/* Product PDM configuration and descriptor bytes from the authenticated
 * Apollo Main initialized low-RAM record. */
#include <stdint.h>

/* am_hal_pdm_transfer_t: ping, pong, bytes per block. Stock points the
 * descriptors at fixed SSRAM blocks (alternate 0x20377bc0/0x20377e40, 640 B;
 * production 0x20347a00/0x20349300, 6,400 B). Those addresses are not these
 * buffers under GNU ld (production landed inside g2_stock_ram_20279670), so
 * the DMA targets are C-owned buffers resolved at link time instead. */
typedef struct {
    uint32_t target;
    uint32_t target_reverse;
    uint32_t total_count;
} g2_pdm_transfer_image_t;
_Static_assert(sizeof(g2_pdm_transfer_image_t) == 12, "PDM transfer extent");

#define PDM_ALT_BLOCK_BYTES 0x280u
#define PDM_PROD_BLOCK_BYTES 0x1900u

__attribute__((aligned(32), used))
uint32_t g2_pdm_alternate_dma_buffer[2u * PDM_ALT_BLOCK_BYTES / 4u];
__attribute__((aligned(32), used))
uint32_t g2_pdm_production_dma_buffer[2u * PDM_PROD_BLOCK_BYTES / 4u];

#define PDM_DESC(name) \
    __attribute__((section(".data.opencfw.pdm." #name), aligned(4), used)) \
    g2_pdm_transfer_image_t g2_pdm_##name

#define PDM_DATA(name, extent) \
    __attribute__((section(".data.opencfw.pdm." #name), aligned(4), used)) \
    uint8_t g2_pdm_##name[extent]

PDM_DATA(alternate_config, 28) = {
    0x01, 0x0e, 0x09, 0x09, 0x00, 0x00, 0x00, 0x00,
    0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x02, 0x02, 0x01, 0x01,
    0x00, 0x00, 0x00, 0x00
};
PDM_DESC(alternate_descriptor) = {
    .target = (uint32_t)(uintptr_t)&g2_pdm_alternate_dma_buffer[0],
    .target_reverse = (uint32_t)(uintptr_t)&g2_pdm_alternate_dma_buffer[PDM_ALT_BLOCK_BYTES / 4u],
    .total_count = PDM_ALT_BLOCK_BYTES,
};
PDM_DATA(production_config, 28) = {
    0x01, 0x0e, 0x09, 0x09, 0x00, 0x00, 0x00, 0x00,
    0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x02, 0x02, 0x01, 0x01,
    0x00, 0x00, 0x00, 0x00
};
PDM_DESC(production_descriptor) = {
    .target = (uint32_t)(uintptr_t)&g2_pdm_production_dma_buffer[0],
    .target_reverse = (uint32_t)(uintptr_t)&g2_pdm_production_dma_buffer[PDM_PROD_BLOCK_BYTES / 4u],
    .total_count = PDM_PROD_BLOCK_BYTES,
};

_Static_assert(sizeof(g2_pdm_alternate_config) == 28, "alternate config extent");
_Static_assert(sizeof(g2_pdm_alternate_descriptor) == 12, "alternate descriptor extent");
_Static_assert(sizeof(g2_pdm_production_config) == 28, "production config extent");
_Static_assert(sizeof(g2_pdm_production_descriptor) == 12, "production descriptor extent");
