#include "blob_read.h"
#include "g2_fw_version.h"
_Static_assert(sizeof(g2_blob)==20,"ARM blob size");
_Static_assert(__builtin_offsetof(g2_blob,saved_len)==16,"saved length offset");
/* Stock pool 0x5412c8 = 0x2005dffc: two fdb_kvdb objects, stride 0x8ac (movw 2220 at 0x541192). */
extern uint8_t g2_flashdb_db_rows[]; /* RAM 0x2005dffc: pool 0x5412c8 in SVC_FlashDBBlobRead */
static const char blob_read_module[] = "db.api"; /* ROM 0x78e54c: pool 0x541268 */
static const char blob_read_source[] =
    "D:\\01_workspace\\s200_ap510b_iar_git\\platform\\service\\flashDB\\db_api\\service_db_api.c"; /* ROM 0x6e4cc8: pool 0x541264 */
static const char blob_read_function[] = "SVC_FlashDBBlobRead"; /* ROM 0x783190: pool 0x5412d0 */
static const char blob_read_fail[] = "get the %s value fail, len = %d\n"; /* ROM 0x75996c: pool 0x5412cc */
static const char blob_read_fail_short[] = "[db.api]get the %s value fail, len = %d\n"; /* ROM 0x743150: pool 0x5412d4 */
/* Stock 0x54116E (SVC_FlashDBBlobRead) */
/* KNOWN UPSTREAM/STOCK BUG, kept deliberately for fidelity to stock 2.2.6.10:
 * g2_flashdb_candidate_get_blob is upstream FlashDB 2.1.1 fdb_kv_get_blob (stock 0x54454a). With
 * FDB_KV_USING_CACHE, find_kv() returns true on a KV-cache hit even when read_kv() then fails
 * (CRC32 mismatch or bad length header), so get_kv() reads the value from kv.addr.value with
 * kv.value_len, both uninitialised. The stock image has the same behaviour (Renode differential:
 * stock read address 0x544fed, C 0xf, both stack garbage). It only triggers after flash corruption
 * of a cached KV; the returned length and blob.saved_len are then garbage-derived.
 * Evidence: g2/evidence/g2-20261122-ws-blestore-fdb-core.json. */
uint32_t g2_flashdb_candidate_blob_read(uint32_t index,uint32_t key,uint32_t buf,uint32_t length) {
    g2_blob blob;
    g2_flashdb_candidate_tick();
    blob.buf=buf;
    blob.size=length & 0xffffu;
    uint32_t result=g2_flashdb_candidate_get_blob((uint32_t)(uintptr_t)g2_flashdb_db_rows+(index&255u)*2220u,key,&blob);
    if (blob.saved_len==0) {
        if (g2_flashdb_candidate_flags() & 2u)
            g2_flashdb_candidate_log(1,(uint32_t)(uintptr_t)blob_read_module,(uint32_t)(uintptr_t)blob_read_source,(uint32_t)(uintptr_t)blob_read_function,G2_FW_SINCE(2, 2, 7, 14, 268u, 241),(uint32_t)(uintptr_t)blob_read_fail,key,result);
        if ((g2_flashdb_candidate_flags() & 1u) || (g2_flashdb_candidate_flags() & 4u))
            g2_flashdb_candidate_compress(0x4800000,(uint32_t)(uintptr_t)blob_read_fail_short,(uint32_t)(uintptr_t)blob_read_fail_short,key,result);
    }
    g2_flashdb_candidate_tick();
    return result;
}
