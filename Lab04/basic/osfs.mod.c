#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0xf0952290, "inode_init_owner" },
	{ 0xa61fd7aa, "__check_object_size" },
	{ 0x48a369e7, "d_instantiate" },
	{ 0x092a35a2, "_copy_from_user" },
	{ 0xd9320bb3, "new_inode" },
	{ 0x5276d427, "unregister_filesystem" },
	{ 0x496c4c28, "simple_statfs" },
	{ 0xf40e3a0a, "d_make_root" },
	{ 0x5a844b26, "__x86_indirect_thunk_r15" },
	{ 0xcbbfdefc, "d_splice_alias" },
	{ 0x70e0c1c5, "current_time" },
	{ 0x1feae725, "iput" },
	{ 0x5276d427, "register_filesystem" },
	{ 0xd272d446, "__fentry__" },
	{ 0x0fd60c7d, "simple_inode_init_ts" },
	{ 0x5a844b26, "__x86_indirect_thunk_rax" },
	{ 0xe8213e80, "_printk" },
	{ 0xd272d446, "__stack_chk_fail" },
	{ 0x3b3c2af8, "make_kuid" },
	{ 0x9479a1e8, "strnlen" },
	{ 0x90a48d82, "__ubsan_handle_out_of_bounds" },
	{ 0xd7a59a65, "vmalloc_noprof" },
	{ 0x7d59fc3e, "set_nlink" },
	{ 0x2435d559, "strncmp" },
	{ 0x9cd884fc, "from_kgid" },
	{ 0xc609ff70, "strncpy" },
	{ 0xe54e0a6b, "__fortify_panic" },
	{ 0x47685acf, "default_llseek" },
	{ 0x0b9b0e46, "from_kuid" },
	{ 0x27683a56, "memset" },
	{ 0x5a844b26, "__x86_indirect_thunk_r10" },
	{ 0x3233b4b3, "__insert_inode_hash" },
	{ 0xd272d446, "__x86_return_thunk" },
	{ 0x092a35a2, "_copy_to_user" },
	{ 0x0e95b205, "make_kgid" },
	{ 0x0e6b39cf, "mount_nodev" },
	{ 0xf1de9e85, "vfree" },
	{ 0xbcedd390, "generic_delete_inode" },
	{ 0x69861528, "generic_file_open" },
	{ 0x6ddd330c, "d_parent_ino" },
	{ 0x3720ad3e, "__mark_inode_dirty" },
	{ 0x47685acf, "generic_file_llseek" },
	{ 0x55149154, "inode_set_ctime_to_ts" },
	{ 0x86c49e96, "nop_mnt_idmap" },
	{ 0x70eca2ca, "module_layout" },
};

static const u32 ____version_ext_crcs[]
__used __section("__version_ext_crcs") = {
	0xf0952290,
	0xa61fd7aa,
	0x48a369e7,
	0x092a35a2,
	0xd9320bb3,
	0x5276d427,
	0x496c4c28,
	0xf40e3a0a,
	0x5a844b26,
	0xcbbfdefc,
	0x70e0c1c5,
	0x1feae725,
	0x5276d427,
	0xd272d446,
	0x0fd60c7d,
	0x5a844b26,
	0xe8213e80,
	0xd272d446,
	0x3b3c2af8,
	0x9479a1e8,
	0x90a48d82,
	0xd7a59a65,
	0x7d59fc3e,
	0x2435d559,
	0x9cd884fc,
	0xc609ff70,
	0xe54e0a6b,
	0x47685acf,
	0x0b9b0e46,
	0x27683a56,
	0x5a844b26,
	0x3233b4b3,
	0xd272d446,
	0x092a35a2,
	0x0e95b205,
	0x0e6b39cf,
	0xf1de9e85,
	0xbcedd390,
	0x69861528,
	0x6ddd330c,
	0x3720ad3e,
	0x47685acf,
	0x55149154,
	0x86c49e96,
	0x70eca2ca,
};
static const char ____version_ext_names[]
__used __section("__version_ext_names") =
	"inode_init_owner\0"
	"__check_object_size\0"
	"d_instantiate\0"
	"_copy_from_user\0"
	"new_inode\0"
	"unregister_filesystem\0"
	"simple_statfs\0"
	"d_make_root\0"
	"__x86_indirect_thunk_r15\0"
	"d_splice_alias\0"
	"current_time\0"
	"iput\0"
	"register_filesystem\0"
	"__fentry__\0"
	"simple_inode_init_ts\0"
	"__x86_indirect_thunk_rax\0"
	"_printk\0"
	"__stack_chk_fail\0"
	"make_kuid\0"
	"strnlen\0"
	"__ubsan_handle_out_of_bounds\0"
	"vmalloc_noprof\0"
	"set_nlink\0"
	"strncmp\0"
	"from_kgid\0"
	"strncpy\0"
	"__fortify_panic\0"
	"default_llseek\0"
	"from_kuid\0"
	"memset\0"
	"__x86_indirect_thunk_r10\0"
	"__insert_inode_hash\0"
	"__x86_return_thunk\0"
	"_copy_to_user\0"
	"make_kgid\0"
	"mount_nodev\0"
	"vfree\0"
	"generic_delete_inode\0"
	"generic_file_open\0"
	"d_parent_ino\0"
	"__mark_inode_dirty\0"
	"generic_file_llseek\0"
	"inode_set_ctime_to_ts\0"
	"nop_mnt_idmap\0"
	"module_layout\0"
;

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "E87338F7E486F8D4FAE90EB");
