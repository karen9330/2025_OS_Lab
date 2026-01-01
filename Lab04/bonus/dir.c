#include <linux/fs.h>
#include <linux/string.h>
#include <linux/timekeeping.h>
#include "osfs.h"

// 根據第 n 個 directory entry, 回傳 physical address
static inline void *osfs_dir_entry_ptr(struct osfs_sb_info *sb_info,
                                       struct osfs_inode *dir_oi,
                                       uint32_t entry_index)
{
    uint32_t block_index = entry_index / MAX_DIR_ENTRIES;
    uint32_t within = entry_index % MAX_DIR_ENTRIES;

    uint32_t pblock;
    if (osfs_map_block(dir_oi, block_index, &pblock))
        return NULL;

    return (char *)sb_info->data_blocks + pblock * BLOCK_SIZE + within * sizeof(struct osfs_dir_entry);
}

// 在 directory 中新增一個 entry
static int osfs_add_dir_entry(struct inode *dir, uint32_t inode_no, const char *name, size_t name_len)
{
    struct osfs_sb_info *sb_info = dir->i_sb->s_fs_info;
    struct osfs_inode *parent = dir->i_private;

    if (name_len == 0 || name_len >= MAX_FILENAME_LEN) return -ENAMETOOLONG;

    uint32_t entry_count = parent->i_size / sizeof(struct osfs_dir_entry);

    // 確保 directory 有足夠的 blocks 放新的 entry
    uint32_t need_block_index = entry_count / MAX_DIR_ENTRIES;
    uint32_t want_blocks = need_block_index + 1;

    // osfs_ensure_blocks() 才會真正去配置 blocks
    int ret = osfs_ensure_blocks(sb_info, parent, want_blocks);
    if (ret) return ret;

    // 檢查重複命名
    for (uint32_t i = 0; i < entry_count; i++) {
        struct osfs_dir_entry *e = osfs_dir_entry_ptr(sb_info, parent, i);
        if (!e) return -EIO;

        if (strlen(e->filename) == name_len &&
            strncmp(e->filename, name, name_len) == 0) {
            return -EEXIST;
        }
    }

    struct osfs_dir_entry *new_e = osfs_dir_entry_ptr(sb_info, parent, entry_count);
    if (!new_e) return -EIO;

    strncpy(new_e->filename, name, name_len);
    new_e->filename[name_len] = '\0';
    new_e->inode_no = inode_no;

    parent->i_size += sizeof(struct osfs_dir_entry);
    dir->i_size = parent->i_size;
    parent->__i_mtime = parent->__i_ctime = current_time(dir);
    inode_set_mtime_to_ts(dir, parent->__i_mtime);
    inode_set_ctime_to_ts(dir, parent->__i_ctime);

    mark_inode_dirty(dir);
    return 0;
}

static struct dentry *osfs_lookup(struct inode *dir, struct dentry *dentry, unsigned int flags)
{
    struct osfs_sb_info *sb_info = dir->i_sb->s_fs_info;
    struct osfs_inode *parent = dir->i_private;

    uint32_t entry_count = parent->i_size / sizeof(struct osfs_dir_entry);

    for (uint32_t i = 0; i < entry_count; i++) {
        struct osfs_dir_entry *e = osfs_dir_entry_ptr(sb_info, parent, i);
        if (!e) return NULL;

        if (strlen(e->filename) == dentry->d_name.len &&
            strncmp(e->filename, dentry->d_name.name, dentry->d_name.len) == 0) {
            struct inode *inode = osfs_iget(dir->i_sb, e->inode_no);
            if (IS_ERR(inode))
                return ERR_CAST(inode);
            return d_splice_alias(inode, dentry);
        }
    }

    return NULL;
}

static int osfs_iterate(struct file *filp, struct dir_context *ctx)
{
    struct inode *inode = file_inode(filp);
    struct osfs_sb_info *sb_info = inode->i_sb->s_fs_info;
    struct osfs_inode *dir_oi = inode->i_private;

    if (ctx->pos == 0) {
        if (!dir_emit_dots(filp, ctx))
            return 0;
    }

    uint32_t entry_count = dir_oi->i_size / sizeof(struct osfs_dir_entry);

    uint32_t i = (ctx->pos >= 2) ? (uint32_t)(ctx->pos - 2) : 0;

    for (; i < entry_count; i++) {
        struct osfs_dir_entry *e = osfs_dir_entry_ptr(sb_info, dir_oi, i);
        if (!e) return 0;

        if (!dir_emit(ctx, e->filename, strlen(e->filename), e->inode_no, DT_UNKNOWN)) return 0;

        ctx->pos++;
    }

    return 0;
}

/* extent-based new inode: 只有在 write 的時候才會 osfs_ensure_blocks() 分配 blocks*/
struct inode *osfs_new_inode(const struct inode *dir, umode_t mode)
{
    struct super_block *sb = dir->i_sb;
    struct osfs_sb_info *sb_info = sb->s_fs_info;

    if (!S_ISDIR(mode) && !S_ISREG(mode))
        return ERR_PTR(-EINVAL);

    if (sb_info->nr_free_inodes == 0)
        return ERR_PTR(-ENOSPC);

    int ino = osfs_get_free_inode(sb_info);
    if (ino < 0)
        return ERR_PTR(ino);

    struct inode *inode = new_inode(sb);
    if (!inode)
        return ERR_PTR(-ENOMEM);

    inode_init_owner(&nop_mnt_idmap, inode, dir, mode);
    inode->i_ino = ino;
    inode->i_sb = sb;
    inode->i_size = 0;
    simple_inode_init_ts(inode);

    if (S_ISDIR(mode)) {
        inode->i_op = &osfs_dir_inode_operations;
        inode->i_fop = &osfs_dir_operations;
        set_nlink(inode, 2);
    } else {
        inode->i_op = &osfs_file_inode_operations;
        inode->i_fop = &osfs_file_operations;
        set_nlink(inode, 1);
    }

    struct osfs_inode *oi = osfs_get_osfs_inode(sb, ino);
    if (!oi) {
        iput(inode);
        return ERR_PTR(-EIO);
    }
    memset(oi, 0, sizeof(*oi));

    oi->i_ino = ino;
    oi->i_mode = inode->i_mode;
    oi->i_uid = i_uid_read(inode);
    oi->i_gid = i_gid_read(inode);
    oi->i_size = 0;
    oi->i_blocks = 0;
    oi->extents_count = 0;
    oi->__i_atime = oi->__i_mtime = oi->__i_ctime = current_time(inode);

    inode->i_private = oi;

    mark_inode_dirty(inode);
    return inode;
}

static int osfs_create(struct mnt_idmap *idmap,
                       struct inode *dir,
                       struct dentry *dentry,
                       umode_t mode,
                       bool excl)
{
    if (dentry->d_name.len == 0 || dentry->d_name.len >= MAX_FILENAME_LEN)
        return -ENAMETOOLONG;

    // 建立新 inode (no blocks allocated)
    struct inode *inode = osfs_new_inode(dir, S_IFREG | mode);
    if (IS_ERR(inode))
        return PTR_ERR(inode);

    // 把這個檔案加入 parent directory entries
    int ret = osfs_add_dir_entry(dir, (uint32_t)inode->i_ino,
                                 dentry->d_name.name, dentry->d_name.len);
    if (ret) {
        iput(inode);
        return ret;
    }

    // 把 inode 綁到 dentry
    d_instantiate(dentry, inode);
    mark_inode_dirty(inode);
    return 0;
}

const struct inode_operations osfs_dir_inode_operations = {
    .lookup = osfs_lookup,
    .create = osfs_create,
    // Add other operations as needed
};

const struct file_operations osfs_dir_operations = {
    .iterate_shared = osfs_iterate,
    .llseek = generic_file_llseek,
    // Add other operations as needed
};

/** ls /mnt/osfs 用到:
 * osfs_dir_operations.iterate_shared = osfs_iterate 來遍歷所有根目錄內的檔案
*/

/**
 * touch /mnt/osfs/a 用到：
 * osfs_dir_inode_operations.lookup = osfs_lookup  確認是否已存在
 * osfs_dir_inode_operations.create = osfs_create 若不存在才會建立
*/
