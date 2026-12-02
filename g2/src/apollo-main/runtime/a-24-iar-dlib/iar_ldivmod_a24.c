/* IAR AEABI 64-bit division helpers, reconstructed from stock 2.2.6.10.
 *
 *   0x47cc1c  __aeabi_ldivmod   signed: negate operands to magnitudes, call the
 *                               unsigned helper (tail-call when both are >= 0),
 *                               negate the quotient when the signs differ and
 *                               the remainder when the dividend was negative.
 *   0x47cc60  __aeabi_uldivmod  unsigned: quotient in r0:r1, remainder in r2:r3.
 *                               Divisor 0 branches to 0x4d2b98 (a bare bx lr), so
 *                               the caller gets quotient = dividend, remainder = 0.
 *
 * The register-pair return (r0:r1, r2:r3) is not expressible in C, so each helper
 * is a short naked entry around a C core that writes {quotient, remainder} to the
 * stack. The core avoids 64-bit '/' and '%' (that would recurse into this file). */
#include <stdint.h>

void g2_iar_uldivmod_core(uint64_t n, uint64_t d, uint64_t *out);
void g2_iar_ldivmod_core(int64_t n, int64_t d, int64_t *out);

void g2_iar_uldivmod_core(uint64_t n, uint64_t d, uint64_t *out)
{
    uint64_t q = 0u;

    if (d == 0u) {                       /* stock 0x47ccc4: b.w 0x4d2b98 (bx lr) */
        out[0] = n;
        out[1] = 0u;
        return;
    }
    if ((uint32_t)(n >> 32) == 0u && (uint32_t)(d >> 32) == 0u) {
        uint32_t a = (uint32_t)n, b = (uint32_t)d;
        out[0] = a / b;
        out[1] = a - (a / b) * b;
        return;
    }
    if (n < d) {                         /* stock 0x47ccd2..0x47ccd0: q 0, rem n */
        out[0] = 0u;
        out[1] = n;
        return;
    }
    {
        int32_t i = (int32_t)(__builtin_clzll(d) - __builtin_clzll(n));
        d <<= (uint32_t)i;
        for (; i >= 0; i--) {
            q <<= 1;
            if (n >= d) {
                n -= d;
                q |= 1u;
            }
            d >>= 1;
        }
    }
    out[0] = q;
    out[1] = n;
}

void g2_iar_ldivmod_core(int64_t n, int64_t d, int64_t *out)
{
    uint64_t un = (n < 0) ? (0u - (uint64_t)n) : (uint64_t)n;
    uint64_t ud = (d < 0) ? (0u - (uint64_t)d) : (uint64_t)d;
    uint64_t r[2];

    g2_iar_uldivmod_core(un, ud, r);
    out[0] = (int64_t)(((n < 0) != (d < 0)) ? (0u - r[0]) : r[0]);
    out[1] = (int64_t)((n < 0) ? (0u - r[1]) : r[1]);
}

/* r0:r1 = n, r2:r3 = d; 16-byte result buffer on the stack, its address passed
 * as the stacked third argument; stack stays 8-byte aligned (8 + 16 + 8). */
__attribute__((naked)) void __aeabi_uldivmod(void)
{
    __asm volatile(
        "push {r4, lr}\n"
        "sub sp, sp, #24\n"
        "add r4, sp, #8\n"
        "str r4, [sp]\n"
        "bl g2_iar_uldivmod_core\n"
        "ldrd r0, r1, [sp, #8]\n"
        "ldrd r2, r3, [sp, #16]\n"
        "add sp, sp, #24\n"
        "pop {r4, pc}\n");
}

__attribute__((naked)) void __aeabi_ldivmod(void)
{
    __asm volatile(
        "push {r4, lr}\n"
        "sub sp, sp, #24\n"
        "add r4, sp, #8\n"
        "str r4, [sp]\n"
        "bl g2_iar_ldivmod_core\n"
        "ldrd r0, r1, [sp, #8]\n"
        "ldrd r2, r3, [sp, #16]\n"
        "add sp, sp, #24\n"
        "pop {r4, pc}\n");
}
