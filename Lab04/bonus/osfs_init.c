#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/printk.h>   // for pr_info/pr_err
#include "osfs.h"

static struct dentry *osfs_mount(struct file_system_type *fs_type,
                                 int flags,
                                 const char *dev_name,
                                 void *data)
{
    pr_info("osfs_mount: called (flags=0x%x, dev_name=%s)\n",
            flags, dev_name ? dev_name : "(null)");

    return mount_nodev(fs_type, flags, data, osfs_fill_super);
}

static void osfs_kill_superblock(struct super_block *sb)
{
    struct osfs_sb_info *sb_info = sb->s_fs_info;

    pr_info("osfs_kill_superblock: called (sb=%p)\n", sb);
  
    if (sb_info) {
        pr_info("osfs_kill_superblock: freeing sb_info=%p (magic=0x%x)\n", sb_info, sb_info->magic);
        vfree(sb_info);
        sb->s_fs_info = NULL;
        pr_info("osfs_kill_superblock: sb_info freed\n");
    }
    pr_info("osfs_kill_superblock: done\n");
}


static struct file_system_type osfs_type = {
    .owner   = THIS_MODULE,
    .name    = "osfs",
    .mount   = osfs_mount,
    .kill_sb = osfs_kill_superblock,
    .fs_flags = FS_USERNS_MOUNT,
};

static int __init osfs_init(void)
{
    int ret = register_filesystem(&osfs_type);

    if (ret) {
        pr_err("osfs_init: register_filesystem failed ret=%d\n", ret);
        return ret;
    }

    pr_info("osfs_init: filesystem registered (name=%s)\n", osfs_type.name);
    return 0;
}

static void __exit osfs_exit(void)
{
    int ret = unregister_filesystem(&osfs_type);

    if (ret)
        pr_err("osfs_exit: unregister_filesystem failed ret=%d\n", ret);
    else
        pr_info("osfs_exit: filesystem unregistered (name=%s)\n", osfs_type.name);
}

module_init(osfs_init);
module_exit(osfs_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("OSLAB");
MODULE_DESCRIPTION("Extent-based memory filesystem (osfs)");

