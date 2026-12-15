// SPDX-License-Identifier: BSD-3-Clause
/* WsfOsSetNextHandler at 0x52B980 in the 2.2.6.10 Apollo main payload.
 * The ten handler slots and count byte use the recovered stock WSF task layout.
 */
#include <stdint.h>

typedef void (*wsf_handler_t)(uint8_t event, void *message);
extern uint8_t audio_wsf_task_state[0x40u]; /* 0x20073230 */

uint8_t WsfOsSetNextHandler(wsf_handler_t handler)
{
    volatile uint8_t *state = audio_wsf_task_state;
    uint8_t id = state[0x3du];
    state[0x3du] = (uint8_t)(state[0x3du] + 1u);
    ((wsf_handler_t *)(void *)audio_wsf_task_state)[id] = handler;
    return id;
}
