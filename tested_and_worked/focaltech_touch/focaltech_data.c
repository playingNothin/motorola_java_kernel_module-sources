/*
 * focaltech_data.c — FocalTech touchscreen data objects (Moto G20 / p352).
 * Driver instance, id/dt tables and sysfs groups, defined in C.
 * Defines: fts_data, fts_ts_driver/id/dt_match, sysfs groups and their
 * attribute arrays (dev_attr_* objects themselves live in their TUs).
 */
#include "focaltech_core.h"
#include <linux/spi/spi.h>
#include <linux/of.h>
#include <linux/sysfs.h>
#include <linux/module.h>

struct fts_ts_data *fts_data;

extern struct device_attribute dev_attr_fts_esd_mode;
extern struct device_attribute dev_attr_fts_glove_mode;
extern struct device_attribute dev_attr_fts_cover_mode;
extern struct device_attribute dev_attr_fts_charger_mode;
extern struct device_attribute dev_attr_fts_gesture_mode;
extern struct device_attribute dev_attr_fts_gesture_buf;
extern struct device_attribute dev_attr_tp_selftest;

static struct attribute *fts_esd_mode_attrs[] = {
	&dev_attr_fts_esd_mode.attr,
	NULL
};

struct attribute_group fts_esd_group = {
	.attrs = fts_esd_mode_attrs
};

static struct attribute *fts_touch_mode_attrs[] = {
	&dev_attr_fts_glove_mode.attr,
	&dev_attr_fts_cover_mode.attr,
	&dev_attr_fts_charger_mode.attr,
	NULL
};

struct attribute_group fts_touch_mode_group = {
	.attrs = fts_touch_mode_attrs
};

static struct attribute *fts_gesture_mode_attrs[] = {
	&dev_attr_fts_gesture_mode.attr,
	&dev_attr_fts_gesture_buf.attr,
	NULL
};

struct attribute_group fts_gesture_group = {
	.attrs = fts_gesture_mode_attrs
};

static const struct spi_device_id fts_ts_id[] = {
	{ "fts_ts", 0 },
	{ }
};

static const struct of_device_id fts_dt_match[] = {
	{ .compatible = "focaltech,fts" },
	{ }
};

MODULE_DEVICE_TABLE(of, fts_dt_match);

struct spi_driver fts_ts_driver = {
	.probe = fts_ts_probe,
	.remove = fts_ts_remove,
	.driver = {
		.name = "fts_ts",
		.owner = THIS_MODULE,
		.of_match_table = of_match_ptr(fts_dt_match),
	},
	.id_table = fts_ts_id,
};

struct ic_type_entry {
	char ic_name[32];
	u32 ic_type;
};

struct ic_type_entry ic_types[] = {
	{ "FT5X46", 0x54000002 },
	{ "FT5X46i", 0x54010002 },
	{ "FT5526", 0x54020002 },
	{ "FT3X17", 0x54030002 },
	{ "FT5436", 0x54040002 },
	{ "FT3X27", 0x54050002 },
	{ "FT5526i", 0x54060002 },
	{ "FT5416", 0x54070002 },
	{ "FT5426", 0x54080002 },
	{ "FT5435", 0x54090002 },
	{ "FT7681", 0x540a0002 },
	{ "FT7661", 0x540b0002 },
	{ "FT7511", 0x540c0002 },
	{ "FT7421", 0x540d0002 },
	{ "FT7311", 0x54100002 },
	{ "FT5526_003", 0x40020082 },
	{ "FT5426_003", 0x40030082 },
	{ "FT3427G_003", 0x40040082 },
	{ "FT3427_003", 0x40050082 },
	{ "FT5446_003", 0x40000082 },
	{ "FT5446_Q03", 0x40000082 },
	{ "FT5446_P03", 0x55060081 },
	{ "FT5446DQS-W01", 0x40000082 },
	{ "FT5452", 0x55000081 },
	{ "FT3518", 0x55010081 },
	{ "FT3558", 0x55020081 },
	{ "FT3528", 0x55030081 },
	{ "FT5536", 0x55040081 },
	{ "FT3418", 0x55070081 },
	{ "FT5536L", 0x55080081 },
	{ "FT5472", 0x8f000083 },
	{ "FT5446U", 0x8f010083 },
	{ "FT5456U", 0x8f020083 },
	{ "FT3417U", 0x8f030083 },
	{ "FT5426U", 0x8f040083 },
	{ "FT3428", 0x8f050083 },
	{ "FT3437U", 0x8f060083 },
	{ "FT5822", 0x58000001 },
	{ "FT5626", 0x58010001 },
	{ "FT5726", 0x58020001 },
	{ "FT5826B", 0x58030001 },
	{ "FT3617", 0x58040001 },
	{ "FT3717", 0x58050001 },
	{ "FT7811", 0x58060001 },
	{ "FT5826S", 0x58070001 },
	{ "FT3517U", 0x58090001 },
	{ "FT3557", 0x580a0001 },
	{ "FT6X36", 0x63000003 },
	{ "FT3X07", 0x63010003 },
	{ "FT6416", 0x63020003 },
	{ "FT6336G/U", 0x63030003 },
	{ "FT7401", 0x63040003 },
	{ "FT3407U", 0x63050003 },
	{ "FT6236U", 0x63060003 },
	{ "FT6436U", 0x63070003 },
	{ "FT3267", 0x63080004 },
	{ "FT3367", 0x63090004 },
	{ "FT6216", 0x64000084 },
	{ "FT7302", 0x64010084 },
	{ "FT7202", 0x64020084 },
	{ "FT3308", 0x64030084 },
	{ "FT6446", 0x64040084 },
	{ "FT8607", 0x81000009 },
	{ "FT8716", 0x82000005 },
	{ "FT8716U", 0x44000005 },
	{ "FT8716F", 0x8a000005 },
	{ "FT8613", 0x4500000c },
	{ "FT8736", 0x83000006 },
	{ "FT8201", 0x87010010 },
	{ "FT7250", 0x8702001a },
	{ "FT8006U", 0x8900000b },
	{ "FT8006S", 0x8901000b },
	{ "FT8006S-AA", 0x9b000019 },
	{ "FT8016", 0x9b01001d },
	{ "FT8719", 0x8e00000d },
	{ "FT8615", 0x9100000f },
	{ "FT8739", 0x8d00000e },
	{ "FT8006P", 0x93000011 },
	{ "FT7120", 0x9e00001b },
	{ "FT7251", 0x8c000012 },
	{ "FT7252", 0x92000013 },
	{ "FT8613S", 0x94000014 },
	{ "FT8756", 0x95000015 },
	{ "FT8656", 0x95010018 },
	{ "FT8302", 0x97000016 },
	{ "FT8009", 0x98000017 },
	{ "FT8720", 0x9c00001c },
	{ "FT3068", 0x65010085 },
	{ "FT3168", 0x65020085 },
	{ "FT3067", 0x65030085 },
	{ "FT3268", 0x65040085 },
	{ "FT6346U", 0x65050085 },
	{ "FT6146", 0x65060085 },
	{ "FT6346G", 0x65070085 },
	{ "FT5726_V03", 0x580c0086 },
	{ "FT5726_003", 0x580c0086 },
	{ "FT3618", 0x59010087 },
	{ "FT5646", 0x59020087 },
	{ "FT3A58", 0x59030087 },
	{ "FT3B58", 0x59040087 },
	{ "FT3D58", 0x59050087 },
	{ "FT5A36", 0x59060087 },
	{ "FT5B36", 0x59070087 },
	{ "FT5D36", 0x59080087 },
	{ "FT5A46", 0x59090087 },
	{ "FT5B46", 0x590a0087 },
	{ "FT5D46", 0x590b0087 },
	{ "FT5936", 0x590c0087 },
	{ "FT5946", 0x590d0087 },
	{ "FT3658U", 0x5a010088 },
	{ "FT2388", 0x9d00001e },
};
