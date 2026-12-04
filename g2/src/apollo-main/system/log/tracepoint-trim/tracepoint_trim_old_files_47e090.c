/* Stock Main 0x47e090: keep fewer than four tracepoint files before creation. */
#include <stdint.h>
#include "g2_fw_version.h"

extern int32_t audio_tracepoint_list_files_47deb4(void *);
extern void audio_tracepoint_format_pull_path_47de0a(char *,uint32_t,uint32_t);
extern int32_t audio_tracepoint_storage_unlink_47498c(const char *);

#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern void ble_diag_buf_class(uint8_t cls); /* 2.2.7.14 0x4bac24 */
#endif
int32_t audio_tracepoint_trim_old_files_47e090(void) {
    struct {
        int32_t count;
        uint32_t oldest_sequence;
        uint32_t reserved;
        char path[64];
    } state;
    for(;;) {
        int32_t status=audio_tracepoint_list_files_47deb4(&state);
        if(status!=0) return status;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        if(state.count<8) return 0; /* 2.2.7.14 0x47ee38: keep up to eight files */
#else
        if(state.count<4) return 0;
#endif
        audio_tracepoint_format_pull_path_47de0a(state.path,64u,
                                                 state.oldest_sequence);
        if(audio_tracepoint_storage_unlink_47498c(state.path)!=0) return -5;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        ble_diag_buf_class(0u); /* 0x4bac24: count the dropped file */
#endif
    }
}
