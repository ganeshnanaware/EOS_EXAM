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
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#define PROC_NAME "sum_product"

static int a = 0;
static int b = 0;
static long sum;
static long product;	/* long, product of two ints can overflow int */

static struct proc_dir_entry *proc_ent;

/* values given at load time: insmod file.ko a=7 b=5 */
module_param(a, int, 0444);
MODULE_PARM_DESC(a, "first number");
module_param(b, int, 0444);
MODULE_PARM_DESC(b, "second number");

/* runs every time user reads /proc/sum_product */
static int proc_show(struct seq_file *m, void *v)
{
	seq_printf(m, "a       : %d\n", a);
	seq_printf(m, "b       : %d\n", b);
	seq_printf(m, "sum     : %ld\n", sum);
	seq_printf(m, "product : %ld\n", product);
	return 0;
}

static int proc_open_fn(struct inode *inode, struct file *file)
{
	return single_open(file, proc_show, NULL);
}

/* proc_ops is used from kernel 5.6 onwards (older kernels use file_operations) */
static const struct proc_ops proc_fops = {
	.proc_open = proc_open_fn,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init sum_product_init(void)
{
	sum = (long)a + b;
	product = (long)a * b;

	proc_ent = proc_create(PROC_NAME, 0444, NULL, &proc_fops);
	if (proc_ent == NULL) {
		pr_err("sum_product: proc_create failed\n");
		return -ENOMEM;
	}

	pr_info("sum_product: loaded a=%d b=%d sum=%ld product=%ld\n", a, b, sum, product);
	return 0;
}

static void __exit sum_product_exit(void)
{
	/* must remove here, else entry is left behind after module is gone */
	remove_proc_entry(PROC_NAME, NULL);
	pr_info("sum_product: unloaded\n");
}

module_init(sum_product_init);
module_exit(sum_product_exit);

MODULE_AUTHOR("ATHARVA");
MODULE_DESCRIPTION("Sum and product of two module parameters shown in /proc");
MODULE_LICENSE("GPL");
