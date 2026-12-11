/*
 * focaltech_core.c — K2 C_IMPLEMENTATION (manual reconstruction, function by function).
 * Reference: K2_OUT/modules/focaltech_touch/focaltech_touch_core.S (ASSEMBLY_EXACT).
 * Toolchain: clang 11.0.2 r383902b, original kernel flags (scripts/build_tu.sh).
 * #line directives align __LINE__/__func__ to the stock DWARF decl_line so that
 * FTS_FUNC_EXIT() (__LINE__) and debug prints materialize the exact immediates.
 * Per-function evidence: C_IMPLEMENTATION_EVIDENCE.md.
 */
#include "focaltech_core.h"

/* .data+0x60 / +0x68 (DWARF decl_line 74/75, char*). */
char *module_name_global = "unknown";
char *IC_name_global = "unknown";
char *module_name_global_focal = "unknown";
extern char *lcd_name;

#line 78 "focaltech_core.c"
/* get_tp_fw_info — DWARF decl_line 78. C_ASM_EXACT (116B). */
int get_tp_fw_info(char *buf)
{
	return sprintf(buf, "%s-%s-%s-V%02x", module_name_global, "P352",
		       IC_name_global, fts_data->fw_ver);
}

#line 95 "focaltech_core.c"
/* fts_check_cid — DWARF decl_line 95. C_ASM_EXACT (164B). */
#define FTS_CID_NOMATCH (-61)
int fts_check_cid(struct fts_ts_data *ts_data, u8 id_h)
{
	struct ft_chip_id_t *cid = &ts_data->ic_info.cid;
	u8 cid_h;
	int i;

	if (!cid->type)
		return FTS_CID_NOMATCH;

	for (i = 0; i < 8; i++) {
		cid_h = (u8)(cid->chip_ids[i] >> 8);
		if (!cid_h)
			continue;
		if (cid_h == id_h)
			return 0;
	}
	return FTS_CID_NOMATCH;
}

#line 122 "focaltech_core.c"
/* fts_wait_tp_to_valid — DWARF decl_line 122. No FUNC_ENTER/EXIT in stock
 * (verified: REF has no Exit-format reloc in this function). Loop printk is
 * FTS_DEBUG-form with __func__. */
int fts_wait_tp_to_valid(void)
{
	int ret = 0;
	int cnt = 0;
	u8 idh = 0;
	struct fts_ts_data *ts_data = fts_data;
	u8 chip_idh = ts_data->ic_info.ids.chip_idh;
	int read_ret;

	do {
		read_ret = fts_read_reg(FTS_REG_CHIP_ID, &idh);
		ret = read_ret;
		if (idh == chip_idh)
			goto ready;
		ret = fts_check_cid(ts_data, idh);
		if (!ret)
			goto ready;
		printk("[FTS_TS]%s:TP Not Ready,ReadData:0x%02x,ret:%d\n", __func__, idh, read_ret);
		msleep(INTERVAL_READ_REG);
		cnt++;
	} while ((cnt * INTERVAL_READ_REG) < TIMEOUT_READ_REG);

	return -EIO;
ready:
	FTS_INFO("TP Ready,Device ID:0x%02x", idh);
	return 0;
}

#line 152 "focaltech_core.c"
/* fts_tp_state_recovery — DWARF decl_line 152; FTS_FUNC_EXIT at line 163. */
void fts_tp_state_recovery(struct fts_ts_data *ts_data)
{
	FTS_FUNC_ENTER();
	fts_wait_tp_to_valid();
	fts_ex_mode_recovery(ts_data);
	fts_gesture_recovery(ts_data);
#line 163 "focaltech_core.c"
	FTS_FUNC_EXIT();
}

#line 166 "focaltech_core.c"
/* fts_reset_proc — DWARF decl_line 166. */
int fts_reset_proc(int hdelayms)
{
	FTS_DEBUG("tp reset");
	gpiod_direction_output_raw(gpio_to_desc(fts_data->pdata->reset_gpio), 0);
	msleep(1);
	gpiod_direction_output_raw(gpio_to_desc(fts_data->pdata->reset_gpio), 1);
	if (hdelayms)
		msleep(hdelayms);
	return 0;
}

#line 1489 "focaltech_core.c"
/* fts_resume_work — DWARF decl_line 1489. */
void fts_resume_work(struct work_struct *work)
{
	fts_ts_resume((struct device *)work);
}

#line 1800 "focaltech_core.c"
/* fts_ts_remove — DWARF decl; FTS_FUNC_EXIT __LINE__=1825. */
int fts_ts_remove(struct spi_device *spi)
{
	struct fts_ts_data *ts_data = spi_get_drvdata(spi);

	FTS_FUNC_ENTER();
	fts_release_apk_debug_channel(ts_data);
	fts_remove_sysfs(ts_data);
	fts_ex_mode_exit(ts_data);
	fts_fwupg_exit(ts_data);
	fts_test_exit(ts_data);
	fts_esdcheck_exit(ts_data);
	fts_gesture_exit(ts_data);
	fts_bus_exit(ts_data);
	free_irq(ts_data->irq, ts_data);
	input_unregister_device(ts_data->input_dev);
	if (ts_data->ts_workqueue)
		destroy_workqueue(ts_data->ts_workqueue);
	if (fb_unregister_client(&ts_data->fb_notif))
		FTS_DEBUG("fb_unregister_client fail");
	if (ts_data->pdata->reset_gpio < 512)
		gpio_free(ts_data->pdata->reset_gpio);
	if (ts_data->pdata->irq_gpio < 512)
		gpio_free(ts_data->pdata->irq_gpio);
	if (ts_data->point_buf) {
		kfree(ts_data->point_buf);
		ts_data->point_buf = NULL;
	}
	if (ts_data->events) {
		kfree(ts_data->events);
		ts_data->events = NULL;
	}
	if (ts_data->pdata) {
		kfree(ts_data->pdata);
		ts_data->pdata = NULL;
	}
	if (ts_data)
		kfree(ts_data);
#line 1825 "focaltech_core.c"
	FTS_FUNC_EXIT();
	return 0;
}

#line 1498 "focaltech_core.c"
/* fb_notifier_callback — DWARF decl_line 1498. */
int fb_notifier_callback(struct notifier_block *self, unsigned long event, void *data)
{
	struct fb_event *evdata = data;
	int *blank = NULL;
	struct fts_ts_data *ts_data = fts_data;

	if (!evdata) {
		FTS_ERROR("evdata is null");
		return 0;
	}
	if (!(event == FB_EVENT_BLANK || event == FB_EARLY_EVENT_BLANK)) {
		FTS_INFO("event(%lu) do not need process\n", event);
		return 0;
	}
	blank = evdata->data;
	FTS_INFO("FB event:%lu,blank:%d", event, *blank);
	switch (*blank) {
	case FB_BLANK_UNBLANK:
		if (event == FB_EARLY_EVENT_BLANK) {
			FTS_INFO("resume: event = %lu, not care\n", event);
		} else if (event == FB_EVENT_BLANK) {
			queue_work_on(8, fts_data->ts_workqueue, &fts_data->resume_work);
		}
		break;
	case FB_BLANK_POWERDOWN:
		if (event == FB_EARLY_EVENT_BLANK) {
			cancel_work_sync(&fts_data->resume_work);
			fts_ts_suspend();
		} else if (event == FB_EVENT_BLANK) {
			FTS_INFO("suspend: event = %lu, not care\n", event);
		}
		break;
	default:
		FTS_INFO("FB BLANK(%d) do not need process\n", *blank);
		break;
	}
	return 0;
}

#line 1830 "focaltech_core.c"
/* fts_ts_suspend — DWARF decl_line 1830; FTS_FUNC_EXIT __LINE__=1872.
 * Defined K&R (empty parens) so fb_notifier's fts_ts_suspend() passes no arg
 * (matches stock: no x0 setup; dev arg unused). fts_irq_disable() inlined. */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wstrict-prototypes"
int fts_ts_suspend()
#pragma clang diagnostic pop
{
	struct fts_ts_data *ts_data = fts_data;
	int ret;

	FTS_FUNC_ENTER();
	if (ts_data->suspended) {
		FTS_INFO("Already in suspend state");
		return 0;
	}
	if (ts_data->fw_loading) {
		FTS_INFO("fw upgrade in process, can't suspend");
		return 0;
	}
	fts_irq_disable();
	fts_esdcheck_suspend();
	if (ts_data->gesture_mode) {
		fts_gesture_suspend(ts_data);
	} else {
		FTS_INFO("make TP enter into sleep mode");
		ret = fts_write_reg(165, 3);
		if (ret < 0) {
			FTS_ERROR("set TP to sleep mode fail, ret=%d", ret);
		} else {
			msleep(10);
		}
	}
	fts_release_all_finger();
	ts_data->suspended = 1;
#line 1872 "focaltech_core.c"
	FTS_FUNC_EXIT();
	return 0;
}


#line 1876 "focaltech_core.c"
/* fts_ts_resume — DWARF decl_line 1876; FTS_FUNC_EXIT __LINE__=1914.
 * fts_irq_enable() inlined (brings its Enter/Exit __func__=fts_irq_enable). */
int fts_ts_resume(struct device *dev)
{
	struct fts_ts_data *ts_data = fts_data;

	FTS_FUNC_ENTER();
	if (ts_data->suspended) {
		fts_release_all_finger();
		if (!ts_data->ic_info.is_incell)
			fts_reset_proc(200);
		if (fts_wait_tp_to_valid_recovery() < 0)
			fts_wait_tp_to_valid();
		fts_ex_mode_recovery(ts_data);
		fts_esdcheck_resume();
		if (ts_data->gesture_mode)
			fts_gesture_resume(ts_data);
		fts_irq_enable();
		ts_data->suspended = 0;
#line 1914 "focaltech_core.c"
		FTS_FUNC_EXIT();
		return 0;
	}
	printk("[FTS_TS]%s:Already in awake state\n", __func__);
	return 0;
}

#line 180 "focaltech_core.c"
/* fts_wait_tp_to_valid_recovery — DWARF decl_line 180. */
int fts_wait_tp_to_valid_recovery(void)
{
	int ret = 0;
	int cnt = 0;
	u8 idh = 0;
	struct fts_ts_data *ts_data = fts_data;
	u8 chip_idh = ts_data->ic_info.ids.chip_idh;
	int read_ret;

	do {
		read_ret = fts_read_reg(FTS_REG_CHIP_ID, &idh);
		ret = read_ret;
		if (idh == chip_idh)
			goto ready;
		ret = fts_check_cid(ts_data, idh);
		if (!ret)
			goto ready;
		printk("[FTS_TS]%s:TP Not Ready,ReadData:0x%02x,ret:%d\n", __func__, idh, read_ret);
		msleep(100);
		cnt++;
	} while ((cnt * 100) < 300);

	FTS_INFO("TP Not Ready, need to do HW reset");
	fts_reset_proc(200);
	return -EIO;
ready:
	FTS_INFO("TP Ready,Device ID:0x%02x", idh);
	return 0;
}

#line 209 "focaltech_core.c"
/* fts_irq_disable — DWARF decl_line 209; FTS_FUNC_EXIT at line 222. */
void fts_irq_disable(void)
{
	unsigned long irqflags;

	FTS_FUNC_ENTER();
	spin_lock_irqsave(&fts_data->irq_lock, irqflags);
	if (!fts_data->irq_disabled) {
		disable_irq_nosync(fts_data->irq);
		fts_data->irq_disabled = true;
	}
	spin_unlock_irqrestore(&fts_data->irq_lock, irqflags);
#line 222 "focaltech_core.c"
	FTS_FUNC_EXIT();
}

#line 225 "focaltech_core.c"
/* fts_irq_enable — DWARF decl_line 225; FTS_FUNC_EXIT at line 238. */
void fts_irq_enable(void)
{
	unsigned long irqflags;

	FTS_FUNC_ENTER();
	spin_lock_irqsave(&fts_data->irq_lock, irqflags);
	if (fts_data->irq_disabled) {
		enable_irq(fts_data->irq);
		fts_data->irq_disabled = false;
	}
	spin_unlock_irqrestore(&fts_data->irq_lock, irqflags);
#line 238 "focaltech_core.c"
	FTS_FUNC_EXIT();
}

#line 456 "focaltech_core.c"
/* fts_release_all_finger — DWARF decl_line 456. */
void fts_release_all_finger(void)
{
	struct fts_ts_data *ts_data = fts_data;
	u32 max_touches = ts_data->pdata->max_touch_number;
	struct input_dev *input_dev = ts_data->input_dev;
	u32 finger_count;

	FTS_FUNC_ENTER();
	mutex_lock(&ts_data->report_mutex);
	if (max_touches) {
		for (finger_count = 0; finger_count < max_touches; finger_count++) {
			input_event(input_dev, EV_ABS, ABS_MT_SLOT, finger_count);
			input_mt_report_slot_state(input_dev, MT_TOOL_FINGER, false);
		}
	}
	input_event(input_dev, 1, 330, 0);
	input_event(input_dev, 0, 0, 0);
	ts_data->touchs = 0;
	ts_data->key_state = 0;
	mutex_unlock(&ts_data->report_mutex);
}

#line 241 "focaltech_core.c"
/* fts_hid2std — DWARF decl_line 241. */
void fts_hid2std(void)
{
	u8 buf[3] = { 0xeb, 0xaa, 0x09 };
	int ret;

	if (fts_data->bus_type == 1) {
		ret = fts_write(buf, 3);
		if (ret < 0) {
			FTS_ERROR("hid2std cmd write fail");
		} else {
			msleep(10);
			buf[0] = buf[1] = buf[2] = 0;
			ret = fts_read(NULL, 0, buf, 3);
			if (ret < 0) {
				FTS_ERROR("hid2std cmd read fail");
			} else if ((buf[0] == 0xeb) && (buf[1] == 0xaa) &&
				   (buf[2] == 8)) {
				FTS_DEBUG("hidi2c change to stdi2c successful");
			} else {
				FTS_DEBUG("hidi2c change to stdi2c not support or fail");
			}
		}
	}
}
/* --- P2 probe helpers (adopted structure from reconstructed/ core, REF-order verified) --- */
#define FTS_DRIVER_NAME	"fts_ts"
#define VALID		1
#define INVALID		0
#define FTS_CMD_START_DELAY	12
#define FTS_CMD_READ_ID_LEN	4
#define FTS_CMD_READ_ID_LEN_INCELL 1
#define FTS_CHIP_TYPE	0x87560815
#define FTS_CHIP_IDC	((FTS_CHIP_TYPE & (1 << 11)) == (1 << 11))
#define FTS_HID_SUPPORTTED ((FTS_CHIP_TYPE & (1 << 10)) == (1 << 10))
#ifndef FTS_GESTURE_POINTS_MAX
#define FTS_GESTURE_POINTS_MAX	6
#endif
#ifndef FTS_GESTURE_DATA_LEN
#define FTS_GESTURE_DATA_LEN	(FTS_GESTURE_POINTS_MAX * 4 + 4)
#endif
#ifndef FTS_COORDS_ARR_SIZE
#define FTS_COORDS_ARR_SIZE	4
#endif
#define FTS_X_MIN_DISPLAY_DEFAULT	0
#define FTS_Y_MIN_DISPLAY_DEFAULT	0
#define FTS_X_MAX_DISPLAY_DEFAULT	720
#define FTS_Y_MAX_DISPLAY_DEFAULT	1280

static int fts_get_chip_types(struct fts_ts_data *ts_data,
			      u8 id_h, u8 id_l, bool fw_valid)
{
	int i = 0;
	struct ft_chip_t ctype[] = {{0x15, 0x87, 0x56, 0x87, 0x56, 0x87, 0x56, 0x00, 0x00} };
	u32 ctype_entries = sizeof(ctype) / sizeof(struct ft_chip_t);

	if ((id_h == 0x0) || (id_l == 0x0)) {
		FTS_ERROR("id_h/id_l is 0");
		return -EINVAL;
	}

	FTS_DEBUG("verify id:0x%02x%02x", id_h, id_l);
	for (i = 0; i < ctype_entries; i++) {
		if (fw_valid == VALID) {
			if ((id_h == ctype[i].chip_idh)
			    && (id_l == ctype[i].chip_idl))
				break;
		} else {
			if (((id_h == ctype[i].rom_idh)
			     && (id_l == ctype[i].rom_idl))
			    || ((id_h == ctype[i].pb_idh)
				&& (id_l == ctype[i].pb_idl))
			    || ((id_h == ctype[i].bl_idh)
				&& (id_l == ctype[i].bl_idl)))
				break;
		}
	}

	if (i >= ctype_entries)
		return -ENODATA;

	ts_data->ic_info.ids = ctype[i];
	return 0;
}

static int fts_read_bootid(struct fts_ts_data *ts_data, u8 *id)
{
	int ret = 0;
	u8 chip_id[2] = { 0 };
	u8 id_cmd[4] = { 0 };
	u32 id_cmd_len = 0;

	id_cmd[0] = FTS_CMD_START1;
	id_cmd[1] = FTS_CMD_START2;
	ret = fts_write(id_cmd, 2);
	if (ret < 0) {
		FTS_ERROR("start cmd write fail");
		return ret;
	}

	msleep(FTS_CMD_START_DELAY);
	id_cmd[0] = FTS_CMD_READ_ID;
	id_cmd[1] = id_cmd[2] = id_cmd[3] = 0x00;
	if (ts_data->ic_info.is_incell)
		id_cmd_len = FTS_CMD_READ_ID_LEN_INCELL;
	else
		id_cmd_len = FTS_CMD_READ_ID_LEN;
	ret = fts_read(id_cmd, id_cmd_len, chip_id, 2);
	if ((ret < 0) || (chip_id[0] == 0x0) || (chip_id[1] == 0x0)) {
		FTS_ERROR("read boot id fail,read:0x%02x%02x", chip_id[0],
			  chip_id[1]);
		return -EIO;
	}

	id[0] = chip_id[0];
	id[1] = chip_id[1];
	return 0;
}

static int fts_get_ic_information(struct fts_ts_data *ts_data)
{
	int ret = 0;
	int cnt = 0;
	u8 chip_id[2] = { 0 };

	ts_data->ic_info.is_incell = FTS_CHIP_IDC;
	ts_data->ic_info.hid_supported = FTS_HID_SUPPORTTED;

	for (cnt = 0; cnt < 3; cnt++) {
		fts_reset_proc(0);
		mdelay(FTS_CMD_START_DELAY);

		ret = fts_read_bootid(ts_data, &chip_id[0]);
		if (ret < 0) {
			FTS_DEBUG("read boot id fail,retry:%d", cnt);
			continue;
		}

		ret = fts_get_chip_types(ts_data, chip_id[0], chip_id[1],
				       INVALID);
		if (ret < 0) {
			FTS_DEBUG("can't get ic informaton,retry:%d", cnt);
			continue;
		}

		break;
	}

	if (cnt >= 3) {
		FTS_ERROR("get ic informaton fail");
		return -EIO;
	}

	FTS_INFO("get ic information, chip id = 0x%02x%02x(cid type=0x%x)",
		 ts_data->ic_info.ids.chip_idh, ts_data->ic_info.ids.chip_idl,
		 ts_data->ic_info.cid.type);

	return 0;
}

static void fts_show_touch_buffer(u8 *data, int datalen)
{
	int i = 0;
	int count = 0;
	char *tmpbuf = NULL;

	tmpbuf = kzalloc(1024, GFP_KERNEL);
	if (!tmpbuf) {
		FTS_ERROR("tmpbuf zalloc fail");
		return;
	}
	for (i = 0; i < datalen; i++) {
		count += snprintf(tmpbuf + count, 1024 - count, "%02X,", data[i]);
		if (count >= 1024)
			break;
	}
	FTS_DEBUG("point buffer:%s", tmpbuf);
	kfree(tmpbuf);
}

static int fts_read_touchdata(struct fts_ts_data *data)
{
	int ret = 0;
	u8 *buf = data->point_buf;

	memset(buf, 0xFF, data->pnt_buf_size);
	buf[0] = 0x01;
	ret = fts_read(buf, 1, buf + 1, data->pnt_buf_size - 1);
	if (((buf[2] == 0xEF) && (buf[3] == 0xEF) && (buf[4] == 0xEF)) ||
	    ((ret < 0) && (buf[1] == 0xEF))) {
		fts_release_all_finger();
		fts_fw_recovery();
		data->fw_is_running = 1;
		return 1;
	} else if (ret < 0) { /* REF: no 0x90 header gate (F2.12 binary proof) */
		FTS_ERROR("touch data(%x) abnormal,ret:%d", buf[1], ret);
		return -EIO;
	}
	if (data->gesture_mode) {
		ret = fts_gesture_readdata(data, buf + FTS_TOUCH_DATA_LEN);
		if (ret == 0) {
			FTS_INFO("succuss to get gesture data in irq handler");
			return 1;
		}
	}
	if (data->log_level >= 3)
		fts_show_touch_buffer(buf, data->pnt_buf_size);
	return 0;
}

static int fts_read_parse_touchdata(struct fts_ts_data *data)
{
	int ret = 0;
	int i = 0;
	u8 pointid = 0;
	int base = 0;
	struct ts_event *events = data->events;
	int max_touch_num = data->pdata->max_touch_number;
	u8 *buf = data->point_buf;

	ret = fts_read_touchdata(data);
	if (ret)
		return ret;
	data->point_num = buf[FTS_TOUCH_POINT_NUM] & 0x0F;
	data->touch_point = 0;
	if (data->ic_info.is_incell) {
		if ((data->point_num == 0x0F) && (buf[2] == 0xFF) &&
		    (buf[3] == 0xFF) && (buf[4] == 0xFF) && (buf[5] == 0xFF) &&
		    (buf[6] == 0xFF)) {
			FTS_DEBUG("touch buff is 0xff, need recovery state");
			fts_release_all_finger();
			fts_tp_state_recovery(data);
			data->point_num = 0; /* REF zeroes on invalid tail (F2.12) */
			return -EIO;
		}
	}
	if (data->point_num > max_touch_num) {
		FTS_INFO("invalid point_num(%d)", data->point_num);
		data->point_num = 0;
		return -EIO;
	}
	for (i = 0; i < max_touch_num; i++) {
		base = FTS_ONE_TCH_LEN * i;
		pointid = (buf[FTS_TOUCH_ID_POS + base]) >> 4;
		if (pointid >= FTS_MAX_ID)
			break;
		else if (pointid >= max_touch_num) {
			FTS_ERROR("ID(%d) beyond max_touch_number", pointid);
			return -EINVAL;
		}
		data->touch_point++;
		events[i].x = ((buf[FTS_TOUCH_X_H_POS + base] & 0x0F) << 8) +
		    (buf[FTS_TOUCH_X_L_POS + base] & 0xFF);
		events[i].y = ((buf[FTS_TOUCH_Y_H_POS + base] & 0x0F) << 8) +
		    (buf[FTS_TOUCH_Y_L_POS + base] & 0xFF);
		events[i].flag = buf[FTS_TOUCH_EVENT_POS + base] >> 6;
		events[i].id = buf[FTS_TOUCH_ID_POS + base] >> 4;
		events[i].area = buf[FTS_TOUCH_AREA_POS + base] >> 4;
		events[i].p = buf[FTS_TOUCH_PRE_POS + base];
		if (EVENT_DOWN(events[i].flag) && (data->point_num == 0)) {
			FTS_INFO("abnormal touch data from fw");
			return -EIO;
		}
	}
	if (data->touch_point == 0) {
		FTS_INFO("no touch point information(%02x)", buf[FTS_TOUCH_POINT_NUM]);
		return -EIO;
	}
	return 0;
}

static int fts_input_report_key(struct fts_ts_data *data, int index)
{
	int i = 0;
	int x = data->events[index].x;
	int y = data->events[index].y;
	int *x_dim = &data->pdata->key_x_coords[0];
	int *y_dim = &data->pdata->key_y_coords[0];

	if (!data->pdata->have_key)
		return -EINVAL;
	for (i = 0; i < data->pdata->key_number; i++) {
		if ((x >= x_dim[i] - FTS_KEY_DIM) && (x <= x_dim[i] + FTS_KEY_DIM) &&
		    (y >= y_dim[i] - FTS_KEY_DIM) && (y <= y_dim[i] + FTS_KEY_DIM)) {
			if (EVENT_DOWN(data->events[index].flag) &&
			    !(data->key_state & (1 << i))) {
				input_report_key(data->input_dev, data->pdata->keys[i], 1);
				data->key_state |= (1 << i);
				FTS_DEBUG("Key%d(%d,%d) DOWN!", i, x, y);
			} else if (EVENT_UP(data->events[index].flag) &&
				   (data->key_state & (1 << i))) {
				input_report_key(data->input_dev, data->pdata->keys[i], 0);
				data->key_state &= ~(1 << i);
				FTS_DEBUG("Key%d(%d,%d) Up!", i, x, y);
			}
			return 0;
		}
	}
	return -EINVAL;
}

static int fts_input_report_b(struct fts_ts_data *data)
{
	int i = 0;
	int uppoint = 0;
	int touchs = 0;
	bool va_reported = false;
	u32 max_touch_num = data->pdata->max_touch_number;
	struct ts_event *events = data->events;

	for (i = 0; i < data->touch_point; i++) {
		if (fts_input_report_key(data, i) == 0)
			continue;
		va_reported = true;
		input_mt_slot(data->input_dev, events[i].id);
		if (EVENT_DOWN(events[i].flag)) {
			input_mt_report_slot_state(data->input_dev, MT_TOOL_FINGER, true);
			if (events[i].area <= 0)
				events[i].area = 0x09;
			input_report_abs(data->input_dev, ABS_MT_POSITION_X, events[i].x);
			input_report_abs(data->input_dev, ABS_MT_POSITION_Y, events[i].y);
			touchs |= BIT(events[i].id);
			data->touchs |= BIT(events[i].id);
			if ((data->log_level >= 2) ||
			    ((data->log_level == 1) && (FTS_TOUCH_DOWN == events[i].flag)))
				FTS_DEBUG("[B]P%d(%d, %d)[p:%d,tm:%d] DOWN!",
					  events[i].id, events[i].x, events[i].y,
					  events[i].p, events[i].area);
		} else {
			uppoint++;
			input_mt_report_slot_state(data->input_dev, MT_TOOL_FINGER, false);
			data->touchs &= ~BIT(events[i].id);
			if (data->log_level >= 1)
				FTS_DEBUG("[B]P%d UP!", events[i].id);
		}
	}
	if (data->touchs ^ touchs) {
		for (i = 0; i < max_touch_num; i++) {
			if (BIT(i) & (data->touchs ^ touchs)) {
				if (data->log_level >= 1)
					FTS_DEBUG("[B]P%d UP!", i);
				va_reported = true;
				input_mt_slot(data->input_dev, i);
				input_mt_report_slot_state(data->input_dev, MT_TOOL_FINGER, false);
			}
		}
	}
	data->touchs = touchs;
	if (va_reported) {
		if (EVENT_NO_DOWN(data) || (!touchs)) {
			if (data->log_level >= 1)
				FTS_DEBUG("[B]Points All Up!");
			input_report_key(data->input_dev, BTN_TOUCH, 0);
		} else {
			input_report_key(data->input_dev, BTN_TOUCH, 1);
		}
	}
	input_sync(data->input_dev);
	return 0;
}

static void fts_irq_read_report(void)
{
	int ret = 0;
	struct fts_ts_data *ts_data = fts_data;

	fts_esdcheck_set_intr(1);
	ret = fts_read_parse_touchdata(ts_data);
	if (ret == 0) {
		mutex_lock(&ts_data->report_mutex);
		fts_input_report_b(ts_data);
		mutex_unlock(&ts_data->report_mutex);
	}
	fts_esdcheck_set_intr(0);
}

/* fts_irq_handler: single-entry wrapper (stock inlines helpers above). */
irqreturn_t fts_irq_handler(int irq, void *data)
{
	fts_irq_read_report();
	return IRQ_HANDLED;
}

static int fts_irq_registration(struct fts_ts_data *ts_data)
{
	int ret = 0;
	struct fts_ts_platform_data *pdata = ts_data->pdata;

	ts_data->irq = gpio_to_irq(pdata->irq_gpio);
	pdata->irq_gpio_flags = IRQF_TRIGGER_FALLING | IRQF_ONESHOT;
	FTS_INFO("irq:%d, flag:%x", ts_data->irq, pdata->irq_gpio_flags);
	ret = request_threaded_irq(ts_data->irq, NULL, fts_irq_handler,
				   pdata->irq_gpio_flags,
				   FTS_DRIVER_NAME, ts_data);

	return ret;
}

static int fts_input_init(struct fts_ts_data *ts_data)
{
	int ret = 0;
	int key_num = 0;
	struct fts_ts_platform_data *pdata = ts_data->pdata;
	struct input_dev *input_dev;

	FTS_FUNC_ENTER();
	input_dev = input_allocate_device();
	if (!input_dev) {
		FTS_ERROR("Failed to allocate memory for input device");
		return -ENODEV;
	}

	input_dev->name = FTS_DRIVER_NAME;
	input_dev->id.bustype = (ts_data->bus_type == 1) ? BUS_I2C : BUS_SPI;
	input_dev->dev.parent = ts_data->dev;
	input_set_drvdata(input_dev, ts_data);

	__set_bit(EV_SYN, input_dev->evbit);
	__set_bit(EV_ABS, input_dev->evbit);
	__set_bit(EV_KEY, input_dev->evbit);
	__set_bit(BTN_TOUCH, input_dev->keybit);
	__set_bit(INPUT_PROP_DIRECT, input_dev->propbit);

	if (pdata->have_key) {
		FTS_INFO("set key capabilities");
		for (key_num = 0; key_num < pdata->key_number; key_num++)
			input_set_capability(input_dev, EV_KEY,
					     pdata->keys[key_num]);
	}
	input_mt_init_slots(input_dev, pdata->max_touch_number,
			    INPUT_MT_DIRECT);
	input_set_abs_params(input_dev, ABS_MT_POSITION_X, pdata->x_min,
			     pdata->x_max, 0, 0);
	input_set_abs_params(input_dev, ABS_MT_POSITION_Y, pdata->y_min,
			     pdata->y_max, 0, 0);
	input_set_abs_params(input_dev, ABS_MT_TOUCH_MAJOR, 0, 0xFF, 0, 0);

	ret = input_register_device(input_dev);
	if (ret) {
		FTS_ERROR("Input device registration failed");
		input_set_drvdata(input_dev, NULL);
		input_free_device(input_dev);
		input_dev = NULL;
		return ret;
	}

	ts_data->input_dev = input_dev;

#line 1029 "focaltech_core.c"
	FTS_FUNC_EXIT();
	return 0;
}

static int fts_report_buffer_init(struct fts_ts_data *ts_data)
{
	int point_num = 0;
	int events_num = 0;

	point_num = FTS_MAX_POINTS_SUPPORT;
	ts_data->pnt_buf_size = FTS_TOUCH_DATA_LEN + FTS_GESTURE_DATA_LEN;

	ts_data->point_buf =
	    (u8 *)kzalloc(ts_data->pnt_buf_size + 1, GFP_KERNEL);
	if (!ts_data->point_buf) {
		FTS_ERROR("failed to alloc memory for point buf");
		return -ENOMEM;
	}

	events_num = point_num * sizeof(struct ts_event);
	ts_data->events = (struct ts_event *)kzalloc(events_num, GFP_KERNEL);
	if (!ts_data->events) {
		FTS_ERROR("failed to alloc memory for point events");
		if (ts_data->point_buf) {
			kfree(ts_data->point_buf);
			ts_data->point_buf = NULL;
		}
		return -ENOMEM;
	}

	return 0;
}

static int fts_gpio_configure(struct fts_ts_data *data)
{
	int ret = 0;

	FTS_FUNC_ENTER();
	if (gpio_is_valid(data->pdata->irq_gpio)) {
		ret = gpio_request(data->pdata->irq_gpio, "fts_irq_gpio");
		if (ret) {
			FTS_ERROR("[GPIO]irq gpio request failed");
			goto err_irq_gpio_req;
		}

		ret = gpio_direction_input(data->pdata->irq_gpio);
		if (ret) {
			FTS_ERROR("[GPIO]set_direction for irq gpio failed");
			goto err_irq_gpio_dir;
		}
	}

	if (gpio_is_valid(data->pdata->reset_gpio)) {
		ret = gpio_request(data->pdata->reset_gpio, "fts_reset_gpio");
		if (ret) {
			FTS_ERROR("[GPIO]reset gpio request failed");
			goto err_irq_gpio_dir;
		}

		ret = gpio_direction_output(data->pdata->reset_gpio, 1);
		if (ret) {
			FTS_ERROR("[GPIO]set_direction for reset gpio failed");
			goto err_reset_gpio_dir;
		}
	}

#line 1356 "focaltech_core.c"
	FTS_FUNC_EXIT();
	return 0;

err_reset_gpio_dir:
	if (gpio_is_valid(data->pdata->reset_gpio))
		gpio_free(data->pdata->reset_gpio);
err_irq_gpio_dir:
	if (gpio_is_valid(data->pdata->irq_gpio))
		gpio_free(data->pdata->irq_gpio);
err_irq_gpio_req:
#line 1366 "focaltech_core.c"
	FTS_FUNC_EXIT();
	return ret;
}

static int fts_get_dt_coords(struct device *dev, char *name,
			     struct fts_ts_platform_data *pdata)
{
	int ret = 0;
	u32 coords[FTS_COORDS_ARR_SIZE] = { 0 };
	struct property *prop;
	struct device_node *np = dev->of_node;
	int coords_size;

	prop = of_find_property(np, name, NULL);
	if (!prop)
		return -EINVAL;
	if (!prop->value)
		return -ENODATA;

	coords_size = prop->length / sizeof(u32);
	if (coords_size != FTS_COORDS_ARR_SIZE) {
		FTS_ERROR("invalid:%s, size:%d", name, coords_size);
		return -EINVAL;
	}

	ret = of_property_read_variable_u32_array(np, name, coords, coords_size, 0);
	if (ret < 0) {
		FTS_ERROR("Unable to read %s, please check dts", name);
		pdata->x_min = FTS_X_MIN_DISPLAY_DEFAULT;
		pdata->y_min = FTS_Y_MIN_DISPLAY_DEFAULT;
		pdata->x_max = FTS_X_MAX_DISPLAY_DEFAULT;
		pdata->y_max = FTS_Y_MAX_DISPLAY_DEFAULT;
		return -ENODATA;
	} else {
		pdata->x_min = coords[0];
		pdata->y_min = coords[1];
		pdata->x_max = coords[2];
		pdata->y_max = coords[3];
	}

	FTS_INFO("display x(%d %d) y(%d %d)", pdata->x_min, pdata->x_max,
		 pdata->y_min, pdata->y_max);
	return 0;
}

static int fts_parse_dt(struct device *dev, struct fts_ts_platform_data *pdata)
{
	int ret = 0;
	struct device_node *np = dev->of_node;
	u32 temp_val = 0;

	FTS_FUNC_ENTER();

	ret = fts_get_dt_coords(dev, "focaltech,display-coords", pdata);
	if (ret < 0)
		FTS_ERROR("Unable to get display-coords");

	pdata->have_key = of_property_read_bool(np, "focaltech,have-key");
	if (pdata->have_key) {
		ret = of_property_read_variable_u32_array(np, "focaltech,key-number",
					 &pdata->key_number, 1, 0);
		if (ret < 0)
			FTS_ERROR("Key number undefined!");

		ret = of_property_read_variable_u32_array(np, "focaltech,keys",
						 pdata->keys,
						 pdata->key_number, 0);
		if (ret < 0) {
			FTS_ERROR("Keys undefined!");
		} else if (pdata->key_number > FTS_MAX_KEYS)
			pdata->key_number = FTS_MAX_KEYS;

		ret = of_property_read_variable_u32_array(np, "focaltech,key-x-coords",
						 pdata->key_x_coords,
						 pdata->key_number, 0);
		if (ret < 0)
			FTS_ERROR("Key Y Coords undefined!");

		ret = of_property_read_variable_u32_array(np, "focaltech,key-y-coords",
						 pdata->key_y_coords,
						 pdata->key_number, 0);
		if (ret < 0)
			FTS_ERROR("Key X Coords undefined!");

		FTS_INFO("VK Number:%d, key:(%d,%d,%d), "
			 "coords:(%d,%d),(%d,%d),(%d,%d)",
			 pdata->key_number,
			 pdata->keys[0], pdata->keys[1], pdata->keys[2],
			 pdata->key_x_coords[0], pdata->key_y_coords[0],
			 pdata->key_x_coords[1], pdata->key_y_coords[1],
			 pdata->key_x_coords[2], pdata->key_y_coords[2]);
	}

	pdata->reset_gpio = of_get_named_gpio_flags(np, "focaltech,reset-gpio",
						    0,
						    &pdata->reset_gpio_flags);
	if (pdata->reset_gpio < 0)
		FTS_ERROR("Unable to get reset_gpio");

	pdata->irq_gpio = of_get_named_gpio_flags(np, "focaltech,irq-gpio",
						  0, &pdata->irq_gpio_flags);
	if (pdata->irq_gpio < 0)
		FTS_ERROR("Unable to get irq_gpio");

	ret = of_property_read_variable_u32_array(np, "focaltech,max-touch-number", &temp_val, 1, 0);
	if (ret < 0) {
		FTS_ERROR("Unable to get max-touch-number, please check dts");
		pdata->max_touch_number = FTS_MAX_POINTS_SUPPORT;
	} else {
		if (temp_val < 2)
			pdata->max_touch_number = 2;
		else if (temp_val > FTS_MAX_POINTS_SUPPORT)
			pdata->max_touch_number = FTS_MAX_POINTS_SUPPORT;
		else
			pdata->max_touch_number = temp_val;
	}

	FTS_INFO("max touch number:%d, irq gpio:%d, reset gpio:%d",
		 pdata->max_touch_number, pdata->irq_gpio, pdata->reset_gpio);

#line 1485 "focaltech_core.c"
	FTS_FUNC_EXIT();
	return 0;
}

static int fts_ts_probe_entry(struct fts_ts_data *ts_data)
{
	int ret = 0;
	int pdata_size = sizeof(struct fts_ts_platform_data);
	FTS_FUNC_ENTER();
	FTS_INFO("%s", FTS_DRIVER_VERSION);
	ts_data->pdata = kzalloc(pdata_size, GFP_KERNEL);
	if (!ts_data->pdata) {
		FTS_ERROR("allocate memory for platform_data fail");
		return -ENOMEM;
	}

	if (ts_data->dev->of_node) {
		ret = fts_parse_dt(ts_data->dev, ts_data->pdata);
	} else {
		if (ts_data->dev->platform_data) {
			memcpy(ts_data->pdata, ts_data->dev->platform_data,
			       pdata_size);
		} else {
			FTS_ERROR("platform_data is null");
			return -ENODEV;
		}
	}

	/* Moto lcd selection */
	if (lcd_name) {
		if (strstr(lcd_name, "ft8756")) {
			FTS_INFO("csot display module\n");
			IC_name_global = "FT8756";
			module_name_global = "HX";
			module_name_global_focal = (char *)lcd_name;
		} else {
			module_name_global_focal = (char *)lcd_name;
		}
		FTS_INFO("%s actived\n", lcd_name);
	}

	ts_data->ts_workqueue = create_singlethread_workqueue("fts_wq");
	if (!ts_data->ts_workqueue)
		FTS_ERROR("create fts workqueue fail");

	spin_lock_init(&ts_data->irq_lock);
	mutex_init(&ts_data->report_mutex);
	mutex_init(&ts_data->bus_lock);

	ret = fts_bus_init(ts_data);
	if (ret) {
		FTS_ERROR("bus initialize fail");
		goto err_bus_init;
	}

	/* Moto lcd selection (REF: invalid lcd name gates input_init) */
	if (!module_name_global_focal) {
		FTS_ERROR("invalid lcd name\\n");
		ret = -1;
		goto err_input_init;
	}

	ret = fts_input_init(ts_data);
	if (ret) {
		FTS_ERROR("input initialize fail");
		goto err_input_init;
	}

	ret = fts_report_buffer_init(ts_data);
	if (ret) {
		FTS_ERROR("report buffer init fail");
		goto err_report_buffer;
	}

	ret = fts_gpio_configure(ts_data);
	if (ret) {
		FTS_ERROR("configure the gpios fail");
		goto err_gpio_config;
	}

	ret = fts_get_ic_information(ts_data);
	if (ret) {
		FTS_ERROR("not focal IC, unregister driver");
		goto err_irq_req;
	}

	ret = fts_create_apk_debug_channel(ts_data);
	if (ret)
		FTS_ERROR("create apk debug node fail");

	ret = fts_create_sysfs(ts_data);
	if (ret)
		FTS_ERROR("create sysfs node fail");

	ret = fts_ex_mode_init(ts_data);
	if (ret)
		FTS_ERROR("init glove/cover/charger fail");

	ret = fts_gesture_init(ts_data);
	if (ret)
		FTS_ERROR("init gesture fail");

	ret = fts_test_init(ts_data);
	if (ret)
		FTS_ERROR("init production test fail");

	ret = fts_esdcheck_init(ts_data);
	if (ret)
		FTS_ERROR("init esd check fail");

	ret = fts_irq_registration(ts_data);
	if (ret) {
		FTS_ERROR("request irq failed");
		goto err_irq_req;
	}

	ret = fts_fwupg_init(ts_data);
	if (ret)
		FTS_ERROR("init fw upgrade fail");

	if (ts_data->ts_workqueue)
		INIT_WORK(&ts_data->resume_work, fts_resume_work);

	ts_data->fb_notif.notifier_call = fb_notifier_callback;
	ret = fb_register_client(&ts_data->fb_notif);
	if (ret)
		FTS_ERROR("[FB]Unable to register fb_notifier: %d", ret);

	full_product_device_info(1, NULL, (void *)get_tp_fw_info, NULL);

#line 1736 "focaltech_core.c"
	FTS_FUNC_EXIT();
	return 0;

err_irq_req:
	if (gpio_is_valid(ts_data->pdata->reset_gpio))
		gpio_free(ts_data->pdata->reset_gpio);
	if (gpio_is_valid(ts_data->pdata->irq_gpio))
		gpio_free(ts_data->pdata->irq_gpio);
err_gpio_config:
	if (ts_data->point_buf) {
		kfree(ts_data->point_buf);
		ts_data->point_buf = NULL;
	}
	if (ts_data->events) {
		kfree(ts_data->events);
		ts_data->events = NULL;
	}
err_report_buffer:
	input_unregister_device(ts_data->input_dev);
err_input_init:
	if (ts_data->ts_workqueue)
		destroy_workqueue(ts_data->ts_workqueue);
err_bus_init:
	if (ts_data->bus_tx_buf) {
		kfree(ts_data->bus_tx_buf);
		ts_data->bus_tx_buf = NULL;
	}
	if (ts_data->bus_rx_buf) {
		kfree(ts_data->bus_rx_buf);
		ts_data->bus_rx_buf = NULL;
	}
	if (ts_data->pdata) {
		kfree(ts_data->pdata);
		ts_data->pdata = NULL;
	}

#line 1764 "focaltech_core.c"
	FTS_FUNC_EXIT();
	return ret;
}

int fts_ts_probe(struct spi_device *spi)
{
	int ret = 0;
	struct fts_ts_data *ts_data = NULL;

	FTS_INFO("Touch Screen(SPI BUS) driver prboe...");

	spi->chip_select = 0;
	spi->bits_per_word = 8;
	spi->mode = SPI_MODE_0;
	ret = spi_setup(spi);
	if (ret) {
		FTS_ERROR("spi setup fail");
		return ret;
	}

	ts_data = (struct fts_ts_data *)kzalloc(sizeof(*ts_data), GFP_KERNEL);
	if (!ts_data) {
		FTS_ERROR("allocate memory for fts_data fail");
		return -ENOMEM;
	}

	fts_data = ts_data;
	ts_data->spi = spi;
	ts_data->dev = &spi->dev;
	ts_data->log_level = 1;
	ts_data->bus_type = 3;
	spi_set_drvdata(spi, ts_data);

	ret = fts_ts_probe_entry(ts_data);
	if (ret) {
		FTS_ERROR("Touch Screen(SPI BUS) driver probe fail");
		kfree(ts_data);
		return ret;
	}

	FTS_INFO("Touch Screen(SPI BUS) driver prboe successfully");
	return 0;
}


