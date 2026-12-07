#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/workqueue.h>
#include <linux/atomic.h>
#include <linux/delay.h>

static int interval = 2000;
module_param(interval, int, 0444);

static struct timer_list my_timer;
static struct work_struct my_work;
static atomic_t count = ATOMIC_INIT(0);

static void my_work_fn(struct work_struct *work)
{
	msleep(100);
	atomic_inc(&count);
	pr_info("Workqueue Executed\n");
	pr_info("Expiration Count: %d\n", atomic_read(&count));
}

static void my_timer_fn(struct timer_list *t)
{
	pr_info("Timer Expired\n");
	schedule_work(&my_work);
	pr_info("Workqueue Scheduled\n");
	mod_timer(&my_timer, jiffies + msecs_to_jiffies(interval));
}

static int __init my_init(void)
{
	if(interval <= 0)
	{
		pr_err("interval must be greater than 0\n");
		return -EINVAL;
	}
	pr_info("Monitoring Module Loaded\n");
	pr_info("Timer Interval: %d ms\n", interval);
	INIT_WORK(&my_work, my_work_fn);
	timer_setup(&my_timer, my_timer_fn, 0);
	mod_timer(&my_timer, jiffies + msecs_to_jiffies(interval));
	return 0;
}

static void __exit my_exit(void)
{
	pr_info("Stopping Timer...\n");
	timer_shutdown_sync(&my_timer);
	pr_info("Cancelling Pending Work...\n");
	cancel_work_sync(&my_work);
	pr_info("Final Expiration Count: %d\n", atomic_read(&count));
	pr_info("Monitoring Module Unloaded\n");
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("kernel timer with workqueue");
MODULE_AUTHOR("Ganesh");
