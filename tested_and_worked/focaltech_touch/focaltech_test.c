/*
 * focaltech_test.c — TELARIS P2 reconstruction from stock assembly (REF .o)
 * + DWARF layouts (focaltech_test.h). Function-by-function byte-verified.
 */
#include "focaltech_test.h"
#include <linux/vmalloc.h>
#include <linux/uaccess.h>

int fts_test_entry(const char *fwname);
static ssize_t fts_test_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t fts_test_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);

#define TENTER() printk("[FTS_TS][TEST]%s: Enter\n", __func__)
#define TEXIT() printk("[FTS_TS][TEST]%s: Exit(%d)\n", __func__, __LINE__)
#define TINFO(fmt, args...) printk(KERN_INFO "[FTS_TS/I][TEST]%s:"fmt"\n", __func__, ##args)
#define TERROR(fmt, args...) printk(KERN_ERR "[FTS_TS/E][TEST]%s:"fmt"\n", __func__, ##args)

struct fts_test *fts_ftest;
struct test_funcs *test_func_list[1] = { &test_func_ft8756 };

int fts_abs(int x)
{
	if (x < 0)
		return -x;
	return x;
}

void sys_delay(int ms)
{
	msleep(ms);
}

void *fts_malloc(size_t size) __attribute__((__noinline__));
void *fts_malloc(size_t size)
{
	return __kmalloc(size, 0x014080c0);
}

void fts_free_proc(void *p)
{
	kfree(p);
}

int fts_test_read_reg(u8 addr, u8 *value)
{
	u8 cmd[1];
	int ret;

	cmd[0] = addr;
	ret = fts_read(cmd, 1, value, 1);
	return ret < 0 ? ret : 0;
}

int fts_test_write_reg(u8 addr, u8 value)
{
	u8 buf[2];
	int ret;

	buf[0] = addr;
	buf[1] = value;
	ret = fts_write(buf, 2);
	return ret < 0 ? ret : 0;
}

int get_fw_wp(int fw, int wp)
{
	if ((unsigned int)(wp - 100) <= 3)
		return (68 & ~fw) != 0;
	if (wp == 0)
		return ((s8)fw >= 0);
	if (wp == 1)
		return !(fw & 0x20);
	return 0;
}

int fts_test_read(u8 addr, u8 *data, int len)
{
	int ret = 0;
	int count = (len + 31) / 32;
	int last = len - (count - 1) * 32;
	int i, offset = 0;

	if (len == 0) {
		ret = fts_read(&addr, 1, data, 0);
		if (ret < 0) {
			TERROR("read buffer fail");
			return ret;
		}
		return 0;
	}
	for (i = 0; i < count; i++) {
		int chunk = (i == count - 1) ? last : 32;

		ret = fts_read(&addr, 1, data + offset, chunk);
		if (ret < 0) {
			TERROR("read buffer fail");
			return ret;
		}
		offset += chunk;
	}
	return 0;
}

int fts_test_write(u8 addr, u8 *data, int len)
{
	u8 *buf;
	int ret = 0;
	int count = (len + 31) / 32;
	int last = len - (count - 1) * 32;
	int i, offset = 0;

	buf = kmalloc(33, GFP_KERNEL);
	if (!buf) {
		TERROR("malloc memory for bus write data fail");
		return -ENOMEM;
	}
	buf[0] = addr;
	for (i = 0; i < count; i++) {
		int chunk = (i == count - 1) ? last : 32;

		if (i)
			buf[0] = addr + i;
		memcpy(buf + 1, data + offset, chunk);
		ret = fts_write(buf, chunk + 1);
		if (ret < 0) {
			TERROR("write buffer fail");
			break;
		}
		offset += chunk;
	}
	kfree(buf);
	return ret;
}

static DEVICE_ATTR(tp_selftest, 0644, fts_test_show, fts_test_store);
static struct attribute *fts_test_attributes[] = {
	&dev_attr_tp_selftest.attr,
	NULL
};
const struct attribute_group fts_test_attribute_group = {
	.attrs = fts_test_attributes
};

static int fts_test_func_init(struct fts_ts_data *ts_data)
{
	u16 ic_code;
	int i;

	ic_code = ts_data->ic_info.ids.type;
	TINFO("init test function");
	for (i = 0; i < 1; i++) {
		struct test_funcs *func = test_func_list[i];
		u16 *ctype = (u16 *)&func->ctype;

		if (ctype[0]) {
			if (ctype[0] == ic_code) {
				TINFO("match test function,type:%x", ic_code);
				fts_ftest->func = func;
			}
			if (ctype[1]) {
				if (ctype[1] == ic_code) {
					TINFO("match test function,type:%x", ic_code);
					fts_ftest->func = func;
				}
				if (ctype[2]) {
					if (ctype[2] == ic_code) {
						TINFO("match test function,type:%x", ic_code);
						fts_ftest->func = func;
					}
					if (ctype[3] && ctype[3] == ic_code) {
						TINFO("match test function,type:%x", ic_code);
						fts_ftest->func = func;
					}
				}
			}
		}
		if (fts_ftest->func)
			break;
	}
	if (!fts_ftest->func) {
		TERROR("no test function match, can't test");
		if (fts_ftest->testresult &&
		    fts_ftest->testresult_len < 409600) {
			fts_ftest->testresult_len +=
			    snprintf(fts_ftest->testresult + fts_ftest->testresult_len,
				     409600 - fts_ftest->testresult_len,
				     "test functions init fail");
			fts_ftest->testresult_len += 1;
		}
		return -ENODATA;
	}
	return 0;
}

int fts_test_init(struct fts_ts_data *ts_data)
{
	int ret = -ENOMEM;
	u16 ic_code = ts_data->ic_info.ids.type;
	int i;

	printk("[FTS_TS][TEST]%s: Enter\n", "fts_test_init");
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:init test function\n",
	       "fts_test_func_init");
	fts_ftest = kzalloc(sizeof(struct fts_test), GFP_KERNEL);
	if (!fts_ftest) {
		TERROR("malloc memory for test fail");
		ret = -ENOMEM;
		goto init_fail_append;
	}
	for (i = 0; i < 1; i++) {
		struct test_funcs *func = test_func_list[i];
		u16 *ctype = (u16 *)&func->ctype;

		if (ctype[0]) {
			if (ctype[0] == ic_code) {
				printk(KERN_ERR "[FTS_TS/I][TEST]%s:match test function,type:%x\n", "fts_test_func_init", ic_code);
				fts_ftest->func = func;
			}
			if (ctype[1]) {
				if (ctype[1] == ic_code) {
					printk(KERN_ERR "[FTS_TS/I][TEST]%s:match test function,type:%x\n", "fts_test_func_init", ic_code);
					fts_ftest->func = func;
				}
				if (ctype[2]) {
					if (ctype[2] == ic_code) {
						printk(KERN_ERR "[FTS_TS/I][TEST]%s:match test function,type:%x\n", "fts_test_func_init", ic_code);
						fts_ftest->func = func;
					}
					if (ctype[3] && ctype[3] == ic_code) {
						printk(KERN_ERR "[FTS_TS/I][TEST]%s:match test function,type:%x\n", "fts_test_func_init", ic_code);
						fts_ftest->func = func;
					}
				}
			}
		}
		if (fts_ftest->func)
			break;
	}
	if (!fts_ftest->func) {
		TERROR("no test function match, can't test");
init_fail_append:
		if (fts_ftest->testresult &&
		    fts_ftest->testresult_len < 409600) {
			memcpy(fts_ftest->testresult + fts_ftest->testresult_len,
			       "test functions init fail", 24);
			fts_ftest->testresult_len += 24;
		}
		TERROR("test functions init fail");
		ret = -ENODATA;
		return ret;
	}
	fts_ftest->ts_data = fts_data;
	ret = sysfs_create_group(&ts_data->dev->kobj, &fts_test_attribute_group);
	if (ret) {
		TERROR("sysfs(test) create fail");
		sysfs_remove_group(&ts_data->dev->kobj, &fts_test_attribute_group);
	} else {
		printk("[FTS_TS][TEST]%s:sysfs(test) create successfully\n", __func__);
	}
exit:
#line 2250 "focaltech_test.c"
	TEXIT();
	return ret;
}

int fts_test_exit(struct fts_ts_data *ts_data)
{
	TENTER();
	sysfs_remove_group(&ts_data->dev->kobj, &fts_test_attribute_group);
	if (fts_ftest) {
		kfree(fts_ftest);
		fts_ftest = NULL;
	}
#line 2261 "focaltech_test.c"
	TEXIT();
	return 0;
}

static ssize_t fts_test_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	int ret = 0;
	int count = 0;

	if (fts_data->suspended) {
		FTS_INFO("In suspend, no test, return now");
		return -EINVAL;
	}
	mutex_lock(&fts_data->input_dev->mutex);
	fts_irq_disable();
	fts_esdcheck_switch(0);
	ret = fts_enter_test_environment(1);
	if (ret < 0) {
		printk(KERN_ERR "[FTS_TS/E]%s:%s\n", __func__, "enter test environment fail");
	} else {
		fts_test_entry((const char *)"dummy name");
		if (fts_ftest->result == 1)
			count = snprintf(buf, PAGE_SIZE, "%s\n", "PASS");
		else
			count = snprintf(buf, PAGE_SIZE, "%s\n", "FAILED");
	}
	ret = fts_enter_test_environment(0);
	if (ret < 0)
		printk(KERN_ERR "[FTS_TS/E]%s:%s\n", __func__, "enter normal environment fail");
	fts_esdcheck_switch(1);
	fts_irq_enable();
	mutex_unlock(&fts_data->input_dev->mutex);
	return count;
}

static ssize_t fts_test_store(struct device *dev, struct device_attribute *attr,
			      const char *buf, size_t count)
{
	char fwname[128] = { 0 };
	int ret = 0;

	if (fts_data->suspended) {
		FTS_INFO("In suspend, no test, return now");
		return -EINVAL;
	}
	snprintf(fwname, 128, "%s", buf);
	fwname[count - 1] = '\0';
	printk("[FTS_TS][TEST]%s:fwname:%s.\n", __func__, fwname);
	mutex_lock(&fts_data->input_dev->mutex);
	fts_irq_disable();
	fts_esdcheck_switch(0);
	ret = fts_enter_test_environment(1);
	if (ret < 0) {
		printk(KERN_ERR "[FTS_TS/E]%s:%s\n", __func__, "enter test environment fail");
	} else {
		fts_test_entry(fwname);
	}
	ret = fts_enter_test_environment(0);
	if (ret < 0)
		printk(KERN_ERR "[FTS_TS/E]%s:%s\n", __func__, "enter normal environment fail");
	fts_esdcheck_switch(1);
	fts_irq_enable();
	mutex_unlock(&fts_data->input_dev->mutex);
	return count;
}

int print_buffer(const u32 *data, int datalen, int per_line)
{
	char *hexbuf;
	int i, off = 0, alloc;
	int per;

	if (fts_ftest && fts_ftest->ts_data &&
	    fts_ftest->ts_data->log_level < 3)
		return 0;
	if (!data || datalen <= 0) {
		return printk("[FTS_TS][TEST]%s:buffer/length(%d) fail\n",
			      __func__, datalen);
	}
	per = per_line == 0 ? datalen : per_line;
	alloc = per * 6 + 128;
	hexbuf = kmalloc(alloc, GFP_KERNEL);
	for (i = 0; i < datalen; i++) {
		off += snprintf(hexbuf + off, alloc - off, "%5d ", data[i]);
		if ((i + 1) % per == 0 || i == datalen - 1) {
			printk("[FTS_TS][TEST]%s:%s\n", __func__, hexbuf);
			off = 0;
		}
	}
	if (hexbuf)
		kfree(hexbuf);
	return 0;
}

int enter_work_mode(void)
{
	u8 cmd = 0;
	u8 val = 0;
	int ret = 0;
	int retry;
	u16 wcmd = 0;

	printk("[FTS_TS][TEST]%s: Enter\n", __func__);
	ret = fts_read(&cmd, 1, &val, 1);
	if (ret >= 0 && val == 0)
		return 0;
	for (retry = 0; retry < 5; retry++) {
		int inner = 20;

		ret = fts_write((u8 *)&wcmd, 2);
		if (ret < 0) {
			msleep(50);
			continue;
		}
		msleep(18);
		while (inner-- > 0) {
			u8 c2 = 0;

			ret = fts_read(&c2, 1, &val, 1);
			if (ret >= 0 && val == 0)
				break;
			msleep(18);
			if (inner < 0)
				break;
		}
		if (val == 0)
			break;
		msleep(50);
	}
	if (val == 0)
		goto succ;
fail:
	TERROR("Enter work mode fail");
	return -EIO;
succ:
	printk(KERN_INFO "[FTS_TS/I][TEST]%s:enter work mode success\n",
	       __func__);
	return 0;
}

int enter_factory_mode(void)
{
	u8 cmd = 0;
	u8 val = 0;
	int ret = 0;
	int retry;
	u16 wcmd = 0x4000;

	ret = fts_read(&cmd, 1, &val, 1);
	if (ret >= 0 && val == 0x40)
		return 0;
	for (retry = 0; retry < 5; retry++) {
		int inner = 20;

		ret = fts_write((u8 *)&wcmd, 2);
		if (ret < 0) {
			msleep(50);
			continue;
		}
		msleep(18);
		while (inner-- > 0) {
			u8 c2 = 0;

			ret = fts_read(&c2, 1, &val, 1);
			if (ret >= 0 && val == 0x40)
				break;
			msleep(18);
			if (inner < 0)
				break;
		}
		if (val == 0x40)
			break;
		msleep(50);
	}
	if (val == 0x40) {
		msleep(200);
		TERROR("enter factory mode success");
		return 0;
	}
fail:
	TERROR("Enter factory mode fail");
	return -EIO;
}

int start_scan(int mode)
{
	struct fts_test *tdata = fts_ftest;
	u8 buf[2];
	u8 status = 0;
	int retry;
	int ret;

	(void)mode;
	if (!tdata || !tdata->func) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "test/func is null\n", 18);
			tdata->testresult_len += 18;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:test/func is null\n\n",
		       "start_scan");
		return -EINVAL;
	}
	buf[0] = (tdata->func->startscan_mode == 1) ? 8 : 0;
	buf[1] = (tdata->func->startscan_mode == 1) ? -63 : -64;
	ret = fts_write(buf, 2);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "write start scan mode fail\n", 27);
			tdata->testresult_len += 27;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write start scan mode fail\n\n",
		       "start_scan");
		return ret;
	}
	for (retry = 1;; retry++) {
		if (retry == 51) {
			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "scan timeout\n", 13);
				tdata->testresult_len += 13;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:scan timeout\n\n",
			       "start_scan");
			return -EIO;
		}
		msleep(18);
		{
			u8 cmd2 = buf[0];

			ret = fts_read(&cmd2, 1, &status, 1);
		}
		if (ret >= 0 &&
		    status == ((tdata->func->startscan_mode == 1) ? 0 : 64))
			break;
		printk("[FTS_TS][TEST]%s:reg%x=%x,retry:%d\n",
		       "start_scan", buf[0], status, retry);
	}
	return 0;
}

int chip_clb(void)
{
	u16 cmd = 0x0404;
	u8 status = 0;
	int retry;
	int ret;

	ret = fts_write((u8 *)&cmd, 2);
	if (ret < 0) {
		struct fts_test *tdata = fts_ftest;

		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "write start clb fail\n", 21);
			tdata->testresult_len += 21;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write start clb fail\n\n",
		       "chip_clb");
		return ret;
	}
	for (retry = 1;; retry++) {
		if (retry == 51) {
			struct fts_test *tdata = fts_ftest;

			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "chip clb timeout\n", 17);
				tdata->testresult_len += 17;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:chip clb timeout\n\n",
			       "chip_clb");
			return -EIO;
		}
		msleep(100);
		{
			u8 cmd2 = 4;

			ret = fts_read(&cmd2, 1, &status, 1);
		}
		if (ret >= 0 && status == 2)
			break;
		printk("[FTS_TS][TEST]%s:reg%x=%x,retry:%d\n",
		       "chip_clb", 4, status, retry);
	}
	return 0;
}

int wait_state_update(int state)
{
	u8 val = 255;
	u8 cmd = 14;
	int retry = 1;
	int ret;

	for (;;) {
		msleep(18);
		val = 255;
		ret = fts_read(&cmd, 1, &val, 1);
		if (ret >= 0 && val == (u8)state) {
			if (retry < 50)
				return 0;
			break;
		}
		printk("[FTS_TS][TEST]%s:reg%x=%x,retry:%d\n", __func__,
		       14, val, retry);
		retry++;
		if (retry == 51)
			break;
	}
	TERROR("Wait State Update fail\n");
	return -EIO;
}

int mapping_switch(u8 mapping)
{
	u8 cmd;
	u8 val = 255;
	int ret;

	if (!fts_ftest->v3_pattern)
		return 0;
	cmd = 84;
	ret = fts_read(&cmd, 1, &val, 1);
	if (ret < 0) {
		TERROR("read 0x54 register fail");
		return ret;
	}
	if (val == mapping)
		return 0;
	{
		u8 buf[2] = { 84, mapping };
		ret = fts_write(buf, 2);
		if (ret < 0) {
			TERROR("write 0x54 register fail");
			return ret;
		}
	}
	msleep(18);
	return 0;
}

int get_tx_rx_num(int addr, u8 *data, int max)
{
	int i;

	for (i = 0; i < 3; i++) {
		if (fts_test_read(addr, data, 1) < 0)
			continue;
		if (*data <= (u8)max)
			return 0;
		msleep(50);
	}
	TERROR("get channel num fail");
	return -EIO;
}

int read_mass_data(u8 addr, int byte_num, int *buf)
{
	u8 *tmp;
	int ret, i;

	tmp = fts_malloc(byte_num);
	if (!tmp) {
		struct fts_test *tdata = fts_ftest;

		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "mass data buffer malloc fail\n", 29);
			tdata->testresult_len += 29;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:mass data buffer malloc fail\n\n",
		       "read_mass_data");
		return -ENOMEM;
	}
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:mass data len:%d\n",
	       "read_mass_data", byte_num);
	ret = fts_test_read(addr, tmp, byte_num);
	if (ret < 0) {
		struct fts_test *tdata = fts_ftest;

		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "read mass data fail\n", 20);
			tdata->testresult_len += 20;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:read mass data fail\n\n",
		       "read_mass_data");
		kfree(tmp);
		return ret;
	}
	for (i = 0; i < byte_num; i += 2)
		buf[i / 2] = (int)(short)((tmp[i] << 8) | tmp[i + 1]);
	kfree(tmp);
	return 0;
}

int read_mass_data_u16(u8 addr, int byte_num, int *buf)
{
	u8 *tmp;
	int ret, i;

	tmp = fts_malloc(byte_num);
	if (!tmp) {
		struct fts_test *tdata = fts_ftest;

		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "mass data buffer malloc fail\n", 29);
			tdata->testresult_len += 29;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:mass data buffer malloc fail\n\n",
		       "read_mass_data_u16");
		return -ENOMEM;
	}
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:mass data len:%d\n",
	       "read_mass_data_u16", byte_num);
	ret = fts_test_read(addr, tmp, byte_num);
	if (ret < 0) {
		struct fts_test *tdata = fts_ftest;

		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "read mass data fail\n", 20);
			tdata->testresult_len += 20;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:read mass data fail\n\n",
		       "read_mass_data_u16");
		kfree(tmp);
		return ret;
	}
	for (i = 0; i < byte_num; i += 2)
		buf[i / 2] = (tmp[i] << 8) | tmp[i + 1];
	kfree(tmp);
	return 0;
}

static int noinline read_rawdata(struct fts_test *tdata, u8 off_addr, u8 off_val,
				 u8 rawdata_addr, int byte_num, int *data)
{
	u8 buf[2];
	int ret;

	buf[0] = off_addr;
	buf[1] = off_val;
	ret = fts_write(buf, 2);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "wirte line/start addr fail\n", 27);
			tdata->testresult_len += 27;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:wirte line/start addr fail\n\n",
		       "read_rawdata");
		return ret;
	}
	if (tdata->func->raw_u16)
		ret = read_mass_data_u16(rawdata_addr, byte_num, data);
	else
		ret = read_mass_data(rawdata_addr, byte_num, data);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "read rawdata fail\n", 18);
			tdata->testresult_len += 18;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:read rawdata fail\n\n",
		       "read_rawdata");
	}
	return ret;
}

int get_rawdata(u8 *data)
{
	struct fts_test *tdata = fts_ftest;
	int ret;

	if (!tdata || !tdata->func) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "test/func is null\n", 18);
			tdata->testresult_len += 18;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:test/func is null\n\n",
		       "get_rawdata");
		return -EINVAL;
	}
	ret = enter_factory_mode();
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600)
			tdata->testresult_len += snprintf(
				tdata->testresult + tdata->testresult_len,
				16384 - tdata->testresult_len,
				"failed to enter factory mode,ret=%d\n", ret);
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:failed to enter factory mode,ret=%d\n\n",
		       "get_rawdata", ret);
		return ret;
	}
	ret = start_scan(1);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "scan fail\n", 10);
			tdata->testresult_len += 10;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:scan fail\n\n",
		       "get_rawdata");
		return ret;
	}
	if (tdata->func->hwtype == 1)
		return read_rawdata(tdata, 1, 173, 106,
				    (int)tdata->node.node_num * 2, (int *)data);
	else if (tdata->func->hwtype == 2)
		return read_rawdata(tdata, 1, 170, 54,
				    (int)tdata->node.node_num * 2, (int *)data);
	else
		return read_rawdata(tdata, 52, 0, 53,
				    (int)tdata->node.node_num * 2, (int *)data);
}

int get_cb_incell(int saddr, int byte_num, int *cb_buf)
{
	struct fts_test *tdata = fts_ftest;
	u8 *buf;
	int ret = 0;
	int packet, remainder;
	int i, offset;

	buf = fts_malloc(byte_num);
	if (!buf) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "cb buffer malloc fail\n", 22);
			tdata->testresult_len += 22;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:cb buffer malloc fail\n\n",
		       "get_cb_incell");
		return -ENOMEM;
	}
	packet = (byte_num > 0) ? (byte_num + 31) / 32 : 0;
	remainder = byte_num - (packet ? (packet - 1) * 32 : 0);
	if (remainder < 0)
		remainder = byte_num - packet * 32;
	if (byte_num > 0 && remainder == 32)
		remainder = 0;
	{
		int full = (byte_num > 0) ? byte_num / 32 : 0;

		remainder = byte_num - full * 32;
		packet = full + ((remainder != 0) ? 1 : 0);
	}
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:cb packet:%d,remainder:%d\n",
	       "get_cb_incell", packet, remainder);
	for (offset = 0, i = 0; i < packet; i++) {
		u8 cmd[2];
		int chunk;
		int addr = saddr + offset;

		chunk = (i == packet - 1 && remainder != 0) ? remainder : 32;
		cmd[0] = 24;
		cmd[1] = (u8)(addr >> 8);
		ret = fts_write(cmd, 2);
		if (ret < 0) {
			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "write cb addr high fail\n", 24);
				tdata->testresult_len += 24;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:write cb addr high fail\n\n",
			       "get_cb_incell");
			goto out;
		}
		cmd[0] = 25;
		cmd[1] = (u8)addr;
		ret = fts_write(cmd, 2);
		if (ret < 0) {
			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "write cb addr low fail\n", 23);
				tdata->testresult_len += 23;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:write cb addr low fail\n\n",
			       "get_cb_incell");
			goto out;
		}
		ret = fts_test_read(110, buf + offset, chunk);
		if (ret != 0) {
			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "read cb fail\n", 13);
				tdata->testresult_len += 13;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:read cb fail\n\n",
			       "get_cb_incell");
			goto out;
		}
		offset += chunk;
	}
	if (byte_num >= 1) {
		for (i = 0; i < byte_num; i++)
			cb_buf[i] = buf[i];
	}
	ret = 0;
out:
	kfree(buf);
	return ret;
}

int get_cb_sc(int len, int *data, int addr)
{
	struct fts_test *tdata = fts_ftest;
	u8 *buf;
	int ret = 0;
	int mode1 = 0;
	int mode2 = 0;
	int packet, remainder;
	int i, offset;
	int chunk;

	if (!tdata || !tdata->func) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "test/func is null\n", 18);
			tdata->testresult_len += 18;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:test/func is null\n\n",
		       "get_cb_sc");
		return -EINVAL;
	}
	buf = fts_malloc(len);
	if (!buf) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "malloc memory for cb buffer fail\n", 33);
			tdata->testresult_len += 33;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:malloc memory for cb buffer fail\n\n",
		       "get_cb_sc");
		return -ENOMEM;
	}
	if (tdata->func->hwtype == 2) {
		mode1 = 73;
		mode2 = 78;
	} else if (tdata->func->hwtype == 3) {
		mode1 = 0;
		mode2 = 57;
	} else {
		mode1 = 0;
		mode2 = 0;
	}
	packet = (len > 0) ? (len + 31) / 32 : 0;
	if (len > 0 && (packet * 32 <= len))
		packet = packet;
	remainder = len - packet * 32;
	if (remainder < 0)
		remainder = len - (packet - 1) * 32;
	/* REF computes packet/remainder via round-down; replicate values */
	{
		int full = (len > 0) ? len / 32 : 0;

		remainder = len - full * 32;
		packet = full + ((remainder != 0) ? 1 : 0);
	}
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:cb packet:%d,remainder:%d\n",
	       "get_cb_sc", packet, remainder);
	for (offset = 0, i = 0; i < packet; i++) {
		u8 cmd[2];
		int this_chunk;

		this_chunk = (i == packet - 1 && remainder != 0) ? remainder : 32;
		if (packet == 1 && remainder == 0)
			this_chunk = 32;
		cmd[0] = (u8)((tdata->func->hwtype == 2) ? 69 :
			      (tdata->func->hwtype == 3) ? 51 : 0);
		cmd[1] = (u8)(offset >> 8);
		/* REF: first write is {mode2, offset_lo} at [x29-16]; second
		 * (cb_high_support) writes {mode1_word, offset_hi} */
		ret = fts_write(cmd, 2);
		if (ret < 0) {
			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "write cb addr offset fail\n", 26);
				tdata->testresult_len += 26;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:write cb addr offset fail\n\n",
			       "get_cb_sc");
			goto out;
		}
		if (((unsigned char *)tdata->func)[24]) {
			u8 cmd2[2];

			cmd2[0] = (u8)mode1;
			cmd2[1] = (u8)(offset >> 8);
			ret = fts_write(cmd2, 2);
			if (ret < 0) {
				if (tdata->testresult &&
				    tdata->testresult_len < 409600) {
					memcpy(tdata->testresult +
					       tdata->testresult_len,
					       "write cb_h addr offset fail\n", 28);
					tdata->testresult_len += 28;
				}
				printk(KERN_ERR "[FTS_TS/E][TEST]%s:write cb_h addr offset fail\n\n",
				       "get_cb_sc");
				goto out;
			}
		}
		ret = fts_test_read(mode2, buf + offset, this_chunk);
		if (ret < 0) {
			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "read cb fail\n", 13);
				tdata->testresult_len += 13;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:read cb fail\n\n",
			       "get_cb_sc");
			goto out;
		}
		offset += this_chunk;
	}
	chunk = data ? 1 : 0;
	(void)chunk;
	if (addr == 1) {
		if (len >= 1) {
			for (i = 0; i + 1 < len; i += 2) {
				int v = (buf[i] << 8) | buf[i + 1];

				data[i / 2] = (buf[i] << 8) | buf[i + 1];
				(void)v;
			}
			/* REF bfi form: high byte from buf[i], low from buf[i+1] */
		}
	} else {
		for (i = 0; i < len; i++)
			data[i] = buf[i];
	}
	ret = 0;
out:
	kfree(buf);
	return ret;
}

int get_cb_mc_sc(int addr, int len, u8 *data, int mode)
{
	u8 cmd[2] = { 68, (u8)addr };
	int ret;

	ret = fts_write(cmd, 2);
	if (ret < 0) {
		struct fts_test *tdata = fts_ftest;

		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "get mc_sc mode fail\n", 20);
			tdata->testresult_len += 20;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get mc_sc mode fail\n\n",
		       "get_cb_mc_sc");
		return ret;
	}
	ret = get_cb_sc(len, (int *)data, mode);
	if (ret < 0) {
		struct fts_test *tdata = fts_ftest;

		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "get sc cb fail\n", 15);
			tdata->testresult_len += 15;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get sc cb fail\n\n",
		       "get_cb_mc_sc");
	}
	return ret;
}

int get_rawdata_mc(int fre, int fir, int *rawdata)
{
	struct fts_test *tdata = fts_ftest;
	u8 cmd[2];
	int ret;

	if (!rawdata) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "rawdata buffer is null\n", 23);
			tdata->testresult_len += 23;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:rawdata buffer is null\n\n",
		       "get_rawdata_mc");
		return -EINVAL;
	}
	cmd[0] = 10;
	cmd[1] = (u8)fre;
	ret = fts_write(cmd, 2);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600)
			tdata->testresult_len += snprintf(
				tdata->testresult + tdata->testresult_len,
				16384 - tdata->testresult_len,
				"set frequecy fail,ret=%d\n", ret & -1);
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:set frequecy fail,ret=%d\n\n",
		       "get_rawdata_mc", ret & -1);
		return ret;
	}
	cmd[0] = 251;
	cmd[1] = (u8)fir;
	ret = fts_write(cmd, 2);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600)
			tdata->testresult_len += snprintf(
				tdata->testresult + tdata->testresult_len,
				16384 - tdata->testresult_len,
				"set fir fail,ret=%d\n", ret & -1);
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:set fir fail,ret=%d\n\n",
		       "get_rawdata_mc", ret & -1);
		return ret;
	}
	get_rawdata((u8 *)rawdata);
	get_rawdata((u8 *)rawdata);
	ret = get_rawdata((u8 *)rawdata);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600)
			tdata->testresult_len += snprintf(
				tdata->testresult + tdata->testresult_len,
				16384 - tdata->testresult_len,
				"get rawdata fail,ret=%d\n", ret);
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get rawdata fail,ret=%d\n\n",
		       "get_rawdata_mc", ret);
	}
	return ret;
}

int get_rawdata_mc_sc(int mode, u8 *data)
{
	struct fts_test *tdata = fts_ftest;
	int addr;
	int byte_num = (int)tdata->sc_node.node_num * 2;
	int ret;

	if (!tdata || !tdata->func) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "test/func is null\n", 18);
			tdata->testresult_len += 18;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:test/func is null\n\n",
		       "get_rawdata_mc_sc");
		return -EINVAL;
	}
	switch (mode) {
	case 0:
		addr = 171;
		break;
	case 1:
		addr = 161;
		break;
	case 2:
		addr = 160;
		break;
	case 3:
		addr = 161;
		byte_num = 8;
		break;
	default:
		addr = 0;
		break;
	}
	ret = read_rawdata(tdata, 1, addr, 54, byte_num, (int *)data);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "read rawdata fail\n", 18);
			tdata->testresult_len += 18;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:read rawdata fail\n\n",
		       "get_rawdata_mc_sc");
	}
	return ret;
}

int short_get_adcdata_incell(int retval, int ch_num, int byte_num, int *adc_buf)
{
	struct fts_test *tdata = fts_ftest;
	u16 cmd = 0x010F;
	u8 status = 0;
	int retry;
	int ret;

	printk("[FTS_TS][TEST]%s: Enter\n", "short_get_adcdata_incell");
	ret = fts_write((u8 *)&cmd, 2);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "start short test fail\n", 22);
			tdata->testresult_len += 22;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:start short test fail\n\n",
		       "short_get_adcdata_incell");
		printk("[FTS_TS][TEST]%s: Exit(%d)\n",
		       "short_get_adcdata_incell", 445);
		return ret;
	}
	msleep(((ch_num & 0xff) + ((ch_num & 0xff) << 3)) << 1);
	for (retry = 0;; retry++) {
		u8 cmd2 = 16;

		ret = fts_read(&cmd2, 1, &status, 1);
		if (ret >= 0 && status == (u8)retval)
			break;
		printk("[FTS_TS][TEST]%s:reg%x=%x,retry:%d\n",
		       "short_get_adcdata_incell", 16, status, retry);
		msleep(100);
		if (retry == 49) {
			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "short test timeout, ADC data not OK\n", 36);
				tdata->testresult_len += 36;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:short test timeout, ADC data not OK\n\n",
			       "short_get_adcdata_incell");
			printk("[FTS_TS][TEST]%s: Exit(%d)\n",
			       "short_get_adcdata_incell", 445);
			return -EIO;
		}
	}
	ret = read_mass_data(137, byte_num, adc_buf);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "get short(adc) data fail\n", 25);
			tdata->testresult_len += 25;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get short(adc) data fail\n\n",
		       "short_get_adcdata_incell");
	}
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "short_get_adcdata_incell", 445);
	return ret;
}

int short_get_adc_data_mc(int retval, int byte_num, int *adc_buf, int mode)
{
	struct fts_test *tdata = fts_ftest;
	u8 cmd[2];
	u8 status = 0;
	int retry;
	int ret;
	int expect;
	int addr;

	printk("[FTS_TS][TEST]%s: Enter\n", "short_get_adc_data_mc");
	if (!tdata->func->mc_sc_short_v2) {
		cmd[0] = 7;
		expect = 7;
		addr = -12;
	} else {
		cmd[0] = -64;
		expect = -61;
		addr = -60;
	}
	cmd[1] = (u8)mode;
	ret = fts_write(cmd, 2);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "write short test mode fail\n", 27);
			tdata->testresult_len += 27;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:write short test mode fail\n\n",
		       "short_get_adc_data_mc");
		printk("[FTS_TS][TEST]%s: Exit(%d)\n",
		       "short_get_adc_data_mc", 1118);
		return ret;
	}
	for (retry = 0;; retry++) {
		u8 cmd2 = (u8)expect;

		msleep(100);
		ret = fts_read(&cmd2, 1, &status, 1);
		if (ret >= 0 && status == (u8)retval)
			break;
		printk("[FTS_TS][TEST]%s:reg%x=%x,retry:%d\n",
		       "short_get_adc_data_mc", cmd2, status, retry);
		if (retry == 49) {
			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				memcpy(tdata->testresult +
				       tdata->testresult_len,
				       "short test timeout, ADC data not OK\n", 36);
				tdata->testresult_len += 36;
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:short test timeout, ADC data not OK\n\n",
			       "short_get_adc_data_mc");
			printk("[FTS_TS][TEST]%s: Exit(%d)\n",
			       "short_get_adc_data_mc", 1118);
			return -EIO;
		}
	}
	ret = read_mass_data(addr, byte_num, adc_buf);
	if (ret < 0) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "get short(adc) data fail\n", 25);
			tdata->testresult_len += 25;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get short(adc) data fail\n\n",
		       "short_get_adc_data_mc");
	} else {
		printk("[FTS_TS][TEST]%s:adc data:\n\n",
		       "short_get_adc_data_mc");
		print_buffer((const u32 *)adc_buf, (byte_num > 0) ? (byte_num + 1) / 2 : 0, 0);
	}
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "short_get_adc_data_mc", 1118);
	return ret;
}

int compare_array(u32 *data, u32 *low, u32 *high, int mode)
{
	struct fts_test *tdata = fts_ftest;
	int rx = (int)tdata->node.rx_num;
	int node_num = (int)tdata->node.node_num;
	int key_num = (int)tdata->node.key_num;
	int count;
	int fail = 1;
	int i;

	if (!data || !low || !high || !tdata->node_valid) {
		if (tdata->testresult) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "data/min/max/node_valid is null\n", 32);
			tdata->testresult_len += 32;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:data/min/max/node_valid is null\n\n",
		       "compare_array");
		return 0;
	}
	if (mode & 1)
		count = node_num;
	else
		count = node_num - key_num;
	if (count < 1)
		return 0;
	for (i = 0; i < count; i++) {
		int v;

		if (tdata->node_valid[i] == 0)
			continue;
		v = (int)data[i];
		if (v < (int)low[i] || v > (int)high[i]) {
			if (tdata->testresult && tdata->testresult_len < 16384)
				tdata->testresult_len += snprintf(
					tdata->testresult + tdata->testresult_len,
					16384 - tdata->testresult_len,
					"test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n",
					i / rx + 1, i % rx + 1, v,
					(int)low[i], (int)high[i]);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n\n",
			       "compare_array", i / rx + 1, i % rx + 1, v,
			       (int)low[i], (int)high[i]);
			fail = 0;
		}
	}
	return fail & 1;
}

int show_data(u8 *data, int len)
{
	struct fts_test *tdata = fts_ftest;
	int tx = (int)tdata->node.tx_num;
	int rx = (int)tdata->node.rx_num;
	int node_num = (int)tdata->node.node_num;
	int i, j;

	printk("[FTS_TS][TEST]%s: Enter\n", "show_data");
	for (i = 0; i < tx; i++) {
		if (tdata->testresult)
			tdata->testresult_len += snprintf(
				tdata->testresult + tdata->testresult_len,
				16384 - tdata->testresult_len,
				"Ch/Tx_%02d:  ", i + 1);
		for (j = 0; j < rx; j++) {
			if (tdata->testresult)
				tdata->testresult_len += snprintf(
					tdata->testresult + tdata->testresult_len,
					16384 - tdata->testresult_len, "%5d, ",
					((u32 *)data)[i * rx + j]);
		}
		if (tdata->testresult) {
			u16 nl = 10;

			memcpy(tdata->testresult + tdata->testresult_len, &nl, 1);
			tdata->testresult_len += 1;
		}
	}
	if ((len & 1) != 0) {
		int total = rx * tx;

		if (tdata->testresult)
			tdata->testresult_len += snprintf(
				tdata->testresult + tdata->testresult_len,
				16384 - tdata->testresult_len,
				"Ch/Tx_%02d:  ", tx + 1);
		if (total < node_num) {
			u32 *p = ((u32 *)data) + total;
			int left = node_num - total;

			for (i = 0; i < left; i++) {
				if (tdata->testresult)
					tdata->testresult_len += snprintf(
						tdata->testresult + tdata->testresult_len,
						16384 - tdata->testresult_len, "%5d, ",
						(int)*p++);
			}
		}
		if (tdata->testresult) {
			u16 nl = 10;

			memcpy(tdata->testresult + tdata->testresult_len, &nl, 1);
			tdata->testresult_len += 1;
		}
	}
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "show_data", 901);
	return 0;
}

void show_data_mc_sc(u8 *data, int len)
{
	struct fts_test *tdata = fts_ftest;
	int *idata = (int *)data;
	u16 nl = 10;
	int rx_num = (int)tdata->sc_node.rx_num;
	int node_num = (int)tdata->sc_node.node_num;
	int i;

	if (tdata->testresult) {
		memcpy(tdata->testresult + tdata->testresult_len, "SCap Rx: ", 9);
		tdata->testresult_len += 9;
	}
	for (i = 0; i < rx_num; i++) {
		if (tdata->testresult)
			tdata->testresult_len += snprintf(
				tdata->testresult + tdata->testresult_len, 16384,
				"%5d, ", idata[i]);
	}
	if (tdata->testresult) {
		memcpy(tdata->testresult + tdata->testresult_len, &nl, 2);
		tdata->testresult_len += 1;
	}
	if (tdata->testresult) {
		memcpy(tdata->testresult + tdata->testresult_len, "SCap Tx: ", 9);
		tdata->testresult_len += 9;
	}
	for (i = rx_num; i < node_num; i++) {
		if (tdata->testresult)
			tdata->testresult_len += snprintf(
				tdata->testresult + tdata->testresult_len, 16384,
				"%5d, ", idata[i]);
	}
	if (tdata->testresult) {
		memcpy(tdata->testresult + tdata->testresult_len, &nl, 2);
		tdata->testresult_len += 1;
	}
}

int compare_mc_sc(int tx_check, int rx_check, int *data, int *min, int *max)
{
	struct fts_test *tdata = fts_ftest;
	int rx_num = (int)tdata->sc_node.rx_num;
	int node_num = (int)tdata->sc_node.node_num;
	int fail = 1;
	int i;

	if (rx_check & 1) {
		for (i = 0; i < rx_num; i++) {
			int v;

			if (tdata->node_valid_sc[i] == 0)
				continue;
			v = data[i];
			if (v < min[i] || v > max[i]) {
				if (tdata->testresult &&
				    tdata->testresult_len < 16384)
					tdata->testresult_len += snprintf(
						tdata->testresult + tdata->testresult_len,
						16384 - tdata->testresult_len,
						"test fail,rx%d=%5d,range=(%5d,%5d)\n",
						i + 1, v, min[i], max[i]);
				printk(KERN_ERR "[FTS_TS/E][TEST]%s:test fail,rx%d=%5d,range=(%5d,%5d)\n\n",
				       "compare_mc_sc", i + 1, v, min[i], max[i]);
				fail = 0;
			}
		}
	}
	if (tx_check & 1) {
		for (i = rx_num; i < node_num; i++) {
			int v;

			if (tdata->node_valid_sc[i] == 0)
				continue;
			v = data[i];
			if (v < min[i] || v > max[i]) {
				if (tdata->testresult &&
				    tdata->testresult_len < 16384)
					tdata->testresult_len += snprintf(
						tdata->testresult + tdata->testresult_len,
						16384 - tdata->testresult_len,
						"test fail,tx%d=%5d,range=(%5d,%5d)\n",
						i + 1 - rx_num, v, min[i], max[i]);
				fail = 0;
			}
		}
	}
	return fail & 1;
}

int compare_data(u16 *data, int low, int high, int thr_low, int thr_high, int mode)
{
	struct fts_test *tdata = fts_ftest;
	int rx = (int)tdata->node.rx_num;
	int node_num = (int)tdata->node.node_num;
	int key_num = (int)tdata->node.key_num;
	int count = node_num - key_num;
	int fail = 0;
	int i;

	if (!data || !tdata->node_valid) {
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "data/node_valid is null\n", 24);
			tdata->testresult_len += 24;
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:data/node_valid is null\n\n",
		       "compare_data");
		return 0;
	}
	if (count < 1)
		return 0;
	for (i = 0; i < count; i++) {
		int v;

		if (tdata->node_valid[i] == 0)
			continue;
		v = ((int *)data)[i];
		if (v < low || v > high) {
			if (tdata->testresult && tdata->testresult_len < 16384)
				tdata->testresult_len += snprintf(
					tdata->testresult + tdata->testresult_len,
					16384 - tdata->testresult_len,
					"test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n",
					i / rx + 1, i % rx + 1, v, low, high);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n\n",
			       "compare_data", i / rx + 1, i % rx + 1, v, low, high);
			fail = 0;
		} else {
			fail = 1;
		}
		if (i == count - 1)
			break;
	}
	if ((mode & 1) != 0) {
		int vk_fail = fail;

		if (count < node_num) {
			for (i = count; i < node_num; i++) {
				int v;

				if (tdata->node_valid[i] == 0)
					continue;
				v = ((int *)data)[i];
				if (v < thr_low || v > thr_high) {
					if (tdata->testresult &&
					    tdata->testresult_len < 16384)
						tdata->testresult_len += snprintf(
							tdata->testresult + tdata->testresult_len,
							16384 - tdata->testresult_len,
							"test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n",
							i / rx + 1, i % rx + 1, v,
							thr_low, thr_high);
					printk(KERN_ERR "[FTS_TS/E][TEST]%s:test fail,node(%4d,%4d)=%5d,range=(%5d,%5d)\n\n",
					       "compare_data", i / rx + 1,
					       i % rx + 1, v, thr_low, thr_high);
					vk_fail = 0;
				} else {
					vk_fail = 1;
				}
			}
		}
		fail = vk_fail;
	}
	return fail & 1;
}

int fts_test_save_data(char *name, int len, u8 *data, int a, int b, int c, int d)
{
	struct fts_test *ft = fts_ftest;
	struct test_item_info *info;
	int idx = ft->testdata.item_count;
	int size;

	if (!name || !data)
		return printk(KERN_ERR "[FTS_TS/E][TEST]%s:name/data is null\n", __func__);
	info = &ft->testdata.info[idx];
	strlcpy(info->name, name, 31);
	info->code = len;
	info->result = d & 1;
	info->mc_sc = b & 1;
	info->key_support = c & 1;
	if (a > 0)
		size = a;
	else if (b & 1)
		size = (int)ft->sc_node.node_num * 2;
	else if (!(c & 1))
		size = (int)(ft->node.tx_num * ft->node.rx_num);
	else if ((int)ft->node.key_num >= 1)
		size = (int)((ft->node.tx_num + 1) * ft->node.rx_num);
	else
		size = (int)(ft->node.tx_num * ft->node.rx_num);
	printk("[FTS_TS][TEST]%s:name:%s,len:%d\n", __func__, name, size);
	info->data = fts_malloc(size << 2);
	if (!info->data) {
		info->datalen = 0;
		return printk(KERN_ERR
			      "[FTS_TS/E][TEST]%s:malloc memory for item(%d) data fail\n",
			      __func__, idx);
	}
	memcpy(info->data, data, size << 2);
	info->datalen = size;
	ft->testdata.item_count++;
	return (int)(long)info->data;
}

static int noinline fts_test_save_test_data(const char *filename, u8 *data, int len)
{
	char path[128];
	struct file *fp;
	loff_t pos = 0;
	mm_segment_t old_fs;

	TENTER();
	memset(path, 0, sizeof(path));
	snprintf(path, sizeof(path), "%s%s", "/mnt/sdcard/", filename);
	printk(KERN_INFO "[FTS_TS/I]%s:save test data to %s\n", __func__,
	       path);
	fp = filp_open(path, O_RDWR | O_CREAT | O_TRUNC, 0);
	if (IS_ERR(fp))
		return TERROR("error occured while opening file %s.", path);
	old_fs = get_fs();
	set_fs(USER_DS);
	vfs_write(fp, data, len, &pos);
	filp_close(fp, NULL);
	set_fs(old_fs);
	return printk("[FTS_TS][TEST]%s: Exit(%d)\n", __func__, 1204);
}

static __attribute__((always_inline)) inline void fts_test_append(char *s, int len)
{
	if (fts_ftest->testresult && fts_ftest->testresult_len < 409600) {
		fts_ftest->testresult_len +=
		    snprintf(fts_ftest->testresult + fts_ftest->testresult_len,
			     409600 - fts_ftest->testresult_len, "%s", s);
	}
}

static __attribute__((always_inline)) inline int get_channel_num(struct fts_test *tdata)
{
	u8 val = 0;
	int ret;

	if (tdata->func->hwtype == 1) {
		ret = fts_test_read_reg(128, &tdata->va_touch_thr);
		ret = fts_test_read_reg(130, &tdata->vk_touch_thr);
	}
	ret = enter_factory_mode();
	if (ret < 0) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:enter factory mode fail\n\n",
		       "fts_test_init_basicinfo");
		if (tdata->testresult && tdata->testresult_len < 409600) {
			memcpy(tdata->testresult + tdata->testresult_len,
			       "enter factory mode fail\n", 24);
			tdata->testresult_len += 24;
		}
		return -EIO;
	}
	if (tdata->func->hwtype == 2) {
		ret = fts_test_read_reg(83, &val);
		tdata->v3_pattern = (val == 1);
		ret = fts_test_read_reg(84, &tdata->mapping);
	}
	if (tdata->func->hwtype == 3) {
		u8 tx = 0, rx = 0;
		ret = get_tx_rx_num(10, &tx, 144);
		if (ret < 0) {
			TERROR("get tx_num fail");
			return -EIO;
		}
		ret = get_tx_rx_num(11, &rx, 6);
		if (ret < 0) {
			TERROR("get rx_num fail");
			return -EIO;
		}
		tdata->node.tx_num = tx;
		tdata->node.rx_num = rx;
		tdata->node.node_num = tx * rx;
		ret = get_tx_rx_num(85, &tx, 60);
		if (ret < 0) {
			TERROR("get no-mappint tx_num fail");
			return -EIO;
		}
		ret = get_tx_rx_num(86, &rx, 60);
		if (ret < 0) {
			TERROR("get no-mapping rx_num fail");
			return -EIO;
		}
		tdata->sc_node.tx_num = tx;
		tdata->sc_node.rx_num = rx;
		tdata->sc_node.node_num = tx + rx;
	}
	TINFO("node_num:%d, tx:%d, rx:%d, key:%d",
	      tdata->node.node_num, tdata->node.tx_num,
	      tdata->node.rx_num, tdata->node.key_num);
	return 0;
}

static __attribute__((always_inline)) inline int fts_test_main_init(struct fts_test *tdata)
{
	int ret = 0;
	u8 fwver = 0;

	TENTER();
	if (tdata)
		memset(&tdata->testdata, 0, sizeof(tdata->testdata));
	if (!tdata || !tdata->func) {
		TERROR("tdata/func is NULL\\n");
		fts_test_append("tdata/func is NULL\\n", 0);
		TEXIT();
		return -EIO;
	}
	ret = fts_test_read_reg(166, &fwver);
	tdata->fw_ver = fwver;
	ret = get_channel_num(tdata);

	if (ret < 0) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:test init basicinfo fail\n",
		       "fts_test_main_init");
		return ret;
	}	if (ret >= 0 && tdata->func->hwtype != 3) {
		u8 tx = 0, rx = 0;

		ret = get_tx_rx_num(2, &tx, 60);
		if (ret < 0) {
			TERROR("get tx_num fail");
			TEXIT();
			return ret;
		}
		ret = get_tx_rx_num(3, &rx, 100);
		if (ret < 0) {
			TERROR("get rx_num fail");
			TEXIT();
			return ret;
		}
		tdata->node.tx_num = tx;
		tdata->node.rx_num = rx;
		tdata->node.node_num = tx * rx;
	}
	if (ret >= 0 && (tdata->func->hwtype == 1 ||
			 tdata->func->hwtype == 2)) {
		int key_total = tdata->func->key_num_total;

		if (key_total == 0) {
			tdata->node.key_num = tdata->func->key_num_total;
		} else {
			int knum = 0;
			u8 v30 = 0, v31 = 0;

			ret = fts_test_read_reg(30, &v30);
			knum = (v30 & 1) + ((v30 >> 1) & 1) + ((v30 >> 2) & 1);
			while (ret >= 0 && knum <= 409600) {
				v31 = 0;
				ret = fts_test_read_reg(31, &v31);
				if (ret < 0)
					break;
				knum += (v31 & 1) + ((v31 >> 1) & 1) +
					((v31 >> 2) & 1);
			}
			if (knum > 409600) {
				printk(KERN_ERR
				       "[FTS_TS/E][TEST]%s:get key num, fw:%d > max:%d\\n",
				       "get_key_num", knum, 409600);
				ret = -EIO;
			} else
				tdata->node.key_num = (u32)knum;
		}
	}
	if (ret >= 0 && tdata->func->hwtype == 2 && tdata->v3_pattern) {
		u8 tx = 0, rx = 0;

		ret = get_tx_rx_num(85, &tx, 60);
		if (ret < 0) {
			TERROR("get no-mappint tx_num fail");
			TEXIT();
			return ret;
		}
		ret = get_tx_rx_num(86, &rx, 60);
		if (ret < 0) {
			TERROR("get no-mapping rx_num fail");
			TEXIT();
			return ret;
		}
		tdata->sc_node.tx_num = tx;
		tdata->sc_node.rx_num = rx;
		tdata->sc_node.node_num = tx + rx;
	}
	TEXIT();
	return ret;
}

static __attribute__((always_inline)) inline int fts_test_init_basicinfo(struct fts_test *tdata)
{
	if (!tdata->testresult) {
		tdata->testresult = vmalloc(409600);
		if (!tdata->testresult) {
			TERROR("tdata->testresult malloc fail\\n\\n");
			return -ENOMEM;
		}
		tdata->testresult_len = 0;
	}
	tdata->testresult_len += snprintf(
	    tdata->testresult + tdata->testresult_len,
	    409600 - tdata->testresult_len, "FW version:0x%02x\\n",
	    tdata->fw_ver);
	tdata->testresult_len += snprintf(
	    tdata->testresult + tdata->testresult_len,
	    409600 - tdata->testresult_len, "tx_num:%d, rx_num:%d, key_num:%d\\n",
	    tdata->node.tx_num, tdata->node.rx_num, tdata->node.key_num);
	tdata->buffer_length = (tdata->node.rx_num + 1) * tdata->node.tx_num * 8;
	printk(KERN_INFO "[FTS_TS/I][TEST]%s:test buffer length:%d\\n",
	       __func__, tdata->buffer_length);
	if (!tdata->buffer) {
		tdata->buffer = fts_malloc(tdata->buffer_length);
		if (!tdata->buffer) {
			TERROR("test buffer(%d) malloc fail\\n", tdata->buffer_length);
			return -ENOMEM;
		}
		memset(tdata->buffer, 0, tdata->buffer_length);
	}
	printk("[FTS_TS][TEST]%s:ini_file_name:%s\\n", __func__,
	       "mp_hx_ft8756.ini");
	return 0;
}

static __attribute__((always_inline)) inline int fts_test_save_data_csv(void)
{
	/* Stock inline body decoded from entry disasm (0xf158+0x700..0xe70):
	 * TINFO "save data in csv format"; csv=vmalloc(409600) ECC header;
	 * line2=fts_malloc(1024); TINFO "test item count:%d";
	 * scap header via get_item_count_scap_csv logic (water/high channel reads);
	 * "TestItem Num, %d, " + per-item rows; "\n"x8 separator (stock literal
	 * "\n\n\n\n\n\n\n\n\n" appended via snprintf "%s"); csv-length TINFO;
	 * save "testdata.csv"; frees. Error strings carry "\n\n" (TERROR adds one
	 * more \n via macro, matching stock "\n\n" in .rodata + macro \n = trace). */
	struct fts_test *tdata = fts_ftest;
	char *csv_buffer;
	char *line2_buffer;
	int i;
	int csv_len = 0;
	int line2_len = 0;

	printk(KERN_ERR "[FTS_TS/I][TEST]%s:save data in csv format\n",
	       "fts_test_save_data_csv");
	csv_buffer = vmalloc(409600);
	if (!csv_buffer) {
		TERROR("csv_buffer malloc fail\n");
		return -ENOMEM;
	}
	line2_buffer = vmalloc(1024);
	if (!line2_buffer) {
		TERROR("line2_buffer malloc fail\n");
		vfree(csv_buffer);
		return -ENOMEM;
	}
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:test item count:%d\n",
	       "fts_test_save_data_csv", tdata->testdata.item_count);
	csv_len += snprintf(csv_buffer + csv_len, 409600 - csv_len,
			   "ECC, 85, 170, IC Name, %s, IC Code, %x\n",
			   tdata->ini.ic_name, tdata->ini.ic_code);
	(void)line2_len;
	csv_len += snprintf(csv_buffer + csv_len, 409600 - csv_len,
			   "TestItem Num, %d, ", tdata->testdata.item_count);
	for (i = 0; i < tdata->testdata.item_count; i++) {
		struct test_item_info *info = &tdata->testdata.info[i];
		int j;
		int item_len;

		if (!info->data) {
			TERROR("test item data is null");
			continue;
		}
		csv_len += snprintf(csv_buffer + csv_len,
				    409600 - csv_len, "%s", info->name);
		item_len = (info->datalen > 0) ? (int)info->datalen : 0;
		line2_len = 0;
		for (j = 0; j < item_len; j++)
			line2_len += snprintf(line2_buffer + line2_len,
					      1024 - line2_len, "%d, ",
					      ((int *)info->data)[j]);
		csv_len += snprintf(csv_buffer + csv_len,
				    409600 - csv_len, "%s", line2_buffer);
	}
	csv_len += snprintf(csv_buffer + csv_len, 409600 - csv_len, "%s",
			    "\n\n\n\n\n\n\n\n\n");
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:csv length:%d\n",
	       "fts_test_save_data_csv", csv_len);
	fts_test_save_test_data("testdata.csv", (u8 *)csv_buffer, csv_len);
	vfree(line2_buffer);
	vfree(csv_buffer);
	return 0;
}

static __attribute__((always_inline)) inline int fts_test_save_result_txt(void)
{
	if (!fts_ftest || !fts_ftest->testresult) {
		TERROR("test result is null\n");
		return -EINVAL;
	}
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:test result length in txt:%d\n",
	       __func__, fts_ftest->testresult_len);
	return fts_test_save_test_data("testresult.txt", fts_ftest->testresult,
				       fts_ftest->testresult_len);
}

static __attribute__((always_inline)) inline int fts_test_malloc_free_data_txt(void)
{
	fts_ftest->testresult = vmalloc(409600);
	if (!fts_ftest->testresult) {
		TERROR("tdata->testresult malloc fail\n");
		return -ENOMEM;
	}
	fts_ftest->buffer = fts_malloc(4096);
	if (!fts_ftest->buffer) {
		TERROR("test buffer(%d) malloc fail", 4096);
		return -ENOMEM;
	}
	return 0;
}

static __attribute__((always_inline)) inline int fts_test_start(void)
{
	if (!fts_ftest->func || !fts_ftest->func->start_test) {
		TERROR("test func/start_test func is null");
		return -ENODATA;
	}
	return fts_ftest->func->start_test(fts_data);
}


#define THR_SLOT(td, off) (*(void **)((char *)(td) + (off)))

static int fts_test_malloc_free_thr(struct fts_test *tdata, int flag)
{
	int ret = 0;
	int buflen;
	int off;
	void *p;

	if (!tdata || !tdata->func) {
		TERROR("tdata/func is NULL\n");
		fts_test_append("tdata/func is NULL\n", 0);
		return -EINVAL;
	}
	buflen = (int)tdata->node.node_num * 4;
	if (flag & 1) {
		if (!tdata->node_valid) {
			tdata->node_valid = fts_malloc(buflen);
			if (!tdata->node_valid)
				goto thr_fail;
		}
		if (!tdata->node_valid_sc) {
			tdata->node_valid_sc =
			    fts_malloc((int)tdata->sc_node.node_num * 4);
			if (!tdata->node_valid_sc)
				goto thr_fail;
		}
	} else {
		if (tdata->node_valid) {
			kfree(tdata->node_valid);
			tdata->node_valid = NULL;
		}
		if (tdata->node_valid_sc) {
			kfree(tdata->node_valid_sc);
			tdata->node_valid_sc = NULL;
		}
	}
	switch (tdata->func->hwtype) {
	case 1:
		if (flag & 1) {
			printk(KERN_ERR "[FTS_TS/I][TEST]%s:buflen:%d\n",
			       "fts_test_malloc_free_incell", buflen);
			p = THR_SLOT(tdata, 224);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 224) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 232);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 232) = p;
				if (!p)
					goto thr_fail;
			}
			if (tdata->func->rawdata2_support) {
				p = THR_SLOT(tdata, 240);
				if (!p) {
					p = fts_malloc(buflen);
					THR_SLOT(tdata, 240) = p;
					if (!p)
						goto thr_fail;
				}
				p = THR_SLOT(tdata, 248);
				if (!p) {
					p = fts_malloc(buflen);
					THR_SLOT(tdata, 248) = p;
					if (!p)
						goto thr_fail;
				}
			}
			p = THR_SLOT(tdata, 256);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 256) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 264);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 264) = p;
				if (!p)
					goto thr_fail;
			}
		} else {
			p = THR_SLOT(tdata, 224);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 224) = NULL;
			}
			p = THR_SLOT(tdata, 232);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 232) = NULL;
			}
			if (tdata->func->rawdata2_support) {
				p = THR_SLOT(tdata, 240);
				if (p) {
					kfree(p);
					THR_SLOT(tdata, 240) = NULL;
				}
				p = THR_SLOT(tdata, 248);
				if (p) {
					kfree(p);
					THR_SLOT(tdata, 248) = NULL;
				}
			}
			p = THR_SLOT(tdata, 256);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 256) = NULL;
			}
			p = THR_SLOT(tdata, 264);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 264) = NULL;
			}
		}
		break;
	case 2:
		if (flag & 1) {
			int scbuflen = (int)tdata->sc_node.node_num * 4;

			p = THR_SLOT(tdata, 272);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 272) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 280);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 280) = p;
				if (!p)
					goto thr_fail;
			}
			if (tdata->func->rawdata2_support) {
				p = THR_SLOT(tdata, 288);
				if (!p) {
					p = fts_malloc(buflen);
					THR_SLOT(tdata, 288) = p;
					if (!p)
						goto thr_fail;
				}
				p = THR_SLOT(tdata, 296);
				if (!p) {
					p = fts_malloc(buflen);
					THR_SLOT(tdata, 296) = p;
					if (!p)
						goto thr_fail;
				}
			}
			p = THR_SLOT(tdata, 304);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 304) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 312);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 312) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 320);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 320) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 328);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 328) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 336);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 336) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 344);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 344) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 352);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 352) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 360);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 360) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 368);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 368) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 376);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 376) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 384);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 384) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 392);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 392) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 400);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 400) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 408);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 408) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 416);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 416) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 424);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 424) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 432);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 432) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 440);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 440) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 448);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 448) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 456);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 456) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 464);
			if (!p) {
				p = fts_malloc(scbuflen);
				THR_SLOT(tdata, 464) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 472);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 472) = p;
				if (!p)
					goto thr_fail;
			}
		} else {
			p = THR_SLOT(tdata, 272);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 272) = NULL;
			}
			p = THR_SLOT(tdata, 280);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 280) = NULL;
			}
			if (tdata->func->rawdata2_support) {
				p = THR_SLOT(tdata, 288);
				if (p) {
					kfree(p);
					THR_SLOT(tdata, 288) = NULL;
				}
				p = THR_SLOT(tdata, 296);
				if (p) {
					kfree(p);
					THR_SLOT(tdata, 296) = NULL;
				}
			}
			p = THR_SLOT(tdata, 304);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 304) = NULL;
			}
			p = THR_SLOT(tdata, 312);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 312) = NULL;
			}
			p = THR_SLOT(tdata, 320);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 320) = NULL;
			}
			p = THR_SLOT(tdata, 328);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 328) = NULL;
			}
			p = THR_SLOT(tdata, 336);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 336) = NULL;
			}
			p = THR_SLOT(tdata, 344);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 344) = NULL;
			}
			p = THR_SLOT(tdata, 352);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 352) = NULL;
			}
			p = THR_SLOT(tdata, 360);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 360) = NULL;
			}
			p = THR_SLOT(tdata, 368);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 368) = NULL;
			}
			p = THR_SLOT(tdata, 376);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 376) = NULL;
			}
			p = THR_SLOT(tdata, 384);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 384) = NULL;
			}
			p = THR_SLOT(tdata, 392);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 392) = NULL;
			}
			p = THR_SLOT(tdata, 400);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 400) = NULL;
			}
			p = THR_SLOT(tdata, 408);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 408) = NULL;
			}
			p = THR_SLOT(tdata, 416);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 416) = NULL;
			}
			p = THR_SLOT(tdata, 424);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 424) = NULL;
			}
			p = THR_SLOT(tdata, 432);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 432) = NULL;
			}
			p = THR_SLOT(tdata, 440);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 440) = NULL;
			}
			p = THR_SLOT(tdata, 448);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 448) = NULL;
			}
			p = THR_SLOT(tdata, 456);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 456) = NULL;
			}
			p = THR_SLOT(tdata, 464);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 464) = NULL;
			}
			p = THR_SLOT(tdata, 472);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 472) = NULL;
			}
		}
		break;
	case 3:
		if (flag & 1) {
			p = THR_SLOT(tdata, 200);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 200) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 208);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 208) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 216);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 216) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 224);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 224) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 232);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 232) = p;
				if (!p)
					goto thr_fail;
			}
			p = THR_SLOT(tdata, 240);
			if (!p) {
				p = fts_malloc(buflen);
				THR_SLOT(tdata, 240) = p;
				if (!p)
					goto thr_fail;
			}
		} else {
			p = THR_SLOT(tdata, 200);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 200) = NULL;
			}
			p = THR_SLOT(tdata, 208);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 208) = NULL;
			}
			p = THR_SLOT(tdata, 216);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 216) = NULL;
			}
			p = THR_SLOT(tdata, 224);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 224) = NULL;
			}
			p = THR_SLOT(tdata, 232);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 232) = NULL;
			}
			p = THR_SLOT(tdata, 240);
			if (p) {
				kfree(p);
				THR_SLOT(tdata, 240) = NULL;
			}
		}
		break;
	default:
		if (fts_ftest->testresult && fts_ftest->testresult_len < 409600) {
			fts_ftest->testresult_len += snprintf(
			    fts_ftest->testresult + fts_ftest->testresult_len,
			    409600 - fts_ftest->testresult_len,
			    "test ic type(%d) fail\n",
			    (int)tdata->func->hwtype);
		}
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:test ic type(%d) fail\n\n",
		       "fts_test_malloc_free_thr", (int)tdata->func->hwtype);
		return -EINVAL;
	}
	return ret;
thr_fail:
	return -ENOMEM;
}

static __attribute__((always_inline)) inline void fts_test_free_data(void)
{
	int i;

	for (i = 0; i < fts_ftest->testdata.item_count; i++) {
		if (fts_ftest->testdata.info[i].data) {
			kfree(fts_ftest->testdata.info[i].data);
			fts_ftest->testdata.info[i].data = NULL;
		}
	}
	if (fts_ftest->testresult) {
		vfree(fts_ftest->testresult);
		fts_ftest->testresult = NULL;
	}
	if (fts_ftest->buffer) {
		kfree(fts_ftest->buffer);
		fts_ftest->buffer = NULL;
	}
}

static __attribute__((always_inline)) inline int fts_test_get_testparams(const char *fwname)
{
	return fts_test_get_testparam_from_ini((char *)fwname);
}

static __attribute__((always_inline)) inline void fts_test_main_exit(void)
{
	printk("[FTS_TS][TEST]%s: Enter\n", "fts_test_main_exit");
	fts_test_save_data_csv();
	fts_test_save_result_txt();
	fts_test_free_data();
	printk("[FTS_TS][TEST]%s: Exit(%d)\n", "fts_test_main_exit", 1999);
}

int fts_test_entry(const char *fwname)
{
	int ret;
	int main_ret;

	ret = fts_test_main_init(fts_ftest);
	main_ret = ret;
	if (ret < 0)
		TERROR("fts_test_main_init fail");
	if (main_ret >= 0) {
		ret = fts_test_malloc_free_thr(fts_ftest, 1);
		if (ret < 0) {
			TERROR("test malloc for threshold fail");
		} else {
			ret = fts_test_init_basicinfo(fts_ftest);
			if (ret < 0)
				TERROR("test init basicinfo fail");
		}
		{
			int mret = fts_test_malloc_free_data_txt();

			if (mret < 0)
				TERROR("tdata->testresult malloc fail");
		}
		fts_test_malloc_free_thr(fts_ftest, 0);
		if (fts_ftest && fts_ftest->testresult && fts_ftest->func) {
			if (fts_test_get_testparams(fwname) < 0)
				TERROR("get testparam fail\n");
			ret = fts_test_start();
			if (ret == 0) {
				fts_test_append("\n\n=======Tp test pass.\n", 0);
				fts_ftest->result = 1;
			} else {
				fts_test_append("\n\n=======Tp test failure.\n", 0);
				fts_ftest->result = 0;
			}
		}
	}
	fts_test_main_exit();
	return enter_work_mode();
}
