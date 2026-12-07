#include <linux/module.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/proc_fs.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/uaccess.h>

#define NAME "monitor"

static int value = 10;
module_param(value, int, 0444);

static int *data;
static struct proc_dir_entry *my_proc;
static struct kobject *my_kobj;

static ssize_t my_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	char text[64];
	int len;
	int sq;
	if(count == 0)
	{
		return 0;
	}
	sq = (*data) * (*data);
	len = sprintf(text, "Configured Value: %d\nSquare: %d\n", *data, sq);
	if(*ppos >= len)
	{
		return 0;
	}
	count = min(count, (size_t)(len - *ppos));
	if(copy_to_user(buf, text + *ppos, count))
	{
		return -EFAULT;
	}
	*ppos += count;
	return count;
}

static const struct proc_ops my_proc_ops = {
	.proc_read = my_read
};

static ssize_t value_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return sprintf(buf, "%d\n", *data);
}

static ssize_t value_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int num;
	if(kstrtoint(buf, 10, &num) < 0)
	{
		return -EINVAL;
	}
	*data = num;
	return count;
}

static struct kobj_attribute value_attr = __ATTR(value, 0664, value_show, value_store);

static int __init my_init(void)
{
	int ret;
	pr_info("Monitoring Module Loaded\n");

	data = kmalloc(sizeof(int), GFP_KERNEL);
	if(!data)
	{
		pr_err("Memory allocation failed\n");
		return -ENOMEM;
	}
	*data = value;
	pr_info("Kernel Memory Allocated Successfully\n");

	my_proc = proc_create(NAME, 0444, NULL, &my_proc_ops);
	if(!my_proc)
	{
		pr_err("Procfs entry failed\n");
		ret = -ENOMEM;
		goto err_mem;
	}
	pr_info("Procfs Entry Created\n");

	my_kobj = kobject_create_and_add(NAME, kernel_kobj);
	if(!my_kobj)
	{
		pr_err("Sysfs directory failed\n");
		ret = -ENOMEM;
		goto err_proc;
	}

	ret = sysfs_create_file(my_kobj, &value_attr.attr);
	if(ret)
	{
		pr_err("Sysfs attribute failed\n");
		goto err_kobj;
	}
	pr_info("Sysfs Attribute Created\n");
	return 0;

err_kobj:
	kobject_put(my_kobj);
err_proc:
	remove_proc_entry(NAME, NULL);
err_mem:
	kfree(data);
	return ret;
}

static void __exit my_exit(void)
{
	pr_info("Monitoring Module Unloaded\n");
	sysfs_remove_file(my_kobj, &value_attr.attr);
	kobject_put(my_kobj);
	pr_info("Sysfs Entry Removed\n");
	remove_proc_entry(NAME, NULL);
	pr_info("Procfs Entry Removed\n");
	kfree(data);
	pr_info("Kernel Memory Released\n");
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("monitor module with procfs and sysfs");
MODULE_AUTHOR("Ganesh");
