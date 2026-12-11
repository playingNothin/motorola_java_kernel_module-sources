/*
 * focaltech_test_ini.c — FocalTech touchscreen INI test helpers (Moto G20 / p352).
 * Helpers inlined in stock; ini_data 0x548 embedded in fts_test.
 */
#include "focaltech_test.h"
#include <linux/firmware.h>
#include <linux/vmalloc.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

#define TENTER() printk("[FTS_TS][TEST]%s: Enter\n", __func__)
#define TEXIT() printk("[FTS_TS][TEST]%s: Exit(%d)\n", __func__, __LINE__)
#define TINFO(fmt, args...) printk(KERN_INFO "[FTS_TS/I][TEST]%s:"fmt"\n", __func__, ##args)
#define TERROR(fmt, args...) printk(KERN_ERR "[FTS_TS/E][TEST]%s:"fmt"\n", __func__, ##args)

static int ini_atoi(const char *str)
{
	int neg = 0, val = 0;

	if (!str)
		return 0;
	while (*str == ' ' || *str == '\t')
		str++;
	if (*str == '-') {
		neg = 1;
		str++;
	} else if (*str == '+') {
		str++;
	}
	while (*str >= '0' && *str <= '9') {
		val = val * 10 + (*str - '0');
		str++;
	}
	return neg ? -val : val;
}

static const char *ini_find_char(const char *str, char ch)
{
	if (!str)
		return NULL;
	while (*str) {
		if (*str == ch)
			return str;
		str++;
	}
	return ch == '\0' ? str : NULL;
}

static int ini_strcase_eq(const char *a, const char *b)
{
	size_t nb = strlen(b), na = strlen(a);
	size_t i;

	if (na != nb)
		return 0;
	for (i = 0; i < na; i++) {
		unsigned char ca = (unsigned char)a[i] | 0x20;
		unsigned char cb = (unsigned char)b[i] | 0x20;

		if (ca != cb)
			return 0;
	}
	return 1;
}

int ini_get_string_value(const char *section, const char *keyword,
			 char *value)
{
	struct ini_data *ini = &fts_ftest->ini;
	int log_level;
	int i, j;

	if (!section || !keyword || !value) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:section_name/key_name/rval is null\n",
		       "ini_get_string_value");
		return -EINVAL;
	}
	log_level = fts_ftest->ts_data->log_level;
	if (log_level >= 10) {
		printk("[FTS_TS][TEST]%s:section name:%s, key name:%s\n",
		       "ini_get_key", section, keyword);
		printk("[FTS_TS][TEST]%s:section num:%d\n",
		       "ini_get_key", ini->section_num);
	}
	if (ini->section_num < 1)
		return -ENODATA;
	for (i = 0; i < ini->section_num; i++) {
		struct ini_section *sec = &ini->section[i];

		if (!ini_strcase_eq(sec->name, section))
			continue;
		if (log_level >= 10)
			printk("[FTS_TS][TEST]%s:section name:%s keyword num:%d\n",
			       "ini_get_key", section, sec->keyword_num);
		for (j = 0; j < sec->keyword_num; j++) {
			struct ini_keyword *kw = &sec->keyword[j];
			size_t vlen;

			if (!ini_strcase_eq(kw->name, keyword))
				continue;
			vlen = strlen(kw->value);
			memcpy(value, kw->value, vlen);
			if (log_level >= 3)
				printk("[FTS_TS][TEST]%s:section:%s,%s=%s\n",
				       "ini_get_key", section, keyword, value);
			return (int)vlen;
		}
	}
	return -ENODATA;
}

__attribute__((always_inline)) inline int get_keyword_value(const char *section, const char *keyword, int *out)
{
	char buf[512];
	char *p;
	int ret, neg = 0;
	long long val = 0;

	memset(buf, 0, sizeof(buf));
	ret = ini_get_string_value(section, keyword, buf);
	if (ret < 1)
		return ret;
	p = buf;
	while (*p == ' ' || (*p >= 9 && *p <= 13))
		p++;
	if (*p == '+') {
		p++;
	} else if (*p == '-') {
		neg = 1;
		p++;
	}
	if (*p < '0' || *p > '9') {
		*out = 0;
		return ret;
	}
	while (*p >= '0' && *p <= '9') {
		val = val * 10 + (*p - '0');
		p++;
	}
	*out = neg ? (int)-val : (int)val;
	return ret;
}

#define W(off) (*(int *)((char *)tdata + (off)))
#define WP(off) (*(int **)((char *)tdata + (off)))

static int ini_thr_sc(struct fts_test *tdata);
static int ini_thr_print_sc(struct fts_test *tdata);
static int ini_thr_incell(struct fts_test *tdata);
static int ini_thr_print_incell(struct fts_test *tdata);
static int ini_thr_mc_sc(struct fts_test *tdata);
static int ini_thr_print_mc_sc(struct fts_test *tdata);

/* ---- TELARIS F2.19: Phase D transcription (assembly-faithful) ---- */
static __attribute__((always_inline)) inline int thr_atoi(const char *str)
{
	int neg = 0;
	long long val = 0;
	const unsigned char *p = (const unsigned char *)str;

	while (*p == ' ' || (*p >= 9 && *p <= 13))
		p++;
	if (*p == '+') {
		p++;
	} else if (*p == '-') {
		neg = 1;
		p++;
	}
	if (*p < '0' || *p > '9')
		return 0;
	while (*p >= '0' && *p <= '9') {
		val = val * 10 + (*p - '0');
		p++;
	}
	return neg ? (int)-val : (int)val;
}

static __attribute__((always_inline)) inline void thr_append(const char *msg, int len)
{
	struct fts_test *t = fts_ftest;

	if (t->testresult && t->testresult_len < 409600) {
		memcpy(t->testresult + t->testresult_len, msg, len);
		t->testresult_len += len;
	}
}

/* REF: get_basic_threshold(name_array, length, val) @0x4238 (676B).
 * name_array holds `length` preformatted 50B keyword slots.
 */
static int noinline get_basic_threshold(const char *name, int length, int *val)
{
	char buf[512];
	int log_level;
	int i;

	log_level = fts_ftest->ts_data->log_level;
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:basic_thr string length(%d), count(%d)\n\n",
	       "get_basic_threshold", length, fts_ftest->basic_thr_count);
	asm volatile("" ::: "memory");
	if (fts_ftest->basic_thr_count < length) {
		thr_append("basic_thr string length > count\n", 32);
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:basic_thr string length > count\n\n",
		       "get_basic_threshold");
		return -22;
	}
	if (length < 1)
		return 0;
	for (i = 0; i < length; i++) {
		const char *key = name + i * 50;
		int ret;

		memset(buf, 0, sizeof(buf));
		ret = ini_get_string_value("Basic_Threshold", key, buf);
		if (ret >= 1)
			val[i] = thr_atoi(buf);
		if (log_level >= 3) {
			if (ret < 0)
				printk("[FTS_TS][TEST]%s:basic thr:%s not found\n",
				       "get_basic_threshold", key);
			else
				printk("[FTS_TS][TEST]%s:basic thr:%s=%d\n",
				       "get_basic_threshold", key, val[i]);
		}
	}
	return 0;
}

/* REF: get_detail_threshold(key_name, is_prex, thr, node_num) @0x44dc (748B). */
static int noinline get_detail_threshold(const char *key_name, int is_prex,
					  int *thr, int node_num)
{
	char buf[512];
	char kname[50];
	int depth = 1;
	int limit = 0;
	int last_ret = 0;
	int out_ret = 0;
	int token_cnt = 0;

	memset(buf, 0, sizeof(buf));
	if (!key_name || !thr)
		return printk(KERN_ERR "[FTS_TS/E][TEST]%s:key_name/thr is null\n",
			      "get_detail_threshold");
	if (is_prex & 1) {
		int nn = (int)fts_ftest->node.tx_num + 1;

		if (nn < 1)
			return -ENODATA;
		depth = (int)fts_ftest->node.rx_num;
		limit = nn;
	} else {
		depth = 0;
		limit = 1;
	}
	{
		int i;

		for (i = 0; i != limit; i++) {
			int ret;
			char token[64];
			int tok_len = 0;
			int vlen;
			int j;

			if (is_prex & 1)
				snprintf(kname, 50, "%s%d", key_name, i + 1);
			else
				snprintf(kname, 50, "%s", key_name);
			ret = ini_get_string_value("SpecialSet", kname, buf);
			last_ret = ret;
			out_ret = ret;
			if (ret < 1)
				continue;
			vlen = ret;
			memset(token, 0, sizeof(token));
			tok_len = 0;
			for (j = 0; j < vlen; j++) {
				char ch = buf[j];

				if (ch == ' ')
					continue;
				if (ch == ',') {
					int pos = i * depth + token_cnt;

					if (pos >= node_num) {
						printk(KERN_ERR "[FTS_TS/E][TEST]%s:key:%s %d,dthr_num(%d>=%d) fail\n",
						       "get_detail_threshold", key_name, i, pos,
						       node_num);
						break;
					}
					token[tok_len] = '\0';
					thr[pos] = thr_atoi(token);
					token_cnt++;
					memset(token, 0, sizeof(token));
					tok_len = 0;
					continue;
				}
				if (tok_len < 63)
					token[tok_len++] = ch;
			}
		}
	}
	return out_ret;
}

/* REF: fts_init_buffer(buffer, value, len, key_check, key_value, key_len)
 * inlined (DWARF decl 640). Observable behavior:
 *  - !buffer -> printk buffer-is-null, return (no fill)
 *  - len < key_len -> printk total-len(len,key_len), return (no fill)
 *  - key_check && !key_value? handled at call sites via separate calls;
 *    matrix sites pass key_len=rx_num and fill first len entries with
 *    value, then (when key_check) last key_len entries region handled by
 *    caller sequence. Faithful fill: buffer[i]=value for i<len, and for
 *    the key region (i in [len-key_len, len)) caller passes key_value as
 *    the tail value via second fill in REF asm; here: if key_check,
 *    entries [len-key_len .. len) <- key_value when key_len in (0,len]
 *    and len>=key_len... DECODED sites disagree; see per-site notes in
 *    ini_init_test. Base helper implements null/len guards + uniform fill;
 *    matrix tail fills done explicitly by callers.
 */
static __attribute__((always_inline)) inline void fts_init_buffer(int *buffer, int value, int len,
			    int key_check, int key_value, int key_len)
{
	int i;

	if (!buffer) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:buffer is null\n\n",
		       "fts_init_buffer");
		return;
	}
	if (len < key_len) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:total len(0x%x) less key len(0x%x)\n\n",
		       "fts_init_buffer", len, key_len);
		return;
	}
	for (i = 0; i < len; i++)
		buffer[i] = value;
	(void)key_check;
	(void)key_value;
}

struct ic_type_entry {
	char ic_name[32];
	u32 ic_type;
};

extern struct ic_type_entry ic_types[];

static const char items_hw1[7][50] = {
		{ "SHORT_CIRCUIT_TEST" },
		{ "OPEN_TEST" },
		{ "CB_TEST" },
		{ "RAWDATA_TEST" },
		{ "LCD_NOISE_TEST" },
		{ "KEY_SHORT_TEST" },
		{ "MUX_OPEN_TEST" }
	};
static const char items_hw2[6][50] = {
		{ "RAWDATA_TEST" },
		{ "UNIFORMITY_TEST" },
		{ "SCAP_CB_TEST" },
		{ "SCAP_RAWDATA_TEST" },
		{ "WEAK_SHORT_CIRCUIT_TEST" },
		{ "PANEL_DIFFER_TEST" }
	};
static const char basic_hw1[21][50] = {
	{ "ShortCircuit_ResMin" },
	{ "ShortCircuit_VkResMin" },
	{ "OpenTest_CBMin" },
	{ "OpenTest_Check_K1" },
	{ "OpenTest_K1Threshold" },
	{ "OpenTest_Check_K2" },
	{ "OpenTest_K2Threshold" },
	{ "CBTest_Min" },
	{ "CBTest_Max" },
	{ "CBTest_VKey_Check" },
	{ "CBTest_Min_Vkey" },
	{ "CBTest_Max_Vkey" },
	{ "RawDataTest_Min" },
	{ "RawDataTest_Max" },
	{ "RawDataTest_VKey_Check" },
	{ "RawDataTest_Min_VKey" },
	{ "RawDataTest_Max_VKey" },
	{ "LCD_NoiseTest_Frame" },
	{ "LCD_NoiseTest_Coefficient" },
	{ "LCD_NoiseTest_Coefficient_key" },
	{ "OpenTest_DifferMin" }
};
static const char basic_hw2a[21][50] = {
	{ "RawDataTest_Min" },
	{ "RawDataTest_Max" },
	{ "CbTest_Min" },
	{ "CbTest_Max" },
	{ "DeltaCbTest_Base" },
	{ "DeltaCbTest_Differ_Max" },
	{ "DeltaCbTest_Include_Key_Test" },
	{ "DeltaCbTest_Key_Differ_Max" },
	{ "DeltaCbTest_Deviation_S1" },
	{ "DeltaCbTest_Deviation_S2" },
	{ "DeltaCbTest_Deviation_S3" },
	{ "DeltaCbTest_Deviation_S4" },
	{ "DeltaCbTest_Deviation_S5" },
	{ "DeltaCbTest_Deviation_S6" },
	{ "DeltaCbTest_Set_Critical" },
	{ "DeltaCbTest_Critical_S1" },
	{ "DeltaCbTest_Critical_S2" },
	{ "DeltaCbTest_Critical_S3" },
	{ "DeltaCbTest_Critical_S4" },
	{ "DeltaCbTest_Critical_S5" },
	{ "DeltaCbTest_Critical_S6" }
};
static const char basic_hw2b[40][50] = {
	{ "RawDataTest_High_Min" },
	{ "RawDataTest_High_Max" },
	{ "RawDataTest_HighFreq" },
	{ "RawDataTest_Low_Min" },
	{ "RawDataTest_Low_Max" },
	{ "RawDataTest_LowFreq" },
	{ "UniformityTest_Check_Tx" },
	{ "UniformityTest_Check_Rx" },
	{ "UniformityTest_Check_MinMax" },
	{ "UniformityTest_Tx_Hole" },
	{ "UniformityTest_Rx_Hole" },
	{ "UniformityTest_MinMax_Hole" },
	{ "SCapCbTest_OFF_Min" },
	{ "SCapCbTest_OFF_Max" },
	{ "ScapCBTest_SetWaterproof_OFF" },
	{ "SCapCbTest_ON_Min" },
	{ "SCapCbTest_ON_Max" },
	{ "ScapCBTest_SetWaterproof_ON" },
	{ "SCapRawDataTest_OFF_Min" },
	{ "SCapRawDataTest_OFF_Max" },
	{ "SCapRawDataTest_SetWaterproof_OFF" },
	{ "SCapRawDataTest_ON_Min" },
	{ "SCapRawDataTest_ON_Max" },
	{ "SCapRawDataTest_SetWaterproof_ON" },
	{ "WeakShortTest_CG" },
	{ "WeakShortTest_CC" },
	{ "PanelDifferTest_Min" },
	{ "PanelDifferTest_Max" },
	{ "SCapCbTest_High_Min" },
	{ "SCapCbTest_High_Max" },
	{ "ScapCBTest_SetHighSensitivity" },
	{ "SCapRawDataTest_High_Min" },
	{ "SCapRawDataTest_High_Max" },
	{ "SCapRawDataTest_SetHighSensitivity" },
	{ "SCapCbTest_Hov_Min" },
	{ "SCapCbTest_Hov_Max" },
	{ "ScapCBTest_SetHov" },
	{ "SCapRawDataTest_Hov_Min" },
	{ "SCapRawDataTest_Hov_Max" },
	{ "SCapRawDataTest_SetHov" }
};
static const char items_hw3[4][50] = {
		{ "RAWDATA_TEST" },
		{ "CB_TEST" },
		{ "DELTA_CB_TEST" },
		{ "WEAK_SHORT_TEST" }
	};


static int ini_thr_sc(struct fts_test *tdata)
{
	int n = (int)tdata->node.node_num;

	fts_init_buffer(WP(208), W(116), n, 0, 0, 0);
	fts_init_buffer(WP(216), W(120), n, 0, 0, 0);
	fts_init_buffer(WP(224), W(124), n, 0, 0, 0);
	if (WP(232)) {
		int i;

		for (i = 0; i < n; i++)
			(*(int **)((char *)tdata + 232))[i] = 0;
	} else {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:buffer is null\n\n",
		       "fts_init_buffer");
	}
	fts_init_buffer(WP(240), W(128), n, 0, 0, 0);
	get_detail_threshold("RawDataTest_Min", 0, WP(200), n);
	get_detail_threshold("RawDataTest_Max", 0, WP(208), n);
	get_detail_threshold("CbTest_Min", 0, WP(216), n);
	get_detail_threshold("CbTest_Max", 0, WP(224), n);
	get_detail_threshold("DeltaCxTest_Sort", 0, WP(232), n);
	get_detail_threshold("DeltaCbTest_Base", 0, WP(240), n);
	return 0;
}

static int ini_thr_print_sc(struct fts_test *tdata)
{
	if (tdata->ts_data->log_level < 3)
		return 0;
	printk("[FTS_TS][TEST]%s:rawdata_min:%d\n", "print_thr_sc", W(112));
	printk("[FTS_TS][TEST]%s:rawdata_max:%d\n", "print_thr_sc", W(116));
	printk("[FTS_TS][TEST]%s:cb_min:%d\n", "print_thr_sc", W(120));
	printk("[FTS_TS][TEST]%s:cb_max:%d\n", "print_thr_sc", W(124));
	printk("[FTS_TS][TEST]%s:dcb_differ_max:%d\n", "print_thr_sc", W(132));
	printk("[FTS_TS][TEST]%s:dcb_key_check:%d\n", "print_thr_sc", W(136));
	printk("[FTS_TS][TEST]%s:dcb_key_differ_max:%d\n", "print_thr_sc", W(140));
	printk("[FTS_TS][TEST]%s:dcb_ds1:%d\n", "print_thr_sc", W(144));
	printk("[FTS_TS][TEST]%s:dcb_ds2:%d\n", "print_thr_sc", W(148));
	printk("[FTS_TS][TEST]%s:dcb_ds3:%d\n", "print_thr_sc", W(152));
	printk("[FTS_TS][TEST]%s:dcb_ds4:%d\n", "print_thr_sc", W(156));
	printk("[FTS_TS][TEST]%s:dcb_ds5:%d\n", "print_thr_sc", W(160));
	printk("[FTS_TS][TEST]%s:dcb_ds6:%d\n", "print_thr_sc", W(164));
	printk("[FTS_TS][TEST]%s:dcb_critical_check:%d\n", "print_thr_sc", W(168));
	printk("[FTS_TS][TEST]%s:dcb_cs1:%d\n", "print_thr_sc", W(172));
	printk("[FTS_TS][TEST]%s:dcb_cs2:%d\n", "print_thr_sc", W(176));
	printk("[FTS_TS][TEST]%s:dcb_cs3:%d\n", "print_thr_sc", W(180));
	printk("[FTS_TS][TEST]%s:dcb_cs4:%d\n", "print_thr_sc", W(184));
	printk("[FTS_TS][TEST]%s:dcb_cs5:%d\n", "print_thr_sc", W(188));
	printk("[FTS_TS][TEST]%s:dcb_cs6:%d\n", "print_thr_sc", W(192));
	print_buffer((const u32 *)WP(200), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(208), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(216), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(224), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(232), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(240), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	return 0;
}

static int ini_thr_incell(struct fts_test *tdata)
{
	int n = (int)tdata->node.node_num;

	fts_init_buffer(WP(280), W(116), n, 0, 0, 0);
	if (tdata->func && ((unsigned char *)tdata->func)[20])
		fts_init_buffer(WP(248), W(212), n, 0, 0, 0);
	fts_init_buffer(WP(240), W(208), n, 0, 0, 0);
	fts_init_buffer(WP(264), W(144), n, 0, W(156), (int)tdata->node.key_num);
	fts_init_buffer(WP(256), W(140), n, 0, W(152), (int)tdata->node.key_num);
	get_detail_threshold("RawData_Max_Tx", 1, WP(232), n);
	get_detail_threshold("RawData_Min_Tx", 1, WP(224), n);
	get_detail_threshold("CB_Max_Tx", 1, WP(264), n);
	get_detail_threshold("CB_Min_Tx", 1, WP(256), n);
	return 0;
}

static int ini_thr_print_incell(struct fts_test *tdata)
{
	if (tdata->ts_data->log_level < 3)
		return 0;
	printk("[FTS_TS][TEST]%s:short_res_min:%d\n", "print_thr_incell", W(112));
	printk("[FTS_TS][TEST]%s:short_res_vk_min:%d\n", "print_thr_incell", W(116));
	printk("[FTS_TS][TEST]%s:open_cb_min:%d\n", "print_thr_incell", W(120));
	printk("[FTS_TS][TEST]%s:open_k1_check:%d\n", "print_thr_incell", W(124));
	printk("[FTS_TS][TEST]%s:open_k1_value:%d\n", "print_thr_incell", W(128));
	printk("[FTS_TS][TEST]%s:open_k2_check:%d\n", "print_thr_incell", W(132));
	printk("[FTS_TS][TEST]%s:open_k2_value:%d\n", "print_thr_incell", W(136));
	printk("[FTS_TS][TEST]%s:cb_min:%d\n", "print_thr_incell", W(140));
	printk("[FTS_TS][TEST]%s:cb_max:%d\n", "print_thr_incell", W(144));
	printk("[FTS_TS][TEST]%s:cb_vkey_check:%d\n", "print_thr_incell", W(148));
	printk("[FTS_TS][TEST]%s:cb_min_vk:%d\n", "print_thr_incell", W(152));
	printk("[FTS_TS][TEST]%s:cb_max_vk:%d\n", "print_thr_incell", W(156));
	printk("[FTS_TS][TEST]%s:rawdata_min:%d\n", "print_thr_incell", W(160));
	printk("[FTS_TS][TEST]%s:rawdata_max:%d\n", "print_thr_incell", W(164));
	printk("[FTS_TS][TEST]%s:rawdata_vkey_check:%d\n", "print_thr_incell", W(168));
	printk("[FTS_TS][TEST]%s:rawdata_min_vk:%d\n", "print_thr_incell", W(172));
	printk("[FTS_TS][TEST]%s:rawdata_max_vk:%d\n", "print_thr_incell", W(176));
	printk("[FTS_TS][TEST]%s:lcdnoise_frame:%d\n", "print_thr_incell", W(180));
	printk("[FTS_TS][TEST]%s:lcdnoise_coefficient:%d\n", "print_thr_incell", W(184));
	printk("[FTS_TS][TEST]%s:lcdnoise_coefficient_vkey:%d\n", "print_thr_incell", W(188));
	printk("[FTS_TS][TEST]%s:open_diff_min:%d\n", "print_thr_incell", W(192));
	printk("[FTS_TS][TEST]%s:open_nmos:%d\n", "print_thr_incell", W(196));
	printk("[FTS_TS][TEST]%s:keyshort_k1:%d\n", "print_thr_incell", W(200));
	printk("[FTS_TS][TEST]%s:keyshort_cb_max:%d\n", "print_thr_incell", W(204));
	printk("[FTS_TS][TEST]%s:rawdata2_min:%d\n", "print_thr_incell", W(208));
	printk("[FTS_TS][TEST]%s:rawdata2_max:%d\n", "print_thr_incell", W(212));
	printk("[FTS_TS][TEST]%s:mux_open_cb_min:%d\n", "print_thr_incell", W(216));
	printk("[FTS_TS][TEST]%s:open_delta_V:%d\n", "print_thr_incell", W(220));
	print_buffer((const u32 *)WP(224), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(232), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(256), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(264), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(240), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(248), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	return 0;
}

static int ini_thr_mc_sc(struct fts_test *tdata)
{
	int n = (int)tdata->node.node_num;
	int nsc = (int)tdata->sc_node.node_num;

	fts_init_buffer(WP(304), W(148), n, 0, 0, 0);
	if (WP(312)) {
		if (n < 0)
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:total len(0x%x) less key len(0x%x)\n\n",
			       "fts_init_buffer", n, 0);
		else
			memset(WP(312), 0, (unsigned long)n * 4);
	} else {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:buffer is null\n\n",
		       "fts_init_buffer");
	}
	fts_init_buffer(WP(320), W(152), n, 0, 0, 0);
	if (WP(328)) {
		if (n < 0)
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:total len(0x%x) less key len(0x%x)\n\n",
			       "fts_init_buffer", n, 0);
		else
			memset(WP(328), 0, (unsigned long)n * 4);
	} else {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:buffer is null\n\n",
		       "fts_init_buffer");
	}
	fts_init_buffer(WP(336), W(160), nsc, 0, 0, 0);
	fts_init_buffer(WP(344), W(164), nsc, 0, 0, 0);
	fts_init_buffer(WP(352), W(172), nsc, 0, 0, 0);
	fts_init_buffer(WP(360), W(176), nsc, 0, 0, 0);
	fts_init_buffer(WP(368), W(224), nsc, 0, 0, 0);
	fts_init_buffer(WP(376), W(228), nsc, 0, 0, 0);
	fts_init_buffer(WP(384), W(248), nsc, 0, 0, 0);
	fts_init_buffer(WP(392), W(252), nsc, 0, 0, 0);
	fts_init_buffer(WP(400), W(184), nsc, 0, 0, 0);
	fts_init_buffer(WP(408), W(188), nsc, 0, 0, 0);
	fts_init_buffer(WP(416), W(196), nsc, 0, 0, 0);
	fts_init_buffer(WP(424), W(200), nsc, 0, 0, 0);
	fts_init_buffer(WP(432), W(236), nsc, 0, 0, 0);
	fts_init_buffer(WP(440), W(240), nsc, 0, 0, 0);
	fts_init_buffer(WP(448), W(260), nsc, 0, 0, 0);
	fts_init_buffer(WP(456), W(264), nsc, 0, 0, 0);
	fts_init_buffer(WP(464), W(216), n, 0, 0, 0);
	fts_init_buffer(WP(472), W(220), n, 0, 0, 0);
	get_detail_threshold("RawData_Min_High_Tx", 1, WP(272), n);
	get_detail_threshold("RawData_Max_High_Tx", 1, WP(280), n);
	if (((unsigned char *)tdata->func)[20]) {
		get_detail_threshold("RawData_Min_Low_Tx", 1, WP(288), n);
		get_detail_threshold("RawData_Max_Low_Tx", 1, WP(296), n);
	}
	get_detail_threshold("Tx_Linearity_Max_Tx", 1, WP(304), n);
	get_detail_threshold("Rx_Linearity_Max_Tx", 1, WP(320), n);
	get_detail_threshold("ScapCB_OFF_Min_", 1, WP(336), nsc);
	get_detail_threshold("ScapCB_OFF_Max_", 1, WP(344), nsc);
	get_detail_threshold("ScapCB_ON_Min_", 1, WP(352), nsc);
	get_detail_threshold("ScapCB_ON_Max_", 1, WP(360), nsc);
	get_detail_threshold("ScapCB_High_Min_", 1, WP(368), nsc);
	get_detail_threshold("ScapCB_High_Max_", 1, WP(376), nsc);
	get_detail_threshold("ScapCB_Hov_Min_", 1, WP(384), nsc);
	get_detail_threshold("ScapCB_Hov_Max_", 1, WP(392), nsc);
	get_detail_threshold("ScapRawData_OFF_Min_", 1, WP(400), nsc);
	get_detail_threshold("ScapRawData_OFF_Max_", 1, WP(408), nsc);
	get_detail_threshold("ScapRawData_ON_Min_", 1, WP(416), nsc);
	get_detail_threshold("ScapRawData_ON_Max_", 1, WP(424), nsc);
	get_detail_threshold("ScapRawData_High_Min_", 1, WP(432), nsc);
	get_detail_threshold("ScapRawData_High_Max_", 1, WP(440), nsc);
	get_detail_threshold("ScapRawData_Hov_Min_", 1, WP(448), nsc);
	get_detail_threshold("ScapRawData_Hov_Max_", 1, WP(456), nsc);
	get_detail_threshold("Panel_Differ_Min_Tx", 1, WP(464), n);
	get_detail_threshold("Panel_Differ_Max_Tx", 1, WP(472), n);
	return 0;
}

static int ini_thr_print_mc_sc(struct fts_test *tdata)
{
	if (tdata->ts_data->log_level < 3)
		return 0;
	printk("[FTS_TS][TEST]%s:rawdata_h_min:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 112));
	printk("[FTS_TS][TEST]%s:rawdata_h_max:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 116));
	printk("[FTS_TS][TEST]%s:rawdata_set_hfreq:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 120));
	printk("[FTS_TS][TEST]%s:rawdata_l_min:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 124));
	printk("[FTS_TS][TEST]%s:rawdata_l_max:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 128));
	printk("[FTS_TS][TEST]%s:rawdata_set_lfreq:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 132));
	printk("[FTS_TS][TEST]%s:uniformity_check_tx:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 136));
	printk("[FTS_TS][TEST]%s:uniformity_check_rx:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 140));
	printk("[FTS_TS][TEST]%s:uniformity_check_min_max:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 144));
	printk("[FTS_TS][TEST]%s:uniformity_tx_hole:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 148));
	printk("[FTS_TS][TEST]%s:uniformity_rx_hole:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 152));
	printk("[FTS_TS][TEST]%s:uniformity_min_max_hole:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 156));
	printk("[FTS_TS][TEST]%s:scap_cb_off_min:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 160));
	printk("[FTS_TS][TEST]%s:scap_cb_off_max:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 164));
	printk("[FTS_TS][TEST]%s:scap_cb_wp_off_check:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 168));
	printk("[FTS_TS][TEST]%s:scap_cb_on_min:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 172));
	printk("[FTS_TS][TEST]%s:scap_cb_on_max:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 176));
	printk("[FTS_TS][TEST]%s:scap_cb_wp_on_check:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 180));
	printk("[FTS_TS][TEST]%s:scap_rawdata_off_min:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 184));
	printk("[FTS_TS][TEST]%s:scap_rawdata_off_max:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 188));
	printk("[FTS_TS][TEST]%s:scap_rawdata_wp_off_check:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 192));
	printk("[FTS_TS][TEST]%s:scap_rawdata_on_min:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 196));
	printk("[FTS_TS][TEST]%s:scap_rawdata_on_max:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 200));
	printk("[FTS_TS][TEST]%s:scap_rawdata_wp_on_check:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 204));
	printk("[FTS_TS][TEST]%s:short_cg:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 208));
	printk("[FTS_TS][TEST]%s:short_cc:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 212));
	printk("[FTS_TS][TEST]%s:panel_differ_min:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 216));
	printk("[FTS_TS][TEST]%s:panel_differ_max:%%d\n", "print_thr_mc_sc", *(int *)((char *)tdata + 220));
	print_buffer((const u32 *)WP(272), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(280), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(288), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(296), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(304), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(320), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(336), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(344), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(352), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(360), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(368), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(376), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(384), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(392), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(400), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(408), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(416), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(424), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(432), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(440), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(448), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(456), (int)tdata->sc_node.rx_num,
		     (int)tdata->sc_node.node_num);
	print_buffer((const u32 *)WP(464), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	print_buffer((const u32 *)WP(472), (int)tdata->node.rx_num,
		     (int)tdata->node.node_num);
	return 0;
}

static int noinline ini_init_test(struct ini_data *ini)
{
	struct fts_test *tdata = fts_ftest;
	char buf[512];
	char kname[350];
	int ret;
	int i;
	u32 ic_code = 0;

	memset(buf, 0, sizeof(buf));
	ret = ini_get_string_value("Interface", "IC_Type", buf);
	snprintf(ini->ic_name, sizeof(ini->ic_name), "%s", buf);
	{
		size_t len = strlen(buf);
		size_t off;

		for (off = 0; off < 3996; off += 36) {
			struct ic_type_entry *e =
			    (struct ic_type_entry *)((char *)ic_types + off);

			if (strncmp(buf, e->ic_name, len) == 0) {
				ic_code = e->ic_type;
				break;
			}
		}
		if (off >= 3996) {
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:no IC type match\n",
			       "ini_get_ic_code");
			ic_code = 0;
		}
	}
	ini->ic_code = ic_code;
	printk(KERN_ERR "[FTS_TS/I][TEST]%s:ic name:%s, ic code:%x\n",
	       "ini_init_interface", ini->ic_name, ic_code);
	if (tdata->func && tdata->func->hwtype == 2) {
		int norm = 0;

		memset(buf, 0, sizeof(buf));
		ret = ini_get_string_value("Interface",
					   "Normalize_Type", buf);
		if (ret >= 1)
			norm = thr_atoi(buf);
		tdata->normalize = (u8)norm;
		printk("[FTS_TS][TEST]%s:normalize:%d\n",
		       "ini_init_interface", (unsigned char)norm);
	}
	if (!tdata || !tdata->node_valid || !tdata->node_valid_sc) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:tdata/node_valid/node_valid_sc is null\n",
		       "init_node_valid");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:init node valid fail\n",
		       "ini_init_test");
		return -EINVAL;
	}
	/* init_node_valid (REF @0x1118): fts_init_buffer fills */
	fts_init_buffer(tdata->node_valid, 1, (int)tdata->node.node_num,
			0, 0, 0);
	if ((int)tdata->node.node_num < 0) {
		/* REF total-len printk already emitted by fts_init_buffer
		 * guard when key_len=0? No: REF prints (node_num,0) here.
		 * fts_init_buffer above with key_len=0 does not print.
		 * Emit faithfully:
		 */
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:total len(0x%x) less key len(0x%x)\n\n",
		       "fts_init_buffer", (int)tdata->node.node_num, 0);
	}
	if (tdata->func && tdata->func->hwtype == 2) {
		fts_init_buffer(tdata->node_valid_sc, 1,
				(int)tdata->sc_node.node_num, 0, 0, 0);
	}
	/* InvalidNode loops (REF @0x1224 hw1/2 mc, @0x135c hw2 sc) */
	if ((int)tdata->node.node_num >= 1 && tdata->func &&
	    (tdata->func->hwtype == 1 || tdata->func->hwtype == 2)) {
		int rx = (int)tdata->node.rx_num;

		for (i = 0; i < (int)tdata->node.node_num; i++) {
			int v = 0;

			snprintf(kname, 50, "InvalidNode[%d][%d]",
				 i / rx + 1, i % rx + 1);
			memset(buf, 0, sizeof(buf));
			ret = ini_get_string_value("INVALID_NODE", kname, buf);
			if (ret >= 1)
				tdata->node_valid[i] = thr_atoi(buf);
		}
	}
	if (tdata->func && tdata->func->hwtype == 2 &&
	    (int)tdata->sc_node.node_num >= 1) {
		int rx = (int)tdata->sc_node.rx_num;
		int nn = (int)tdata->sc_node.node_num;

		for (i = 0; i < nn; i++) {
			int v = 0;
			int row, col;

			if (i < rx) {
				row = 1;
				col = i + 1;
			} else {
				row = i / rx + 1;
				col = i % rx + 1;
			}
			snprintf(kname, 50, "InvalidNodeS[%d][%d]", row, col);
			memset(buf, 0, sizeof(buf));
			ret = ini_get_string_value("INVALID_NODES", kname, buf);
			if (ret >= 1)
				tdata->node_valid_sc[i] = thr_atoi(buf);
		}
	}
	print_buffer((const u32 *)tdata->node_valid,
		     (int)tdata->node.rx_num, (int)tdata->node.node_num);
	print_buffer((const u32 *)tdata->node_valid_sc,
		     (int)tdata->sc_node.rx_num, (int)tdata->sc_node.node_num);
	/* hw dispatch (REF @0x1560) */
	if (!tdata->func || (tdata->func->hwtype != 1 &&
			     tdata->func->hwtype != 2 &&
			     tdata->func->hwtype != 3)) {
		{
			int hw = tdata->func ? (int)tdata->func->hwtype : 0;

			if (tdata->testresult &&
			    tdata->testresult_len < 409600) {
				tdata->testresult_len +=
				    snprintf(tdata->testresult +
					     tdata->testresult_len,
					     16384 - tdata->testresult_len,
					     "test ic type(%d) fail\n", hw);
			}
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:test ic type(%d) fail\n\n",
			       "ini_init_test", hw);
		}
		return -22;
	}
	if (tdata->func->hwtype == 3) {
				int bits = 0;
		int base = (int)((char *)tdata + 112);

		(void)base;
		memcpy(kname, items_hw3, 200);
		printk(KERN_INFO "[FTS_TS/I][TEST]%s:test items in total of driver:%d\n",
		       "get_test_item", 4);
		for (i = 0; i < 4; i++) {
			const char *key = kname + i * 50;
			int v = 0;

			memset(buf, 0, sizeof(buf));
			ret = ini_get_string_value("TestItem", key, buf);
			if (ret >= 1)
				v = thr_atoi(buf);
			if (ret < 0)
				printk("[FTS_TS][TEST]%s:test item:%s not found\n",
				       "get_test_item", key);
			else
				printk("[FTS_TS][TEST]%s:test item:%s=%d\n",
				       "get_test_item", key, v);
			bits |= (v << i);
		}
		*(int *)((char *)tdata + 272) = bits;
		*(int *)((char *)tdata + 96) = 22;
		ret = get_basic_threshold((const char *)basic_hw2a, 21, (int *)((char *)tdata + 112));
		if (ret < 0) {
			thr_append("get basic thr fail\n", 19);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:get basic thr fail\n\n",
			       "get_basic_threshold");
			return ret;
		}
		if (tdata->func->param_init)
			ret = tdata->func->param_init(tdata->ts_data);
		if (ret < 0) {
			thr_append("special basic thr init fail\n", 28);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:special basic thr init fail\n\n",
			       "get_test_threshold_sc");
			thr_append("get sc threshold fail\n", 22);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:get sc threshold fail\n\n",
			       "ini_init_test_sc");
			return ret;
		}
		/* sc detail thresholds + print_thr_sc via helpers below */
		ret = ini_thr_sc(tdata);
		if (ret < 0)
			return ret;
		ret = ini_thr_print_sc(tdata);
		return ret;
	}
	if (tdata->func->hwtype == 2) {
				int bits = 0;

		memcpy(kname, items_hw2, 300);
		printk(KERN_INFO "[FTS_TS/I][TEST]%s:test items in total of driver:%d\n",
		       "get_test_item", 6);
		for (i = 0; i < 6; i++) {
			const char *key = kname + i * 50;
			int v = 0;

			memset(buf, 0, sizeof(buf));
			ret = ini_get_string_value("TestItem", key, buf);
			if (ret >= 1)
				v = thr_atoi(buf);
			if (ret < 0)
				printk("[FTS_TS][TEST]%s:test item:%s not found\n",
				       "get_test_item", key);
			else
				printk("[FTS_TS][TEST]%s:test item:%s=%d\n",
				       "get_test_item", key, v);
			bits |= (v << i);
		}
		printk(KERN_INFO "[FTS_TS/I][TEST]%s:test item:0x%x in ini\n",
		       "get_test_item_mc_sc", bits);
		*(int *)((char *)tdata + 480) = bits;
		*(int *)((char *)tdata + 96) = 40;
		ret = get_basic_threshold((const char *)basic_hw2b, 40, (int *)((char *)tdata + 112));
		if (ret < 0) {
			thr_append("get basic thr fail\n", 19);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:get basic thr fail\n\n",
			       "get_basic_threshold");
			return ret;
		}
		if (tdata->func->param_init)
			ret = tdata->func->param_init(tdata->ts_data);
		if (ret < 0) {
			thr_append("special basic thr init fail\n", 28);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:special basic thr init fail\n\n",
			       "get_test_threshold_mc_sc");
			thr_append("get mc_sc threshold fail\n", 25);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:get mc_sc threshold fail\n\n",
			       "ini_init_test_mc_sc");
			return ret;
		}
		if (*(int **)((char *)tdata + 272)) {
			int *b = *(int **)((char *)tdata + 272);
			int v = *(int *)((char *)tdata + 112);
			int n = (int)tdata->node.node_num;

			for (i = 0; i < n; i++)
				b[i] = v;
		}
		ret = ini_thr_mc_sc(tdata);
		if (ret < 0)
			return ret;
		ret = ini_thr_print_mc_sc(tdata);
		return ret;
	}
	/* hwtype == 1 */
	{
				int bits = 0;

		memcpy(kname, items_hw1, 350);
		printk(KERN_INFO "[FTS_TS/I][TEST]%s:test items in total of driver:%d\n",
		       "get_test_item", 7);
		for (i = 0; i < 7; i++) {
			const char *key = kname + i * 50;
			int v = 0;

			memset(buf, 0, sizeof(buf));
			ret = ini_get_string_value("TestItem", key, buf);
			if (ret >= 1)
				v = thr_atoi(buf);
			if (ret < 0)
				printk("[FTS_TS][TEST]%s:test item:%s not found\n",
				       "get_test_item", key);
			else
				printk("[FTS_TS][TEST]%s:test item:%s=%d\n",
				       "get_test_item", key, v);
			bits |= (v << i);
		}
		*(int *)((char *)tdata + 272) = bits;
		*(int *)((char *)tdata + 96) = 28;
		ret = get_basic_threshold((const char *)basic_hw1, 21, (int *)((char *)tdata + 112));
		if (ret < 0) {
			thr_append("get basic thr fail\n", 19);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:get basic thr fail\n\n",
			       "get_basic_threshold");
			return ret;
		}
		if (tdata->func->param_init)
			ret = tdata->func->param_init(tdata->ts_data);
		if (ret < 0) {
			thr_append("special basic thr init fail\n", 28);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:special basic thr init fail\n\n",
			       "get_test_threshold_incell");
			thr_append("get incell threshold fail\n", 26);
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:get incell threshold fail\n\n",
			       "ini_init_test_incell");
			return ret;
		}
		ret = ini_thr_incell(tdata);
		if (ret < 0)
			return ret;
		ret = ini_thr_print_incell(tdata);
		return ret;
	}
}

static int ini_tokenize(void)
{
	struct ini_data *ini = &fts_ftest->ini;
	char line[562];
	int pos = 0;
	int ret = 0;

	if (!ini->data || !ini->tmp) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:ini/data/tmp is null\n",
		       "ini_parse_section");
		return -ENOMEM;
	}
	ini->section_num = 0;
	ini->keyword_num_total = 0;
	if (ini->length < 1)
		return -ENODATA;
	memset(line, 0, sizeof(line));
	while (pos < ini->length) {
		int li = 0;

		while (pos + li < ini->length) {
			char ch = ini->data[pos + li];

			if (ch == '\r' || ch == '\n')
				break;
			if (li >= 562) {
				printk(KERN_ERR "[FTS_TS/E][TEST]%s:line length(%d)>max(%d)\n",
				       "ini_get_line", li, 562);
				return -EIO;
			}
			line[li++] = ch;
		}
		line[li] = '\0';
		if (pos + li < ini->length &&
		    ini->data[pos + li] == '\r' &&
		    pos + li + 1 < ini->length &&
		    (ini->data[pos + li + 1] == '\n' ||
		     ini->data[pos + li + 1] == '\r'))
			pos += li + 2;
		else
			pos += li + 1;
		/* strip all spaces (REF compaction) */
		{
			char *r = line, *w = line;

			while (*r) {
				if (*r != ' ')
					*w++ = *r;
				r++;
			}
			*w = '\0';
		}
		if (line[0] == '\0' || line[0] == '#')
			continue;
		if (line[0] == '[') {
			size_t len = strlen(line);
			struct ini_section *sec;
			size_t nlen;

			if (len < 3 || (int)(len - 3) > 48) {
				printk(KERN_ERR "[FTS_TS/E][TEST]%s:section line length fail\n",
				       "ini_parse_section");
				return -EIO;
			}
			if (ini->section_num >= 20) {
				printk(KERN_ERR "[FTS_TS/E][TEST]%s:section num(%d)>max(%d), please check MAX_INI_SECTION_NUM\n",
				       "ini_parse_section",
				       ini->section_num, 20);
				return -EIO;
			}
			sec = &ini->section[ini->section_num];
			nlen = len - 2;
			memcpy(sec->name, line + 1, nlen);
			sec->name[nlen] = '\0';
			sec->keyword = (struct ini_keyword *)ini->tmp +
				       ini->keyword_num_total;
			sec->keyword_num = 0;
			printk(KERN_ERR "[FTS_TS/I][TEST]%s:section:%s, keyword offset:%d\n",
			       "ini_parse_section", sec->name,
			       ini->keyword_num_total);
			ini->section_num++;
			continue;
		}
		{
			size_t len = strlen(line);
			size_t eq = 1;
			struct ini_section *sec;
			struct ini_keyword *kw;
			size_t vlen;

			while (eq < len && line[eq] != '=')
				eq++;
			if (eq >= len || len < 1) {
				printk(KERN_ERR "[FTS_TS/E][TEST]%s:mark(=)in keyword line fail\n",
				       "ini_parse_keyword");
				return -EIO;
			}
			if (ini->section_num < 1 || ini->section_num - 1 > 18) {
				printk(KERN_ERR "[FTS_TS/E][TEST]%s:section_num(%d) fail\n",
				       "ini_parse_keyword", ini->section_num);
				return -EIO;
			}
			if (ini->keyword_num_total >= 1001) {
				printk(KERN_ERR "[FTS_TS/E][TEST]%s:keyword num(%d)>max(%d),please check MAX_KEYWORD_NUM\n",
				       "ini_parse_keyword",
				       ini->keyword_num_total, 1000);
				return -EIO;
			}
			sec = &ini->section[ini->section_num - 1];
			kw = &sec->keyword[sec->keyword_num];
			memcpy(kw->name, line, eq);
			kw->name[eq] = '\0';
			kw->name[0x32 - 1] = '\0';
			vlen = len - eq - 1;
			memcpy(kw->value, line + eq + 1, vlen);
			kw->value[vlen] = '\0';
			sec->keyword_num++;
			ini->keyword_num_total++;
		}
	}
	return ret;
}

static void print_ini_data(struct ini_data *ini)
{
	int i, j;

	if (!ini) {
		printk("[FTS_TS][TEST]%s:ini is null\n", "print_ini_data");
		return;
	}
	if (fts_ftest->ts_data && fts_ftest->ts_data->log_level >= 10) {
		printk("[FTS_TS][TEST]%s:section num:%d, keyword num total:%d\n",
		       "print_ini_data", ini->section_num,
		       ini->keyword_num_total);
		for (i = 0; i < ini->section_num; i++) {
			printk("[FTS_TS][TEST]%s:section name:[%s] keyword num:%d\n",
			       "print_ini_data", ini->section[i].name,
			       ini->section[i].keyword_num);
			for (j = 0; j < ini->section[i].keyword_num; j++)
				printk("[FTS_TS][TEST]%s:%s=%s\n",
				       "print_ini_data",
				       ini->section[i].keyword[j].name,
				       ini->section[i].keyword[j].value);
		}
	}
}

int fts_test_get_testparam_from_ini(char *config_name)
{
	int ret = 0;
	const struct firmware *fw = NULL;
	char fwname[128];
	struct file *fp = NULL;
	char path[128];
	long long file_len = 0;
	struct inode *inode;
	loff_t pos = 0;

	snprintf(fwname, sizeof(fwname), "%s", "mp_hx_ft8756.ini");
	ret = request_firmware(&fw, fwname, fts_data->dev);
	if (ret < 0) {
		printk(KERN_ERR "[FTS_TS/I][TEST]%s:firmware request(%s) fail,ret=%d\n",
		       "fts_test_get_ini_via_request_firmware", fwname, ret);
		ret = -ENOMEM;
		if (fw)
			release_firmware(fw);
		fw = NULL;
	} else {
		printk(KERN_ERR "[FTS_TS/I][TEST]%s:firmware request(%s) success\n",
		       "fts_test_get_ini_via_request_firmware", fwname);
		fts_ftest->ini.data = vmalloc(fw->size + 1);
		if (!fts_ftest->ini.data) {
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:malloc memory for ini data fail\n",
			       "fts_test_get_ini_via_request_firmware");
			release_firmware(fw);
			ret = -ENOMEM;
			goto out;
		}
		memcpy(fts_ftest->ini.data, fw->data, fw->size);
		fts_ftest->ini.data[fw->size] = '\n';
		fts_ftest->ini.length = (int)fw->size + 1;
		release_firmware(fw);
		fw = NULL;
		ret = 0;
		goto read_ini;
	}
	/* fw request failed: sdcard fallback (REF shared tail) */
	printk("[FTS_TS][TEST]%s: Enter\n",
	       "fts_test_get_ini_size");
	memset(path, 0, sizeof(path));
	snprintf(path, sizeof(path), "%s%s", "/mnt/sdcard/", config_name);
	fp = filp_open(path, 0, 0);
	if (IS_ERR(fp)) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:error occured while opening file %s.\n",
		       "fts_test_get_ini_size", path);
		printk("[FTS_TS][TEST]%s:ini file size:%d\n",
		       "fts_test_get_ini_default", -EIO);
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get ini file size fail\n",
		       "fts_test_get_ini_default");
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get ini(default) fail\n",
		       "fts_test_get_testparam_from_ini");
		ret = -ENODATA;
		goto out;
	}
	inode = fp->f_inode;
	file_len = inode->i_size;
	printk("[FTS_TS][TEST]%s:ini file size:%d\n",
	       "fts_test_get_ini_size", (int)file_len);
	if (file_len < 1) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:get ini file size fail\n",
		       "fts_test_get_ini_size");
		filp_close(fp, NULL);
		ret = -ENODATA;
		goto out;
	}
	{
		char *old_data = fts_ftest->ini.data;

		fts_ftest->ini.data = vmalloc(file_len + 1);
		if (!fts_ftest->ini.data) {
			printk(KERN_ERR "[FTS_TS/E][TEST]%s:malloc memory for ini data fail\n",
			       "fts_test_get_ini_via_request_firmware");
			filp_close(fp, NULL);
			ret = -ENOMEM;
			goto out;
		}
		if (old_data)
			vfree(old_data);
	}
	memset(fts_ftest->ini.data, 0, file_len + 1);
	fts_ftest->ini.length = (int)file_len + 1;
	printk("[FTS_TS][TEST]%s: Enter\n", "fts_test_read_ini_data");
	{
		mm_segment_t old_fs = get_fs();

		set_fs(KERNEL_DS);
		ret = vfs_read(fp, fts_ftest->ini.data, file_len, &pos);
		set_fs(old_fs);
	}
	filp_close(fp, NULL);
	if (ret < 0) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:read ini file fail\n",
		       "fts_test_read_ini_data");
		ret = -ENODATA;
		goto out;
	}
	read_ini:
	fts_ftest->ini.tmp = vmalloc(562000);
	if (!fts_ftest->ini.tmp) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:malloc memory for ini tmp fail\n",
		       "fts_test_get_testparam_from_ini");
		ret = -ENOMEM;
		goto out;
	}
	memset(fts_ftest->ini.tmp, 0, 562000);
	ret = ini_tokenize();
	if (ret < 0)
		goto out;
	print_ini_data(&fts_ftest->ini);
	ret = ini_init_test(&fts_ftest->ini);
	if (ret < 0) {
		printk(KERN_ERR "[FTS_TS/E][TEST]%s:ini init fail\n",
		       "fts_test_get_testparam_from_ini");
		goto out;
	}
	ret = 0;
out:
	if (fts_ftest->ini.tmp) {
		vfree(fts_ftest->ini.tmp);
		fts_ftest->ini.tmp = NULL;
	}
	if (fts_ftest->ini.data) {
		vfree(fts_ftest->ini.data);
		fts_ftest->ini.data = NULL;
	}
	return ret;
}

