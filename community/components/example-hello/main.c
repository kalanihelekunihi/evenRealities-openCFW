/* SPDX-License-Identifier: MIT */
/* Example community component. opencfw_config.h is force-included by the build:
 * OPENCFW_CONFIG_EXAMPLE_HELLO_STEP is this component's option, and the linker
 * places .opencfw_region.example_hello in the region its manifest requests. */
#include <stdint.h>

struct example_hello_state {
    uint32_t magic;
    uint32_t boots;
};

/* The region is not cleared at startup, so it keeps its content across a warm reset. */
static struct example_hello_state example_hello_state
    __attribute__((section(".opencfw_region.example_hello"), used));

void example_hello_init(void);

void example_hello_init(void)
{
    if (example_hello_state.magic != 0x48454C4Fu) {
        example_hello_state.magic = 0x48454C4Fu;
        example_hello_state.boots = 0u;
    }
    example_hello_state.boots += OPENCFW_CONFIG_EXAMPLE_HELLO_STEP;
}
