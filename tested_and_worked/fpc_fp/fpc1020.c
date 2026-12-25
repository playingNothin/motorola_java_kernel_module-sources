/*
 * fpc1020.c - FPC fingerprint sensor GPIO/IRQ/sysfs companion driver
 *
 * Reconstructed from the stock G20 module ko/socko/fpc_fp.ko
 * (DWARF types + AArch64 disassembly; Fingerprints AB authored,
 * sheldon <sheldon.xie@fingerprints.com>).
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/device.h>
#include <linux/sysfs.h>
#include <linux/interrupt.h>
#include <linux/pm_wakeup.h>
#include <linux/pinctrl/consumer.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/spi/spi.h>
#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/string.h>

static const struct attribute_group fpc_attribute_group;
static struct device_attribute dev_attr_irq;

struct fpc_dev {
	int clk_enable;
	int wakeup_enable;
	int irq_num;
	int gpio[3];
	struct device *dev;
	void *spidev;
	struct wakeup_source *ttw_wl;
	struct platform_device *pldev;
};

struct fpc_pinctl_dts {
	char name[12];
	u8 ms;
};

static struct fpc_dev m_dev;

static const char m_gpio_name[3][16] = {
	"fpc,vdd",
	"fpreset-gpios",
	"fpint-gpios",
};

static const struct fpc_pinctl_dts m_pdts[8] = {
	{"fpc_vdd_on", 2},
	{"fpc_rst_high", 2},
	{"fpc_rst_low", 3},
	{"fpc_rst_high", 0},
	{"fpc_spi_cs", 0},
	{"fpc_spi_clk", 0},
	{"fpc_spi_miso", 0},
	{"fpc_spi_mosi", 0},
};

static irqreturn_t fpc_irq_handler(int irq, void *dev_id)
{
	if (m_dev.wakeup_enable == 1)
		pm_wakeup_ws_event(m_dev.ttw_wl, 1000, 0);

	sysfs_notify(&m_dev.dev->kobj, NULL, dev_attr_irq.attr.name);

	return 1;
}

static void fpc_gpio_reset(void)
{
	gpio_direction_output(m_dev.gpio[1], 1);
	msleep(2);
	gpio_set_value(m_dev.gpio[1], 0);
	msleep(3);
	gpio_set_value(m_dev.gpio[1], 1);

	printk(KERN_INFO "%s\n", __func__);
}

static void fpc_gpio_power(int state)
{
	int i;

	if (m_dev.gpio[0] >= 0) {
		gpio_direction_output(m_dev.gpio[0], state == 9);
		msleep(2);
	}

	if (state == 10) {
		for (i = 0; i < 3; i++) {
			if (m_dev.gpio[i] >= 0)
				devm_gpio_free(m_dev.dev, m_dev.gpio[i]);
		}

		disable_irq_wake(m_dev.irq_num);
		devm_free_irq(m_dev.dev, m_dev.irq_num, &m_dev);
	}

	printk(KERN_INFO "%s, %s\n", __func__, (state == 9) ? "on" : "off");
}

static int fpc_pinctrl_gpio(void)
{
	int i;
	struct pinctrl *ptl;
	struct pinctrl_state *ptl_s;

	ptl = devm_pinctrl_get(m_dev.dev);
	if (IS_ERR(ptl)) {
		printk(KERN_INFO "%s, no pinctrl dts, run gpio func\n",
		       __func__);
		fpc_gpio_power(9);
		fpc_gpio_reset();
		return -1;
	}

	for (i = 0; i < 3; i++) {
		ptl_s = pinctrl_lookup_state(ptl, m_pdts[i].name);
		if (IS_ERR(ptl_s)) {
			printk(KERN_INFO "%s, not found %s\n",
			       __func__, m_pdts[i].name);
		} else {
			pinctrl_select_state(ptl, ptl_s);
			msleep(m_pdts[i].ms);
		}
	}

#pragma clang loop unroll(disable)
	for (i = 3; i < 8; i++) {
		ptl_s = pinctrl_lookup_state(ptl, m_pdts[i].name);
		if (IS_ERR(ptl_s)) {
			printk(KERN_INFO "%s, not found %s\n",
			       __func__, m_pdts[i].name);
		} else {
			pinctrl_select_state(ptl, ptl_s);
		}
	}

	return 0;
}

static int fpc_request_gpio(void)
{
	int i;
	int status;
	struct device_node *node;

	node = of_find_compatible_node(NULL, NULL, "chipone,fingerprint");
	if (!node) {
		printk(KERN_ERR "%s, err is %s in dts ?\n",
		       __func__, "fpc,fpc1020");
		return -1;
	}

	for (i = 0; i < 3; i++) {
		status = of_get_named_gpio_flags(node, m_gpio_name[i], 0, NULL);
		m_dev.gpio[i] = status;
		if (status >= 0) {
			status = devm_gpio_request(m_dev.dev, status,
						   m_gpio_name[i]);
			if (status) {
				printk(KERN_ERR
				       "%s, err devm_gpio_request status = %d, gpio = %d\n",
				       __func__, status, m_dev.gpio[i]);
				return status;
			}
		} else {
			printk(KERN_INFO "%s, not found %s in dts\n",
			       __func__, m_gpio_name[i]);
		}
	}

	printk(KERN_INFO "%s\n", __func__);
	return 0;
}

static int fpc_request_irq(void)
{
	int status;
	int irq_gpio = m_dev.gpio[2];
	int irqf = IRQF_TRIGGER_RISING | IRQF_ONESHOT | IRQF_NO_SUSPEND;

	gpio_direction_input(irq_gpio);

	m_dev.irq_num = gpio_to_irq(irq_gpio);
	if (!m_dev.irq_num) {
		printk(KERN_ERR "%s, err gpio_to_irq\n", __func__);
		return -1;
	}

	status = devm_request_threaded_irq(m_dev.dev, m_dev.irq_num,
					   NULL, fpc_irq_handler, irqf,
					   dev_name(m_dev.dev), &m_dev);
	if (status) {
		printk(KERN_ERR
		       "%s, err request m_dev.irq_num = %d, status = %d\n",
		       __func__, m_dev.irq_num, status);
		return status;
	}

	irq_set_irq_wake(m_dev.irq_num, 1);

	printk(KERN_INFO "%s, irq_gpio = %d, irq_num = %d",
	       __func__, irq_gpio, m_dev.irq_num);
	return 0;
}

static int fpc_read_id(void)
{
	printk(KERN_INFO "%s, do nothing\n", __func__);
	return 0;
}

static int fpc_enable_gpio(void)
{
	if (fpc_request_gpio())
		return -1;
	fpc_pinctrl_gpio();
	fpc_read_id();
	return 0;
}

static int fpc_sys_init(struct platform_device *pdev)
{
	int status = sysfs_create_group(&pdev->dev.kobj, &fpc_attribute_group);

	if (status) {
#line 259
		printk(KERN_ERR "%s err line:%d status = %d",
		       __func__, __LINE__, status);
		return -1;
	}

	m_dev.ttw_wl = wakeup_source_register(m_dev.dev, "fpc_ttw_wl");

	printk(KERN_INFO "%s, compatible\n", __func__);

	return 0;
}

static int fpc_probe(struct platform_device *pdev)
{
	m_dev.pldev = pdev;
	m_dev.dev = &pdev->dev;

	return fpc_sys_init(pdev);
}

static int fpc_remove(struct platform_device *pdev)
{
	sysfs_remove_group(&pdev->dev.kobj, &fpc_attribute_group);

	fpc_gpio_power(10);

	wakeup_source_unregister(m_dev.ttw_wl);

	return 0;
}

static ssize_t wakeup_enable_set(struct device *dev,
				 struct device_attribute *attr,
				 const char *buf, size_t count)
{
	m_dev.wakeup_enable = (strncmp(buf, "enable", 6) == 0);

	return count;
}

static ssize_t irq_get(struct device *dev, struct device_attribute *attr,
		       char *buf)
{
	return scnprintf(buf, 4096, "%i\n",
			 gpiod_get_raw_value(gpio_to_desc(m_dev.gpio[2])));
}

static ssize_t irq_ack(struct device *dev, struct device_attribute *attr,
		       const char *buf, size_t count)
{
	return count;
}

static ssize_t clk_enable_set(struct device *dev, struct device_attribute *attr,
			      const char *buf, size_t count)
{
	return count;
}

static ssize_t compatible_all_set(struct device *dev,
				  struct device_attribute *attr,
				  const char *buf, size_t count)
{
	if (strncmp(buf, "enable", 6) == 0) {
		fpc_enable_gpio();
		fpc_request_irq();
	} else if (strncmp(buf, "disable", 7) == 0) {
		fpc_gpio_power(10);
	}

	return count;
}

static DEVICE_ATTR(compatible_all, S_IWUSR, NULL, compatible_all_set);
static DEVICE_ATTR(clk_enable, S_IWUSR, NULL, clk_enable_set);
static DEVICE_ATTR(irq, S_IRUSR | S_IWUSR, irq_get, irq_ack);
static DEVICE_ATTR(wakeup_enable, S_IWUSR, NULL, wakeup_enable_set);

static struct attribute *fpc_attributes[] = {
	&dev_attr_wakeup_enable.attr,
	&dev_attr_irq.attr,
	&dev_attr_clk_enable.attr,
	&dev_attr_compatible_all.attr,
	NULL
};

static const struct attribute_group fpc_attribute_group = {
	.attrs = fpc_attributes
};

static struct of_device_id fpc_of_match[] = {
	{.compatible = "fpc,fpc1020"},
	{},
};

MODULE_DEVICE_TABLE(of, fpc_of_match);

static struct platform_driver fpc_platform_driver = {
	.probe = fpc_probe,
	.remove = fpc_remove,
	.driver = {
		.name = "fpc1020",
		.owner = THIS_MODULE,
		.of_match_table = fpc_of_match,
	},
};

static int __init fpc_init(void)
{
	int ret = platform_driver_register(&fpc_platform_driver);

	if (ret)
		printk(KERN_ERR "%s, err status = %d.\n", __func__, ret);
	else
		printk(KERN_INFO "%s, ok.\n", __func__);

	return ret;
}

static void __exit fpc_exit(void)
{
	platform_driver_unregister(&fpc_platform_driver);
}

module_init(fpc_init);
module_exit(fpc_exit);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("sheldon <sheldon.xie@fingerprints.com>");
