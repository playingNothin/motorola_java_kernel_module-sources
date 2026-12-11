# Touchscreen fixes (Moto G20 java, UMS512, kernel 4.14.193 F4) — 2026-12-10

Sources reconstructed for the F4 kernel (vermagic 4.14.193); hardware-validated
in Recovery (V15). Fixes applied vs the previous recon builds:

## NVT_Touch (nt36xxx.c)
- Defined the missing `nvt_spi_driver` initializer:
  `id_table`, `probe`/`remove`/`shutdown`,
  `driver.name = NVT_SPI_NAME`, `owner = THIS_MODULE`,
  `of_match_table = novatek,NVT-ts-spi`.
  Previously it was a tentative definition in `.bss` (all-zero), so
  `spi_register_driver` dereferenced a NULL `driver.name` in `strcmp`
  during `driver_register` → kernel panic on insmod (ramoops):
  `__pi_strcmp <- kset_find_obj <- driver_register <- __spi_register_driver <- init_module [NVT_Touch]`.
- Added `MODULE_LICENSE("GPL")`. Without it the kernel rejects every
  `EXPORT_SYMBOL_GPL` import (`Unknown symbol ... (err 0)`).
- Defined vendor globals previously supplied only by the stock data
  object: `module_name_global`/`IC_name_global` = `"unknown"`,
  `BOOT_UPDATE_FIRMWARE_NAME = "novatek_ts_fw.bin"`,
  `MP_UPDATE_FIRMWARE_NAME = "novatek_ts_mp.bin"`.

## oreo_ili9882n (ili9882_qcom.c, firmware/ilitek_v3_fw.h)
- GPIO property names now match the device tree:
  `touch,irq-gpio` / `touch,reset-gpio` (were `ilitek,irq-gpio` /
  `ilitek,reset-gpio`). Previously `of_get_named_gpio_flags` returned -2,
  IRQ registration failed (`irq_num = -22`), touch stayed dead.
- TXD7806S firmware filp path: `/vendor/firmware/ILITEK_FW_TXD_7806S`
  (was `/sdcard/ILITEK_FW_TXD_7806S`, absent in Recovery).

## focaltech_touch
- Source as delivered (no change needed). Probe correctly reports
  "not focal IC" on this Ilitek panel and unregisters cleanly.

Validation: all three modules load on the F4 kernel (CRCs match
Module.symvers, vermagic 4.14.193, MODULE_LICENSE(GPL) present);
Ilitek reports touches (BTN_TOUCH + ABS_MT_POSITION) via getevent.
