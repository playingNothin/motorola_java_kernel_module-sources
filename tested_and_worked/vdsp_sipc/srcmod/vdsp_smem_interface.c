/*
 * vdsp_smem_interface.c - TU1 of vdsp_sipc (Cadence uipc/sipc).
 * Reconstructed by hand, function-by-function, against approved assembly
 *   K2_OUT/modules/vdsp_sipc/vdsp_smem_interface.S (READ-ONLY reference).
 * Types from stock DWARF (canonical anchor). Each function is a guarded
 * dispatch through ctx->ops-><member>; NULL ctx/ops/member -> return -1.
 */
#include <linux/module.h>
#include "vdsp_smem.h"

int vdsp_share_mem_alloc(struct vdsp_mem_desc *ctx, struct ion_buf *ion_buf, int heap_type, size_t size)
{
	int ret;

	if (ctx && ctx->ops && ctx->ops->mem_alloc)
		ret = ctx->ops->mem_alloc(ctx, ion_buf, heap_type, size);
	else
		ret = -1;
	return ret;
}
EXPORT_SYMBOL_GPL(vdsp_share_mem_alloc);

int vdsp_share_mem_free(struct vdsp_mem_desc *ctx, struct ion_buf *ion_buf)
{
	int ret;

	if (ctx && ctx->ops && ctx->ops->mem_free)
		ret = ctx->ops->mem_free(ctx, ion_buf);
	else
		ret = -1;
	return ret;
}
EXPORT_SYMBOL_GPL(vdsp_share_mem_free);

int vdsp_share_mem_kmap(struct vdsp_mem_desc *ctx, struct ion_buf *buf_info)
{
	int ret;

	if (ctx && ctx->ops && ctx->ops->mem_kmap)
		ret = ctx->ops->mem_kmap(ctx, buf_info);
	else
		ret = -1;
	return ret;
}
EXPORT_SYMBOL_GPL(vdsp_share_mem_kmap);

int vdsp_share_mem_unkmap(struct vdsp_mem_desc *ctx, struct ion_buf *buf_info)
{
	int ret;

	if (ctx && ctx->ops && ctx->ops->mem_kunmap)
		ret = ctx->ops->mem_kunmap(ctx, buf_info);
	else
		ret = -1;
	return ret;
}
EXPORT_SYMBOL_GPL(vdsp_share_mem_unkmap);

int vdsp_share_mem_iommu_map(struct vdsp_mem_desc *ctx, struct ion_buf *pfinfo, int idx)
{
	int ret;

	if (ctx && ctx->ops && ctx->ops->mem_iommu_map)
		ret = ctx->ops->mem_iommu_map(ctx, pfinfo, idx);
	else
		ret = -1;
	return ret;
}
EXPORT_SYMBOL_GPL(vdsp_share_mem_iommu_map);

int vdsp_share_mem_iommu_unmap(struct vdsp_mem_desc *ctx, struct ion_buf *pfinfo, int idx)
{
	int ret;

	if (ctx && ctx->ops && ctx->ops->mem_iommu_unmap)
		ret = ctx->ops->mem_iommu_unmap(ctx, pfinfo, idx);
	else
		ret = -1;
	return ret;
}
EXPORT_SYMBOL_GPL(vdsp_share_mem_iommu_unmap);