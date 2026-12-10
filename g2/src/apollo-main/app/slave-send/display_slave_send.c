/* Apollo display sender wrappers 0x4441ec, 0x4442d0, 0x4443cc, 0x4444b8.
 * The queue, mutex, and ring cells are initialized by service_prepare0.c.
 * 2.2.8.4: display_startup 0x444208, display_refresh 0x4442ec, display_close
 * 0x4443e4, display_close_all 0x4444d0 (tail 0x44454a); only the log line
 * numbers moved (+2). */
#include <stdint.h>

extern void *g2_display_queue;
extern void *g2_display_sender_mutex;
extern uint32_t g2_display_ring[5];
extern int32_t audio_file_mutex_acquire(void *,uint32_t);
extern int32_t audio_file_mutex_release(void *);
extern uint32_t audio_uart_input_ring_write(void *,const void *,uint32_t);
extern int32_t audio_cmsis_queue_put(void *,const void *,uint8_t,uint32_t);
extern int32_t audio_ble_hci_boot_log_4733ee(const void *,...);
extern void audio_delay_scheduler_assert(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="display_thread";
static const char source[]=G2_STOCK_ROOT "\\framework\\sync\\display_thread.c";
static const char long_message[]="send data length more than %d Byte,can't load it,exit ...";
static const char compact_message[]="[display_thread]send data length more than %d Byte,can't load it,exit ...";
static const char start_failure[]="message queue send failed";
static const char refresh_failure[]="reflash :message queue send failed";
static const char close_failure[]="close: message queue send failed";

static int32_t send_display(uint8_t kind,uint32_t id,const void *payload,
                            uint32_t bytes,const char *function,
                            uint32_t line,const char *failure)
{
    if(bytes>0x2800u) {
        uint32_t level=audio_log_flags();
        if((level&2u)!=0u)
            audio_log_extended(2u,module,source,function,line,long_message,0x2800u);
        level=audio_log_flags();
        if((level&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08400000u,compact_message,
                                        compact_message,0x2800u);
        return -1;
    }
    uint32_t notice[3]={kind,id,bytes};
    (void)audio_file_mutex_acquire(g2_display_sender_mutex,UINT32_MAX);
    (void)audio_uart_input_ring_write(g2_display_ring,payload,bytes);
    (void)audio_file_mutex_release(g2_display_sender_mutex);
    if(audio_cmsis_queue_put(g2_display_queue,notice,0u,1000u)!=0) {
        (void)audio_ble_hci_boot_log_4733ee(failure);
        audio_delay_scheduler_assert();
        for(;;) __asm volatile("nop");
    }
    return 0;
}

/* Stock 0x4441EC (display_startup) */
int32_t audio_uart_slave_display_start(uint32_t id,const void *payload,uint32_t bytes)
{
    /* 2.3.0.24 display_startup 0x445e18, display_refresh 0x445efc, display_close 0x445ff4, display_close_all
     * 0x4460e0: same code, log lines +71. */
    /* 2.3.2.14 display_startup 0x445dc4, display_refresh 0x445ea8, display_close 0x445fa0, display_close_all
     * 0x44608c: same code, log lines 1164 / 1194 / 1224 / 1252. */
    return send_display(2u,id,payload,bytes,"display_startup",G2_FW_SINCE(2, 3, 2, 14, 1164u, G2_FW_SINCE(2, 3, 0, 24, 1048u, G2_FW_SINCE(2, 2, 10, 10, 977u, G2_FW_SINCE(2, 2, 9, 22, 0x3a6u, G2_FW_SINCE(2, 2, 8, 4, 0x36fu, 0x36du))))),start_failure);
}
/* Stock 0x4442D0 (display_refresh) */
int32_t audio_uart_slave_display_refresh(uint32_t id,const void *payload,uint32_t bytes)
{
    return send_display(3u,id,payload,bytes,"display_refresh",G2_FW_SINCE(2, 3, 2, 14, 1194u, G2_FW_SINCE(2, 3, 0, 24, 1078u, G2_FW_SINCE(2, 2, 10, 10, 1007u, G2_FW_SINCE(2, 2, 9, 22, 0x3c4u, G2_FW_SINCE(2, 2, 8, 4, 0x38du, 0x38bu))))),refresh_failure);
}
/* Stock 0x4443CC (display_close) */
int32_t audio_uart_slave_display_stop(uint32_t id,const void *payload,uint32_t bytes)
{
    return send_display(5u,id,payload,bytes,"display_close",G2_FW_SINCE(2, 3, 2, 14, 1224u, G2_FW_SINCE(2, 3, 0, 24, 1108u, G2_FW_SINCE(2, 2, 10, 10, 1037u, G2_FW_SINCE(2, 2, 9, 22, 0x3e2u, G2_FW_SINCE(2, 2, 8, 4, 0x3abu, 0x3a9u))))),close_failure);
}
/* Stock 0x4444B8 (display_close_all) */
int32_t audio_uart_slave_display_control(const void *payload,uint32_t bytes)
{
    return send_display(8u,0u,payload,bytes,"display_close_all",G2_FW_SINCE(2, 3, 2, 14, 1252u, G2_FW_SINCE(2, 3, 0, 24, 1136u, G2_FW_SINCE(2, 2, 10, 10, 1065u, G2_FW_SINCE(2, 2, 9, 22, 0x3feu, G2_FW_SINCE(2, 2, 8, 4, 0x3c7u, 0x3c5u))))),close_failure);
}
