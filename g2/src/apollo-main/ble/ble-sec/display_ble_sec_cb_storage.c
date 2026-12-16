/* Source-owned Cordio secCb BSS, native RAM base 0x20072cb8.
 * Pinned sec_main.h defines 32 random bytes, three 8-byte WSF queues,
 * token/top/bottom, then five 4-byte HCI callback slots. Final linker
 * placement at the native address is a separate image-layout gate. */
#include <stdint.h>
#include <stddef.h>
struct audio_ble_sec_cb {
    uint8_t random[32];
    struct { void *head; void *tail; } aes, public_key, dh_key;
    uint8_t token, random_top, random_bottom, padding;
    void (*callbacks[5])(void);
};
_Static_assert(offsetof(struct audio_ble_sec_cb,aes)==0x20u,"AES queue ABI");
_Static_assert(offsetof(struct audio_ble_sec_cb,token)==0x38u,"token ABI");
_Static_assert(offsetof(struct audio_ble_sec_cb,callbacks)==0x3cu,"callback ABI");
_Static_assert(sizeof(struct audio_ble_sec_cb)==0x50u,"secCb extent");

/* Cordio SecInit, stock 0x536324. The native secCb BSS address and callback
 * entry are supplied by the stock layout until the RAM image is source-built. */
extern struct audio_ble_sec_cb audio_ble_stack_state_20072cb8;
extern void secHciCback(void *, void *);
extern void HciSecRegister(void (*callback)(void *, void *));

void audio_ble_stack_lower_536324(void)
{
    struct audio_ble_sec_cb *sec = &audio_ble_stack_state_20072cb8;
    sec->aes.head = sec->aes.tail = 0;
    sec->public_key.head = sec->public_key.tail = 0;
    sec->dh_key.head = sec->dh_key.tail = 0;
    sec->token = 0;
    HciSecRegister(secHciCback);
}

/* Cordio SecAesInit, SecCmacInit and SecEccInit. The callbacks retain their
 * native Thumb entry addresses while the callback bodies remain stock-backed. */
extern void SecAesHciCback(void);
extern void SecCmacHciCback(void);
extern void SecEccHciCback(void);

static __attribute__((noinline)) void audio_sec_aes_init_53648e_body(void)
{
    audio_ble_stack_state_20072cb8.callbacks[0] = SecAesHciCback;
}

void audio_sec_aes_init_53648e(void)
{
    audio_sec_aes_init_53648e_body();
}

void audio_sec_cmac_init_5366cc(void)
{
    audio_ble_stack_state_20072cb8.callbacks[1] = SecCmacHciCback;
}

static __attribute__((noinline)) void audio_sec_ecc_init_5367ca_body(void)
{
    audio_ble_stack_state_20072cb8.callbacks[2] = SecEccHciCback;
}

void audio_sec_ecc_init_5367ca(void)
{
    audio_sec_ecc_init_5367ca_body();
}
