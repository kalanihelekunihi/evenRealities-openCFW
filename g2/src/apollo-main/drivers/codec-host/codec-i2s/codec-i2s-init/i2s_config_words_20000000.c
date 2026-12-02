/* I2S configuration and DMA descriptor initialized from the official
 * Apollo Main low-RAM record. The config's +0x24 word changes at runtime.
 *
 * Stock keeps these at fixed RAM addresses: config 0x20000000, data format
 * 0x20000728, IO signal config 0x20073ff0 (a zero-initialised DTCM cell),
 * transfer descriptor 0x20000740 with RX ping/pong buffers 0x20364e18 and
 * 0x20365a98 (800 words each). Under GNU ld none of those addresses belong to
 * these objects (the C image has audio_terminal_tx_staging at 0x20000728, the
 * BLE WSF thread stack at 0x20073ff0 and other SSRAM objects at 0x20364e18),
 * so the pointers are link-time symbol addresses here instead of stock
 * literals. Values are unchanged. */
#include <stdint.h>

typedef struct {
    uint8_t mode;               /* +0x00 0 = slave */
    uint8_t xfer;               /* +0x01 0 = RX */
    uint8_t pad_02[2];
    uint32_t clock;             /* +0x04 0x20b */
    uint32_t div3;              /* +0x08 */
    uint32_t pad_0c;
    uint32_t nco_div[2];        /* +0x10 f64NcoDiv = 0.0 */
    uint32_t asrc;              /* +0x18 */
    const void *data_format;    /* +0x1c */
    const void *io_signal;      /* +0x20 */
    const void *transfer;       /* +0x24 set at runtime */
} g2_i2s_config_image_t;

typedef struct {
    uint8_t phase;              /* +0x00 0 = single phase */
    uint8_t pad_01[3];
    uint32_t channels_phase1;   /* +0x04 2 */
    uint32_t channels_phase2;   /* +0x08 0 */
    uint8_t channel_len_phase1; /* +0x0c 5 = 32-bit */
    uint8_t channel_len_phase2; /* +0x0d */
    uint8_t pad_0e[2];
    uint32_t data_delay;        /* +0x10 1 */
    uint8_t sample_len_phase1;  /* +0x14 2 = 16-bit */
    uint8_t sample_len_phase2;  /* +0x15 */
    uint8_t justify;            /* +0x16 0 */
    uint8_t pad_17;
} g2_i2s_data_format_image_t;

typedef struct {
    uint32_t rx_target;         /* +0x00 ping */
    uint32_t rx_target_reverse; /* +0x04 pong */
    uint32_t rx_total_count;    /* +0x08 words per block */
    uint32_t tx_target;
    uint32_t tx_target_reverse;
    uint32_t tx_total_count;
} g2_i2s_transfer_image_t;

_Static_assert(sizeof(g2_i2s_config_image_t) == 40, "I2S config selected access extent");
_Static_assert(sizeof(g2_i2s_data_format_image_t) == 24, "I2S data format extent");
_Static_assert(sizeof(g2_i2s_transfer_image_t) == 24, "I2S DMA descriptor extent");

#define G2_CODEC_I2S_RX_WORDS 800u

/* Stock 0x20364e18 / 0x20365a98: contiguous RX ping and pong blocks. */
__attribute__((aligned(32), used))
uint32_t g2_codec_i2s_rx_buffer[2u * G2_CODEC_I2S_RX_WORDS];

/* Stock 0x20073ff0: zero-initialised IO signal configuration. */
__attribute__((aligned(4), used))
uint32_t g2_codec_i2s_io_signal[8];

/* Stock 0x20000728. */
__attribute__((section(".data.opencfw.codec.i2s_data_format"), aligned(4), used))
const g2_i2s_data_format_image_t g2_codec_i2s_data_format = {
    .phase = 0u,
    .channels_phase1 = 2u,
    .channels_phase2 = 0u,
    .channel_len_phase1 = 5u,
    .channel_len_phase2 = 0u,
    .data_delay = 1u,
    .sample_len_phase1 = 2u,
    .sample_len_phase2 = 0u,
    .justify = 0u,
};

/* Stock 0x20000000. */
__attribute__((section(".data.opencfw.codec.i2s_config_base"), aligned(4), used))
g2_i2s_config_image_t g2_codec_i2s_config_base = {
    .mode = 0u,
    .xfer = 0u,
    .clock = 0x20bu,
    .div3 = 0u,
    .asrc = 0u,
    .data_format = &g2_codec_i2s_data_format,
    .io_signal = g2_codec_i2s_io_signal,
    .transfer = 0,
};

/* Stock 0x20000740. */
__attribute__((section(".data.opencfw.codec.i2s_dma_descriptor"), aligned(4), used))
g2_i2s_transfer_image_t g2_codec_i2s_dma_descriptor = {
    .rx_target = (uint32_t)(uintptr_t)&g2_codec_i2s_rx_buffer[0],
    .rx_target_reverse = (uint32_t)(uintptr_t)&g2_codec_i2s_rx_buffer[G2_CODEC_I2S_RX_WORDS],
    .rx_total_count = G2_CODEC_I2S_RX_WORDS,
};
