#ifndef G2_CANDIDATE_BLOB_READ_H
#define G2_CANDIDATE_BLOB_READ_H
#include <stdint.h>
/* ARM32 contract. Provider must initialize saved_len before returning. */
typedef struct { uint32_t buf, size, saved_meta[2], saved_len; } g2_blob;
extern uint32_t g2_flashdb_candidate_tick(void); /* 0x4490cc (bl 0x54117a, 0x5411e8) */
extern uint32_t g2_flashdb_candidate_get_blob(uint32_t db, uint32_t key, g2_blob *blob); /* 0x54454a (bl 0x54119c) */
extern uint32_t g2_flashdb_candidate_flags(void); /* 0x43d0ce (bl 0x5411a8) */
extern void g2_flashdb_candidate_log(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x43d574 (bl 0x5411c4) */
extern void g2_flashdb_candidate_compress(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x43ce9e (bl 0x5411e4) */
uint32_t g2_flashdb_candidate_blob_read(uint32_t index,uint32_t key,uint32_t buf,uint32_t length);
#endif
