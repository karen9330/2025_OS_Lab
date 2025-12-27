#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <asm/current.h>

#define procfs_name "Mythread_info"
#define BUFSIZE  1024
char buf[BUFSIZE];

static struct proc_dir_entry *my_entry;

static ssize_t Mywrite(struct file *fileptr, const char __user *ubuf, size_t buffer_len, loff_t *offset){
    /* Do nothing */
	return 0;
}


static ssize_t Myread(struct file *fileptr, char __user *ubuf, size_t buffer_len, loff_t *offset){
    /*Your code here*/
    if (*offset > 0) return 0;  // EOF

    int pos = 0, n = 0;
    struct task_struct *thread;
    for_each_thread(current, thread) {
        // Do not list the thread that is currently reading /proc as well.
        if(current->pid == thread->pid) continue;
        n = sprintf(
            &buf[pos],
            "PID: %d, TID: %d, Priority: %d, State: %d\n",
            current->pid, thread->pid, thread->prio, thread->__state
        );
        pos += n;
    }
    int fail = copy_to_user(ubuf, buf, pos);
    if (fail) return -EFAULT;

    *offset += pos;

    return pos;
    /****************/
}

static struct proc_ops Myops = {
    .proc_read = Myread,
    .proc_write = Mywrite,
};

// Load the module
static int My_Kernel_Init(void){
    my_entry = proc_create(procfs_name, 0644, NULL, &Myops);   
    if (!my_entry) return -ENOMEM;
    pr_info("My kernel says Hi");
    return 0;
}

// Unload module
static void My_Kernel_Exit(void){
    if (my_entry) proc_remove(my_entry); 
    pr_info("My kernel says GOODBYE");
}

module_init(My_Kernel_Init);
module_exit(My_Kernel_Exit);

MODULE_LICENSE("GPL");
