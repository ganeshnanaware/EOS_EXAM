/*
 * Write a linux kernel module that accepts two integer values through module parameters,
 * calculates their sum and product, and exposes the values and results through a procfs
 * entry
 * 1. Implement module initialization and exit functions and include author, description and license metadata.
 * 2. Accept two integer module parameters and calculate their sum and product.
 * 3. Create a /proc entry that displays both input values and the calculated results.
 * 4. Remove the procfs entry when the module is unloaded.
 * */

#include <linux/module.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>

static int a;
static int b;
static int sum;
static int product;
static struct proc_dir_entry *my_proc;

static ssize_t my_read(struct file *file, char __user *buf, size_t count, loff_t *ppos) {
	char data[100];
	int len;
	len = sprintf(data, "a = %d\nb = %d\nsum = %d\nproduct = %d\n", a, b, sum, product);
	return simple_read_from_buffer(buf, count, ppos, data, len);
}

static const struct proc_ops my_proc_ops = {
	.proc_read = my_read
};

static int __init my_init(void) {
	sum = a + b;
	product = a * b;
	my_proc = proc_create("sum_product", 0444, NULL, &my_proc_ops);
	if(!my_proc) {
		pr_err("q1: proc entry failed\n");
		return -ENOMEM;
	}
	pr_info("q1: module init\n");
	pr_info("q1: a = %d, b = %d\n", a, b);
	pr_info("q1: sum = %d, product = %d\n", sum, product);
	return 0;
}

static void __exit my_exit(void) {
	remove_proc_entry("sum_product", NULL);		//remove proc entry
	pr_info("q1: module exit\n");
}

module_param(a, int, 0444);
module_param(b, int, 0444);
module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("module that accepts two integers and shows sum and product");
MODULE_AUTHOR("ATHARVA");
