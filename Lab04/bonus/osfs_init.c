#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include "osfs.h"

static struct dentry *osfs_mount(struct file_system_type *fs_type,
                                 int flags,
                                 const char *dev_name,
                                 void *data)
{
    return mount_nodev(fs_type, flags, data, osfs_fill_super);
}

static void osfs_kill_superblock(struct super_block *sb)
{
    struct osfs_sb_info *sb_info = sb->s_fs_info;
    if (sb_info) {
        vfree(sb_info); /* sb_info is the vmalloc base */
        sb->s_fs_info = NULL;
    }
    kill_litter_super(sb);
}

static struct file_system_type osfs_type = {
    .owner = THIS_MODULE,
    .name = "osfs",
    .mount = osfs_mount,
    .kill_sb = osfs_kill_superblock,
    .fs_flags = FS_USERNS_MOUNT,
};

static int __init osfs_init(void)
{
    return register_filesystem(&osfs_type);
}

static void __exit osfs_exit(void)
{
    unregister_filesystem(&osfs_type);
}

module_init(osfs_init);
module_exit(osfs_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("OSLAB");
MODULE_DESCRIPTION("Extent-based memory filesystem (osfs)");
