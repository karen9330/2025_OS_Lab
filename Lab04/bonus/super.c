#include <linux/fs.h>
#include <linux/pagemap.h>
#include <linux/vmalloc.h>
#include <linux/timekeeping.h>
#include "osfs.h"

const struct super_operations osfs_super_ops = {
    .statfs = simple_statfs,
    .drop_inode = generic_delete_inode,
    .destroy_inode = osfs_destroy_inode,
};

void osfs_destroy_inode(struct inode *inode)
{
    inode->i_private = NULL;
}

int osfs_fill_super(struct super_block *sb, void *data, int silent)
{
    struct inode *root_inode;
    struct osfs_sb_info *sb_info;
    void *memory_region;
    size_t total_memory_size;

    total_memory_size = sizeof(struct osfs_sb_info) +
                        INODE_BITMAP_SIZE * sizeof(unsigned long) +
                        BLOCK_BITMAP_SIZE * sizeof(unsigned long) +
                        INODE_COUNT * sizeof(struct osfs_inode) +
                        DATA_BLOCK_COUNT * BLOCK_SIZE;

    memory_region = vmalloc(total_memory_size);
    if (!memory_region)
        return -ENOMEM;

    memset(memory_region, 0, total_memory_size);

    sb_info = (struct osfs_sb_info *)memory_region;
    sb_info->magic = OSFS_MAGIC;
    sb_info->block_size = BLOCK_SIZE;
    sb_info->inode_count = INODE_COUNT;
    sb_info->block_count = DATA_BLOCK_COUNT;

    sb_info->nr_free_inodes = INODE_COUNT - 1; /* reserve ROOT */
    sb_info->nr_free_blocks = DATA_BLOCK_COUNT;

    sb_info->inode_bitmap = (unsigned long *)(sb_info + 1);
    sb_info->block_bitmap = sb_info->inode_bitmap + INODE_BITMAP_SIZE;
    sb_info->inode_table  = (void *)(sb_info->block_bitmap + BLOCK_BITMAP_SIZE);
    sb_info->data_blocks  = (void *)((char *)sb_info->inode_table +
                                     INODE_COUNT * sizeof(struct osfs_inode));

    memset(sb_info->inode_bitmap, 0, INODE_BITMAP_SIZE * sizeof(unsigned long));
    memset(sb_info->block_bitmap, 0, BLOCK_BITMAP_SIZE * sizeof(unsigned long));

    sb->s_magic = sb_info->magic;
    sb->s_fs_info = sb_info;
    sb->s_op = &osfs_super_ops;

    root_inode = new_inode(sb);
    if (!root_inode) {
        vfree(memory_region);
        return -ENOMEM;
    }

    root_inode->i_ino = ROOT_INODE;
    root_inode->i_sb = sb;
    root_inode->i_op = &osfs_dir_inode_operations;
    root_inode->i_fop = &osfs_dir_operations;
    root_inode->i_mode = S_IFDIR | 0755;
    set_nlink(root_inode, 2);
    simple_inode_init_ts(root_inode);
    inode_init_owner(&nop_mnt_idmap, root_inode, NULL, root_inode->i_mode);

    /* init root osfs_inode */
    struct osfs_inode *root_oi = osfs_get_osfs_inode(sb, ROOT_INODE);
    if (!root_oi) {
        iput(root_inode);
        vfree(memory_region);
        return -EIO;
    }
    memset(root_oi, 0, sizeof(*root_oi));

    root_oi->i_ino = ROOT_INODE;
    root_oi->i_mode = root_inode->i_mode;
    root_oi->i_links_count = 2;
    root_oi->i_uid = i_uid_read(root_inode);
    root_oi->i_gid = i_gid_read(root_inode);
    root_oi->i_size = 0;
    root_oi->i_blocks = 0;
    root_oi->extents_count = 0;
    root_oi->__i_atime = root_oi->__i_mtime = root_oi->__i_ctime = current_time(root_inode);

    root_inode->i_private = root_oi;

    set_bit(ROOT_INODE, sb_info->inode_bitmap);

    sb->s_root = d_make_root(root_inode);
    if (!sb->s_root) {
        iput(root_inode);
        vfree(memory_region);
        return -ENOMEM;
    }

    return 0;
}
