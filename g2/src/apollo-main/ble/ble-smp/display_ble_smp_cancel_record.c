/* Native Cordio SMP CCB lookup 0x5375fc, cancellation 0x56d188,
 * pairing-failure record update 0x542838. Diagnostic branches retained. */
#include <stdint.h>

extern uint8_t audio_ble_smp_handler_state[]; /* live 0x20070aec */
extern uint8_t audio_ble_smp_database[];      /* live 0x200708ec */
extern const uint8_t *audio_ble_comm_registration_slot; /* live pointer 0x200004b8 */
extern volatile uint8_t audio_ble_trace_level_cell; /* live 0x2007502f */
extern int32_t audio_ble_hci_vendor_compare_44b610(const void *,const void *,uint32_t); /* 0x44b610 bounded strncmp */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern void audio_ble_wsf_trace(const char *,const char *,...);
extern uint8_t *smpDbGetRecord(uint8_t); /* native 0x541fb8 */

static const char err[]="ERR", warn[]="WARN", info[]="INFO";
static const char smp[]="SMP", hci[]="HCI";
static const char sc_main[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-host\\sources\\stack\\smp\\smp_sc_main.c";
static const char db_main[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-host\\sources\\stack\\smp\\smp_db.c";
static const char ccb_name[]="smpCcbByConnId", cancel_name[]="SmpScGetCancelMsgWithReattempt", fail_name[]="SmpDbPairingFailed";
static const char cancel_msg[]="SmpScGetCancelMsgWithReattempt: %d";
static const char fail_msg[]="SmpDbPairingFailed: connId: %d";

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22: the level-1 trace arm also emits a rate-limited compact record (message as both
 * strings, header 0x04000000 | nargs << 22). That is the only change in
 * 2.2.9.22 SmpScGetCancelMsgWithReattempt 0x584f58..0x5850f4 and SmpDbPairingFailed 0x55a554..0x55a692
 * (ndiff vs 8.4: the L1 compact arm and register allocation; lines 0x248 / 0x14d unchanged). */
extern uint8_t compress_log_rate_allow_43d760(void);
extern uint32_t compress_log_output(uint32_t,const char *,const char *,...);
#define SMP_COMPACT_OK(level) ((level)==1u && ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u) && \
                               compress_log_rate_allow_43d760()!=0u)
#endif
static uint32_t cmp(const char *a,const char *b,uint32_t n) {
    return (uint32_t)audio_ble_hci_vendor_compare_44b610(a,b,n);
}
static void diagnostic(uint8_t severity,const char *path,const char *name,
                       uint32_t line,const char *msg,uint32_t value) {
    const char *tag=severity==2u?warn:info;
    uint8_t level=0u;
    if(audio_ble_trace_level_cell!=0u && cmp(tag,err,3u)==0u)level=1u;
    else if(audio_ble_trace_level_cell!=0u && cmp(tag,warn,4u)==0u)level=2u;
    else if(audio_ble_trace_level_cell!=0u && cmp(tag,info,4u)==0u)level=3u;
    else if(audio_ble_trace_level_cell!=0u)level=4u;
    if(level!=0u) {
        if(audio_log_flags()&2u)
            audio_log_extended(level,smp,path,name,line,msg,value);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        if(SMP_COMPACT_OK(level))(void)compress_log_output(0x04400000u,msg,msg,value);
#endif
    } else {
        /* Native disabled-policy branch tests SMP versus HCI before WsfTrace. */
        if(audio_ble_trace_level_cell==0u || cmp(smp,hci,3u)!=0u)
            audio_ble_wsf_trace(tag,msg,value);
    }
}

extern uint8_t *smpCcbByConnId(uint8_t conn); /* opencfw U5: now provided by the Cordio unit */
void SmpDbPairingFailed(uint8_t conn) {
    uint8_t *record=smpDbGetRecord(conn);
    diagnostic(3u,db_main,fail_name,0x14du,fail_msg,conn);
    __builtin_memcpy(record+0x10u,audio_ble_comm_registration_slot+0x10u,4u);
}
void SmpScGetCancelMsgWithReattempt(uint8_t conn,void *packet,uint8_t reason) {
    uint8_t *ccb=smpCcbByConnId(conn);
    uint8_t *message=(uint8_t *)packet;
    diagnostic(3u,sc_main,cancel_name,0x248u,cancel_msg,ccb[0x42u]);
    ccb[0x42u]=(uint8_t)(ccb[0x42u]+1u);
    message[0]=conn;message[1]=0u;message[3]=reason;
    SmpDbPairingFailed(conn);
    message[2]=ccb[0x42u]==audio_ble_comm_registration_slot[7u]?0x0du:3u;
}
