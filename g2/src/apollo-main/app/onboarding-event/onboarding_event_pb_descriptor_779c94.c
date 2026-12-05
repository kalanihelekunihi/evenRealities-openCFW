/* Stock nanopb descriptor graph rooted at Apollo ROM 0x779c94. */
#include <stddef.h>
#include <stdint.h>

struct onboarding_pb_msgdesc {
    const uint32_t *field_info;
    const struct onboarding_pb_msgdesc *const *submsg_info;
    const uint8_t *default_value;
    void *field_callback;
    uint16_t field_count, required_field_count, largest_tag;
};
_Static_assert(sizeof(struct onboarding_pb_msgdesc) == 24u, "ARM nanopb descriptor ABI");
_Static_assert(offsetof(struct onboarding_pb_msgdesc, field_count) == 16u,
               "ARM nanopb descriptor counts offset");

static const struct onboarding_pb_msgdesc node_779cac;
static const struct onboarding_pb_msgdesc node_779cc4;
static const struct onboarding_pb_msgdesc node_779cdc;
static const uint32_t fields_7572c0[] = {
    0x10001204u, 0x10011208u, 0x2001380du, 0x00020004u,
    0x20013811u, 0x00010004u, 0x20013815u, 0x000c0004u, 0u
};
static const struct onboarding_pb_msgdesc *const sub_787b70[] = {
    &node_779cac, &node_779cc4, &node_779cdc, 0
};
const struct onboarding_pb_msgdesc audio_onboarding_event_descriptor_779c94 = {
    fields_7572c0, sub_787b70, 0, 0, 5u, 0u, 5u
};
static const uint32_t fields_78b63c[] = {0x10001204u, 0x10011208u, 0u};
static const uint32_t fields_78de3c[] = {0x10001204u, 0u};
static const uint32_t fields_787b80[] = {
    0x10001204u, 0x40041208u, 0x1008120cu, 0u
};
static const struct onboarding_pb_msgdesc *const empty_78f324[] = {0};
static const struct onboarding_pb_msgdesc *const empty_78f328[] = {0};
static const struct onboarding_pb_msgdesc *const empty_78f32c[] = {0};
static const struct onboarding_pb_msgdesc node_779cac = {
    fields_78b63c, empty_78f324, 0, 0, 2u, 0u, 2u
};
static const struct onboarding_pb_msgdesc node_779cc4 = {
    fields_78de3c, empty_78f328, 0, 0, 1u, 0u, 1u
};
static const struct onboarding_pb_msgdesc node_779cdc = {
    fields_787b80, empty_78f32c, 0, 0, 3u, 0u, 3u
};

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 graph rooted at ROM 0x7a2c20 (read from the stock image). Same root and heartbeat / event nodes; the config payload
 * grows from 2 to 6 bytes and gains oneof tag 3 (sub_process_type at +2) carrying the touch_process submessage {u8 at +4}.
 * Used from the onboarding wiring stage (PB_RxOnboardingConfig and the config encoders). */
static const struct onboarding_pb_msgdesc node_922_7a2c38;
static const struct onboarding_pb_msgdesc node_922_7a2c50;
static const struct onboarding_pb_msgdesc node_922_7a2c68;
static const struct onboarding_pb_msgdesc node_922_7a2c80;
static const uint32_t fields_922_77ea70[] = {
    0x10001204u, 0x10011208u, 0x2001380du, 0x00060004u,
    0x20013811u, 0x00010004u, 0x20013815u, 0x000c0004u, 0u
};
static const struct onboarding_pb_msgdesc *const sub_922_7b1904[] = {
    &node_922_7a2c50, &node_922_7a2c68, &node_922_7a2c80, 0
};
const struct onboarding_pb_msgdesc audio_onboarding_event_descriptor_922_7a2c20 = {
    fields_922_77ea70, sub_922_7b1904, 0, 0, 5u, 0u, 5u
};
static const uint32_t fields_922_7aaba0[] = {0x10001204u, 0x10011208u, 0x2001380du, 0x00010004u, 0u};
static const uint32_t fields_922_7b8070[] = {0x10001204u, 0u};
static const uint32_t fields_922_7b8080[] = {0x10001204u, 0u};
static const uint32_t fields_922_7b1914[] = {0x10001204u, 0x40041208u, 0x1008120cu, 0u};
static const struct onboarding_pb_msgdesc *const sub_922_7b8078[] = {&node_922_7a2c38, 0};
static const struct onboarding_pb_msgdesc *const empty_922_7b96ac[] = {0};
static const struct onboarding_pb_msgdesc *const empty_922_7b96b0[] = {0};
static const struct onboarding_pb_msgdesc *const empty_922_7b96b4[] = {0};
static const struct onboarding_pb_msgdesc node_922_7a2c50 = {fields_922_7aaba0, sub_922_7b8078, 0, 0, 3u, 0u, 3u};
static const struct onboarding_pb_msgdesc node_922_7a2c38 = {fields_922_7b8070, empty_922_7b96ac, 0, 0, 1u, 0u, 1u};
static const struct onboarding_pb_msgdesc node_922_7a2c68 = {fields_922_7b8080, empty_922_7b96b0, 0, 0, 1u, 0u, 1u};
static const struct onboarding_pb_msgdesc node_922_7a2c80 = {fields_922_7b1914, empty_922_7b96b4, 0, 0, 3u, 0u, 3u};
#endif
