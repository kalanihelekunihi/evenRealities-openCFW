/* Native role strap sampling 0x45a578 and millisecond wait 0x4910f4.
 * Five 5-ms samples determine role. The GPIO read 0x480f8a is upstream
 * am_hal_gpio_state_read (AmbiqSuite 5.1.0 am_hal_gpio.c unit); the
 * audio_uart_pin_read name is a payload defsym alias of it. */
#include <stdint.h>

extern const uint32_t audio_uart_role_pin_config; /* 0x78ee44: pool 0x45ade0 */
extern volatile uint8_t audio_uart_device_role_cell; /* 0x20075024: pool 0x45b0f4 */
extern uint32_t g2_codec_pin_function(uint32_t,uint32_t); /* selected 0x480f0c */
extern uint32_t audio_uart_pin_read(uint32_t pin,uint32_t mode,uint32_t *value); /* 0x480f8a am_hal_gpio_state_read */
extern void audio_delay_us_selected(uint32_t); /* selected 0x4807a0 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern const char audio_uart_role_module[]; /* 0x77c07c */
extern const char audio_uart_role_source[]; /* 0x705fb8 */
extern const char audio_uart_role_function[]; /* 0x765790 */
extern const char audio_uart_role_e_read[]; /* 0x75a5a8 */
extern const char audio_uart_role_c_read[]; /* 0x718e8c */
extern const char audio_uart_role_e_unstable[]; /* 0x74e9ac */
extern const char audio_uart_role_c_unstable[]; /* 0x70f4e4 */
extern const char audio_uart_role_e_stable[]; /* 0x74e9d4 */
extern const char audio_uart_role_c_stable[]; /* 0x718ec8 */

/* Millisecond wait 0x4910f4: audio_uart_wait_ms is an alias of
 * audio_ble_hci_radio_reset_4910f4 (ble/ble-hci/display_ble_hci_radio_context_children.c). */
void audio_uart_wait_ms(uint32_t milliseconds); /* 0x4910f4 */

/* Stock 0x45A578 (role strap sampling, audio_uart_role_get) */
uint8_t audio_uart_role_get(void) {
    (void)g2_codec_pin_function(0x9cu,audio_uart_role_pin_config);
    uint32_t samples[5]={0u,0u,0u,0u,0u};
    uint8_t stable=1u;
    for(uint32_t i=0;i<5u;i++) {
        uint32_t value;
        if(audio_uart_pin_read(0x9cu,0u,&value)!=0u) {
            if(audio_log_flags()&2u)
                audio_log_extended(1u,audio_uart_role_module,
                                   audio_uart_role_source,
                                   audio_uart_role_function,G2_FW_SINCE(2, 3, 2, 14, 128u, 0x7fu),
                                   audio_uart_role_e_read,i);
            if((audio_log_flags()&1u)||(audio_log_flags()&4u))
                (void)compressed_log_output(0x4400000u,
                                            audio_uart_role_c_read,
                                            audio_uart_role_c_read,i);
            return 3u;
        }
        samples[i]=value;
        if(i>0u && value!=samples[0]) stable=0u;
        if(i<4u) audio_uart_wait_ms(5u);
    }
    if(stable==0u) {
        if(audio_log_flags()&2u)
            audio_log_extended(2u,audio_uart_role_module,
                               audio_uart_role_source,
                               audio_uart_role_function,G2_FW_SINCE(2, 3, 2, 14, 146u, 0x91u),
                               audio_uart_role_e_unstable);
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x8000000u,
                                        audio_uart_role_c_unstable,
                                        audio_uart_role_c_unstable);
        return 3u;
    }
    if(audio_log_flags()&2u)
        audio_log_extended(4u,audio_uart_role_module,
                           audio_uart_role_source,
                           audio_uart_role_function,G2_FW_SINCE(2, 3, 2, 14, 153u, 0x98u),
                           audio_uart_role_e_stable,samples[0]);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,
                                    audio_uart_role_c_stable,
                                    audio_uart_role_c_stable,samples[0]);
    audio_uart_device_role_cell=(samples[0]==1u)?2u:1u;
    return audio_uart_device_role_cell;
}
