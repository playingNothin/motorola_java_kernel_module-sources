/*
 * focaltech_test_ft8756.c - FocalTech FT8756 factory test (Moto G20 / p352).
 */
#include "focaltech_test.h"

#define TENTER() printk("[FTS_TS][TEST]%s: Enter\n", __func__)
#define TEXIT() printk("[FTS_TS][TEST]%s: Exit(%d)\n", __func__, __LINE__)
#define TINFO(fmt, args...) printk(KERN_INFO "[FTS_TS/I][TEST]%s:"fmt"\n", __func__, ##args)
#define TERROR(fmt, args...) printk(KERN_ERR "[FTS_TS/E][TEST]%s:"fmt"\n", __func__, ##args)

static int param_init_ft8756(struct fts_ts_data *ts_data)
{
	int down = 0;
	int up = 0;
	int target = 0;
	int ret;
	struct fts_test *ftest = fts_ftest;

	ret = fts_test_read_reg(202, (u8 *)&target);
	if (ret < 0 || target == 234) {
		printk("[FTS_TS][TEST]%s:not support rawdata to target(%x)\n",
		       __func__, target);
		goto out;
	}
	ret = get_keyword_value("Basic_Threshold", "RawDataTest_DownOffset",
				&down);
	ret = get_keyword_value("Basic_Threshold", "RawDataTest_UpOffset",
				&up);
	target = target * 100;
	ftest->ic.incell.thr.basic.rawdata_min = target - down;
	ftest->ic.incell.thr.basic.rawdata_max = up + target;
	printk("[FTS_TS][TEST]%s:rawdata after target min:%d, max:%d\n",
	       __func__, target - down, up + target);
out:
	return 0;
}


static __attribute__((always_inline)) inline void st_append(const char *msg, int len)
{
	struct fts_test *t = fts_ftest;

	if (t->testresult) {
		memcpy(t->testresult + t->testresult_len, msg, len);
		t->testresult_len += len;
	}
}

static __attribute__((always_inline)) inline void st_appendf(const char *fmt, int ret)
{
	struct fts_test *t = fts_ftest;

	if (t->testresult && t->testresult_len < 409600)
		t->testresult_len += snprintf(t->testresult + t->testresult_len,
					     16384 - t->testresult_len, fmt, ret);
}

#define ST_FAIL_APPEND(msg) st_append(msg, sizeof(msg) - 1)

static int ft8756_short_test(struct fts_ts_data *ts_data)
{
	struct fts_test *tdata = fts_ftest;
	u8 *data;
	int ret;
	int cmp_ret = 0;
	int wr_ret = 0;
	int pass = 0;
	int i;

	(void)ts_data;
	printk("[FTS_TS][TEST]%s: Enter\n", "ft8756_short_test");
	ST_FAIL_APPEND("\n============ Test Item: Short Circuit Test\n");
	data = tdata->buffer;
	memset(data, 0, tdata->buffer_length);
	ret = enter_factory_mode();
	if (ret < 0) {
		st_appendf("enter factory mode fail,ret=%d\n", ret);
		TERROR("enter factory mode fail,ret=%d\n", ret);
		cmp_ret = 0;
		goto tail;
	}
	ret = short_get_adcdata_incell(170, (int)tdata->node.rx_num,
				       (int)tdata->node.node_num * 2, (int *)data);
	if (ret < 0) {
		ST_FAIL_APPEND("get adc data fail\n");
		TERROR("get adc data fail\n");
		cmp_ret = 0;
		goto tail;
	}
	for (i = 0; i < (int)tdata->node.node_num; i++) {
		int v = (int)((u32 *)data)[i];
		int num, den;

		if (v > 3500)
			v = 3500;
		num = v * 17760 + 409600 + (1160 << 12);
		den = v * -320 + 409600 + (180 << 12);
		((u32 *)data)[i] = num / den;
	}
	show_data(data, 0);
	ret = compare_data((u16 *)data, *(int *)((char *)tdata + 112), 65535,
			   *(int *)((char *)tdata + 112), 65535, 0);
	cmp_ret = ret;
tail:
	ret = fts_test_write_reg(16, 3);
	if (ret < 0) {
		ST_FAIL_APPEND("write idle to short test state fail\n");
		TERROR("write idle to short test state fail\n");
	}
	wr_ret = ret;
	if ((cmp_ret & 1) != 0) {
		pass = 1;
		ST_FAIL_APPEND("------ Short Circuit Test PASS\n");
	} else {
		ST_FAIL_APPEND("------ Short Circuit Test NG\n");
	}
	fts_test_save_data("Short Circuit Test", 15, data, 0, 0, 0,
			   pass != 0, wr_ret >= 0);
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "ft8756_short_test", 110);
	return (wr_ret >= 0) ? (cmp_ret != 0) : 0;
}

static void st_open_restore(struct fts_test *tdata, u8 k1, u8 k2)
{
	int ret;

	if (*(int *)((char *)tdata + 124)) {
		ret = fts_test_write_reg(49, k1);
		if (ret < 0) {
			ST_FAIL_APPEND("restore reg k1 fail\n");
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:restore reg k1 fail\n\n",
			       "ft8756_open_test");
		}
	}
	if (*(int *)((char *)tdata + 132)) {
		ret = fts_test_write_reg(50, k2);
		if (ret < 0) {
			ST_FAIL_APPEND("restore reg k2 fail\n");
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:restore reg k2 fail\n\n",
			       "ft8756_open_test");
		}
	}
	ret = chip_clb();
	if (ret < 0) {
		ST_FAIL_APPEND("auto clb fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:auto clb fail\n\n",
		       "ft8756_open_test");
	}
}

static int ft8756_open_test(struct fts_ts_data *ts_data)
{
	struct fts_test *tdata = fts_ftest;
	u8 *data;
	u8 k1 = 0, k2 = 0;
	int ret = 0;
	int cmp_ret = 0;
	int wr_ret = 0;
	int pass = 0;
	int retry;
	u8 regv = 0;

	(void)ts_data;
	printk("[FTS_TS][TEST]%s: Enter\n", "ft8756_open_test");
	ST_FAIL_APPEND("\n============ Test Item: Open Test\n");
	data = tdata->buffer;
	memset(data, 0, tdata->buffer_length);
	ret = enter_factory_mode();
	if (ret < 0) {
		st_appendf("enter factory mode fail,ret=%d\n", ret);
		TERROR("enter factory mode fail,ret=%d\n", ret);
		cmp_ret = 0;
		goto tail;
	}
	if (*(int *)((char *)tdata + 124)) {
		ret = fts_test_read_reg(49, &k1);
		if (ret < 0) {
			ST_FAIL_APPEND("read k1 fail\n");
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:read k1 fail\n\n",
			       "ft8756_open_test");
			cmp_ret = 0;
			goto tail;
		}
	}
	if (*(int *)((char *)tdata + 132)) {
		ret = fts_test_read_reg(50, &k2);
		if (ret < 0) {
			ST_FAIL_APPEND("read k2 fail\n");
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:read k2 fail\n\n",
			       "ft8756_open_test");
			cmp_ret = 0;
			goto tail;
		}
	}
	if (*(int *)((char *)tdata + 124)) {
		ret = fts_test_write_reg(49, *(int *)((char *)tdata + 128));
		if (ret < 0) {
			ST_FAIL_APPEND("write reg k1 fail\n");
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:write reg k1 fail\n\n",
			       "ft8756_open_test");
			cmp_ret = 0;
			goto tail;
		}
	}
	if (*(int *)((char *)tdata + 132)) {
		ret = fts_test_write_reg(50, *(int *)((char *)tdata + 136));
		if (ret < 0) {
			ST_FAIL_APPEND("write reg k2 fail\n");
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:write reg k2 fail\n\n",
			       "ft8756_open_test");
			cmp_ret = 0;
			goto tail;
		}
	}
	ret = fts_test_write_reg(21, 1);
	if (ret < 0) {
		ST_FAIL_APPEND("start open test fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:start open test fail\n\n",
		       "ft8756_open_test");
		cmp_ret = 0;
		goto tail;
	}
	for (retry = 0; retry < 50; retry++) {
		sys_delay(100);
		ret = fts_test_read_reg(22, &regv);
		if (ret >= 0 && regv == 170)
			break;
		printk("[FTS_TS][TEST]%s:reg%x=%x,retry:%d\n\n",
		       "ft8756_open_test", 22, regv, retry);
	}
	if (retry >= 50) {
		ST_FAIL_APPEND("open test timeout\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:open test timeout\n\n",
		       "ft8756_open_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = get_cb_incell(0, (int)tdata->node.node_num, (int *)data);
	if (ret != 0) {
		ST_FAIL_APPEND("get CB fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get CB fail\n\n",
		       "ft8756_open_test");
		cmp_ret = 0;
		goto tail;
	}
	show_data(data, 0);
	ret = compare_data((u16 *)data, *(int *)((char *)tdata + 120), 255, 0, 0, 0);
	cmp_ret = ret;
tail:
	/* restore + clb runs on all paths reaching here in REF */
	st_open_restore(tdata, k1, k2);
	ret = fts_test_write_reg(22, 3);
	if (ret < 0) {
		ST_FAIL_APPEND("write idle to open test state fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write idle to open test state fail\n\n",
		       "ft8756_open_test");
	}
	wr_ret = ret;
	if ((cmp_ret & 1) != 0) {
		pass = 1;
		ST_FAIL_APPEND("------ Open Test PASS\n");
	} else {
		ST_FAIL_APPEND("------ Open Test NG\n");
	}
	fts_test_save_data("Open Test", 25, data, 0, 0, 0,
			   pass != 0, wr_ret >= 0);
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "ft8756_open_test", 246);
	return (wr_ret >= 0 ? 1 : 0) & (cmp_ret != 0);
}

static int ft8756_cb_test(struct fts_ts_data *ts_data)
{
	struct fts_test *tdata = fts_ftest;
	u8 *data;
	int ret = 0;
	int cmp_ret = 0;
	int wr_ret = 0;
	int pass = 0;

	(void)ts_data;
	printk("[FTS_TS][TEST]%s: Enter\n", "ft8756_cb_test");
	ST_FAIL_APPEND("\n============ Test Item: CB Test\n");
	data = tdata->buffer;
	memset(data, 0, tdata->buffer_length);
	if (!*(int **)((char *)tdata + 256) ||
	    !*(int **)((char *)tdata + 264)) {
		ST_FAIL_APPEND("cb_min/max is null\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:cb_min/max is null\n\n",
		       "ft8756_cb_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = enter_factory_mode();
	if (ret < 0) {
		st_appendf("enter factory mode fail,ret=%d\n", ret);
		TERROR("enter factory mode fail,ret=%d\n", ret);
		cmp_ret = 0;
		goto tail;
	}
	ret = fts_test_write_reg(159, 1);
	if (ret < 0) {
		ST_FAIL_APPEND("cb test enable fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:cb test enable fail\n\n",
		       "ft8756_cb_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = chip_clb();
	if (ret < 0) {
		ST_FAIL_APPEND("auto clb fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:auto clb fail\n\n",
		       "ft8756_cb_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = get_cb_incell(0, *(int *)((char *)tdata + 20), (int *)data);
	if (ret < 0) {
		ST_FAIL_APPEND("get CB fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get CB fail\n\n",
		       "ft8756_cb_test");
		cmp_ret = 0;
		goto tail;
	}
	show_data(data, 0);
	{
		int *lo = *(int **)((char *)tdata + 256);
		int *hi = *(int **)((char *)tdata + 264);

		ret = compare_array((u32 *)data, (u32 *)lo, (u32 *)hi, 0);
	}
	cmp_ret = ret;
tail:
	ret = fts_test_write_reg(159, 0);
	if (ret < 0) {
		ST_FAIL_APPEND("cb test disable fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:cb test disable fail\n\n",
		       "ft8756_cb_test");
	}
	wr_ret = ret;
	if ((cmp_ret & 1) != 0) {
		pass = 1;
		ST_FAIL_APPEND("------ CB Test PASS\n");
	} else {
		ST_FAIL_APPEND("------ CB Test NG\n");
	}
	fts_test_save_data("CB Test", 12, data, 0, 0, 0,
			   pass != 0, wr_ret >= 0);
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "ft8756_cb_test", 320);
	return (wr_ret >= 0 ? 1 : 0) & (cmp_ret != 0);
}

static int ft8756_rawdata_test(struct fts_ts_data *ts_data)
{
	struct fts_test *tdata = fts_ftest;
	u8 *data;
	int ret = 0;
	int cmp_ret = 0;
	int wr_ret = 0;
	int pass = 0;

	(void)ts_data;
	printk("[FTS_TS][TEST]%s: Enter\n", "ft8756_rawdata_test");
	ST_FAIL_APPEND("\n============ Test Item: RawData Test\n");
	data = tdata->buffer;
	memset(data, 0, tdata->buffer_length);
	if (!*(int **)((char *)tdata + 224) ||
	    !*(int **)((char *)tdata + 232)) {
		ST_FAIL_APPEND("rawdata_min/max is null\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:rawdata_min/max is null\n\n",
		       "ft8756_rawdata_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = enter_factory_mode();
	if (ret < 0) {
		st_appendf("enter factory mode fail,ret=%d\n", ret);
		TERROR("enter factory mode fail,ret=%d\n", ret);
		cmp_ret = 0;
		goto tail;
	}
	ret = fts_test_write_reg(158, 1);
	if (ret < 0) {
		ST_FAIL_APPEND("rawdata test enable fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:rawdata test enable fail\n\n",
		       "ft8756_rawdata_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = get_rawdata(data);
	if (ret < 0) {
		st_appendf("get RawData fail,ret=%d\n", ret);
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get RawData fail,ret=%d\n\n",
		       "ft8756_rawdata_test", ret);
		cmp_ret = 0;
		goto tail;
	}
	show_data(data, 0);
	{
		int *lo = *(int **)((char *)tdata + 224);
		int *hi = *(int **)((char *)tdata + 232);

		ret = compare_array((u32 *)data, (u32 *)lo, (u32 *)hi, 0);
	}
	cmp_ret = ret;
tail:
	ret = fts_test_write_reg(158, 0);
	if (ret < 0) {
		ST_FAIL_APPEND("rawdata test disable fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:rawdata test disable fail\n\n",
		       "ft8756_rawdata_test");
	}
	wr_ret = ret;
	if ((cmp_ret & 1) != 0) {
		pass = 1;
		ST_FAIL_APPEND("------ RawData Test PASS\n");
	} else {
		ST_FAIL_APPEND("------ RawData Test NG\n");
	}
	fts_test_save_data("RawData Test", 7, data, 0, 0, 0,
			   pass != 0, wr_ret >= 0);
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "ft8756_rawdata_test", 390);
	return (wr_ret >= 0 ? 1 : 0) & (cmp_ret != 0);
}

static int ft8756_lcdnoise_test(struct fts_ts_data *ts_data)
{
	struct fts_test *tdata = fts_ftest;
	u8 *data;
	u8 reg06 = 0;
	int ret = 0;
	int cmp_ret = 0;
	int wr_ret = 0;
	int pass = 0;
	int frame;
	int retry;
	u8 regv = 0;

	(void)ts_data;
	printk("[FTS_TS][TEST]%s: Enter\n", "ft8756_lcdnoise_test");
	ST_FAIL_APPEND("\n============ Test Item: LCD Noise Test\n");
	data = tdata->buffer;
	memset(data, 0, tdata->buffer_length);
	ret = enter_factory_mode();
	if (ret < 0) {
		st_appendf("enter factory mode fail,ret=%d\n", ret);
		TERROR("enter factory mode fail,ret=%d\n", ret);
		cmp_ret = 0;
		goto tail;
	}
	ret = fts_test_read_reg(6, &reg06);
	if (ret < 0) {
		ST_FAIL_APPEND("read reg06 fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:read reg06 fail\n\n",
		       "ft8756_lcdnoise_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = fts_test_write_reg(6, 1);
	if (ret < 0) {
		ST_FAIL_APPEND("write 1 to reg06 fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write 1 to reg06 fail\n\n",
		       "ft8756_lcdnoise_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = fts_test_write_reg(1, 173);
	if (ret < 0) {
		ST_FAIL_APPEND("write reg01 fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write reg01 fail\n\n",
		       "ft8756_lcdnoise_test");
		cmp_ret = 0;
		goto tail;
	}
	frame = *(int *)((char *)tdata + 180);
	{
		int v = frame + 3;

		if (frame >= 0)
			v = frame;
		ret = fts_test_write_reg(18, (u8)(v >> 2));
	}
	if (ret < 0) {
		ST_FAIL_APPEND("write frame num fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write frame num fail\n\n",
		       "ft8756_lcdnoise_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = fts_test_write_reg(17, 1);
	if (ret < 0) {
		/* REF: no append/printk on this path? fail block @16f1c is reg06-write; reg11(17) fail joins tail */
		cmp_ret = 0;
		goto tail;
	}
	{
		int w8 = frame + (frame << 3);
		int w9 = w8 << 1;
		int sel;

		/* bfi w24(1), w8, #1, #31 then csel lt w9 */
		sel = (w9 < 0) ? (int)(1u | ((unsigned int)w8 << 1)) : w9;
		sys_delay(sel >> 1);
	}
	for (retry = 0; retry < 50; retry++) {
		regv = 255;
		ret = fts_test_read_reg(19, &regv);
		if (ret >= 0 && regv == 170)
			break;
		printk("[FTS_TS][TEST]%s:reg%x=%x,retry:%d\n\n",
		       "ft8756_lcdnoise_test", 19, regv, retry);
		sys_delay(100);
	}
	if (retry >= 50) {
		ST_FAIL_APPEND("lcdnoise test timeout\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:lcdnoise test timeout\n\n",
		       "ft8756_lcdnoise_test");
		cmp_ret = 0;
		goto tail;
	}
	ret = read_mass_data(106, *(int *)((char *)tdata + 20) * 2, (int *)data);
	if (ret < 0) {
		ST_FAIL_APPEND("get cb fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get cb fail\n\n",
		       "ft8756_lcdnoise_test");
		cmp_ret = 0;
		goto tail;
	}
	show_data(data, 0);
	{
		int thr;
		int touch_thr = *(int *)((char *)tdata + 49);
		long long prod = (long long)(*(int *)((char *)tdata + 184) * touch_thr) << 5;

		thr = (int)((prod * 34079) >> 37) +
		      (int)(((prod * 34079) >> 63) & 1);
		printk("[FTS_TS][TEST]%s:touch thr:%d, max:%d\n",
		       "ft8756_lcdnoise_test", thr, touch_thr);
		ret = compare_data((u16 *)data, thr, 0, 0, 0, 0);
	}
	cmp_ret = ret;
tail:
	ret = fts_test_write_reg(6, reg06);
	if (ret < 0) {
		ST_FAIL_APPEND("restore reg06 fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:restore reg06 fail\n\n",
		       "ft8756_lcdnoise_test");
	}
	ret = fts_test_write_reg(17, 0);
	if (ret < 0) {
		ST_FAIL_APPEND("write 0 to reg11 fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write 0 to reg11 fail\n\n",
		       "ft8756_lcdnoise_test");
	}
	ret = fts_test_write_reg(19, 3);
	if (ret < 0) {
		ST_FAIL_APPEND("write idle to lcdnoise test state fail\n");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write idle to lcdnoise test state fail\n\n",
		       "ft8756_lcdnoise_test");
	}
	wr_ret = ret;
	if ((cmp_ret & 1) != 0) {
		pass = 1;
		ST_FAIL_APPEND("------ LCD Noise Test PASS\n");
	} else {
		ST_FAIL_APPEND("------ LCD Noise Test NG\n");
	}
	fts_test_save_data("LCD Noise Test", 27, data, 0, 0, 0,
			   pass != 0, wr_ret >= 0);
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "ft8756_lcdnoise_test", 511);
	return (wr_ret >= 0 ? 1 : 0) & (cmp_ret != 0);
}

static int start_test_ft8756(struct fts_ts_data *ts_data)
{
	struct fts_test *tdata = fts_ftest;
	int ret = 1;
	u8 bits;

	printk("[FTS_TS][TEST]%s: Enter\n", "start_test_ft8756");
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:test item:0x%x\n",
	       "start_test_ft8756", *(int *)((char *)tdata + 272));
	if (!tdata || !tdata->testresult || !tdata->buffer) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:tdata is null\n",
		       "start_test_ft8756");
		return -22;
	}
	bits = *(u8 *)((char *)tdata + 272);
	if (bits & 1)
		ret = ft8756_short_test(ts_data) ? 1 : 0;
	if (bits & 2)
		ret = ft8756_open_test(ts_data) ? 1 : 0;
	if (bits & 4)
		ret = ft8756_cb_test(ts_data) ? 1 : 0;
	if (bits & 8)
		ret = ft8756_rawdata_test(ts_data) ? 1 : 0;
	if (bits & 16)
		ret = ft8756_lcdnoise_test(ts_data) ? 1 : 0;
	return ret;
}

struct test_funcs test_func_ft8756 = {
	.ctype = 0x00180015,
	.hwtype = 1,
	.startscan_mode = 0,
	.key_num_total = 0,
	.param_init = param_init_ft8756,
	.init = NULL,
	.start_test = start_test_ft8756,
};
