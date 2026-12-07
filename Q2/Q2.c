#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include "ioctl.h"

#define DEVICE_NAME "counter"
#define CLASS_NAME "counter_class"
#define CAPACITY 16

struct demo_device
{
	dev_t number;
	struct cdev cdev;
	struct class *class;
	struct device *device;
};

static struct demo_device demo;

struct session
{
	struct demo_device *owner;
	size_t length;
	u8 data[CAPACITY];
};

static int counter;
static DEFINE_MUTEX(lock);

static int my_open(struct inode *inode, struct file *file)
{
	struct session *s;
	s = kzalloc(sizeof(*s), GFP_KERNEL);
	if(!s)
	{
		return -ENOMEM;
	}
	s->owner = &demo;
	file->private_data = s;
	return 0;
}

static int my_release(struct inode *inode, struct file *file)
{
	kfree(file->private_data);
	file->private_data = NULL;
	return 0;
}

static ssize_t my_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	struct session *s = file->private_data;
	if(count == 0)
	{
		return 0;
	}
	if(*ppos == 0)
	{
		mutex_lock(&lock);
		s->length = sprintf(s->data, "%d\n", counter);
		mutex_unlock(&lock);
	}
	if(*ppos >= s->length)
	{
		return 0;
	}
	count = min(count, s->length - (size_t)*ppos);
	if(copy_to_user(buf, s->data + *ppos, count))
	{
		return -EFAULT;
	}
	*ppos += count;
	return count;
}

static ssize_t my_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
	struct session *s = file->private_data;
	int num;
	if(count == 0)
	{
		return 0;
	}
	count = min(count, (size_t)(CAPACITY - 1));
	if(copy_from_user(s->data, buf, count))
	{
		return -EFAULT;
	}
	s->data[count] = '\0';
	if(kstrtoint(s->data, 10, &num) < 0)
	{
		return -EINVAL;
	}
	mutex_lock(&lock);
	if(counter + num < 0)
	{
		mutex_unlock(&lock);
		return -EINVAL;
	}
	counter += num;
	mutex_unlock(&lock);
	return count;
}

static long my_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int num;
	if(_IOC_TYPE(cmd) != COUNTER_MAGIC || _IOC_NR(cmd) > COUNTER_MAX_NR)
	{
		return -ENOTTY;
	}
	switch(cmd)
	{
		case COUNTER_SET:
			if(get_user(num, (int __user *)arg))
			{
				return -EFAULT;
			}
			if(num < 0)
			{
				return -EINVAL;
			}
			mutex_lock(&lock);
			counter = num;
			mutex_unlock(&lock);
			break;
		case COUNTER_GET:
			mutex_lock(&lock);
			num = counter;
			mutex_unlock(&lock);
			if(put_user(num, (int __user *)arg))
			{
				return -EFAULT;
			}
			break;
		case COUNTER_RESET:
			mutex_lock(&lock);
			counter = 0;
			mutex_unlock(&lock);
			break;
		default:
			return -ENOTTY;
	}
	return 0;
}

static const struct file_operations demo_operation = {
	.owner = THIS_MODULE,
	.open = my_open,
	.release = my_release,
	.read = my_read,
	.write = my_write,
	.unlocked_ioctl = my_ioctl
};

static int __init my_init(void)
{
	int ret;

	ret = alloc_chrdev_region(&demo.number, 0, 1, DEVICE_NAME);
	if(ret < 0)
	{
		pr_err("alloc_chrdev_region failed\n");
		return ret;
	}

	cdev_init(&demo.cdev, &demo_operation);
	demo.cdev.owner = THIS_MODULE;
	ret = cdev_add(&demo.cdev, demo.number, 1);
	if(ret < 0)
	{
		pr_err("cdev_add failed\n");
		goto err_numbers;
	}

	demo.class = class_create(CLASS_NAME);
	if(IS_ERR(demo.class))
	{
		pr_err("class_create failed\n");
		ret = PTR_ERR(demo.class);
		goto err_cdev;
	}

	demo.device = device_create(demo.class, NULL, demo.number, NULL, DEVICE_NAME);
	if(IS_ERR(demo.device))
	{
		pr_err("device_create failed\n");
		ret = PTR_ERR(demo.device);
		goto err_class;
	}

	pr_info("Character Device Registered Successfully\n");
	return 0;

err_class:
	class_destroy(demo.class);
err_cdev:
	cdev_del(&demo.cdev);
err_numbers:
	unregister_chrdev_region(demo.number, 1);
	return ret;
}

static void __exit my_exit(void)
{
	device_destroy(demo.class, demo.number);
	class_destroy(demo.class);
	cdev_del(&demo.cdev);
	unregister_chrdev_region(demo.number, 1);
	pr_info("Character Device Unregistered\n");
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("char driver with shared counter, mutex and ioctl");
MODULE_AUTHOR("Ganesh");
