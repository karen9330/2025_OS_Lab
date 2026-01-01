#include <linux/fs.h>
#include <linux/uaccess.h>
#include "osfs.h"

static void osfs_dump_extents(const char *tag, struct osfs_inode *oi)
{
    int e;
    pr_info("[OSFS][%s] ino=%u size=%u blocks=%u extents=%u\n",
            tag, oi->i_ino, oi->i_size, oi->i_blocks, oi->extents_count);

    for (e = 0; e < oi->extents_count; e++) {
        pr_info("  extent[%d] start=%u len=%u\n",
                e, oi->extents[e].start, oi->extents[e].len);
    }
}

/**
 * Function: osfs_read
 * Description: Reads data from a file.
 * Inputs:
 *   - filp: The file pointer representing the file to read from.
 *   - buf: The user-space buffer to copy the data into.
 *   - len: The number of bytes to read.
 *   - ppos: The file position pointer.
 * Returns:
 *   - The number of bytes read on success.
 *   - 0 if the end of the file is reached.
 *   - -EFAULT if copying data to user space fails.
 */
static ssize_t osfs_read(struct file *filp, char __user *buf, size_t len, loff_t *ppos)
{
    struct inode *inode = file_inode(filp);
    struct osfs_inode *oi = inode->i_private;
    struct osfs_sb_info *sb_info = inode->i_sb->s_fs_info;

    // If the file has not been allocated a data block, it indicates the file is empty
    if (*ppos >= oi->i_size) return 0;

    if (*ppos + len > oi->i_size) len = oi->i_size - *ppos;

    size_t left = len;
    size_t copied = 0;
    
    // Step1. 判斷還有沒有沒讀完的 bytes
    while (left > 0) {
        // Step2. 把 logical block -> physical block
        uint32_t lblock = (uint32_t)(*ppos / BLOCK_SIZE);
        uint32_t off = (uint32_t)(*ppos % BLOCK_SIZE);
        uint32_t pblock;
        int ret = osfs_map_block(oi, lblock, &pblock);
        if(ret) break;

        // Step3. 可能要讀的檔案是跨 blocks 的, 需要決定讀取當前 block 的範圍
        size_t chunk = min_t(size_t, left, (size_t)(BLOCK_SIZE - off));

        // Step4. 把資料取出來放到 user buffer
        char *src = (char *)sb_info->data_blocks + pblock * BLOCK_SIZE + off;
        if (copy_to_user(buf + copied, src, chunk)) return -EFAULT;

        *ppos += chunk;     // 更新讀檔案的位置
        copied += chunk;    // 更新已經讀的 bytes 數
        left -= chunk;      // 更新剩下還沒讀完的 bytes 數
    }
    

    return (ssize_t)copied;
}


/**
 * Function: osfs_write
 * Description: Writes data to a file.
 * Inputs:
 *   - filp: The file pointer representing the file to write to.
 *   - buf: The user-space buffer containing the data to write.
 *   - len: The number of bytes to write.
 *   - ppos: The file position pointer.
 * Returns:
 *   - The number of bytes written on success.
 *   - -EFAULT if copying data from user space fails.
 *   - Adjusted length if the write exceeds the block size.
 */
static ssize_t osfs_write(struct file *filp, const char __user *buf, size_t len, loff_t *ppos)
{   

    struct inode *inode = file_inode(filp);
    struct osfs_inode *oi = inode->i_private;
    struct osfs_sb_info *sb_info = inode->i_sb->s_fs_info;

    // Step1. 先計算寫完檔案後需要的 bytes 數
    loff_t end_pos = *ppos + (loff_t)len;
    uint32_t want_blocks = (uint32_t)((end_pos + BLOCK_SIZE - 1) / BLOCK_SIZE);
    pr_info("[OSFS] write ino=%lu ppos=%lld len=%zu\n",inode->i_ino, *ppos, len);

    int ret = osfs_ensure_blocks(sb_info, oi, want_blocks);
    if (ret) return ret;

    size_t left = len;
    size_t written = 0;

    // Step2. 判斷還有沒有還沒寫入的 bytes
    while (left > 0) {
        // Step3. 把 logical block -> physical block
        uint32_t lblock = (uint32_t)(*ppos / BLOCK_SIZE);
        uint32_t off = (uint32_t)(*ppos % BLOCK_SIZE);
        uint32_t pblock;

        ret = osfs_map_block(oi, lblock, &pblock);
        if (ret) return -EIO;

        // Step4. 可能需要跨 blocks 寫, 所以要判斷當前的 block 還能再寫多少 bytes
        size_t chunk = min_t(size_t, left, (size_t)(BLOCK_SIZE - off));

        // Step5. 把資料從 user buffer 取出放到 kernel buffer
        char *dst = (char *)sb_info->data_blocks + pblock * BLOCK_SIZE + off;
        if (copy_from_user(dst, buf + written, chunk)) return -EFAULT;
        
        *ppos += chunk;
        written += chunk;
        left -= chunk;
    }
    
    if (oi->i_size < (uint32_t)(*ppos)) oi->i_size = (uint32_t)(*ppos);
        
    oi->__i_mtime = oi->__i_ctime = current_time(inode);
    inode->i_size = oi->i_size;
    inode_set_mtime_to_ts(inode, oi->__i_mtime);
    inode_set_ctime_to_ts(inode, oi->__i_ctime);
    
    mark_inode_dirty(inode);
    osfs_dump_extents("write_done", oi);

    return (ssize_t)written;
}

/**
 * Struct: osfs_file_operations
 * Description: Defines the file operations for regular files in osfs.
 */
const struct file_operations osfs_file_operations = {
    .open = generic_file_open, // Use generic open or implement osfs_open if needed
    .read = osfs_read,
    .write = osfs_write,
    .llseek = default_llseek,
    // Add other operations as needed
};

/**
 * Struct: osfs_file_inode_operations
 * Description: Defines the inode operations for regular files in osfs.
 * Note: Add additional operations such as getattr as needed.
 */
const struct inode_operations osfs_file_inode_operations = {
    // Add inode operations here, e.g., .getattr = osfs_getattr,
};


/** echo hi > /mnt/osfs/a 用到：
 * osfs_file_operations.write = osfs_write 來寫入東西到檔案裡
 */

 /** cat /mnt/osfs/a 用到：
  * osfs_file_operations.read = osfs_read 來讀檔案
  * 
  */
