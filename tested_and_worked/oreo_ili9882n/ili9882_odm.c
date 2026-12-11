/*
 * ili9882_odm.c — Motorola P352CE ODM-specific functions for oreo_ili9882n.
 *
 * NOT present in the public ILITEK v3 TDDI source (MotorolaMobilityLLC/kernel-sprd).
 * Genuine Motorola ODM additions, reconstructed by hand from the APPROVED assembly
 * (K2_OUT/assembly/WP-OREO2, FULL_BINARY_IDENTICAL) with string literals resolved
 * from .rodata.str1.1 relocations of the reference object. No automatic conversion.
 * License: GPL (ILITEK / Motorola). See reports/PROVENANCE.md.
 */
#include "ili9882.h"

char *module_name_global_ilitek;
char *module_name_global = "unknown";
char *IC_name_global = "unknown";

/* Reference: snprintf(buf, 4096, "%s\n", module_name_global_ilitek). */
ssize_t touchscreen_vendor_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	return snprintf(buf, 4096, "%s\n", module_name_global_ilitek);
}

/*
 * tp_selftest_show — faithful reconstruction from REF .text (148B? no, 348B):
 *   ILI_INFO("Run MP test with LCM on\n")            [__LINE__=391]
 *   esd_spi = ilits->wq_esd_ctrl; esd_i2c = ilits->wq_bat_ctrl;  (lock AFTER reads in REF?)
 *   REF order: printk, mutex_lock, wq_ctrl(WQ_ESD,OFF) if esd_spi, wq_ctrl(WQ_BAT,OFF) if esd_i2c,
 *              ret=ili_mp_test_handler(NULL,1),
 *              ILI_INFO("MP TEST %s, Error code = %d\n", ret<0?"FAIL":"PASS", ret)  [__LINE__=401, strings PASS/FAIL]
 *              snprintf(buf,4096,"%s\n", ret<0?"FAILED":"PASS")
 *              if(esd_spi) wq_ctrl(WQ_ESD,ENABLE); if(esd_i2c) wq_ctrl(WQ_BAT,ENABLE);
 *              mutex_unlock; return ret.   NOTE: REF word196: movz w0,#0 then cmp w0? (ret<0 check via cmp w0,#0 at word184: 7100001f cmp w0,#0; csel/cset) — ret in w0.
 */
ssize_t tp_selftest_show(struct device *dev,
			 struct device_attribute *attr, char *buf)
{
	u8 esd_spi, esd_i2c;
	int ret;

	esd_spi = ilits->wq_esd_ctrl;
	esd_i2c = ilits->wq_bat_ctrl;

#line 391 "ili9882_odm.c"
	ILI_INFO("Run MP test with LCM on\n");

	mutex_lock(&ilits->touch_mutex);

	if (esd_spi)
		ili_wq_ctrl(WQ_ESD, OFF);
	if (esd_i2c)
		ili_wq_ctrl(WQ_BAT, OFF);

	ret = ili_mp_test_handler(NULL, 1);
#line 401 "ili9882_odm.c"
	ILI_INFO("MP TEST %s, Error code = %d\n", ret < 0 ? "FAIL" : "PASS", ret);

	ret = snprintf(buf, 4096, "%s\n", ret < 0 ? "FAILED" : "PASS"); /* F2.12-cont item4b: REF returns snprintf ret E3 (mov w19,w0) */

	if (esd_spi)
		ili_wq_ctrl(WQ_ESD, ENABLE);
	if (esd_i2c)
		ili_wq_ctrl(WQ_BAT, ENABLE);

	mutex_unlock(&ilits->touch_mutex);

	return ret;
}

DEVICE_ATTR(touchscreen_vendor, 0444, touchscreen_vendor_show, NULL);
DEVICE_ATTR(tp_selftest, 0444, tp_selftest_show, NULL);

/*
 * get_tp_fw_info — REF (148B):
 *   fw = ilits->chip->fw_ver (u32 @ chip+40)
 *   return sprintf(buf, "%s-%s-%s-V%d.%d.%d.%d",
 *                  module_name_global, IC_name_global, "P352",
 *                  fw>>24&ff, fw>>16&ff, fw>>8&ff, fw&ff);
 *   varargs: x0=buf x1=fmt x2=module_name_global x3=IC_name_global x4="P352"
 *            x5=b3 x6=b2 x7=b1 stack=w8=b0  (matches REF regalloc ubfx->w5,w6,w7, str w8,[sp])
 */
int get_tp_fw_info(char *buf)
{
	u32 fw = ilits->chip->fw_ver;

	return sprintf(buf, "%s-%s-%s-V%d.%d.%d.%d",
		       module_name_global, "P352", IC_name_global, /* F2.12-cont item4: REF arg order x2=mod,x3=P352,x4=IC E3 */
		       (fw >> 24) & 0xFF, (fw >> 16) & 0xFF,
		       (fw >> 8) & 0xFF, fw & 0xFF);
}
