/* Stock 2.2.6.10 ATT signing accessors at 0x52DBB8..0x52DBF0. */
#include <stdint.h>

typedef struct {
    uint32_t sign_counter;
    uint8_t *csrk;
    void *pending_buffer;
    uint8_t authenticated;
} AttsSignConnection;

extern AttsSignConnection *attsSignCcbByConnId(uint8_t connection);

void AttsSetCsrk(uint8_t connection, uint8_t *csrk, uint8_t authenticated)
{
    attsSignCcbByConnId(connection)->csrk = csrk;
    attsSignCcbByConnId(connection)->authenticated = authenticated;
}

void AttsSetSignCounter(uint8_t connection, uint32_t counter)
{
    attsSignCcbByConnId(connection)->sign_counter = counter;
}

uint32_t AttsGetSignCounter(uint8_t connection)
{
    return attsSignCcbByConnId(connection)->sign_counter;
}
