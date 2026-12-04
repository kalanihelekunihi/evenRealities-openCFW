/* Native SVC_FlashDBBlobWrite 0x5411f2. Database rows need final placement. */
#include <stdint.h>
#include "g2_fw_version.h"
extern uint8_t g2_flashdb_db_rows[]; /* native RAM base 0x2005dffc */
extern uint32_t g2_flashdb_candidate_tick(void); /* native 0x4490cc */
extern int32_t audio_flashdb_blob_store(void *,const char *,const void *); /* 0x54503a */
#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 row 0x546df6: a failed store is logged and traced (rate-limited, 0x546a70). */
extern void flashdb_trace_kv_error_546a70(uint32_t error);
extern uint32_t g2_flashdb_candidate_flags(void);
extern void g2_flashdb_candidate_log(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t audio_log_simple(uint32_t,const char *,const char *,...);
static const char blob_module[]="db.api";
static const char blob_file[]="D:\\01_workspace\\s200_ap510b_iar_git\\platform\\service\\flashDB\\db_api\\service_db_api.c";
static const char blob_function[]="SVC_FlashDBBlobWrite";
static const char blob_fail[]="set the %s value fail, ret = %d\n";              /* 2.2.7.14 ROM 0x761714 */
static const char blob_fail_short[]="[db.api]set the %s value fail, ret = %d\n";   /* 2.2.7.14 ROM 0x74ae98 */
#endif

struct audio_flashdb_blob_request {
    const void *data;
    uint32_t length;
};

/* Stock 0x5411F2 (SVC_FlashDBBlobWrite) */
int32_t audio_flashdb_blob_write(uint32_t index,const char *key,const void *data,uint16_t length) {
    (void)g2_flashdb_candidate_tick();
    struct audio_flashdb_blob_request request={data,(uint32_t)length};
    void *db=g2_flashdb_db_rows+((index&255u)*0x8acu);
    int32_t result=audio_flashdb_blob_store(db,key,&request);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    if(result!=0) {
        if(g2_flashdb_candidate_flags()&2u)
            g2_flashdb_candidate_log(1u,blob_module,blob_file,blob_function,284u,blob_fail,key,result);
        if((g2_flashdb_candidate_flags()&1u)||(g2_flashdb_candidate_flags()&4u))
            (void)audio_log_simple(0x04800000u,blob_fail_short,blob_fail_short,key,result);
        flashdb_trace_kv_error_546a70((uint32_t)result);
    }
#endif
    (void)g2_flashdb_candidate_tick();
    return -result;
}
