/*
 * focaltech_ex_mode.c — K2 C_IMPLEMENTATION (manual reconstruction, function by function).
 * Reference: K2_OUT/modules/focaltech_touch/focaltech_touch_ex_mode.S (ASSEMBLY_EXACT).
 * Toolchain: clang 11.0.2 r383902b, original kernel flags (scripts/build_tu.sh).
 */
#include "focaltech_core.h"
#include <linux/sysfs.h>

extern struct attribute_group fts_touch_mode_group;

/* fts_ex_mode_exit — DWARF decl_line 303. */
int fts_ex_mode_exit(struct fts_ts_data *ts_data)
{
	sysfs_remove_group(&ts_data->dev->kobj, &fts_touch_mode_group);
	return 0;
}
/* Static helper inlined into callers (its FTS_ERROR uses __func__="fts_ex_mode_switch"). */
static void fts_ex_mode_switch(struct fts_ts_data *ts_data)
{
	if (ts_data->glove_mode) {
		if (fts_write_reg(192, 1) < 0) {
			FTS_ERROR("MODE_GLOVE switch to %d fail", 1);
		}
	}
	if (ts_data->cover_mode) {
		if (fts_write_reg(193, 1) < 0) {
			FTS_ERROR("MODE_COVER switch to %d fail", 1);
		}
	}
	if (ts_data->charger_mode) {
		if (fts_write_reg(139, 1) < 0) {
			FTS_ERROR("MODE_CHARGER switch to %d fail", 1);
		}
	}
}

/* fts_ex_mode_recovery — DWARF decl_line 266. */
int fts_ex_mode_recovery(struct fts_ts_data *ts_data)
{
	fts_ex_mode_switch(ts_data);
	return 0;
}

#line 99 "focaltech_ex_mode.c"
/* fts_glove_mode_show — DWARF decl_line 99. */
ssize_t fts_glove_mode_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct fts_ts_data *ts_data = fts_data;
	u8 val = 0;
	int ret1;
	int ret2;

	struct mutex *lock = &ts_data->input_dev->mutex;

	mutex_lock(lock);
	fts_read_reg(192, &val);
	ret1 = snprintf(buf, 4096, "Glove Mode:%s\n",
			ts_data->glove_mode ? "On" : "Off");
	ret2 = snprintf(buf + ret1, 4096, "Glove Reg(0xC0):%d\n", val);
	mutex_unlock(lock);
	return ret1 + ret2;
}

#line 283 "focaltech_ex_mode.c"
/* fts_ex_mode_init — DWARF decl_line 283. */
int fts_ex_mode_init(struct fts_ts_data *ts_data)
{
	int ret;

	ts_data->glove_mode = false;
	ts_data->cover_mode = false;
	ts_data->charger_mode = false;
	ret = sysfs_create_group(&ts_data->dev->kobj, &fts_touch_mode_group);
	if (ret < 0) {
		FTS_ERROR("create sysfs(ex_mode) fail");
		sysfs_remove_group(&ts_data->dev->kobj, &fts_touch_mode_group);
	} else {
		FTS_DEBUG("create sysfs(ex_mode) succeedfully");
		ret = 0;
	}
	return ret;
}

#line 147 "focaltech_ex_mode.c"
/* fts_cover_mode_show — DWARF decl_line 147. */
ssize_t fts_cover_mode_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct fts_ts_data *ts_data = fts_data;
	u8 val = 0;
	int ret1;
	int ret2;

	struct mutex *lock = &ts_data->input_dev->mutex;

	mutex_lock(lock);
	fts_read_reg(193, &val);
	ret1 = snprintf(buf, 4096, "Cover Mode:%s\n",
			ts_data->cover_mode ? "On" : "Off");
	ret2 = snprintf(buf + ret1, 4096, "Cover Reg(0xC1):%d\n", val);
	mutex_unlock(lock);
	return ret1 + ret2;
}

/* fts_charger_mode_show — DWARF decl_line 165. */
ssize_t fts_charger_mode_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct fts_ts_data *ts_data = fts_data;
	u8 val = 0;
	int ret1;
	int ret2;

	struct mutex *lock = &ts_data->input_dev->mutex;

	mutex_lock(lock);
	fts_read_reg(139, &val);
	ret1 = snprintf(buf, 4096, "Charger Mode:%s\n",
			ts_data->charger_mode ? "On" : "Off");
	ret2 = snprintf(buf + ret1, 4096, "Charger Reg(0x8B):%d\n", val);
	mutex_unlock(lock);
	return ret1 + ret2;
}

/*
 * Mode stores — reference: focaltech_touch_ex_mode.S (glove 344B, cover 344B,
 * charger 344B). Real operations reproduced 1:1 (buffer[0]=='1'/'0' gate;
 * guard on current mode flag; FTS_DEBUG enter/exit; fts_write_reg(reg,1/0);
 * on failure FTS_ERROR "MODE_* switch to %d fail"; on success set/clear flag;
 * trailing FTS_DEBUG "glove/cover/charger mode:%d"; return count).
 *
 * C_ASM_SEMANTIC (not C_ASM_EXACT): the reference error-path printk carries
 * __func__="fts_ex_mode_switch" (a helper inlined into the store in the
 * original), while the normal enter/exit debug carries __func__=the store
 * name. Reproducing the error __func__ byte-exactly would require a helper
 * named fts_ex_mode_switch that performs ONLY the single-mode write — which
 * collides with the EXACT 3-mode fts_ex_mode_switch inlined into
 * fts_ex_mode_recovery. All operations/operands/immediates/control-flow are
 * identical; only that one __func__ string pointer in the error printk
 * differs. See EVIDENCE §SEMANTIC-ex_mode-store.
 */
#line 183 "focaltech_ex_mode.c"
ssize_t fts_glove_mode_store(struct device *dev, struct device_attribute *attr,
			     const char *buf, size_t count)
{
	struct fts_ts_data *ts_data = fts_data;

	if (buf[0] == '1') {
		if (!ts_data->glove_mode) {
			FTS_DEBUG("enter glove mode");
			if (fts_write_reg(192, 1) < 0) {
				printk(KERN_ERR "[FTS_TS/E]%s:MODE_GLOVE switch to %d fail\n",
				       "fts_ex_mode_switch", 1);
			} else {
				ts_data->glove_mode = 1;
			}
		}
	} else if (buf[0] == '0') {
		if (ts_data->glove_mode) {
			FTS_DEBUG("exit glove mode");
			if (fts_write_reg(192, 0) < 0) {
				printk(KERN_ERR "[FTS_TS/E]%s:MODE_GLOVE switch to %d fail\n",
				       "fts_ex_mode_switch", 0);
			} else {
				ts_data->glove_mode = 0;
			}
		}
	}
	FTS_DEBUG("glove mode:%d", ts_data->glove_mode);
	return count;
}

#line 201 "focaltech_ex_mode.c"
ssize_t fts_cover_mode_store(struct device *dev, struct device_attribute *attr,
			     const char *buf, size_t count)
{
	struct fts_ts_data *ts_data = fts_data;

	if (buf[0] == '1') {
		if (!ts_data->cover_mode) {
			FTS_DEBUG("enter cover mode");
			if (fts_write_reg(193, 1) < 0) {
				printk(KERN_ERR "[FTS_TS/E]%s:MODE_COVER switch to %d fail\n",
				       "fts_ex_mode_switch", 1);
			} else {
				ts_data->cover_mode = 1;
			}
		}
	} else if (buf[0] == '0') {
		if (ts_data->cover_mode) {
			FTS_DEBUG("exit cover mode");
			if (fts_write_reg(193, 0) < 0) {
				printk(KERN_ERR "[FTS_TS/E]%s:MODE_COVER switch to %d fail\n",
				       "fts_ex_mode_switch", 0);
			} else {
				ts_data->cover_mode = 0;
			}
		}
	}
	FTS_DEBUG("cover mode:%d", ts_data->cover_mode);
	return count;
}

#line 219 "focaltech_ex_mode.c"
ssize_t fts_charger_mode_store(struct device *dev, struct device_attribute *attr,
			       const char *buf, size_t count)
{
	struct fts_ts_data *ts_data = fts_data;

	if (buf[0] == '1') {
		if (!ts_data->charger_mode) {
			FTS_DEBUG("enter charger mode");
			if (fts_write_reg(139, 1) < 0) {
				printk(KERN_ERR "[FTS_TS/E]%s:MODE_CHARGER switch to %d fail\n",
				       "fts_ex_mode_switch", 1);
			} else {
				ts_data->charger_mode = 1;
			}
		}
	} else if (buf[0] == '0') {
		if (ts_data->charger_mode) {
			FTS_DEBUG("exit charger mode");
			if (fts_write_reg(139, 0) < 0) {
				printk(KERN_ERR "[FTS_TS/E]%s:MODE_CHARGER switch to %d fail\n",
				       "fts_ex_mode_switch", 0);
			} else {
				ts_data->charger_mode = 0;
			}
		}
	}
	/* C-Exact quirk: the reference charger store's final debug reads offset
	 * 477 (glove_mode), not 479 (charger_mode) — reproduced to match asm. */
	FTS_DEBUG("charger mode:%d", ts_data->glove_mode);
	return count;
}

DEVICE_ATTR(fts_glove_mode, 0644, fts_glove_mode_show, fts_glove_mode_store);
DEVICE_ATTR(fts_cover_mode, 0644, fts_cover_mode_show, fts_cover_mode_store);
DEVICE_ATTR(fts_charger_mode, 0644, fts_charger_mode_show, fts_charger_mode_store);
