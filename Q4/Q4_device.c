#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/ioport.h>
#include <linux/platform_device.h>
#include "platform.h"

static struct resource my_res[] = {
	{
		.start = 0x10000000,
		.end = 0x100000ff,
		.flags = IORESOURCE_MEM
	}
};

static struct platform_data my_pdata = {
	.address = 0x50
};

static void my_release(struct device *dev)
{
}

static struct platform_device my_device = {
	.name = "example-device",
	.id = 0,
	.resource = my_res,
	.num_resources = ARRAY_SIZE(my_res),
	.dev = {
		.platform_data = &my_pdata,
		.release = my_release
	}
};

static int __init my_init(void)
{
	int ret;
	ret = platform_device_register(&my_device);
	if(ret < 0)
	{
		pr_err("Platform device register failed\n");
		return ret;
	}
	pr_info("Virtual Platform Device Registered\n");
	return 0;
}

static void __exit my_exit(void)
{
	platform_device_unregister(&my_device);
	pr_info("Virtual Platform Device Unregistered\n");
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("virtual platform device for testing the platform driver");
MODULE_AUTHOR("GANESH");
