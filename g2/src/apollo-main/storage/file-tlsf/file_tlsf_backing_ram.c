/* Stock TLSF backing region zeroed by 0x5eda64 before pool creation. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

/* 2.3.2.14: 0xbb800 bytes (tlsf_adapter_init 0x623a68). */
#define FILE_TLSF_BACKING_BYTES G2_FW_SINCE(2, 3, 2, 14, 0xbb800u, 0x70800u)

uint8_t g2_file_tlsf_backing_20208e70[FILE_TLSF_BACKING_BYTES]
    __attribute__((section(".bss.opencfw.fileheap.tlsf.backing"), aligned(16), used));

_Static_assert(sizeof(g2_file_tlsf_backing_20208e70) == FILE_TLSF_BACKING_BYTES,
               "stock TLSF backing extent");
