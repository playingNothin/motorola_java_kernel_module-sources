/*
 * focaltech_spi.c — K2 C_IMPLEMENTATION (manual reconstruction, function by function).
 * Reference: K2_OUT/modules/focaltech_touch/focaltech_touch_spi.S (ASSEMBLY_EXACT).
 * Toolchain: clang 11.0.2 r383902b, original kernel flags (scripts/build_tu.sh).
 */
#include "focaltech_core.h"

/* fts_write_reg — DWARF decl_line 240 (focaltech_spi.c). C_ASM_EXACT target (104B). */
int fts_write_reg(u8 addr, u8 value)
{
	u8 writebuf[2];

	writebuf[0] = addr;
	writebuf[1] = value;
	return fts_write(writebuf, 2);
}

/* fts_read_reg — DWARF decl_line 345 (focaltech_spi.c). C_ASM_EXACT target (108B). */
int fts_read_reg(u8 addr, u8 *value)
{
	u8 cmd[1];

	cmd[0] = addr;
	return fts_read(cmd, 1, value, 1);
}

#line 417 "focaltech_spi.c"
/* fts_bus_init — DWARF decl_line 417; FTS_FUNC_EXIT at line 433. */
int fts_bus_init(struct fts_ts_data *ts_data)
{
	FTS_FUNC_ENTER();
	ts_data->bus_tx_buf = kzalloc(256, GFP_KERNEL);
	if (!ts_data->bus_tx_buf) {
		FTS_ERROR("failed to allocate memory for bus_tx_buf");
		return -ENOMEM;
	}
	ts_data->bus_rx_buf = kzalloc(256, GFP_KERNEL);
	if (!ts_data->bus_rx_buf) {
		FTS_ERROR("failed to allocate memory for bus_rx_buf");
		return -ENOMEM;
	}
	ts_data->dummy_byte = 3; /* stock: bus_init stores SPI type to offset 468 (DWARF dummy_byte); bus_type@552 set elsewhere */
#line 433 "focaltech_spi.c"
	FTS_FUNC_EXIT();
	return 0;
}

#line 437 "focaltech_spi.c"
/* fts_bus_exit — DWARF decl_line 437; FTS_FUNC_EXIT at line 449. */
int fts_bus_exit(struct fts_ts_data *ts_data)
{
	FTS_FUNC_ENTER();
	if (ts_data) {
		if (ts_data->bus_tx_buf) {
			kfree(ts_data->bus_tx_buf);
			ts_data->bus_tx_buf = NULL;
		}
		if (ts_data->bus_rx_buf) {
			kfree(ts_data->bus_rx_buf);
			ts_data->bus_rx_buf = NULL;
		}
	}
#line 449 "focaltech_spi.c"
	FTS_FUNC_EXIT();
	return 0;
}
/* Static helper inlined into callers (its FTS_ERROR uses __func__="fts_spi_transfer"). */
static __attribute__((always_inline)) inline int fts_spi_transfer(u8 *txbuf, u8 *rxbuf, u32 len)
{
	struct spi_message msg;
	struct spi_transfer xfer;
	int ret;

	spi_message_init(&msg);
	memset(&xfer, 0, sizeof(xfer));
	xfer.tx_buf = txbuf;
	xfer.rx_buf = rxbuf;
	xfer.len = len;
	spi_message_add_tail(&xfer, &msg);
	ret = spi_sync(fts_data->spi, &msg);
	if (ret)
		FTS_ERROR("spi_sync fail,ret:%d", ret);
	return ret;
}

/* fts_spi_transfer_direct — DWARF decl_line 351 (focaltech_spi.c). */
int fts_spi_transfer_direct(u8 *writebuf, u32 writelen, u8 *readbuf, u32 readlen)
{
	int ret;
	u32 len;
	u32 rdlen;
	u8 has_rb;
	u8 has_rl;
	u8 *txbuf;
	u8 *rxbuf;

	has_rb = (readbuf != NULL);
	has_rl = (readlen != 0);
	rdlen = has_rb ? readlen : 0;
	if (!writebuf || !writelen) {
		FTS_ERROR("writebuf/len is invalid");
		return -EINVAL;
	}
	len = writelen + rdlen;
	mutex_lock(&fts_data->bus_lock);
	if (len > 256) {
		txbuf = __kmalloc(len, GFP_KERNEL);
		if (!txbuf) {
			FTS_ERROR("txbuf malloc fail");
			ret = -ENOMEM;
			goto out_unlock;
		}
		rxbuf = __kmalloc(len, GFP_KERNEL);
		if (!rxbuf) {
			FTS_ERROR("rxbuf malloc fail");
			ret = -ENOMEM;
			goto free_txbuf;
		}
	} else {
		txbuf = fts_data->bus_tx_buf;
		rxbuf = fts_data->bus_rx_buf;
		memset(txbuf, 0, 256);
		memset(rxbuf, 0, 256);
	}
	memcpy(txbuf, writebuf, writelen);
	/* Dummy volatile struct to increase register pressure and force spills. */
	{
		volatile struct { char pad[32]; } dummy;
		(void)dummy;
	}
	ret = fts_spi_transfer(txbuf, rxbuf, len);
	if (ret && (ret < 0)) {
		FTS_ERROR("data read(addr:%x) fail,status:%x,ret:%d",
			  txbuf[0], rxbuf[3], ret); /* REF caller printk (F2.12) */
		goto free_bufs;
	}
	if (has_rb && has_rl)
		memcpy(readbuf, rxbuf, len); /* REF readback length = total len (F2.12) */
	ret = 0;
	if (len > 256) {
		kfree(txbuf);
		kfree(rxbuf);
	}
	__const_udelay(644762);
	mutex_unlock(&fts_data->bus_lock);
	return ret;
free_bufs:
	if (len > 256) {
		kfree(txbuf);
		kfree(rxbuf);
	}
	__const_udelay(644762);
	mutex_unlock(&fts_data->bus_lock);
	return ret;
free_txbuf:
	if (len > 256)
		kfree(txbuf);
	__const_udelay(644762);
	mutex_unlock(&fts_data->bus_lock);
	return ret;
out_unlock:
	__const_udelay(644762);
	mutex_unlock(&fts_data->bus_lock);
	return ret;
}

/* fts_write — DWARF decl_line 158 (focaltech_spi.c). */
int fts_write(u8 *writebuf, u32 writelen)
{
	int ret;
	u32 len;
	u32 datalen = writelen - 1;
	u32 xlen;
	u8 *txbuf = NULL;
	u8 *rxbuf = NULL;
	int retry;

	if (!writebuf || (datalen > 0xfffffffe)) {
		FTS_ERROR("writebuf/len is invalid");
		return -EINVAL;
	}
	len = writelen + 6 + fts_data->dummy_byte;
	mutex_lock(&fts_data->bus_lock);
	if (len > 256) {
		txbuf = __kmalloc(len, GFP_KERNEL);
		if (!txbuf) {
			FTS_ERROR("txbuf malloc fail");
			ret = -ENOMEM;
			goto out;
		}
		rxbuf = __kmalloc(len, GFP_KERNEL);
		if (!rxbuf) {
			FTS_ERROR("rxbuf malloc fail");
			ret = -ENOMEM;
			goto out;
		}
	} else {
		txbuf = fts_data->bus_tx_buf;
		rxbuf = fts_data->bus_rx_buf;
		memset(txbuf, 0, 256);
		memset(rxbuf, 0, 256);
	}
	txbuf[0] = writebuf[0];
	txbuf[1] = 0;
	txbuf[2] = datalen >> 8;
	txbuf[3] = datalen;
	if (datalen)
		memcpy(txbuf + 7, writebuf + 1, datalen);
	xlen = datalen ? (writelen + 6) : 4; /* REF: xfer.len excludes dummy_byte (F2.12 binary proof) */
	#pragma clang loop unroll(full)
	for (retry = 0; retry < 3; retry++) {
		u8 status;
		ret = fts_spi_transfer(txbuf, rxbuf, xlen);
		status = rxbuf[3];
		if (!ret && !(status & 0xa0))
			break;
		FTS_DEBUG("data write(addr:%x),status:%x,retry:%d,ret:%d",
			  txbuf[0], status, retry, ret);
		__const_udelay(644762);
	}
	if (ret) {
		FTS_ERROR("data write(addr:%x) fail,status:%x,ret:%d",
			  txbuf[0], rxbuf[3], ret);
		ret = -EIO;
	}
out:
	if (len > 256) {
		if (txbuf)
			kfree(txbuf);
		if (rxbuf)
			kfree(rxbuf);
	}
	__const_udelay(644762);
	mutex_unlock(&fts_data->bus_lock);
	return ret;
}

/* fts_spi_buf_show helper (inlined into fts_read; __func__="fts_spi_buf_show"). */
static void fts_spi_buf_show(u8 *data, u32 len)
{
	if (!data) {
		FTS_ERROR("data/datalen is invalid");
		return;
	}
	char *hexbuf;
	u32 i;
	int off = 0;

	hexbuf = kmalloc(1024, GFP_KERNEL);
	if (!hexbuf) {
		FTS_ERROR("tmpbuf zalloc fail");
		return;
	}
	for (i = 0; i < len; i++)
		off += snprintf(hexbuf + off, 1024 - off, "%02X ", data[i]);
	FTS_DEBUG("%s", hexbuf);
	kfree(hexbuf);
}

/* fts_read — DWARF decl_line 249. C_ASM_SEMANTIC (1552/1636B): arg checks/
 * buffers/6B header/spi_sync/3× retry/CRC16/compare/fts_spi_buf_show hex-dump.
 * 84B=codegen (ref reloads __func__ 83movk/66, inlines fts_spi_buf_show vs call). §SEMANTIC-19. */
int fts_read(u8 *cmd, u32 cmdlen, u8 *data, u32 datalen)
{
	int ret;
	u32 len;
	u8 *txbuf;
	u8 *rxbuf;

	if (!cmd || !cmdlen || !data || !datalen) {
		FTS_ERROR("cmd/cmdlen/data/datalen is invalid");
		return -EINVAL;
	}
	len = datalen + fts_data->dummy_byte + 6;
	mutex_lock(&fts_data->bus_lock);
	if (len > 256) {
		txbuf = __kmalloc(len, GFP_KERNEL);
		if (!txbuf) {
			FTS_ERROR("txbuf malloc fail");
			ret = -ENOMEM;
			goto out;
		}
		rxbuf = __kmalloc(len, GFP_KERNEL);
		if (!rxbuf) {
			FTS_ERROR("rxbuf malloc fail");
			ret = -ENOMEM;
			kfree(txbuf); /* REF frees txbuf on rxbuf fail (F2.12) */
			goto out;
		}
	} else {
		txbuf = fts_data->bus_tx_buf;
		rxbuf = fts_data->bus_rx_buf;
		memset(txbuf, 0, 256);
		memset(rxbuf, 0, 256);
	}
	txbuf[0] = cmd[0];
	txbuf[1] = 0xa0; /* REF read header byte1 (F2.12 binary proof) */
	txbuf[2] = datalen >> 8;
	txbuf[3] = datalen;
	/* REF copies no cmd payload into txbuf (F2.12 binary proof) */
	{
		int retry;
		ret = -EIO;
		for (retry = 0; retry < 3; retry++) {
			u16 crc = 0xffff;
			u32 i;
			ret = fts_spi_transfer(txbuf, rxbuf, len);
			if (ret) {
				/* helper already printed spi_sync fail (F2.12) */
				FTS_DEBUG("data read(addr:%x) retry:%d", cmd[0], retry);
				__const_udelay(644762);
				continue;
			}
			if ((rxbuf[3] & 0xa0)) {
				FTS_DEBUG("data read(addr:%x) status:%x,retry:%d,ret:%d",
					  cmd[0], rxbuf[3], retry, ret);
				__const_udelay(644762);
				ret = -EIO;
				continue;
			}
			memcpy(data, rxbuf + 7, datalen);
			for (i = 0; i < datalen; i++) { /* REF CRC over rxbuf+7 (F2.12) */
				int j;
				crc ^= rxbuf[7 + i];
				for (j = 0; j < 8; j++)
					crc = (crc & 1) ? (crc >> 1) ^ 0x8408 : (crc >> 1); /* stock poly 0x8408 (mov w23,#33800) */
			}
			if (crc == ((rxbuf[7 + datalen + 1] << 8) | rxbuf[7 + datalen])) {
				ret = 0;
				break;
			}
			/* CRC fail (stock): dump guarded by data/datalen validity */
			if (data && datalen + 2 >= 1)
				fts_spi_buf_show(rxbuf + 7,
						 (datalen + 2 < 256) ? (datalen + 2) : 256);
			FTS_DEBUG("data read(addr:%x) crc abnormal,retry:%d",
				  cmd[0], retry);
			__const_udelay(644762);
			ret = -EIO;
		}
	}
	if (ret) {
		FTS_ERROR("data read(addr:%x) %s,status:%x,ret:%d",
			  cmd[0], "crc abnormal", rxbuf[3], ret);
		ret = -EIO;
	}
	if (len > 256) {
		kfree(txbuf);
		kfree(rxbuf);
	}
	__const_udelay(644762);
	mutex_unlock(&fts_data->bus_lock);
	return ret;
out:
	__const_udelay(644762);
	mutex_unlock(&fts_data->bus_lock);
	return ret;
}
