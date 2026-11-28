/* Pinned Cordio app_slave.c appSlaveAdvStart and force-data sync;
 * native Main 0x4b446a, 0x4b33d2 and 0x4b467c. */
#include <stdint.h>
extern uint8_t audio_ble_subsystem_link_state_200719c8[];
extern uint8_t AppDbCheckBonded(void); /* 0x47a600: first bl 0x4b448a in 0x4b446a */
extern void appAdvStart(uint8_t count,const uint8_t *handles,const uint16_t *interval,const uint16_t *duration,const uint8_t *maximum_events,uint8_t configure); /* 0x4b42f0: final bl 0x4b44fa in 0x4b446a */
static void set16(uint8_t *p,uint16_t v) { p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8u); }

extern void AppSetBondable(uint8_t bondable); /* 0x4b467c: bl 0x4b4494/0x4b44a2/0x4b44b0; opencfw U5 Cordio unit provides it */

/* Existing product callers name the same native 0x4b467c entry by role.
 * AppSetBondable is defined in the upstream Cordio unit, so this is a C tail
 * call rather than an alias; nothing compares its address. */
void audio_ble_app_adv_set_state(uint8_t bondable)
{
    AppSetBondable(bondable);
}

/* Stock 0x4B33D2 (appSlaveForceAdvDataSync; upstream third-party/upstream/cordio/ble-profiles/sources/af/app_slave.c) */
void appSlaveForceAdvDataSync(uint8_t handle,uint8_t mode)
{
    uint8_t *const state=audio_ble_subsystem_link_state_200719c8;
    uint32_t offset=0x40u+(uint32_t)handle*8u+(uint32_t)mode*4u;
    set16(state+offset,0u);
    set16(state+offset+2u,0u);
    state[0x55u+handle]=0u;
}

/* Stock 0x4B446A (appSlaveAdvStart product variant) */
void appSlaveAdvStart(uint8_t count,const uint8_t *handles,
                      const uint16_t *interval,const uint16_t *duration,
                      const uint8_t *maximum_events,uint8_t configure,uint8_t mode)
{
    uint8_t *const state=audio_ble_subsystem_link_state_200719c8;
    uint8_t previous=state[0x5du];
    if (mode==2u) {
        if (!AppDbCheckBonded()) {
            AppSetBondable(1u);
            state[0x5du]=1u;
        } else {
            AppSetBondable(0u);
            state[0x5du]=0u;
        }
    } else {
        AppSetBondable(1u); /* product native non-auto branch */
        state[0x5du]=mode;
    }
    if (previous!=state[0x5du]) {
        for (uint8_t i=0u;i<count;i++)
            appSlaveForceAdvDataSync(handles[i],state[0x5du]);
    }
    (void)configure; /* Native always configures on this entry. */
    appAdvStart(count,handles,interval,duration,maximum_events,1u);
}
