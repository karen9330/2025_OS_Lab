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
 * Function: osfs_get_osfs_inode
 * Description: Retrieves the osfs_inode structure for a given inode number.
 * Inputs:
 *   - sb: The superblock of the filesystem.
 *   - ino: The inode number to retrieve.
 * Returns:
 *   - A pointer to the osfs_inode structure if successful.
 *   - NULL if the inode number is invalid or out of bounds.
 */
struct osfs_inode *osfs_get_osfs_inode(struct super_block *sb, uint32_t ino)
{
    struct osfs_sb_info *sb_info = sb->s_fs_info;

    if (ino == 0 || ino >= sb_info->inode_count) // File system inode count upper bound
        return NULL;
    return &((struct osfs_inode *)(sb_info->inode_table))[ino];
}

/**
 * Function: osfs_get_free_inode
 * Description: Allocates a free inode number from the inode bitmap.
 * Inputs:
 *   - sb_info: The superblock information of the filesystem.
 * Returns:
 *   - The allocated inode number on success.
 *   - -ENOSPC if no free inode is available.
 */
int osfs_get_free_inode(struct osfs_sb_info *sb_info)
{
    uint32_t ino;

    for (ino = 1; ino < sb_info->inode_count; ino++) {
        if (!test_bit(ino, sb_info->inode_bitmap)) {
            set_bit(ino, sb_info->inode_bitmap);
            sb_info->nr_free_inodes--;
            return ino;
        }
    }
    pr_err("osfs_get_free_inode: No free inode available\n");
    return -ENOSPC;
}

/**
 * Function: osfs_iget
 * Description: Creates or retrieves a VFS inode from a given inode number.
 * Inputs:
 *   - sb: The superblock of the filesystem.
 *   - ino: The inode number to load.
 * Returns:
 *   - A pointer to the VFS inode on success.
 *   - ERR_PTR(-EFAULT) if the osfs_inode cannot be retrieved.
 *   - ERR_PTR(-ENOMEM) if memory allocation for the inode fails.
 */
struct inode *osfs_iget(struct super_block *sb, unsigned long ino)
{
    struct osfs_inode *osfs_inode;
    struct inode *inode;

    osfs_inode = osfs_get_osfs_inode(sb, ino);
    if (!osfs_inode)
        return ERR_PTR(-EFAULT);

    inode = new_inode(sb);
    if (!inode)
        return ERR_PTR(-ENOMEM);

    inode->i_ino = ino;
    inode->i_sb = sb;
    inode->i_mode = osfs_inode->i_mode;
    i_uid_write(inode, osfs_inode->i_uid);
    i_gid_write(inode, osfs_inode->i_gid);
    inode_set_atime_to_ts(inode, osfs_inode->__i_atime);
    inode_set_mtime_to_ts(inode, osfs_inode->__i_mtime);
    inode_set_ctime_to_ts(inode, osfs_inode->__i_ctime);
    inode->i_size = osfs_inode->i_size;
    inode->i_blocks = osfs_inode->i_blocks;
    inode->i_private = osfs_inode;

    if (S_ISDIR(inode->i_mode)) {
        inode->i_op = &osfs_dir_inode_operations;
        inode->i_fop = &osfs_dir_operations;
    } else if (S_ISREG(inode->i_mode)) {
        inode->i_op = &osfs_file_inode_operations;
        inode->i_fop = &osfs_file_operations;
    }

    // Insert the inode into the inode hash
    insert_inode_hash(inode);

    return inode;
}

/** Not used!!!!
 * Function: osfs_alloc_data_block
 * Description: Allocates a free data block from the block bitmap.
 * Inputs:
 *   - sb_info: The superblock information of the filesystem.
 *   - block_no: Pointer to store the allocated block number.
 * Returns:
 *   - 0 on successful allocation.
 *   - -ENOSPC if no free data block is available.
 */
int osfs_alloc_data_block(struct osfs_sb_info *sb_info, uint32_t *block_no)
{
    uint32_t i;

    for (i = 0; i < sb_info->block_count; i++) {
        if (!test_bit(i, sb_info->block_bitmap)) {
            set_bit(i, sb_info->block_bitmap);
            sb_info->nr_free_blocks--;
            *block_no = i;
            return 0;
        }
    }
    pr_err("osfs_alloc_data_block: No free data block available\n");
    return -ENOSPC;
}

void osfs_free_data_block(struct osfs_sb_info *sb_info, uint32_t block_no)
{
    clear_bit(block_no, sb_info->block_bitmap);
    sb_info->nr_free_blocks++;
}

/* -------- extent -------- */
// 找到 need 個連續的空 block, 並把它們標成已用
int osfs_alloc_extent(struct osfs_sb_info *sb_info,
                             uint32_t need,
                             uint32_t *out_start,
                             uint32_t *out_len)
{
    uint32_t i = 0;

    while (i < sb_info->block_count) {
        // Step1. 跳過已用 block, 找第一個空 block 當開頭
        while (i < sb_info->block_count && test_bit(i, sb_info->block_bitmap))
            i++;
        // 沒有空的 block 可以配置
        if (i == sb_info->block_count) break;

        uint32_t start = i;
        uint32_t run = 0;

        // Step2. 往後數連續空 block, 最多數到 need
        while (i < sb_info->block_count && !test_bit(i, sb_info->block_bitmap) && run < need) {
            run++;
            i++;
        }
        
        // Step3. 如果 run == need, 就代表這一段夠長
        if (run == need) {
            for (uint32_t b = 0; b < need; b++)
                set_bit(start + b, sb_info->block_bitmap);

            sb_info->nr_free_blocks -= need;
            *out_start = start;
            *out_len = need;
            pr_info("[OSFS] alloc_extent need=%u -> start=%u len=%u\n", need, start, need);
            return 0;   // 配置成功回傳 0
        }

        // 不夠長就繼續往後找
    }
    
    return -ENOSPC;
}

// 清空 block
void osfs_zero_blocks(struct osfs_sb_info *sb_info, uint32_t start, uint32_t len)
{
    for (uint32_t b = 0; b < len; b++) {
        char *p = (char *)sb_info->data_blocks + (start + b) * BLOCK_SIZE;
        memset(p, 0, BLOCK_SIZE);
    }
}

// 把分配到的 (start, len) 加到 osfs_inode 的 extents[]
int osfs_add_extent(struct osfs_inode *oi, uint32_t start, uint32_t len)
{
    if (len == 0)
        return 0;
    
    if (oi->extents_count > 0) {
        struct osfs_extent *last = &oi->extents[oi->extents_count - 1];
        /* 
            如果新分配的 extent 剛好緊接在最後一個 extent 後面，就把它 merge 在同一個 extent 中
            例如: extents[0] = {start=2, len=3} (用 block2~4), 若新的 extents = {start=5, len=2}
            則可以和 extents[0] 合併在一起
        */ 
        if (last->start + last->len == start) {
            last->len += len;
            oi->i_blocks += len;
            pr_info("[OSFS] extent merge: last_start=%u new_len=%u => last_len=%u\n",
                    last->start, len, last->len);

            return 0;
        }
    }
    if (oi->extents_count >= OSFS_MAX_EXTENTS)
        return -ENOSPC;
    
    // 新增 extent
    oi->extents[oi->extents_count].start = start;
    oi->extents[oi->extents_count].len = len;
    oi->extents_count++;
    oi->i_blocks += len;
    pr_info("[OSFS] extent add: idx=%u start=%u len=%u\n",
            oi->extents_count, start, len);

    return 0;
}

// read/write 需要用到的 mapping
int osfs_map_block(const struct osfs_inode *oi,
                          uint32_t lblock,
                          uint32_t *pblock)
{
    uint32_t x = lblock;

    for (uint32_t e = 0; e < oi->extents_count; e++) {
        if (x < oi->extents[e].len) {
            *pblock = oi->extents[e].start + x;
            return 0;
        }
        x -= oi->extents[e].len;
    }
    return -ENOENT; // 還沒配置到這個 logical block
}

// ensure file has at least want_blocks data blocks allocated 
int osfs_ensure_blocks(struct osfs_sb_info *sb_info, struct osfs_inode *oi, uint32_t want_blocks)
{
    if (want_blocks <= oi->i_blocks) return 0;
    pr_info("[OSFS] ensure_blocks ino=%u current=%u want=%u\n",
            oi->i_ino, oi->i_blocks, want_blocks);

    // 負責決定要做幾輪
    while(oi->i_blocks < want_blocks) {
        uint32_t remain = want_blocks - oi->i_blocks;   // 還缺 remain 個 blocks

        int ret = -ENOSPC;
        uint32_t start = 0, len = 0;
        
        // 決定這一輪可以拿到最多幾個 blocks
        for (uint32_t try_len = remain; try_len > 0; try_len--) {
            ret = osfs_alloc_extent(sb_info, try_len, &start, &len);
            if (ret == 0) break;
        }
        if (ret) return ret;
        osfs_zero_blocks(sb_info, start, len);
        ret = osfs_add_extent(oi, start, len);
        
        // oi->extents_count >= OSFS_MAX_EXTENTS 發生時要把 blocks 還回去
        if (ret) {
            /* rollback allocated blocks */
            for (uint32_t b = 0; b < len; b++)
                clear_bit(start + b, sb_info->block_bitmap);
            sb_info->nr_free_blocks += len;
            return ret;
        }
    }
    osfs_dump_extents("ensure_done", oi);
    return 0;
}
