#include "ownership.h"
/* Stock-RAM literals rewritten to named objects (sim-test wave 2026-10-26,
 * .waves/sim-fix/apply.py): g2ref_X is the linker symbol X. */
#include <stdint.h>
extern unsigned char g2ref_g2_stock_ram_20074228[] __asm__("g2_stock_ram_20074228");
extern unsigned char g2ref_g2_stock_ram_20074f30[] __asm__("g2_stock_ram_20074f30");
extern unsigned char g2ref_g2_stock_ram_20073320[] __asm__("g2_stock_ram_20073320");
/* g_ui32ClkMgrClkSrcBm = stock 0x20073324 (pool 0x4c43dc) = g2_stock_ram_20073320+4. */
#define W(a) (*(volatile uint32_t *)(a))
#define B(a) (*(volatile uint8_t *)(a))
static volatile uint32_t *row(uint32_t c){return (volatile uint32_t *)((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20073320+4u+8u*(uint8_t)c);}
__attribute__((noinline)) uint32_t audio_clock_any(uint32_t c){for(unsigned i=0;i<2;i++)if(row(c)[i])return 1;return 0;}
__attribute__((noinline)) uint32_t audio_clock_user(uint32_t c,uint32_t u){return (row(c)[(uint8_t)u>>5]>>(u&31))&1;}
/* Stock 0x4c3750 (am_hal_clkmgr calculate_bit_set): SWAR population count. */
__attribute__((noinline)) uint32_t audio_clock_bit_count(uint32_t v){v-=(v>>1)&0x55555555u;v=(v&0x33333333u)+((v>>2)&0x33333333u);return (uint8_t)((((v+(v>>4))&0x0f0f0f0fu)*0x01010101u)>>24);}
/* Stock 0x4c37ca (am_hal_clkmgr_user_count_get): sum of both bitmap words. */
uint32_t audio_clock_count(uint32_t c){uint32_t n=0;for(unsigned i=0;i<2;i++)n+=audio_clock_bit_count(row(c)[i]);return (uint8_t)n;}
__attribute__((noinline)) uint32_t audio_clock_set(uint32_t c,uint32_t u,uint32_t yes){
 if((uint8_t)c>=7||(uint8_t)u>=57)return 6;
 volatile uint32_t *p=row(c)+((uint8_t)u>>5);uint32_t bit=1u<<(u&31);
 if((uint8_t)yes)*p|=bit;else *p&=~bit;return 0;
}
uint32_t audio_xtal_status(uint8_t *s){if(W(0x4002012c)&256)*s=2;else if(W(0x4002012c)&1)*s=1;else *s=0;return 0;}
extern uint32_t stock_save_irq(void);
extern uint32_t stock_oscillator(uint32_t,const void *);
uint32_t audio_xtal_release(uint32_t u){
 if(!audio_clock_user(2,(uint8_t)u))return 0;
 uint32_t mask=stock_save_irq();audio_clock_set(2,(uint8_t)u,0);
 if(!audio_clock_any(2)){uint8_t yes=1;stock_oscillator(4,&yes);B(((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20074f30+0x26u))=0;W(((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20074228+0x38u))=0;}
 __asm volatile("msr primask, %0"::"r"(mask):"memory");return 0;
}
