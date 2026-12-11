/*
 * focaltech_test.h — TELARIS P2 reconstruction (DWARF-verified layouts).
 * Stock header: focaltech_test/focaltech_test.h (DWARF decl).
 * Struct sizes/offsets from stock DWARF (.ko): fts_test 0xf50,
 * fts_test_data 0x808, test_funcs 0x38, fts_test_node 0x14.
 */
#ifndef __LINUX_FOCALTECH_TEST_H__
#define __LINUX_FOCALTECH_TEST_H__

#include "focaltech_core.h"
#include <linux/firmware.h>
#include <linux/sysfs.h>

#define TEST_MAX_ITEMS	32

struct fts_test_node {
	u32 channel_num;
	u32 tx_num;
	u32 rx_num;
	u32 node_num;
	u32 key_num;
};

struct test_item_info {
	char name[32];
	u32 code;
	u8 *data;
	u32 datalen;
	u32 result;
	u32 mc_sc;
	u32 key_support;
};

struct fts_test_data {
	int item_count;
	struct test_item_info info[TEST_MAX_ITEMS];
};

struct ini_keyword {
	char name[0x32];
	char value[0x200];
};

struct ini_section {
	char name[0x34];
	int keyword_num;
	struct ini_keyword *keyword;
};

struct ini_data {
	char *data;
	int length;
	int keyword_num_total;
	int section_num;
	struct ini_section section[20];
	u8 *tmp;
	char ic_name[32];
	u32 ic_code;
	u32 pad_tail;
};

struct test_funcs {
	u64 ctype;
	u32 hwtype;
	u32 startscan_mode;
	u32 key_num_total;
	u8 rawdata2_support;
	u8 force_touch;
	u8 mc_sc_short_v2;
	u8 raw_u16;
	u8 cb_high_support;
	u8 pad[7];
	int (*param_init)(struct fts_ts_data *ts_data);
	int (*init)(struct fts_ts_data *ts_data);
	int (*start_test)(struct fts_ts_data *ts_data);
};

struct fts_test {
	struct fts_ts_data *ts_data;
	struct fts_test_node node;
	struct fts_test_node sc_node;
	u8 fw_ver;
	u8 va_touch_thr;
	u8 vk_touch_thr;
	bool key_support;
	u8 v3_pattern;
	u8 mapping;
	u8 normalize;
	u8 pad7;
	int test_num;
	u8 *buffer;
	u32 buffer_length;
	int *node_valid;
	int *node_valid_sc;
	int basic_thr_count;
	int code1;
	int code2;
	int offset;
	union {
		struct {
			union {
				struct {
					u8 pad_basic[48];
					int rawdata_min;
					int rawdata_max;
					u8 pad_basic_rest[160 - 56];
				} basic;
				u8 thr_pad[160];
			} thr;
			u8 incell_rest[8];
		} incell;
		struct {
			u8 mc_sc_pad[376];
		} mc_sc;
		struct {
			u8 sc_pad[376];
		} sc;
	} ic;
	struct test_funcs *func;
	struct fts_test_data testdata;
	char *testresult;
	int testresult_len;
	int result;
	struct ini_data ini;
};

extern struct fts_test *fts_ftest;
extern struct test_funcs *test_func_list[1];
extern struct test_funcs test_func_ft8756;

int fts_abs(int x);
void sys_delay(int ms);
void *fts_malloc(size_t size);
void fts_free_proc(void *p);
int print_buffer(const u32 *data, int datalen, int per_line);
int fts_test_read_reg(u8 addr, u8 *value);
int fts_test_write_reg(u8 addr, u8 value);
int get_fw_wp(int fw, int wp);
int fts_test_read(u8 addr, u8 *data, int len);
int fts_test_write(u8 addr, u8 *data, int len);
int enter_work_mode(void);
int enter_factory_mode(void);
int read_mass_data(u8 addr, int byte_num, int *buf);
int read_mass_data_u16(u8 addr, int byte_num, int *buf);
int start_scan(int mode);
int chip_clb(void);
int compare_array(u32 *data, u32 *low, u32 *high, int mode);
int get_rawdata(u8 *data);
int compare_data(u16 *data, int low, int high, int thr_low, int thr_high, int mode);
int get_cb_incell(int saddr, int byte_num, int *cb_buf);
int get_cb_sc(int len, int *data, int addr);
int get_cb_mc_sc(int addr, int len, u8 *data, int mode);
int get_rawdata_mc(int fre, int fir, int *rawdata);
int get_rawdata_mc_sc(int mode, u8 *data);
int show_data(u8 *data, int len);
int mapping_switch(u8 mapping);
int wait_state_update(int state);
int short_get_adcdata_incell(int retval, int ch_num, int byte_num, int *adc_buf);
int short_get_adc_data_mc(int retval, int byte_num, int *adc_buf, int mode);
int compare_mc_sc(int tx_check, int rx_check, int *data, int *min, int *max);
void show_data_mc_sc(u8 *data, int len);
int get_tx_rx_num(int addr, u8 *data, int max);
int fts_test_init(struct fts_ts_data *ts_data);
int fts_test_exit(struct fts_ts_data *ts_data);
int fts_test_get_testparam_from_ini(char *config_name);
int get_keyword_value(const char *section, const char *keyword, int *out);
int ini_get_string_value(const char *section_name, const char *key_name, char *rval);

#endif
