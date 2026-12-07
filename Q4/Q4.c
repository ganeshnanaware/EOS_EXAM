#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/slab.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/i2c.h>
#include <linux/pm.h>
#include "platform.h"

#define COMPATIBLE "example,embedded-device"
#define ADDRESS 0x50
#define PERIPHERAL_ID 0xA5

static void mock_transfer(struct i2c_msg *msgs, int num)
{
	int i;
	for(i = 0; i < num; i++)
	{
		if(msgs[i].flags & I2C_M_RD)
		{
			msgs[i].buf[0] = PERIPHERAL_ID;
		}
		pr_info("i2c %s addr 0x%x\n", (msgs[i].flags & I2C_M_RD) ? "read" : "write", msgs[i].addr);
	}
}

static void peripheral_write(int addr, u8 reg, u8 val)
{
	u8 data[2] = {reg, val};
	struct i2c_msg msg = { .addr = addr, .len = 2, .buf = data };
	mock_transfer(&msg, 1);
}

static u8 peripheral_id(int addr)
{
	u8 reg = 0;
	u8 id;
	struct i2c_msg msgs[2] = {
		{ .addr = addr, .len = 1, .buf = &reg },
		{ .addr = addr, .flags = I2C_M_RD, .len = 1, .buf = &id }
	};
	mock_transfer(msgs, 2);
	return id;
}

static int my_probe(struct platform_device *pdev)
{
	struct platform_data *pdata = dev_get_platdata(&pdev->dev);
	int *addr;

	if(pdev->dev.of_node)
	{
		pr_info("Device Tree Node Matched\n");
	}
	else
	{
		pr_info("Device Matched by Name\n");
	}
	pr_info("Compatible String: %s\n", COMPATIBLE);
	pr_info("Probe Function Called\n");

	if(!platform_get_resource(pdev, IORESOURCE_MEM, 0))
	{
		pr_err("No resource found\n");
		return -ENODEV;
	}
	pr_info("Device Resource Obtained\n");

	addr = kmalloc(sizeof(*addr), GFP_KERNEL);
	if(!addr)
	{
		pr_err("Memory allocation failed\n");
		return -ENOMEM;
	}
	*addr = pdata ? pdata->address : ADDRESS;

	peripheral_write(*addr, 0x01, 0x01);
	if(peripheral_id(*addr) != PERIPHERAL_ID)
	{
		pr_err("Peripheral Initialization Failed\n");
		kfree(addr);
		return -ENODEV;
	}
	dev_set_drvdata(&pdev->dev, addr);
	pr_info("Peripheral Initialized Successfully\n");
	return 0;
}

static void my_remove(struct platform_device *pdev)
{
	int *addr = dev_get_drvdata(&pdev->dev);
	pr_info("Remove Callback Invoked\n");
	peripheral_write(*addr, 0x01, 0x00);
	kfree(addr);
	pr_info("Device Resources Released\n");
}

static int my_suspend(struct device *dev)
{
	int *addr = dev_get_drvdata(dev);
	pr_info("Device Suspend Callback Invoked\n");
	peripheral_write(*addr, 0x01, 0x00);
	pr_info("Peripheral Entering Low Power State\n");
	return 0;
}

static int my_resume(struct device *dev)
{
	int *addr = dev_get_drvdata(dev);
	pr_info("Device Resume Callback Invoked\n");
	peripheral_write(*addr, 0x01, 0x01);
	pr_info("Peripheral Restored Successfully\n");
	return 0;
}

static const struct dev_pm_ops my_pm_ops = {
	.suspend = my_suspend,
	.resume = my_resume
};

static const struct of_device_id my_of_match[] = {
	{ .compatible = COMPATIBLE },
	{ }
};
MODULE_DEVICE_TABLE(of, my_of_match);

static struct platform_driver my_driver = {
	.probe = my_probe,
	.remove = my_remove,
	.driver = {
		.name = "example-device",
		.of_match_table = my_of_match,
		.pm = &my_pm_ops
	}
};

static int __init my_init(void)
{
	int ret;
	ret = platform_driver_register(&my_driver);
	if(ret < 0)
	{
		pr_err("Platform driver register failed\n");
		return ret;
	}
	pr_info("Platform Driver Registered\n");
	pr_info("Waiting for Matching Device...\n");
	return 0;
}

static void __exit my_exit(void)
{
	platform_driver_unregister(&my_driver);
	pr_info("Platform Driver Unregistered\n");
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("platform driver with device tree match, mock i2c and power management");
MODULE_AUTHOR("Ganesh");
