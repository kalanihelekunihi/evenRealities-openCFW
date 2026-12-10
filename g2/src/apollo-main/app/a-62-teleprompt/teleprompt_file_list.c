/* Teleprompt file list cache, stock
 * D:\01_workspace\s200_ap510b_iar_git\app\gui\teleprompt\teleprompt_file_list.c.
 * Native 0x58bce0..0x58bd86; literal pool 0x58bd88..0x58bda7.
 *
 * Holds the last FileList message from the phone: u16 file_count followed
 * by 0xc4-byte items (u16 name_len, name[0x42], title[0x80]); 0xf52 bytes
 * is room for 20 items. */
#include <stddef.h>
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include "g2_teleprompt_page_data.h"

#if G2_FW_AT_LEAST(2, 3, 2, 14)
/* 2.3.2.14: the list lives on the file heap while the app runs (teleprompt_file_list_alloc 0x5b5754,
 * teleprompt_file_list_free 0x5b57d0); pointer RAM 0x20078034. */
static uint8_t *g2_teleprompt_file_list;
#else
static uint8_t g2_teleprompt_file_list[G2_TELEPROMPT_FILE_LIST_SIZE] __attribute__((aligned(4))); /* RAM 0x201093d4 */
#endif

extern void *aeabi_memset_43c0e4(void *dst, uint32_t len, int32_t value);
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len); /* 0x439be4 memcpy */
extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
extern void *file_heap_allocate(uint32_t size); /* 2.3.2.14 0x47ec6a */
extern void file_heap_free(void *buffer);       /* 2.3.2.14 0x47ecae */
extern uint32_t ulSetInterruptMask(void);       /* 2.3.2.14 0x63322c */
#endif

static const char module_tag[] = "teleprompt.file"; /* ROM 0x789720 */
static const char source_file[] = G2_STOCK_ROOT "\\app\\gui\\teleprompt\\teleprompt_file_list.c"; /* ROM 0x6f0088 */
static const char fn_update[] = "teleprompt_file_list_update"; /* ROM 0x772a40 */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
static const char fn_alloc[] = "teleprompt_file_list_alloc"; /* 2.3.2.14 ROM 0x7ce214 */
static const char alloc_failed[] = "file list allocation failed: bytes=%u"; /* 2.3.2.14 ROM 0x7a570c */
static const char alloc_failed_c[] = "[teleprompt.file]file list allocation failed: bytes=%u"; /* 2.3.2.14 ROM 0x772880 */
static const char list_null[] = "file list unavailable"; /* 2.3.2.14 ROM 0x7d9ed4 */
static const char list_null_c[] = "[teleprompt.file]file list unavailable"; /* 2.3.2.14 ROM 0x7a5734 */
#else
static const char list_null[] = "file_list is NULL"; /* ROM 0x783dfc */
static const char list_null_c[] = "[teleprompt.file]file_list is NULL"; /* ROM 0x75abb4 */
#endif
static const char list_updated[] = "file_list updated: file_count=%d"; /* ROM 0x75abd8 */
static const char list_updated_c[] = "[teleprompt.file]file_list updated: file_count=%d"; /* ROM 0x72e560 */

#if G2_FW_AT_LEAST(2, 3, 2, 14)
/* 2.3.2.14 0x5b5754 (new): allocate and zero the list once. Allocation failure is fatal: mask
 * interrupts and fault on a write to 0xffffffff (0x5b57b2..0x5b57be). Always returns 1. */
uint8_t teleprompt_file_list_alloc(void)
{
    if (g2_teleprompt_file_list == NULL) {
        g2_teleprompt_file_list = file_heap_allocate(G2_TELEPROMPT_FILE_LIST_SIZE);
        if (g2_teleprompt_file_list == NULL) {
            if (audio_log_flags() & 2u)
                audio_log_extended(1u, module_tag, source_file, fn_alloc, 18u, alloc_failed,
                                   (uint32_t)G2_TELEPROMPT_FILE_LIST_SIZE);
            if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
                (void)compress_log_output(0x04400000u, alloc_failed_c, alloc_failed_c,
                                          (uint32_t)G2_TELEPROMPT_FILE_LIST_SIZE);
        }
        if (g2_teleprompt_file_list == NULL) {
            (void)ulSetInterruptMask();
            *(volatile uint32_t *)(uintptr_t)0xffffffffu = 0u;
            for (;;) {
            }
        }
        (void)aeabi_memset_43c0e4(g2_teleprompt_file_list, G2_TELEPROMPT_FILE_LIST_SIZE, 0);
    }
    return 1u;
}

/* 2.3.2.14 0x5b57d0 (new) */
void teleprompt_file_list_free(void)
{
    file_heap_free(g2_teleprompt_file_list);
    g2_teleprompt_file_list = NULL;
}

/* 2.3.2.14 0x5b57e0: 0 (line 35, "file list unavailable") without a source or a list, else 1. */
#define FL_UPDATE_RET uint8_t
#define FL_UPDATE_FAIL 0u
#define FL_UPDATE_OK 1u
#define FL_UNAVAILABLE(src) ((src) == NULL || g2_teleprompt_file_list == NULL)
#else
#define FL_UPDATE_RET void
#define FL_UPDATE_FAIL
#define FL_UPDATE_OK
#define FL_UNAVAILABLE(src) ((src) == NULL)
#endif

FL_UPDATE_RET teleprompt_file_list_update(const void *file_list)
{
    if (FL_UNAVAILABLE(file_list)) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module_tag, source_file, fn_update, G2_FW_SINCE(2, 3, 2, 14, 35u, 0x0eu), list_null);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x04000000u, list_null_c, list_null_c);
        return FL_UPDATE_FAIL;
    }
    (void)audio_queue_copy_bytes(g2_teleprompt_file_list, file_list, G2_TELEPROMPT_FILE_LIST_SIZE);
    uint32_t count = *(const uint16_t *)file_list;
    if (audio_log_flags() & 2u)
        audio_log_extended(4u, module_tag, source_file, fn_update, G2_FW_SINCE(2, 3, 2, 14, 40u, 0x13u), list_updated, count);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x10400000u, list_updated_c, list_updated_c, count);
    return FL_UPDATE_OK;
}

const void *teleprompt_file_list_get(void)
{
    return g2_teleprompt_file_list;
}

/* 2.3.2.14 0x5b5882: only when the list is allocated. */
void teleprompt_file_list_reset(void)
{
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    if (g2_teleprompt_file_list != NULL)
#endif
        (void)aeabi_memset_43c0e4(g2_teleprompt_file_list, G2_TELEPROMPT_FILE_LIST_SIZE, 0);
}
