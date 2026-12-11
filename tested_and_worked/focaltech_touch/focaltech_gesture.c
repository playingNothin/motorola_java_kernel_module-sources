/*
 * focaltech_gesture.c — K2 C_IMPLEMENTATION (manual reconstruction, function by function).
 * Reference: K2_OUT/modules/focaltech_touch/focaltech_touch_gesture.S (ASSEMBLY_EXACT).
 * Toolchain: clang 11.0.2 r383902b, original kernel flags (scripts/build_tu.sh).
 */
#include "focaltech_core.h"
#include <linux/sysfs.h>

extern struct attribute_group fts_gesture_group;

#line 102 "focaltech_gesture.c"
/* fts_gesture_show — DWARF decl_line 102. */
ssize_t fts_gesture_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct fts_ts_data *ts_data = fts_data;
	u8 val = 0;
	int ret1;
	int ret2;

	mutex_lock(&ts_data->input_dev->mutex);
	fts_read_reg(208, &val);
	ret1 = snprintf(buf, 4096, "Gesture Mode:%s\n",
			ts_data->gesture_mode ? "On" : "Off");
	ret2 = snprintf(buf + ret1, 4096, "Reg(0xD0)=%d\n", val);
	mutex_unlock(&ts_data->input_dev->mutex);
	return ret1 + ret2;
}

#line 348 "focaltech_gesture.c"
/* fts_gesture_suspend — DWARF decl_line 348; FTS_FUNC_EXIT __LINE__=377. */
int fts_gesture_suspend(struct fts_ts_data *ts_data)
{
	u8 state = 255;
	int i;

	FTS_FUNC_ENTER();
	if (irq_set_irq_wake(ts_data->irq, 1))
		FTS_DEBUG("enable_irq_wake(irq:%d) fail", ts_data->irq);
	i = 5;
	while (i != 0) {
		fts_write_reg(209, 255);
		fts_write_reg(210, 255);
		fts_write_reg(213, 255);
		fts_write_reg(214, 255);
		fts_write_reg(215, 255);
		fts_write_reg(216, 255);
		fts_write_reg(208, 1);
		msleep(1);
		fts_read_reg(208, &state);
		if (state == 1)
			break;
		i--;
	}
	if (state == 1) {
		FTS_INFO("Enter into gesture(suspend) successfully");
	} else {
		FTS_ERROR("make IC enter into gesture(suspend) fail,state:%x", state);
	}
#line 377 "focaltech_gesture.c"
	FTS_FUNC_EXIT();
	return 0;
}

#line 165 "focaltech_gesture.c"
/* fts_gesture_buf_store — DWARF decl_line 165. C_ASM_EXACT target (8B, mov x0,#-1). */
ssize_t fts_gesture_buf_store(void)
{
	return -1;
}

#line 334 "focaltech_gesture.c"
/* fts_gesture_recovery — DWARF decl_line 334. */
void fts_gesture_recovery(struct fts_ts_data *ts_data)
{
	if (ts_data->gesture_mode && ts_data->suspended) {
		FTS_DEBUG("gesture recovery...");
		fts_write_reg(209, 255);
		fts_write_reg(210, 255);
		fts_write_reg(213, 255);
		fts_write_reg(214, 255);
		fts_write_reg(215, 255);
		fts_write_reg(216, 255);
		fts_write_reg(208, 1);
	}
}

#line 453 "focaltech_gesture.c"
/* fts_gesture_exit — DWARF decl_line 453; FTS_FUNC_EXIT at line 457. */
int fts_gesture_exit(struct fts_ts_data *ts_data)
{
	FTS_FUNC_ENTER();
	sysfs_remove_group(&ts_data->dev->kobj, &fts_gesture_group);
#line 457 "focaltech_gesture.c"
	FTS_FUNC_EXIT();
	return 0;
}

#line 119 "focaltech_gesture.c"
/* fts_gesture_store — DWARF decl_line 119. */
ssize_t fts_gesture_store(struct device *dev, struct device_attribute *attr,
			  const char *buf, size_t count)
{
	struct fts_ts_data *ts_data = fts_data;

	mutex_lock(&ts_data->input_dev->mutex);
	if (buf[0] == '1') {
		FTS_DEBUG("enable gesture");
		ts_data->gesture_mode = 1;
	} else if (buf[0] == '0') {
		FTS_DEBUG("disable gesture");
		ts_data->gesture_mode = 0;
	}
	mutex_unlock(&ts_data->input_dev->mutex);
	return count;
}
#line 381 "focaltech_gesture.c"
/* fts_gesture_resume — DWARF decl_line 381; FTS_FUNC_EXIT __LINE__=404. */
int fts_gesture_resume(struct fts_ts_data *ts_data)
{
	u8 state = 255;
	int i;

	FTS_FUNC_ENTER();
	if (irq_set_irq_wake(ts_data->irq, 0)) {
		FTS_DEBUG("disable_irq_wake(irq:%d) fail", ts_data->irq);
	}
	for (i = 0; i < 5; i++) {
		fts_write_reg(208, 0);
		msleep(1);
		fts_read_reg(208, &state);
		if (state == 0)
			break;
	}
	if (state == 0) {
		FTS_INFO("resume from gesture successfully");
	} else {
		FTS_ERROR("make IC exit gesture(resume) fail,state:%x", state);
	}
#line 404 "focaltech_gesture.c"
	FTS_FUNC_EXIT();
	return 0;
}

/* .bss gesture buffer (26 bytes). */
u8 fts_gesture_data[26];

/* Static helper inlined into fts_gesture_init (its FTS_ERROR __func__). */
static int fts_create_gesture_sysfs(struct device *dev)
{
	int ret;

	ret = sysfs_create_group(&dev->kobj, &fts_gesture_group);
	if (ret) {
		FTS_ERROR("gesture sys node create fail");
		sysfs_remove_group(&dev->kobj, &fts_gesture_group);
	}
	return ret;
}

#line 408 "focaltech_gesture.c"
/* fts_gesture_init — DWARF decl_line 408; FTS_FUNC_EXIT __LINE__=449. */
int fts_gesture_init(struct fts_ts_data *ts_data)
{
	struct input_dev *input_dev = ts_data->input_dev;

	FTS_FUNC_ENTER();
	input_set_capability(input_dev, EV_KEY, 116);
	input_set_capability(input_dev, EV_KEY, 22);
	input_set_capability(input_dev, EV_KEY, 103);
	input_set_capability(input_dev, EV_KEY, 108);
	input_set_capability(input_dev, EV_KEY, 105);
	input_set_capability(input_dev, EV_KEY, 106);
	input_set_capability(input_dev, EV_KEY, 24);
	input_set_capability(input_dev, EV_KEY, 18);
	input_set_capability(input_dev, EV_KEY, 50);
	input_set_capability(input_dev, EV_KEY, 38);
	input_set_capability(input_dev, EV_KEY, 17);
	input_set_capability(input_dev, EV_KEY, 31);
	input_set_capability(input_dev, EV_KEY, 47);
	input_set_capability(input_dev, EV_KEY, 44);
	input_set_capability(input_dev, EV_KEY, 46);
	__set_bit(22, input_dev->keybit);
	__set_bit(103, input_dev->keybit);
	__set_bit(108, input_dev->keybit);
	__set_bit(105, input_dev->keybit);
	__set_bit(106, input_dev->keybit);
	__set_bit(24, input_dev->keybit);
	__set_bit(18, input_dev->keybit);
	__set_bit(50, input_dev->keybit);
	__set_bit(38, input_dev->keybit);
	__set_bit(17, input_dev->keybit);
	__set_bit(31, input_dev->keybit);
	__set_bit(47, input_dev->keybit);
	__set_bit(44, input_dev->keybit);
	__set_bit(46, input_dev->keybit);
	fts_create_gesture_sysfs(ts_data->dev);
	memset(fts_gesture_data, 0, 26);
	ts_data->gesture_mode = 0;
#line 449 "focaltech_gesture.c"
	FTS_FUNC_EXIT();
	return 0;
}

#line 138 "focaltech_gesture.c"
/* fts_gesture_buf_show — DWARF decl_line 138. */
ssize_t fts_gesture_buf_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct mutex *lock = &fts_data->input_dev->mutex;
	int ret1;
	int ret2;
	int ret;
	int off;
	int i;

	mutex_lock(lock);
	ret1 = snprintf(buf, 4096, "Gesture ID:%d\n", fts_gesture_data[0]);
	ret2 = snprintf(buf + ret1, 4096, "Gesture PointNum:%d\n",
			fts_gesture_data[1]);
	memcpy(buf + ret1 + ret2, "Gesture Points Buffer:\n", 24);
	off = ret1 + ret2 + 23;
	for (i = 0; i < 6; i++) {
		ret = snprintf(buf + off, 4096, "%3d(%4d,%4d) ", i,
			       *(u16 *)(fts_gesture_data + 2 + 2 * i),
			       *(u16 *)(fts_gesture_data + 14 + 2 * i));
		off += ret;
		if ((i == 3) || (i == 5)) {
			*(u16 *)(buf + off) = 10;
			off++;
		}
	}
	mutex_unlock(lock);
	return off;
}

/* Inlined helper: REF emits its gid printk in main flow before switch (F2.12);
 * helper itself only sends events. */
static void fts_gesture_report(struct input_dev *input_dev, int key)
{
	input_event(input_dev, EV_KEY, key, 1);
	input_event(input_dev, 0, 0, 0);
	input_event(input_dev, EV_KEY, key, 0);
	input_event(input_dev, 0, 0, 0);
}

#line 286 "focaltech_gesture.c"
/* fts_gesture_readdata — DWARF decl_line 286. Jump-table switch mapped from .rodata+0x328. */
int fts_gesture_readdata(struct fts_ts_data *ts_data, u8 *data)
{
	u8 buf[36] = { 0 };
	int index;
	int i;
	int ret;
	int key;
	int gid;

	if (!ts_data->suspended || !ts_data->gesture_mode)
		return 1;
	if (!data) {
		FTS_ERROR("gesture data buffer is null");
		return -EINVAL;
	}
	memcpy(buf, data, 36);
	if ((buf[0] & 0xff) != 1) {
		FTS_DEBUG("gesture not enable in fw, don't process gesture");
		return 1;
	}
	/* type==1: bit-pack 6 points into fts_gesture_data. */
	memset(fts_gesture_data, 0, 26);
	fts_gesture_data[0] = buf[2];
	fts_gesture_data[1] = buf[3];
	FTS_DEBUG("gesture_id=%d, point_num=%d", fts_gesture_data[0],
		  fts_gesture_data[1]);
	/* REF packing (F2.12 binary proof): gd[2..13] from buf[4,8,12,16,20,24] pairs,
	 * gd[14..25] from buf[6,10,14,18,22,26] pairs. */
	for (i = 0; i < 6; i++) {
		*(u16 *)(fts_gesture_data + 2 + 2 * i) =
			((buf[4 + 4 * i] & 0xf) << 8) | buf[5 + 4 * i];
		*(u16 *)(fts_gesture_data + 14 + 2 * i) =
			((buf[6 + 4 * i] & 0xf) << 8) | buf[7 + 4 * i];
	}
	gid = fts_gesture_data[0];
	printk("[FTS_TS]%s:gesture_id:0x%x\n", "fts_gesture_report", gid);
	switch (gid) {
	case 33: key = 106; break;
	case 34: key = 103; break;
	case 35: key = 108; break;
	case 36: key = 22; break;
	case 48: key = 24; break;
	case 49: key = 17; break;
	case 50: key = 50; break;
	case 51: key = 18; break;
	case 52: key = 46; break;
	case 65: key = 44; break;
	case 68: key = 38; break;
	case 70: key = 31; break;
	case 84: key = 47; break;
	default: return 0; /* REF: out-of-table gid returns 0 silently (F2.12) */
	}
	printk("[FTS_TS]%s:Gesture Code=%d\n", "fts_gesture_readdata", key);
	fts_gesture_report(ts_data->input_dev, key);
	return 0;
}

DEVICE_ATTR(fts_gesture_mode, 0644, fts_gesture_show, fts_gesture_store);
DEVICE_ATTR(fts_gesture_buf, 0644, fts_gesture_buf_show,
	    (ssize_t (*)(struct device *, struct device_attribute *, const char *, size_t))fts_gesture_buf_store);
