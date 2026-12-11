/*
 * focaltech_esdcheck.c — K2 C_IMPLEMENTATION (manual reconstruction, function by function).
 * Reference: K2_OUT/modules/focaltech_touch/focaltech_touch_esdcheck.S (ASSEMBLY_EXACT).
 * Toolchain: clang 11.0.2 r383902b, original kernel flags (scripts/build_tu.sh).
 */
#include "focaltech_core.h"
#include <linux/sysfs.h>

extern struct attribute_group fts_esd_group;

/* .bss flag object (DWARF size 16); bit0..: bit2=proc_busy, bit3=intr, byte1=intr state. */
u8 fts_esdcheck_data[16];

/* fts_esdcheck_proc_busy — DWARF decl_line 309. */
int fts_esdcheck_proc_busy(bool proc_debug)
{
	fts_esdcheck_data[0] = (fts_esdcheck_data[0] & 0xfb) | (proc_debug ? 4 : 0);
	return 0;
}

/* fts_esdcheck_set_intr — DWARF decl_line 287. */
int fts_esdcheck_set_intr(bool intr)
{
	fts_esdcheck_data[0] = (fts_esdcheck_data[0] & 0xf7) | (intr ? 8 : 0);
	fts_esdcheck_data[1] = intr & 1;
	return 0;
}
/* fts_esdcheck_exit — DWARF decl_line 456. */
int fts_esdcheck_exit(struct fts_ts_data *ts_data)
{
	sysfs_remove_group(&ts_data->dev->kobj, &fts_esd_group);
	return 0;
}

/* fts_create_esd_sysfs — DWARF decl_line 421. */
int fts_create_esd_sysfs(struct device *dev)
{
	int ret;

	ret = sysfs_create_group(&dev->kobj, &fts_esd_group);
	if (ret) {
		FTS_ERROR("fts_create_esd_sysfs(sysfs) create fail");
		sysfs_remove_group(&dev->kobj, &fts_esd_group);
	}
	return ret;
}

/* fts_esdcheck_show — DWARF decl_line 390. */
ssize_t fts_esdcheck_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	int ret;
	struct mutex *lock = &fts_data->input_dev->mutex;

	mutex_lock(lock);
	ret = snprintf(buf, 4096, "Esd check: %s\n",
		       (fts_esdcheck_data[0] & 1) ? "On" : "Off");
	mutex_unlock(lock);
	return ret;
}

#line 323 "focaltech_esdcheck.c"
/* fts_esdcheck_switch — DWARF decl_line 323; FTS_FUNC_EXIT __LINE__=343. */
int fts_esdcheck_switch(bool enable)
{
	struct fts_ts_data *ts_data = fts_data;
	u8 *esd = fts_esdcheck_data;

	FTS_FUNC_ENTER();
	if (esd[0] & 1) {
		if (enable) {
			FTS_DEBUG("ESD check start");
			esd[0] &= 0xf7;
			esd[3] = 0;
			esd[1] = 0;
			esd[2] = 0;
			queue_delayed_work_on(8, ts_data->ts_workqueue,
					      &ts_data->esdcheck_work, 250);
		} else {
			FTS_DEBUG("ESD check stop");
			cancel_delayed_work_sync(&ts_data->esdcheck_work);
		}
	}
#line 343 "focaltech_esdcheck.c"
	FTS_FUNC_EXIT();
	return 0;
}

#line 347 "focaltech_esdcheck.c"
/* fts_esdcheck_suspend — DWARF decl_line 347; inlines fts_esdcheck_switch(false); FTS_FUNC_EXIT@354. */
int fts_esdcheck_suspend(void)
{
	FTS_FUNC_ENTER();
	fts_esdcheck_switch(false);
	fts_esdcheck_data[0] = (fts_esdcheck_data[0] & 0xf7) | 0x2;
	fts_esdcheck_data[1] = 0;
#line 354 "focaltech_esdcheck.c"
	FTS_FUNC_EXIT();
	return 0;
}

#line 358 "focaltech_esdcheck.c"
/* fts_esdcheck_resume — DWARF decl_line 358; inlines fts_esdcheck_switch(true); FTS_FUNC_EXIT@365. */
int fts_esdcheck_resume(void)
{
	FTS_FUNC_ENTER();
	fts_esdcheck_switch(true);
	fts_esdcheck_data[0] &= 0xf5;
	fts_esdcheck_data[1] = 0;
#line 365 "focaltech_esdcheck.c"
	FTS_FUNC_EXIT();
	return 0;
}

#include <linux/module.h>
#include <linux/spi/spi.h>
extern struct spi_driver fts_ts_driver;

#line 2000 "focaltech_esdcheck.c"
/* fts_ts_init (init_module alias) — FTS_FUNC_EXIT __LINE__=2028. */
int fts_ts_init(void)
{
	int ret;

	FTS_FUNC_ENTER();
	ret = __spi_register_driver(&__this_module, &fts_ts_driver);
	if (ret) {
		FTS_ERROR("Focaltech touch screen driver init failed!");
	}
#line 2028 "focaltech_esdcheck.c"
	FTS_FUNC_EXIT();
	return ret;
}
module_init(fts_ts_init);
MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("FocalTech Driver Team");
MODULE_DESCRIPTION("FocalTech Touchscreen Driver");

/* module exit (cleanup_module alias). */
static void fts_ts_exit(void)
{
	driver_unregister(&fts_ts_driver.driver);
}
module_exit(fts_ts_exit);

#line 369 "focaltech_esdcheck.c"
/* fts_esdcheck_store — DWARF decl_line 369. Reference 504B: enable sets esd[0]|=1
 * then switch(true); disable does switch(false) then esd[0]&=0xfe (clear bit0). */
ssize_t fts_esdcheck_store(struct device *dev, struct device_attribute *attr,
			   const char *buf, size_t count)
{
	struct fts_ts_data *ts_data = fts_data;
	struct mutex *lock = &ts_data->input_dev->mutex;

	mutex_lock(lock);
	if (buf[0] == '1') {
		FTS_DEBUG("enable esdcheck");
		fts_esdcheck_data[0] |= 1;
		fts_esdcheck_switch(true);
	} else if (buf[0] == '0') {
		FTS_DEBUG("disable esdcheck");
		fts_esdcheck_switch(false);
		fts_esdcheck_data[0] &= 0xfe;
	}
	mutex_unlock(lock);
	return count;
}

extern void esdcheck_func(struct work_struct *work);

#line 434 "focaltech_esdcheck.c"
/* fts_esdcheck_init — DWARF decl_line 434; FTS_FUNC_EXIT __LINE__=452. */
int fts_esdcheck_init(struct fts_ts_data *ts_data)
{
	FTS_FUNC_ENTER();
	if (!ts_data->ts_workqueue) {
		FTS_ERROR("fts workqueue is NULL, can't run esd check function");
		return -EINVAL;
	}
	INIT_DELAYED_WORK(&ts_data->esdcheck_work, esdcheck_func);
	*(u64 *)fts_esdcheck_data = 1;
	*(u64 *)(fts_esdcheck_data + 8) = 0;
	fts_esdcheck_switch(true);
	fts_create_esd_sysfs(ts_data->dev);
#line 452 "focaltech_esdcheck.c"
	FTS_FUNC_EXIT();
	return 0;
}

/* esdcheck_func state (16B .bss): flags[0], intr_cnt[1], flow struct[2..], last91[3]. */
struct esd_state {
	u8 flags;	/* 0: bit0 en, bit1 suspend, bit2 busy, bit3 intr */
	u8 intr_cnt;	/* 1 */
	u8 flow_cnt;	/* 2 */
	u8 last91;	/* 3 */
	u8 pad[2];	/* 4,5 */
	u32 c6;		/* 6 */
	u32 c8;		/* 8 */
	u32 c10;	/* 10 */
	u32 c14;	/* 14 (within 16? no, 16 bytes total) */
};

static __attribute__((always_inline)) inline int fts_esdcheck_tp_reset(struct fts_ts_data *ts_data)
{
	printk("[FTS_TS]%s:NoACK=%d, Error Data=%d, Hardware Reset=%d\n",
	       "fts_esdcheck_tp_reset",
	       *(u32 *)(fts_esdcheck_data + 8),
	       *(u32 *)(fts_esdcheck_data + 12),
	       *(u32 *)(fts_esdcheck_data + 4)); /* REF stats (F2.12) */
	FTS_FUNC_ENTER();
	fts_esdcheck_data[2] = 0;
	*(u32 *)(fts_esdcheck_data + 4) += 1;
	fts_reset_proc(200);
	fts_release_all_finger();
	fts_tp_state_recovery(ts_data);
#line 131 "focaltech_esdcheck.c"
	FTS_FUNC_EXIT();
	return 0;
}

/* get_chip_id (__func__="get_chip_id"). Stock retries continue after read
 * error (error+counter+msleep, loop); only success breaks. After 3 failed
 * attempts it runs the tp_reset recovery. */
static int get_chip_id(struct fts_ts_data *ts_data, u8 *val)
{
	int ret;
	int retry;

	for (retry = 0; retry < 3; retry++) {
		ret = fts_read_reg(163, val);
		if (ret < 0) {
			FTS_ERROR("read chip id fail,ret:%d", ret);
			*(u32 *)(fts_esdcheck_data + 8) += 1;
			msleep(10);
			continue;
		}
		/* REF chip-mismatch counter at +12 handled below */
		if (*val == ts_data->ic_info.ids.chip_idh)
			return 0;
		ret = fts_check_cid(ts_data, *val);
		if (!ret)
			return 0;
		FTS_DEBUG("read chip_id:%x,retry:%d", *val, retry);
		*(u32 *)(fts_esdcheck_data + 12) += 1;
		msleep(10);
	}
	FTS_ERROR("read chip id 3 times fail, need execute TP reset");
	fts_esdcheck_tp_reset(ts_data);
	return ret;
}

/* get_flow_cnt helper (inlined; __func__="get_flow_cnt"). Returns 1 if reset needed. */
static int get_flow_cnt(struct fts_ts_data *ts_data)
{
	u8 reg91 = 0;
	int ret;

	ret = fts_read(0x91, 1, &reg91, 1);
	if (ret < 0) {
		FTS_ERROR("read reg0x91 fail,ret:%d", ret);
		*(u32 *)(fts_esdcheck_data + 8) += 1;
	} else if (reg91 == fts_esdcheck_data[3]) {
		FTS_DEBUG("reg0x91,val:%x,last:%x", reg91, fts_esdcheck_data[3]);
		fts_esdcheck_data[2]++;
	} else {
		fts_esdcheck_data[2] = 0;
	}
	fts_esdcheck_data[3] = reg91;
	if ((fts_esdcheck_data[2] & 0xff) >= 5) {
		FTS_INFO("reg0x91 keep a value for 5 times, need execute TP reset");
		return 1;
	}
	return 0;
}

static __attribute__((always_inline)) inline void esdcheck_algorithm(struct fts_ts_data *ts_data)
{
	u8 *st = fts_esdcheck_data;
	u8 val = 0;
	int ret;

	if (!(st[0] & 1))
		return;
	if (st[0] & 8) {
		st[1]++;
		if ((st[1] & 0xff) >= 3)
			st[0] &= 0xf7;
		else
			return; /* REF: queue immediately (F2.12) */
	}
	if (st[0] & 2) {
		FTS_DEBUG("In suspend, not check esd");
		return;
	}
	if (st[0] & 4) {
		FTS_INFO("In apk/adb command mode, not check esd");
		return;
	}
	ret = fts_read_reg(0, &val);
	if (ret < 0) {
		/* REF: counter++ then FALLTHROUGH to get_chip_id (no return) (F2.12) */
		*(u32 *)(st + 8) += 1;
	} else if (val & 0x70) {
		printk("[FTS_TS]%s:not in work mode(%x), no check esd\n",
		       "esdcheck_algorithm", val);
		return;
	}
	ret = get_chip_id(ts_data, &val);
	if (ret)
		return;
	if (get_flow_cnt(ts_data)) {
		fts_esdcheck_tp_reset(ts_data);
	}
}

#line 274 "focaltech_esdcheck.c"
/* esdcheck_func — DWARF decl_line 274. */
void esdcheck_func(struct work_struct *work)
{
	struct fts_ts_data *ts_data = (struct fts_ts_data *)((char *)work -
		offsetof(struct fts_ts_data, esdcheck_work)); /* manual: avoid __compiletime_assert_92 UND (REF has none) */

	if (!(fts_esdcheck_data[0] & 1))
		return; /* REF: no requeue when disabled (F2.12) */
	esdcheck_algorithm(ts_data);
	queue_delayed_work_on(8, ts_data->ts_workqueue, &ts_data->esdcheck_work, 250);
}

DEVICE_ATTR(fts_esd_mode, 0644, fts_esdcheck_show, fts_esdcheck_store);
