#include <stdint.h>
#include <stdarg.h>
#include "../../../../include/g2_fw_version.h"

extern int32_t audio_log_policy(uint32_t mask);
extern int32_t audio_log_lock(void *state, uint32_t timeout);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t audio_log_format(uint32_t token, const char *copy, va_list args);
extern void *xTaskGetCurrentTaskHandle(void);            /* 0x44cb58 */
extern void *volatile g2_clog_owner_task;                /* RAM 0x20076610 */
extern void *volatile g2_clog_tail_log_task;             /* RAM 0x20076614 */
extern uint32_t compress_log_flush_request_43d23a(uint8_t urgent);
#else
extern void audio_log_format(uint32_t token, const char *copy, va_list args);
#endif
extern void audio_log_unlock(void *state);
extern void *audio_log_lock_state;

/* Same native 0x43ce9e entry as audio_log_simple. Complete local control flow of stock 0x43ce9e. Lower policy, lock,
 * formatter, unlock and RAM state remain separate source contracts. */
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
uint32_t compressed_log_output(uint32_t mask, const char *format, const char *copy, ...) {
    if (audio_log_policy(mask) != 0) return 0;
    uint32_t ipsr;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    if (ipsr || !audio_log_lock_state) return 0;
    uint32_t token = (mask & 0xffc00000u) | ((uint32_t)(uintptr_t)format & 0x003fffffu);
    void *state = audio_log_lock_state;
    if (audio_log_lock(state, 500) == 1) {
        va_list args;
        va_start(args, copy);
        audio_log_format(token, copy, args);
        va_end(args);
        audio_log_unlock(audio_log_lock_state);
    }
    return 0;
}
#else
/* 2.2.9.22 0x43CFF4: logs from the task currently draining the ring are dropped; a queued
 * urgent record asks for a (rate-limited) flush unless the latch logger itself wrote it. */
uint32_t compressed_log_output(uint32_t mask, const char *format, const char *copy, ...) {
    if (audio_log_policy(mask) != 0) return 0;
    uint32_t ipsr;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    if (ipsr || !audio_log_lock_state) return 0;
    void *owner = g2_clog_owner_task;
    if (owner == xTaskGetCurrentTaskHandle()) return 0;
    uint32_t token = (mask & 0xffc00000u) | ((uint32_t)(uintptr_t)format & 0x003fffffu);
    uint8_t result = 0u;
    if (audio_log_lock(audio_log_lock_state, 500) == 1) {
        va_list args;
        va_start(args, copy);
        result = audio_log_format(token, copy, args);
        va_end(args);
        audio_log_unlock(audio_log_lock_state);
    }
    if ((result & 3u) == 3u) {
        void *tail = g2_clog_tail_log_task;
        if (tail != xTaskGetCurrentTaskHandle())
            (void)compress_log_flush_request_43d23a(0u);
    }
    return 0;
}

/* 2.2.9.22 0x43D090: compact log that must reach flash (reset/shutdown paths). Unlike
 * 0x43CFF4 it also logs from the draining task, and a queued record always requests an
 * urgent flush; returns that request's sequence number (0 when nothing was queued). */
uint32_t compressed_log_output_urgent_43d090(uint32_t mask, const char *format, const char *copy, ...) {
    if (audio_log_policy(mask) != 0) return 0;
    uint32_t ipsr;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    if (ipsr || !audio_log_lock_state) return 0;
    uint32_t token = (mask & 0xffc00000u) | ((uint32_t)(uintptr_t)format & 0x003fffffu);
    uint8_t result = 0u;
    if (audio_log_lock(audio_log_lock_state, 500) == 1) {
        va_list args;
        va_start(args, copy);
        result = audio_log_format(token, copy, args);
        va_end(args);
        audio_log_unlock(audio_log_lock_state);
    }
    if ((result & 1u) == 0u) return 0;
    return compress_log_flush_request_43d23a(1u);
}
#endif
