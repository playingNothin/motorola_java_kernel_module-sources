/*
 * vdsp_smem.h - P352CE (Moto G20) variant, reconstructed from stock DWARF
 *   (canonical anchor) + genuine Cadence ud710 header for the non-varying parts.
 * VARIANT NOTE: stock vdsp_mem_ops has mem_kmap_userbuf/mem_kunmap_userbuf at
 *   0x30/0x38 (DWARF), which the ud710_bsp variant lacks. Layout below matches
 *   the stock DWARF byte-for-byte (vdsp_mem_desc ops@0x58, vdsp_mem_ops size 0x68).
 */
#ifndef VDSP_SMEM_H
#define VDSP_SMEM_H

#include <linux/types.h>
#include <linux/sprd_iommu.h>
#include <linux/sprd_ion.h>
#include "ion.h"

#define CB_MSG	0
#define CB_MAX	3

typedef phys_addr_t (*mem_cb_t)(void *);

enum {
	IOMMU_MSTI = 0,
	IOMMU_MSTD,
	IOMMU_IDMA,
	IOMMU_VDMA,
	IOMMU_ALL,
};

struct ion_buf {
	struct device *dev;
	int mfd[3];
	unsigned int num; /*valid buf num,max 3*/
	struct sg_table *table[3];
	void *buf[3];
	size_t size[3];
	unsigned long addr_k[3];
	unsigned long iova[3];
	struct dma_buf *dmabuf_p[3];
	unsigned int offset[3];
	unsigned long addr_p[3];
};

struct vdsp_mem_ops;
struct vdsp_mem_desc {
	struct device *dev;                /* 0x00 */
	mem_cb_t  cb_func[CB_MAX];         /* 0x08 */
	void *    cb_args[CB_MAX];         /* 0x20 */
	struct mutex iommu_lock;           /* 0x38 */
	struct vdsp_mem_ops *ops;          /* 0x58 */
};

struct vdsp_mem_ops {
	int (*ctx_init)(struct vdsp_mem_desc *ctx);                            /* 0x00 */
	int (*ctx_deinit)(struct vdsp_mem_desc *ctx);                          /* 0x08 */
	int (*mem_alloc)(struct vdsp_mem_desc *ctx, struct ion_buf *ion_buf, int heap_type, size_t size); /* 0x10 */
	int (*mem_free)(struct vdsp_mem_desc *ctx, struct ion_buf *buf_info);  /* 0x18 */
	int (*mem_kmap)(struct vdsp_mem_desc *ctx, struct ion_buf *buf_info);  /* 0x20 */
	int (*mem_kunmap)(struct vdsp_mem_desc *ctx, struct ion_buf *buf_info);/* 0x28 */
	int (*mem_kmap_userbuf)(struct ion_buf *buf_info);             /* 0x30  (P352CE) */
	int (*mem_kunmap_userbuf)(struct ion_buf *buf_info);           /* 0x38  (P352CE) */
	int (*mem_iommu_map)(struct vdsp_mem_desc *ctx, struct ion_buf *pfinfo, int idx); /* 0x40 */
	int (*mem_iommu_unmap)(struct vdsp_mem_desc *ctx, struct ion_buf *pfinfo, int idx);/* 0x48 */
	int (*mem_get_ionbuf)(struct vdsp_mem_desc *ctx, struct ion_buf *pfinfo); /* 0x50 */
	int (*mem_register_callback)(struct vdsp_mem_desc *ctx, unsigned int idx, mem_cb_t cb, void *arg); /* 0x58 */
	int (*mem_unregister_callback)(struct vdsp_mem_desc *ctx, unsigned int idx); /* 0x60 */
};

struct vdsp_mem_desc *get_vdsp_mem_ctx_desc(struct device *dev);

#endif /* VDSP_SMEM_H */