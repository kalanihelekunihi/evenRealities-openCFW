#include <stdint.h>
#include <stddef.h>

extern uint8_t audio_ble_hci_cmd_state_20073a90[];
extern void *WsfMsgAlloc(uint16_t len);

uint8_t *hciCmdAlloc(uint16_t opcode, uint16_t len)
{
    uint8_t *p = WsfMsgAlloc((uint16_t)(len + 3u));

    if (p != 0) {
        p[0] = (uint8_t)opcode;
        p[1] = (uint8_t)(opcode >> 8);
        p[2] = (uint8_t)len;
    }
    return p;
}

void hciCmdInit(void)
{
    uint8_t *cmd = audio_ble_hci_cmd_state_20073a90;

    *(uint32_t *)(void *)(cmd + 0x10u) = 0u;
    *(uint32_t *)(void *)(cmd + 0x14u) = 0u;
    cmd[0x1au] = 1u;
    cmd[0x0au] = 1u;
    /* Locked 2.2.6.10 layout: the HCI handler ID is 0x200 bytes
       before command state, at 0x20073890. */
    cmd[0x0cu] = *(volatile uint8_t *)(uintptr_t)((uintptr_t)cmd - 0x200u);
}

extern void HciDrvRadioShutdown(void);
extern void HciDrvRadioBoot(uint8_t mode);
extern void DmDevReset(void);

void hciCmdTimeout(void)
{
    HciDrvRadioShutdown();
    HciDrvRadioBoot(0u);
    DmDevReset();
}

extern void WsfTimerStop(void *timer);
extern void WsfMsgEnq(void *queue, uint8_t handler_id, void *message);
extern void *WsfMsgPeek(void *queue, uint8_t *handler_id);
extern void *WsfMsgDeq(void *queue, uint8_t *handler_id);
extern void WsfMsgFree(void *message);
extern void WsfTimerStartSec(void *timer, uint32_t seconds);
extern uint32_t audio_ble_hci_transport_send_cmd(const void *message);

uint32_t hciCmdSend(uint8_t *pData)
{
    uint8_t *cmd = audio_ble_hci_cmd_state_20073a90;
    uint32_t handler_id;

    if (pData != 0) WsfMsgEnq(cmd + 0x10u, 0u, pData);
    if (cmd[0x1au] == 0u) return 0u;
    uint8_t *p = WsfMsgPeek(cmd + 0x10u, (uint8_t *)&handler_id);
    if (p == 0) return 0u;
    __builtin_memcpy(cmd + 0x18u, p, 2u);
    WsfTimerStartSec(cmd, 10u);
    if (audio_ble_hci_transport_send_cmd(p) != 1u) return 0u;
    WsfMsgDeq(cmd + 0x10u, (uint8_t *)&handler_id);
    cmd[0x1au] -= 1u;
    WsfMsgFree(p);
    return 1u;
}

void hciCmdRecvCmpl(uint8_t numCmdPkts)
{
    (void)numCmdPkts;
    uint8_t *cmd = audio_ble_hci_cmd_state_20073a90;

    WsfTimerStop(cmd);
    cmd[0x1au] = 1u;
    hciCmdSend(0);
}

void HciDisconnectCmd(uint16_t handle, uint8_t reason)
{
    uint8_t *p = hciCmdAlloc(0x0406u, 3u);

    if (p != 0) {
        p[3] = (uint8_t)handle;
        p[4] = (uint8_t)(handle >> 8);
        p[5] = reason;
        hciCmdSend(p);
    }
}

void HciLeReadLocalP256PubKey(void)
{
    uint8_t *p = hciCmdAlloc(0x2025u, 0u);

    if (p != 0) hciCmdSend(p);
}

void HciLeReadMaxDataLen(void)
{
    uint8_t *p = hciCmdAlloc(0x202fu, 0u);

    if (p != 0) hciCmdSend(p);
}

extern void *memcpy(void *dst, const void *src, size_t len);

void HciLeEncryptCmd(const uint8_t *key, const uint8_t *data)
{
    uint8_t *p = hciCmdAlloc(0x2017u, 32u);

    if (p != 0) {
        memcpy(p + 3u, key, 16u);
        memcpy(p + 19u, data, 16u);
        hciCmdSend(p);
    }
}

void HciLeRandCmd(void)
{
    uint8_t *p = hciCmdAlloc(0x2018u, 0u);
    if (p != 0) hciCmdSend(p);
}

void HciLeReadBufSizeCmd(void)
{
    uint8_t *p = hciCmdAlloc(0x2002u, 0u);
    if (p != 0) hciCmdSend(p);
}

void HciLeReadLocalSupFeatCmd(void)
{
    uint8_t *p = hciCmdAlloc(0x2003u, 0u);
    if (p != 0) hciCmdSend(p);
}

void HciLeReadSupStatesCmd(void)
{
    uint8_t *p = hciCmdAlloc(0x201cu, 0u);
    if (p != 0) hciCmdSend(p);
}

void HciLeReadWhiteListSizeCmd(void)
{
    uint8_t *p = hciCmdAlloc(0x200fu, 0u);
    if (p != 0) hciCmdSend(p);
}

void HciLeLtkReqNegReplCmd(uint16_t handle)
{
    uint8_t *p = hciCmdAlloc(0x201bu, 2u);

    if (p != 0) {
        p[3] = (uint8_t)handle;
        p[4] = (uint8_t)(handle >> 8);
        hciCmdSend(p);
    }
}

void HciLeLtkReqReplCmd(uint16_t handle, const uint8_t *key)
{
    uint8_t *p = hciCmdAlloc(0x201au, 18u);

    if (p != 0) {
        p[3] = (uint8_t)handle;
        p[4] = (uint8_t)(handle >> 8);
        memcpy(p + 5u, key, 16u);
        hciCmdSend(p);
    }
}

void HciLeReadRemoteFeatCmd(uint16_t handle)
{
    uint8_t *p = hciCmdAlloc(0x2016u, 2u);

    if (p != 0) {
        p[3] = (uint8_t)handle;
        p[4] = (uint8_t)(handle >> 8);
        hciCmdSend(p);
    }
}

void HciLeSetAdvEnableCmd(uint8_t enable)
{
    uint8_t *p = hciCmdAlloc(0x200au, 1u);

    if (p != 0) {
        p[3] = enable;
        hciCmdSend(p);
    }
}

void HciLeSetAdvDataCmd(uint8_t len, const uint8_t *data)
{
    uint8_t *p = hciCmdAlloc(0x2008u, 32u);

    if (p != 0) {
        p[3] = len;
        memcpy(p + 4u, data, len);
        for (uint32_t i = len; i < 31u; ++i) {
            p[4u + i] = 0u;
        }
        hciCmdSend(p);
    }
}

extern void BdaToBstream(uint8_t *out, const uint8_t *address);
extern uint8_t *BdaClr(uint8_t *out);
void HciLeSetAdvParamCmd(uint16_t interval_min, uint16_t interval_max,
                         uint8_t type, uint8_t own_address_type,
                         uint8_t peer_address_type, const uint8_t *peer_address,
                         uint8_t channel_map, uint8_t filter_policy)
{
    uint8_t *p = hciCmdAlloc(0x2006u, 15u);
    if (p != 0) {
        p[3] = (uint8_t)interval_min;
        p[4] = (uint8_t)(interval_min >> 8);
        p[5] = (uint8_t)interval_max;
        p[6] = (uint8_t)(interval_max >> 8);
        p[7] = type;
        p[8] = own_address_type;
        p[9] = peer_address_type;
        if (peer_address != 0) {
            BdaToBstream(p + 10u, peer_address);
        } else {
            BdaClr(p + 10u);
        }
        p[16] = channel_map;
        p[17] = filter_policy;
        hciCmdSend(p);
    }
}

void HciLeSetEventMaskCmd(const uint8_t *mask)
{
    uint8_t *p = hciCmdAlloc(0x2001u, 8u);

    if (p != 0) {
        memcpy(p + 3u, mask, 8u);
        hciCmdSend(p);
    }
}

void HciLeSetRandAddrCmd(const uint8_t *address)
{
    uint8_t *p = hciCmdAlloc(0x2005u, 6u);

    if (p != 0) {
        memcpy(p + 3u, address, 6u);
        hciCmdSend(p);
    }
}

void HciLeSetScanEnableCmd(uint8_t enable, uint8_t filter_duplicates)
{
    uint8_t *p = hciCmdAlloc(0x200cu, 2u);

    if (p != 0) {
        p[3] = enable;
        p[4] = filter_duplicates;
        hciCmdSend(p);
    }
}

void HciLeSetScanParamCmd(uint8_t type, uint16_t interval, uint16_t window,
                          uint8_t own_address_type, uint8_t filter_policy)
{
    uint8_t *p = hciCmdAlloc(0x200bu, 7u);

    if (p != 0) {
        p[3] = type;
        p[4] = (uint8_t)interval;
        p[5] = (uint8_t)(interval >> 8);
        p[6] = (uint8_t)window;
        p[7] = (uint8_t)(window >> 8);
        p[8] = own_address_type;
        p[9] = filter_policy;
        hciCmdSend(p);
    }
}

void HciLeSetScanRespDataCmd(uint8_t len, const uint8_t *data)
{
    uint8_t *p = hciCmdAlloc(0x2009u, 32u);

    if (p != 0) {
        p[3] = len;
        memcpy(p + 4u, data, len);
        for (uint32_t i = len; i < 31u; ++i) {
            p[4u + i] = 0u;
        }
        hciCmdSend(p);
    }
}

void HciLeStartEncryptionCmd(uint16_t handle, const uint8_t *rand,
                             uint16_t diversifier, const uint8_t *key)
{
    uint8_t *p = hciCmdAlloc(0x2019u, 28u);
    if (p != 0) {
        p[3] = (uint8_t)handle;
        p[4] = (uint8_t)(handle >> 8);
        memcpy(p + 5u, rand, 8u);
        p[13] = (uint8_t)diversifier;
        p[14] = (uint8_t)(diversifier >> 8);
        memcpy(p + 15u, key, 16u);
        hciCmdSend(p);
    }
}

void HciReadBdAddrCmd(void)
{
    uint8_t *p = hciCmdAlloc(0x1009u, 0u);
    if (p != 0) {
        hciCmdSend(p);
    }
}

void HciReadBufSizeCmd(void)
{
    uint8_t *p = hciCmdAlloc(0x1001u, 0u);
    if (p != 0) {
        hciCmdSend(p);
    }
}

void HciReadRssiCmd(uint16_t handle)
{
    uint8_t *p = hciCmdAlloc(0x1405u, 2u);
    if (p != 0) {
        p[3] = (uint8_t)handle;
        p[4] = (uint8_t)(handle >> 8);
        hciCmdSend(p);
    }
}

void HciSetEventMaskCmd(const uint8_t *mask)
{
    uint8_t *p = hciCmdAlloc(0x0c01u, 8u);
    if (p != 0) {
        memcpy(p + 3u, mask, 8u);
        hciCmdSend(p);
    }
}

void HciSetEventMaskPage2Cmd(const uint8_t *mask)
{
    uint8_t *p = hciCmdAlloc(0x0c63u, 8u);
    if (p != 0) {
        memcpy(p + 3u, mask, 8u);
        hciCmdSend(p);
    }
}

void HciWriteAuthPayloadTimeout(uint16_t handle, uint16_t timeout)
{
    uint8_t *p = hciCmdAlloc(0x0c7cu, 4u);
    if (p != 0) {
        p[3] = (uint8_t)handle;
        p[4] = (uint8_t)(handle >> 8);
        p[5] = (uint8_t)timeout;
        p[6] = (uint8_t)(timeout >> 8);
        hciCmdSend(p);
    }
}

void HciLeAddDeviceToResolvingListCmd(uint8_t peer_type, const uint8_t *address,
                                     const uint8_t *peer_irk, const uint8_t *local_irk)
{
    uint8_t *p = hciCmdAlloc(0x2027u, 39u);
    if (p != 0) {
        p[3] = peer_type;
        BdaToBstream(p + 4u, address);
        memcpy(p + 10u, peer_irk, 16u);
        memcpy(p + 26u, local_irk, 16u);
        hciCmdSend(p);
    }
}

void HciLeRemoveDeviceFromResolvingList(uint8_t peer_type, const uint8_t *address)
{
    uint8_t *p = hciCmdAlloc(0x2028u, 7u);
    if (p != 0) {
        p[3] = peer_type;
        BdaToBstream(p + 4u, address);
        hciCmdSend(p);
    }
}

void HciLeClearResolvingList(void)
{
    uint8_t *p = hciCmdAlloc(0x2029u, 0u);
    if (p != 0) {
        hciCmdSend(p);
    }
}

void HciLeReadResolvingListSize(void)
{
    uint8_t *p = hciCmdAlloc(0x202au, 0u);
    if (p != 0) {
        hciCmdSend(p);
    }
}

void HciLeSetAddrResolutionEnable(uint8_t enable)
{
    uint8_t *p = hciCmdAlloc(0x202du, 1u);
    if (p != 0) {
        p[3] = enable;
        hciCmdSend(p);
    }
}

void HciLeSetPrivacyModeCmd(uint8_t addr_type, const uint8_t *address, uint8_t mode)
{
    uint8_t *p = hciCmdAlloc(0x204eu, 8u);
    if (p != 0) {
        p[3] = addr_type;
        BdaToBstream(p + 4u, address);
        p[10] = mode;
        hciCmdSend(p);
    }
}

void HciVendorSpecificCmd(uint16_t opcode, uint8_t len, const uint8_t *data)
{
    uint8_t *p = hciCmdAlloc(opcode, len);
    if (p != 0) {
        memcpy(p + 3u, data, len);
        hciCmdSend(p);
    }
}

void audio_ble_hci_req_peer_sca_52b87a(uint16_t handle)
{
    uint8_t *p = hciCmdAlloc(0x206du, 2u);
    if (p != 0) {
        p[3] = (uint8_t)handle;
        p[4] = (uint8_t)(handle >> 8);
        hciCmdSend(p);
    }
}
