/* Native PrintSmpDbRecord 0x4789b0, authenticated app_db.c log fields. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t audio_ble_privacy_nvm_records[10u*256u];
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern void audio_dump_hex(const char *,uint32_t,const uint8_t *,uint32_t);
static const char module[]="ble.smpdb";
static const char source[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="PrintSmpDbRecord";
#define E0(level,line,msg) do { if(audio_log_flags()&2u) audio_log_extended(level,module,source,function,line,msg); } while(0)
#define E(level,line,msg,...) do { if(audio_log_flags()&2u) audio_log_extended(level,module,source,function,line,msg,__VA_ARGS__); } while(0)
#define C0(flags,msg) do { if((audio_log_flags()&1u)||(audio_log_flags()&4u)) (void)compressed_log_output(flags,msg,msg); } while(0)
#define C(flags,msg,...) do { if((audio_log_flags()&1u)||(audio_log_flags()&4u)) (void)compressed_log_output(flags,msg,msg,__VA_ARGS__); } while(0)
static uint16_t half(const uint8_t *p) { return *(const uint16_t *)(const void *)p; }
static uint32_t word(const uint8_t *p) { return *(const uint32_t *)(const void *)p; }
/* Stock 0x4789B0 (PrintSmpDbRecord; TSV FUN_004789b0). 2.2.7.14 0x479860 (TSV row
 * 0x479aee): same body and record layout, every log line moved down 0x22.
 * 2.2.9.22 0x47f784..0x4801ee (TSV row 0x47FBDA is mid-body): same body vs 2.2.8.4 0x479884,
 * every log line +26 (0x1a); the stock null-row branch (line 215/241) is unreachable here.
 * 2.2.10.10 0x480a4c: body unchanged, every line +2 (245 -> 247 ... 311 -> 313). */
void audio_ble_privacy_dump_row(uint8_t *ignored,uint8_t index) {
    (void)ignored;
    const uint8_t *row=audio_ble_privacy_nvm_records+(uint32_t)index*256u;
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 247u, G2_FW_SINCE(2, 2, 9, 22, 0xf5u, G2_FW_SINCE(2, 2, 7, 14, 0xdbu, 0xb9u))),"===== Device Database Record[%d] =====",index);
    C(0x10400000u,"[ble.smpdb]===== Device Database Record[%d] =====",index);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 251u, G2_FW_SINCE(2, 2, 9, 22, 0xf9u, G2_FW_SINCE(2, 2, 7, 14, 0xdfu, 0xbdu))),"Peer Address  : %02X:%02X:%02X:%02X:%02X:%02X",row[5],row[4],row[3],row[2],row[1],row[0]);
    C(0x11800000u,"[ble.smpdb]Peer Address  : %02X:%02X:%02X:%02X:%02X:%02X",row[5],row[4],row[3],row[2],row[1],row[0]);
    const char *type=row[6]==0u?"Public":(row[6]==1u?"Random":"Unknown");
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 255u, G2_FW_SINCE(2, 2, 9, 22, 0xfdu, G2_FW_SINCE(2, 2, 7, 14, 0xe3u, 0xc1u))),"Address Type  : %s (%d)",type,row[6]);
    C(0x10800000u,"[ble.smpdb]Address Type  : %s (%d)",type,row[6]);
    const char *in_use=row[0x2fu]?"TRUE":"FALSE";
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 256u, G2_FW_SINCE(2, 2, 9, 22, 0xfeu, G2_FW_SINCE(2, 2, 7, 14, 0xe4u, 0xc2u))),"Record In Use : %s",in_use);
    C(0x10400000u,"[ble.smpdb]Record In Use : %s",in_use);
    const char *valid=row[0x30u]?"TRUE":"FALSE";
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 257u, G2_FW_SINCE(2, 2, 9, 22, 0xffu, G2_FW_SINCE(2, 2, 7, 14, 0xe5u, 0xc3u))),"Record Valid  : %s",valid);
    C(0x10400000u,"[ble.smpdb]Record Valid  : %s",valid);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 258u, G2_FW_SINCE(2, 2, 9, 22, 0x100u, G2_FW_SINCE(2, 2, 7, 14, 0xe6u, 0xc4u))),"Record Timestamp=%lu",word(row+0xc4u));
    C(0x10400000u,"[ble.smpdb]Record Timestamp=%lu",word(row+0xc4u));
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 259u, G2_FW_SINCE(2, 2, 9, 22, 0x101u, G2_FW_SINCE(2, 2, 7, 14, 0xe7u, 0xc5u))),"Key Valid Mask: 0x%02X",row[0x2eu]);
    C(0x10400000u,"[ble.smpdb]Key Valid Mask: 0x%02X",row[0x2eu]);
    const char *added=row[0x31u]?"TRUE":"FALSE";
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 260u, G2_FW_SINCE(2, 2, 9, 22, 0x102u, G2_FW_SINCE(2, 2, 7, 14, 0xe8u, 0xc6u))),"Peer Added to Resolving List: %s",added);
    C(0x10400000u,"[ble.smpdb]Peer Added to Resolving List: %s",added);
    const char *rpa=row[0x32u]?"TRUE":"FALSE";
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 261u, G2_FW_SINCE(2, 2, 9, 22, 0x103u, G2_FW_SINCE(2, 2, 7, 14, 0xe9u, 0xc7u))),"Peer RPA Only : %s",rpa);
    C(0x10400000u,"[ble.smpdb]Peer RPA Only : %s",rpa);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 262u, G2_FW_SINCE(2, 2, 9, 22, 0x104u, G2_FW_SINCE(2, 2, 7, 14, 0xeau, 0xc8u))),"keyValidMask : 0x%02X",row[0x2eu]);
    C(0x10400000u,"[ble.smpdb]keyValidMask : 0x%02X",row[0x2eu]);
    audio_dump_hex("Peer IRK",16u,row+7u,16u);
    audio_dump_hex("Peer CSRK",16u,row+0x1eu,16u);
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 270u, G2_FW_SINCE(2, 2, 9, 22, 0x10cu, G2_FW_SINCE(2, 2, 7, 14, 0xf2u, 0xd0u))),"--- Slave Role Fields ---");
    C0(0x10000000u,"[ble.smpdb]--- Slave Role Fields ---");
    audio_dump_hex("Slave Local LTK",16u,row+0x34u,16u);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 273u, G2_FW_SINCE(2, 2, 9, 22, 0x10fu, G2_FW_SINCE(2, 2, 7, 14, 0xf5u, 0xd3u))),"Local LTK Security Level: %d",row[0x4eu]);
    C(0x10400000u,"[ble.smpdb]Local LTK Security Level: %d",row[0x4eu]);
    const char *resolution=row[0x4fu]?"Supported":"Not Supported";
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 274u, G2_FW_SINCE(2, 2, 9, 22, 0x110u, G2_FW_SINCE(2, 2, 7, 14, 0xf6u, 0xd4u))),"Peer Address Resolution: %s",resolution);
    C(0x10400000u,"[ble.smpdb]Peer Address Resolution: %s",resolution);
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 277u, G2_FW_SINCE(2, 2, 9, 22, 0x113u, G2_FW_SINCE(2, 2, 7, 14, 0xf9u, 0xd7u))),"--- Master Role Fields ---");
    C0(0x10000000u,"[ble.smpdb]--- Master Role Fields ---");
    audio_dump_hex("Master Peer LTK",16u,row+0x50u,16u);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 279u, G2_FW_SINCE(2, 2, 9, 22, 0x115u, G2_FW_SINCE(2, 2, 7, 14, 0xfbu, 0xd9u))),"Peer LTK Security Level: %d",row[0x6au]);
    C(0x10400000u,"[ble.smpdb]Peer LTK Security Level: %d",row[0x6au]);
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 282u, G2_FW_SINCE(2, 2, 9, 22, 0x118u, G2_FW_SINCE(2, 2, 7, 14, 0xfeu, 0xdcu))),"--- ATT Server Fields ---");
    C0(0x10000000u,"[ble.smpdb]--- ATT Server Fields ---");
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 283u, G2_FW_SINCE(2, 2, 9, 22, 0x119u, G2_FW_SINCE(2, 2, 7, 14, 0xffu, 0xddu))),"Peer Sign Counter: %u",word(row+0x80u));
    C(0x10400000u,"[ble.smpdb]Peer Sign Counter: %u",word(row+0x80u));
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 284u, G2_FW_SINCE(2, 2, 9, 22, 0x11au, G2_FW_SINCE(2, 2, 7, 14, 0x100u, 0xdeu))),"Change Aware State: %d",row[0x84u]);
    C(0x10400000u,"[ble.smpdb]Change Aware State: %d",row[0x84u]);
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 286u, G2_FW_SINCE(2, 2, 9, 22, 0x11cu, G2_FW_SINCE(2, 2, 7, 14, 0x102u, 0xe0u))),"CCCD Table: ");
    C0(0x10000000u,"[ble.smpdb]CCCD Table: ");
    for(uint32_t i=0;i<10u;i++) {
        uint16_t value=half(row+0x6cu+i*2u);
        if(value!=0u) {
            E(4u,G2_FW_SINCE(2, 2, 10, 10, 289u, G2_FW_SINCE(2, 2, 9, 22, 0x11fu, G2_FW_SINCE(2, 2, 7, 14, 0x105u, 0xe3u))),"[%d]=0x%04X ",i,value);
            C(0x10800000u,"[ble.smpdb][%d]=0x%04X ",i,value);
        }
    }
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 293u, G2_FW_SINCE(2, 2, 9, 22, 0x123u, G2_FW_SINCE(2, 2, 7, 14, 0x109u, 0xe7u))),"Client Supported Features: ");
    C0(0x10000000u,"[ble.smpdb]Client Supported Features: ");
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 295u, G2_FW_SINCE(2, 2, 9, 22, 0x125u, G2_FW_SINCE(2, 2, 7, 14, 0x10bu, 0xe9u))),"%02X",row[0x85u]);
    C(0x10400000u,"[ble.smpdb]%02X",row[0x85u]);
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 299u, G2_FW_SINCE(2, 2, 9, 22, 0x129u, G2_FW_SINCE(2, 2, 7, 14, 0x10fu, 0xedu))),"--- ATT Client Fields ---");
    C0(0x10000000u,"[ble.smpdb]--- ATT Client Fields ---");
    const char *hash=row[0x86u]?"TRUE":"FALSE";
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 300u, G2_FW_SINCE(2, 2, 9, 22, 0x12au, G2_FW_SINCE(2, 2, 7, 14, 0x110u, 0xeeu))),"Cache by Hash: %s",hash);
    C(0x10400000u,"[ble.smpdb]Cache by Hash: %s",hash);
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 304u, G2_FW_SINCE(2, 2, 9, 22, 0x12eu, G2_FW_SINCE(2, 2, 7, 14, 0x114u, 0xf2u))),"Handle List: ");
    C0(0x10000000u,"[ble.smpdb]Handle List: ");
    for(uint32_t i=0;i<21u;i++) {
        uint16_t value=half(row+0x98u+i*2u);
        if(value!=0u) {
            E(4u,G2_FW_SINCE(2, 2, 10, 10, 307u, G2_FW_SINCE(2, 2, 9, 22, 0x131u, G2_FW_SINCE(2, 2, 7, 14, 0x117u, 0xf5u))),"0x%04X ",value);
            C(0x10400000u,"[ble.smpdb]0x%04X ",value);
        }
    }
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 311u, G2_FW_SINCE(2, 2, 9, 22, 0x135u, G2_FW_SINCE(2, 2, 7, 14, 0x11bu, 0xf9u))),"Discovery Status: 0x%02X",row[0xc2u]);
    C(0x10400000u,"[ble.smpdb]Discovery Status: 0x%02X",row[0xc2u]);
    const char *master=row[0xc3u]?"TRUE":"FALSE";
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 312u, G2_FW_SINCE(2, 2, 9, 22, 0x136u, G2_FW_SINCE(2, 2, 7, 14, 0x11cu, 0xfau))),"Master Role: %s",master);
    C(0x10400000u,"[ble.smpdb]Master Role: %s",master);
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 313u, G2_FW_SINCE(2, 2, 9, 22, 0x137u, G2_FW_SINCE(2, 2, 7, 14, 0x11du, 0xfbu))),"===============================");
    C0(0x10000000u,"[ble.smpdb]===============================");
}

#if G2_FW_AT_LEAST(2, 2, 7, 14) && !G2_FW_AT_LEAST(2, 2, 9, 22) /* AT^BTDBG test switches: 2.2.7.14..2.2.8.4 only */
/* 2.2.7.14 AppDbConnFlagsNvmSkipSet (0x4795d0..0x47963f, app_db.c line 0x81): test
 * switch behind AT^BTDBG DBNVM; while set, the conn-flags NVM write is skipped
 * (flag byte RAM 0x2007583a; read by the 2.2.7.14 AppDbSetCacheByHash 0x47cd0c in display_ble_pair_record_clear.c). */
uint8_t g2_appdb_conn_flags_nvm_skip; /* 2.2.7.14 RAM 0x2007583a */
static const char skip_fn[]="AppDbConnFlagsNvmSkipSet"; /* ROM 0x771210 */
void AppDbConnFlagsNvmSkipSet(uint8_t skip) {
    g2_appdb_conn_flags_nvm_skip=skip!=0u ? 1u : 0u;
    const char *state=g2_appdb_conn_flags_nvm_skip!=0u ? "SKIPPED(test)" : "enabled(default)";
    if(audio_log_flags()&2u)
        audio_log_extended(3u,module,source,skip_fn,0x81u,
                           "AppDbConnFlagsNvmSkipSet: conn-flags NVM write %s",state);
    state=g2_appdb_conn_flags_nvm_skip!=0u ? "SKIPPED(test)" : "enabled(default)";
    C(0x0c400000u,"[ble.smpdb]AppDbConnFlagsNvmSkipSet: conn-flags NVM write %s",state);
}
#endif
