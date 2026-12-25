/*
 * x86_settings.c — C_IMPLEMENTATION (K2 phase C) part 1 of microarray_fp.
 * Manual C reconstruction of the approved Assembly reference
 * K2_OUT/modules/microarray_fp/{spi,platform,gpio,irq}.S (stock sha256
 * 3fde9eff2581f5333f26692c6828924751e85dae5c9e373110eda9a659eea3ef).
 * Source anchor: upstream/ud710_bsp/.../microarray/x86-settings.c
 * (binary authoritative; deltas recorded in C_IMPLEMENTATION_EVIDENCE.md).
 */

#include "x86-settings.h"

static unsigned int int_gpio;

static int en_gpio;

static struct of_device_id sof_match[] = {
	  { .compatible = MA_DTS_NAME, },		/*this name is used for matching the dts device for settings the gpios*/
	  { },
};
MODULE_DEVICE_TABLE(of, sof_match);

static struct platform_driver spdrv = {
	  .probe   = mas_plat_probe,
	  .remove  = mas_plat_remove,
	  .driver = {
		   .name  = MA_DRV_NAME,
		   .owner = THIS_MODULE,
		   .of_match_table = sof_match,
	  }
};

void mas_select_transfer(struct spi_device *spi, int len)
{
	printk("mas_select_transfer start");
}

/*
 *  set spi speed, often we must check whether the setting is efficient
 */

void ma_spi_change(struct spi_device *spi, unsigned int  speed, int flag)
{
	printk("ma_spi_change start");
}

int mas_get_platform(void)
{
	int ret;
	MALOGD("start");
	ret = platform_driver_register(&spdrv);
	if (ret) {
		printk("MAFP mas_get_platform  spi_register_driver ret = %d", ret);
	}
	MALOGD("end");
	return ret;
}

int mas_remove_platform(void)
{
	return 0;
}

int mas_finger_get_gpio_info(struct platform_device *pdev)
{
	return 0;
}

int mas_finger_set_spi(int cmd)
{
	return 0;
}

int mas_finger_set_power(int cmd)
{
	return 0;
}

/*
 * this is a demo function,if the power on-off switch by other way
 * modify it as the right way
 * on_off 1 on  0 off
 */
int mas_switch_power(unsigned int on_off)
{
	return 0;
}

int mas_finger_set_eint(int cmd)
{
	return 0;
}

int mas_finger_set_gpio_info(int cmd)
{
	return 0;
}

void mas_enable_spi_clock(struct spi_device *spi)
{
/*  mt_spi_enable_clk(spi_master_get_devdata(spi->master));*/
}

void mas_disable_spi_clock(struct spi_device *spi)
{
/*  mt_spi_disable_clk(spi_master_get_devdata(spi->master));*/
}

unsigned int mas_get_irq(struct platform_device *pdev)
{
	int ret = 0;
	int status  = 0;
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;

	int_gpio = of_get_named_gpio(np, "fpint-gpios", 0);
	status = gpio_request(int_gpio, "microarray_eint");
	if (status < 0) {
		MALOGE("gpio request error! ");
		return 0;
	}
	status = gpio_direction_input(int_gpio);
	if (status) {
		MALOGE("gpio_direction_input fail");
		return 0;
	}
	status = gpio_to_irq(int_gpio);
	if (status < 0) {
		MALOGE("gpio_to_irq failed\n");
		return 0;
	}
	return status;
}

/*
 * this function used for check the interrupt gpio state
 * @index 0 gpio level 1 gpio mode, often use 0
 * @return 0 gpio low 1 gpio high if index = 1,the return is the gpio mode
 */
int mas_get_interrupt_gpio(unsigned int index)
{
	int ret;

	ret = gpio_get_value(int_gpio);
	pr_debug("MAFP guq int %d\n", ret);
	return ret;
}

int mas_set_enable_gpio(struct platform_device *pdev)
{
	int ret = 0;
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;

	en_gpio = of_get_named_gpio(np, "fpen-gpios", 0);
	if (en_gpio < 0) {
		MALOGD("en gpio not exist");
		return 0;
	}
	ret = gpio_request(en_gpio, "microarray_en");
	if (ret < 0) {
		MALOGE("en gpio request error! ");
		return ret;
	}
	ret = gpio_direction_output(en_gpio, 1);
	if (ret < 0) {
		MALOGE("en gpio set output error! ");
		gpio_free(en_gpio);
		return ret;
	}
	return 0;
}