#include <stdint.h>
#include "../../include/g2_fw_version.h"

/* Native ANCC RAM 0x200695c8..0x20069b23. Reset clears through +0x55b;
 * another native literal references the immediately following address.
 * 2.2.7.14 (0x20068248..0x200689a3): the +0x35c buffer grew 0x200 -> 0x400,
 * so reset clears through +0x75b and the following-address literal is +0x75c. */
/* 2.3.0.24 0x4d7ee0/0x4d8130 (ANCS filter): two u32[64] fingerprint rings at +0x75c/+0x85c and their
 * count/head bytes at +0x95c..+0x95f follow the buffer, so the state is 0x960 bytes. */
uint8_t audio_ble_ancc_state[G2_FW_SINCE(2, 3, 0, 24, 0x960u, G2_FW_SINCE(2, 2, 7, 14, 0x75cu, 0x55cu))] __attribute__((aligned(4)));

/* Native compressed-RAM ANCC service state 0x200036c8. Stock .data init
 * is 01 01 0a 00 00. C reads [0], [1], [3], [4]; only [4] is written
 * later (whitelist). SVC_ANCC_Init does not set these bytes first. */
uint8_t audio_ble_ancc_service_state[5] = { 1u, 1u, 0x0au, 0u, 0u };
