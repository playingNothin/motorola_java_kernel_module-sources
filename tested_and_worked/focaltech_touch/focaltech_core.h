/*
 * focaltech_core.h — K2 C_IMPLEMENTATION reconstructed header (core TU).
 * Struct layouts/offsets from stock DWARF (Motorola P352CE focaltech_core.h).
 * Uses the SAME kernel headers as the stock build so type sizes/offsets match.
 */
#ifndef __LINUX_FOCALTECH_CORE_H__
#define __LINUX_FOCALTECH_CORE_H__

#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/errno.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/i2c.h>
#include <linux/spi/spi.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/spinlock.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/slab.h>
#include <linux/gpio.h>
#include <linux/regulator/consumer.h>
#include <linux/mutex.h>
#include <linux/workqueue.h>
#include <linux/wait.h>
#include <linux/jiffies.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/notifier.h>
#include <linux/fb.h>

/* FTS log macros (verbatim focaltech_common.h; stock FTS_DEBUG_EN=1). */
#define FTS_DEBUG(fmt, args...) \
	printk("[FTS_TS]%s:"fmt"\n", __func__, ##args);
#define FTS_INFO(fmt, args...) \
	printk(KERN_INFO "[FTS_TS/I]%s:"fmt"\n", __func__, ##args);
#define FTS_ERROR(fmt, args...) \
	printk(KERN_ERR "[FTS_TS/E]%s:"fmt"\n", __func__, ##args);
#define FTS_FUNC_ENTER()  printk("[FTS_TS]%s: Enter\n", __func__)
#define FTS_FUNC_EXIT()   printk("[FTS_TS]%s: Exit(%d)\n", __func__, __LINE__)

#define FTS_REG_CHIP_ID		0xA3	/* 163 */
#define INTERVAL_READ_REG	200
#define TIMEOUT_READ_REG	1000

#define FTS_MAX_POINTS_SUPPORT	10
#define FTS_MAX_KEYS		4
#define FTS_ONE_TCH_LEN		6
#define FTS_MAX_ID		0x0A

/* Touch data layout (stock/ud710 V3.x). */
#define FTS_TOUCH_DATA_LEN	(FTS_MAX_POINTS_SUPPORT * FTS_ONE_TCH_LEN + 3)
#define FTS_TOUCH_POINT_NUM	2
#define FTS_TOUCH_EVENT_POS	3
#define FTS_TOUCH_ID_POS	5
#define FTS_TOUCH_X_H_POS	3
#define FTS_TOUCH_X_L_POS	4
#define FTS_TOUCH_Y_H_POS	5
#define FTS_TOUCH_Y_L_POS	6
#define FTS_TOUCH_PRE_POS	7
#define FTS_TOUCH_AREA_POS	8
#define FTS_TOUCH_DOWN		0
#define FTS_TOUCH_UP		1
#define EVENT_DOWN(flag)	((flag == FTS_TOUCH_DOWN) || \
				 (flag == (FTS_TOUCH_DOWN | 0x04)))
#define EVENT_UP(flag)		(flag == FTS_TOUCH_UP)
#define EVENT_NO_DOWN(data)	(!data->point_num)
#ifndef FTS_KEY_DIM
#define FTS_KEY_DIM		10
#endif

/* ft_chip_t (DWARF size 0xa). */
struct ft_chip_t {
	u16 type;
	u8 chip_idh;
	u8 chip_idl;
	u8 rom_idh;
	u8 rom_idl;
	u8 pb_idh;
	u8 pb_idl;
	u8 bl_idh;
	u8 bl_idl;
};
/* ft_chip_id_t (DWARF size 0x12). */
struct ft_chip_id_t {
	u16 type;
	u16 chip_ids[8];
};
/* ts_ic_info (DWARF size 0x1e). */
struct ts_ic_info {
	bool is_incell;
	bool hid_supported;
	struct ft_chip_t ids;
	struct ft_chip_id_t cid;
};
/* fts_ts_platform_data (DWARF size 0x5c). */
struct fts_ts_platform_data {
	u32 irq_gpio;
	u32 irq_gpio_flags;
	u32 reset_gpio;
	u32 reset_gpio_flags;
	bool have_key;
	u32 key_number;
	u32 keys[FTS_MAX_KEYS];
	u32 key_y_coords[FTS_MAX_KEYS];
	u32 key_x_coords[FTS_MAX_KEYS];
	u32 x_max;
	u32 y_max;
	u32 x_min;
	u32 y_min;
	u32 max_touch_number;
};
/* ts_event (DWARF size 0x18). */
struct ts_event {
	int x;
	int y;
	int p;
	int flag;
	int id;
	int area;
};
/* pen_event (DWARF size 0x28). */
struct pen_event {
	int inrange;
	int tip;
	int x;
	int y;
	int p;
	int flag;
	int id;
	int tilt_x;
	int tilt_y;
	int z;
};
/* ftxxxx_proc (DWARF size 0x20). */
#define FTX_MAX_COMMMAND_LENGTH	16
struct ftxxxx_proc {
	struct proc_dir_entry *proc_entry;
	u8 opmode;
	u8 cmd_len;
	u8 cmd[FTX_MAX_COMMMAND_LENGTH];
};
/* fts_ts_data (DWARF size 0x278) — Motorola layout. */
struct fts_ts_data {
	struct i2c_client *client;
	struct spi_device *spi;
	struct device *dev;
	struct input_dev *input_dev;
	struct input_dev *pen_dev;
	struct fts_ts_platform_data *pdata;
	struct ts_ic_info ic_info;
	struct workqueue_struct *ts_workqueue;
	struct work_struct fwupg_work;
	struct delayed_work esdcheck_work;
	struct delayed_work prc_work;
	struct work_struct resume_work;
	struct ftxxxx_proc proc;
	spinlock_t irq_lock;
	struct mutex report_mutex;
	struct mutex bus_lock;
	unsigned long intr_jiffies;
	int irq;
	int log_level;
	int fw_is_running;
	int dummy_byte;
	bool suspended;
	bool fw_loading;
	u8 fw_ver;
	bool irq_disabled;
	bool power_disabled;
	bool glove_mode;
	bool cover_mode;
	bool charger_mode;
	bool gesture_mode;
	bool prc_mode;
	struct pen_event pevent;
	struct ts_event *events;
	u8 *bus_tx_buf;
	u8 *bus_rx_buf;
	int bus_type;
	u8 *point_buf;
	int pnt_buf_size;
	int touchs;
	int key_state;
	int touch_point;
	int point_num;
	struct regulator *vdd;
	struct regulator *vcc_i2c;
	struct notifier_block fb_notif;
};

extern struct fts_ts_data *fts_data;
extern char *module_name_global;
extern char *IC_name_global;
extern char *module_name_global_focal;

int fts_read_reg(u8 addr, u8 *value);
int fts_write(u8 *writebuf, u32 writelen);
int fts_read(u8 *cmd, u32 cmdlen, u8 *data, u32 datalen);
int fts_check_cid(struct fts_ts_data *ts_data, u8 id_h);
int get_tp_fw_info(char *buf);
int fts_wait_tp_to_valid(void);
int fts_ex_mode_recovery(struct fts_ts_data *ts_data);
void fts_gesture_recovery(struct fts_ts_data *ts_data);
int fts_ts_resume(struct device *dev);
int fts_reset_proc(int hdelayms);
void fts_tp_state_recovery(struct fts_ts_data *ts_data);
int fts_ts_probe(struct spi_device *spi);
int fts_ts_remove(struct spi_device *spi);
/* K&R empty parens: fb_notifier calls fts_ts_suspend() with no arg (dev unused;
 * stock passes cancel_work_sync's x0 through). Suppress strict-prototypes. */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wstrict-prototypes"
int fts_ts_suspend();
#pragma clang diagnostic pop
void fts_release_apk_debug_channel(struct fts_ts_data *ts_data);
int fts_remove_sysfs(struct fts_ts_data *ts_data);
int fts_ex_mode_exit(struct fts_ts_data *ts_data);
int fts_fwupg_exit(struct fts_ts_data *ts_data);
int fts_test_exit(struct fts_ts_data *ts_data);
int fts_esdcheck_exit(struct fts_ts_data *ts_data);
int fts_gesture_exit(struct fts_ts_data *ts_data);
int fts_bus_exit(struct fts_ts_data *ts_data);
int fts_esdcheck_suspend(void);
int fts_esdcheck_resume(void);
int fts_gesture_suspend(struct fts_ts_data *ts_data);
int fts_gesture_resume(struct fts_ts_data *ts_data);
int fts_wait_tp_to_valid_recovery(void);
void fts_irq_disable(void);
void fts_irq_enable(void);
irqreturn_t fts_irq_handler(int irq, void *data);
void fts_release_all_finger(void);

#endif

/* --- adopted ex_fun/flash compat (P1): register/driver macros from stock
 * focaltech_common.h/config (values verbatim) + cross-TU prototypes. --- */
#define FTS_DRIVER_VERSION	"Focaltech V3.3 20201229"
#define FILE_NAME_LENGTH	128
#define FTS_REG_INT_CNT		0x8F
#define FTS_REG_FLOW_WORK_CNT	0x91
#define FTS_REG_WORKMODE	0x00
#define FTS_REG_POWER_MODE	0xA5
#define FTS_REG_FW_VER		0xA6
#define FTS_REG_VENDOR_ID	0xA8
#define FTS_REG_LCD_BUSY_NUM	0xAB
#define FTS_REG_IDE_PARA_VER_ID	0xB5
#define FTS_REG_IDE_PARA_STATUS	0xB6
#define FTS_REG_GESTURE_EN	0xD0
#define FTS_REG_LIC_VER		0xE4
#define FTS_REG_CHARGER_MODE_EN	0x8B
#define FTS_SYSFS_ECHO_ON(buf)	(buf[0] == '1')
#define FTS_SYSFS_ECHO_OFF(buf)	(buf[0] == '0')
#define FTS_GET_MODULE_NUM	0
#define FTS_UPGRADE_FW_FILE	"include/firmware/fw_sample.i"
#define FTS_UPGRADE_FW2_FILE	"include/firmware/fw_sample.i"
#define FTS_UPGRADE_FW3_FILE	"include/firmware/fw_sample.i"
#define kfree_safe(pbuf) do { kfree(pbuf); pbuf = NULL; } while (0)
#define ENABLE 1
#define DISABLE 0
#ifndef FTS_ESDCHECK_EN
#define FTS_ESDCHECK_EN 1
#endif
#ifndef FTS_DEBUG_EN
#define FTS_DEBUG_EN 1
#endif
int fts_create_apk_debug_channel(struct fts_ts_data *ts_data);
int fts_create_sysfs(struct fts_ts_data *ts_data);
int fts_upgrade_bin(char *fw_name, bool force);
int fts_enter_test_environment(bool test_state);
int fts_fw_resume(bool need_reset);
int fts_fw_recovery(void);
int fts_fwupg_init(struct fts_ts_data *ts_data);
int fts_test_init(struct fts_ts_data *ts_data);
int fts_gesture_readdata(struct fts_ts_data *ts_data, u8 *data);
void fts_gesture_recovery(struct fts_ts_data *ts_data);
extern struct attribute_group fts_esd_group;
extern struct attribute_group fts_gesture_group;

#define FTX_MAX_COMPATIBLE_TYPE	4
#define FTS_MODULE_ID		0x0000
#define FTS_MODULE_NAME		""
#define FTS_MODULE2_ID		0x0000
#define FTS_MODULE2_NAME	""
#define FTS_MODULE3_ID		0x0000
#define FTS_MODULE3_NAME	""
#define FTS_CMD_START1		0x55
#define FTS_CMD_START2		0xAA
#define FTS_CMD_READ_ID		0x90
#define FTS_REG_FACTORY_MODE_DETACH_FLAG 0xB4
#define FTS_AUTO_UPGRADE_EN 1
#define BYTE_OFF_0(x) (u8)((x) & 0xFF)
#define BYTE_OFF_8(x) (u8)(((x) >> 8) & 0xFF)
#define BYTE_OFF_16(x) (u8)(((x) >> 16) & 0xFF)
#define BYTE_OFF_24(x) (u8)(((x) >> 24) & 0xFF)
