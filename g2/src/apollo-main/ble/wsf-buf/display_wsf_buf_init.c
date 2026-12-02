/* Native Cordio WsfBufInit 0x530364. Pool storage/configuration are caller owned. */
#include <stdint.h>

struct wsf_pool_desc_init {
    uint16_t size;
    uint8_t count;
    uint8_t reserved;
    void *first;
    void *free_head;
};
struct wsf_pool_config { uint16_t size; uint8_t count; uint8_t reserved; };
_Static_assert(sizeof(struct wsf_pool_desc_init)==12u,"WSF descriptor ABI");
_Static_assert(sizeof(struct wsf_pool_config)==4u,"WSF config ABI");

extern struct wsf_pool_desc_init *audio_wsf_pool_list; /* RAM pointer cell 0x20074eec */
extern volatile uint8_t audio_wsf_pool_count; /* RAM 0x20075044 */
extern volatile uint16_t audio_wsf_pool_used_bytes; /* RAM 0x20074f4a */

/* Stock 0x530364 (WsfBufInit; upstream third-party/local-vendor/sources/AmbiqSuite_R3.2.0/third_party/cordio/wsf/sources/port/freertos/wsf_buf.c) */
uint16_t audio_wsf_buffer_init(uint16_t bytes, void *memory, uint8_t count,
                               const struct wsf_pool_config *config) {
    /* Stock 0x530364 rereads every cell after each store (the pool list 0x20074eec for each limit check,
     * pool->size/count back from the descriptor, config bytes per test), so the blocks' link writes may
     * overlap the descriptors or the caller's config exactly as on stock. Volatile keeps that order. */
    volatile struct wsf_pool_desc_init *volatile *list=(volatile struct wsf_pool_desc_init *volatile *)&audio_wsf_pool_list;
    volatile const uint8_t *cfg=(volatile const uint8_t *)config;
    *list=(struct wsf_pool_desc_init *)memory;                       /* 0x530368 */
    volatile uint8_t *pool=(volatile uint8_t *)*list;                /* 0x53036a */
    uint8_t *next=(uint8_t *)pool+(uint32_t)count*12u;               /* 0x53036e..0x530374 */
    audio_wsf_pool_count=count;                                      /* 0x53037a */
#define WSF_LIMIT() ((uint8_t *)*list+(((uint32_t)bytes>>3u)<<3u))
    for(;;) {
        if(WSF_LIMIT()<next) return 0;                               /* 0x53038a..0x530398 */
        if(count==0u) {                                               /* 0x53039a..0x5303a2 -> 0x5303c4 */
            audio_wsf_pool_used_bytes=(uint16_t)(next-(uint8_t *)*list);
            return audio_wsf_pool_used_bytes;
        }
        count=(uint8_t)(count-1u);
        uint16_t size;
        if(*(volatile const uint16_t *)cfg<8u) size=8u;              /* 0x5303a4 */
        else if((cfg[0]&7u)!=0u) size=(uint16_t)(*(volatile const uint16_t *)cfg+8u-(cfg[0]&7u)); /* 0x5303d8 */
        else size=*(volatile const uint16_t *)cfg;                   /* 0x5303e8 */
        *(volatile uint16_t *)pool=size;
        pool[2]=cfg[2];                                              /* 0x5303ae */
        cfg+=4;
        *(volatile uint32_t *)(pool+4)=(uint32_t)(uintptr_t)next;    /* 0x5303b4 */
        *(volatile uint32_t *)(pool+8)=(uint32_t)(uintptr_t)next;
        uint16_t block_size=(uint16_t)(*(volatile uint16_t *)pool>>3u); /* 0x5303b8 */
        uint8_t blocks=pool[2];                                      /* 0x5303bc */
        while(blocks>=2u) {                                          /* 0x530408 */
            if(!(WSF_LIMIT()>=next)) return 0;                       /* 0x530414..0x530428 */
            *(volatile uint32_t *)next=(uint32_t)(uintptr_t)(next+(uint32_t)block_size*8u); /* 0x5303f8 */
            next+=(uint32_t)block_size*8u;
            blocks--;
        }
        if(!(WSF_LIMIT()>=next)) return 0;                           /* 0x53042e..0x530440 */
        *(volatile uint32_t *)next=0;                                /* 0x530380 */
        next+=(uint32_t)block_size*8u;
        pool+=12;                                                    /* 0x530388 */
    }
#undef WSF_LIMIT
}
