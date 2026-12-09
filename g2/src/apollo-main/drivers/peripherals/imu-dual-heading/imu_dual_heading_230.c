/* Dual-side compass heading (driver\sensor\imu\imu_dual_heading.c, log module "imu.dual_heading"),
 * added in 2.3.0.24 (stock 0x522ffc..0x524007; the helpers 0x52302c..0x5230d5 sit right before the
 * named functions).  When the compass is opened on the master (HUB_IMUFuncOpenHandler), the master
 * starts a session on the slave (app 0x112, 17-byte peer packets {2, cmd, session, ...}); the slave
 * opens its own compass and sends its heading every 100 ms.  Once three consecutive peer samples
 * agree with the local heading within 45 degrees the master enters "fusion" and slews its output
 * (at most 3 cdeg/ms) to the midpoint of the two headings.  The slave keeps a 3 s lease refreshed by
 * the master's 1 s control packets.  Commands: 1 start, 2 keep-alive, 3 sample, 4 stop.  Lease and
 * stop handling run on the sensor-hub thread (hub messages 9 and 10).  Empty below 2.3.0.24. */
#include <stdint.h>
#include <stddef.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void *osMutexNew(const void *attr);
extern int32_t osMutexAcquire(void *mutex, uint32_t timeout);
extern int32_t osMutexRelease(void *mutex);
extern void *osTimerNew(void (*func)(void *), uint32_t type, void *argument, const void *attr);
extern int32_t osTimerStart(void *timer, uint32_t ticks);
extern int32_t osTimerStop(void *timer);
extern uint32_t osKernelGetTickCount(void);
extern uint8_t audio_uart_device_role_get(void);
extern int32_t iar_abs_509694(int32_t x);
extern uint32_t audio_uart_handshake_send(uint32_t app, const void *bytes, uint32_t length, uint32_t id,
                                          uint32_t event); /* 2.3.0.24 SendDataToPeerExt 0x46b07c */
extern uint32_t semantic_get_state_20074678(void);        /* 2.3.0.24 0x4ba422 compass open */
extern int32_t HUB_Open(uint8_t func_type);               /* 2.3.0.24 0x4baf06 */
extern void hub_post_dual_heading_lease_check(void);      /* 2.3.0.24 0x4ba9f0 */
extern void hub_post_dual_heading_stop_close(uint16_t session); /* 2.3.0.24 0x4baa14 */
extern void hub_close_slave_compass(void);                /* 2.3.0.24 0x4bb708 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);

static const char dh_module[] = "imu.dual_heading";
static const char dh_path[] = G2_STOCK_ROOT "\\driver\\sensor\\imu\\imu_dual_heading.c";
#define DH_LOG(level, fn, line, cflags, text, ...) do {                                         \
    if (audio_log_flags() & 2u)                                                                 \
        audio_log_extended((level), dh_module, dh_path, (fn), (line), (text), ##__VA_ARGS__);   \
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                                   \
        (void)compress_log_output((cflags), "[imu.dual_heading]" text, "[imu.dual_heading]" text, \
                                    ##__VA_ARGS__);                                             \
} while (0)

#define DH_APP_ID 0x112u
#define DH_PEER_EVENT 5u
#define DH_MAGIC 2u
enum { DH_CMD_START = 1u, DH_CMD_KEEPALIVE = 2u, DH_CMD_SAMPLE = 3u, DH_CMD_STOP = 4u };

/* Heading sample: the local one from DRV_IMUCheckCompassEvent, the peer one from a sample packet. */
typedef struct {
    uint32_t tick;      /* +0 sample time */
    int32_t heading;    /* +4 cdeg */
    uint8_t valid;      /* +8 */
    uint8_t mag_valid;  /* +9 */
    uint8_t calibrated; /* +10 */
    uint8_t accuracy;   /* +11 */
    uint8_t anomaly;    /* +12 */
} dual_heading_sample_t;
_Static_assert(sizeof(dual_heading_sample_t) == 16, "sample");

/* Peer packet, 17 bytes. */
typedef struct __attribute__((packed)) {
    uint8_t magic;        /* +0 always 2 */
    uint8_t cmd;          /* +1 */
    uint16_t session;     /* +2 */
    uint16_t seq;         /* +4 sample only */
    uint16_t heading;     /* +6 cdeg 0..35999 */
    uint32_t tick;        /* +8 */
    uint8_t heading_valid; /* +12 fresh sample */
    uint8_t mag_valid;    /* +13 */
    uint8_t calibrated;   /* +14 */
    uint8_t accuracy;     /* +15 */
    uint8_t anomaly;      /* +16 */
} dual_heading_packet_t;
_Static_assert(sizeof(dual_heading_packet_t) == 17, "packet");

/* 2.3.0.24 RAM 0x20075a48. */
static struct {
    void *mutex;                 /* +0 */
    void *lease_timer;           /* +4 */
    uint16_t session;            /* +8 */
    uint16_t tx_seq;             /* +10 */
    uint16_t peer_seq;           /* +12 */
    uint16_t eval_seq;           /* +14 */
    uint32_t last_tx_tick;       /* +16 slave */
    uint32_t last_sample_tick;   /* +20 slave */
    uint32_t last_control_tick;  /* +24 master */
    uint32_t peer_seen_tick;     /* +28 */
    uint32_t peer_sample_tick;   /* +32 */
    uint32_t slew_tick;          /* +36 */
    uint32_t log_tick;           /* +40 */
    int32_t correction;          /* +44 cdeg */
    int32_t target;              /* +48 cdeg */
    dual_heading_sample_t peer;  /* +52 */
    uint8_t open;                /* +68 compass open locally */
    uint8_t active;              /* +69 session active */
    uint8_t peer_online;         /* +70 */
    uint8_t peer_calibrated;     /* +71 */
    uint8_t peer_sample_valid;   /* +72 */
    uint8_t peer_sample_fresh;   /* +73 */
    uint8_t agree_count;         /* +74 */
    uint8_t reject_count;        /* +75 */
    uint8_t fused;               /* +76 */
    uint8_t peer_seq_valid;      /* +77 */
    uint8_t eval_seq_valid;      /* +78 */
    uint8_t last_sample_valid;   /* +79 */
} dh;

/* 2.3.0.24 0x52302c: cdeg into 0..35999. */
static int32_t dh_wrap(int32_t cdeg)
{
    int32_t r = cdeg % 36000;
    return r < 0 ? r + 36000 : r;
}

/* 2.3.0.24 0x523040: signed shortest difference a - b in cdeg. */
static int32_t dh_diff(int32_t a, int32_t b)
{
    int32_t d = dh_wrap(a) - dh_wrap(b);
    if (d >= 18001) d -= 36000;
    else if (d < -18000) d += 36000;
    return d;
}

/* 2.3.0.24 0x523074: 16-bit sequence a newer than b. */
static uint8_t dh_seq_after(uint16_t a, uint16_t b) { return (uint8_t)((int16_t)(a - b) >= 1); }

/* 2.3.0.24 0x523086: tick a later than b. */
static uint8_t dh_tick_after(uint32_t a, uint32_t b) { return (uint8_t)((int32_t)(a - b) >= 1); }

/* 2.3.0.24 0x523096: valid, magnetic, calibrated, accuracy non-zero and no anomaly. */
static uint8_t dh_sample_usable(const dual_heading_sample_t *s)
{
    return (uint8_t)(s->valid && s->mag_valid && s->calibrated && s->accuracy && s->anomaly == 0u);
}

/* 2.3.0.24 0x5230be. */
static void dh_lock(void) { if (dh.mutex != NULL) (void)osMutexAcquire(dh.mutex, 0xffffffffu); }

/* 2.3.0.24 0x5230d6. */
static void dh_unlock(void) { if (dh.mutex != NULL) (void)osMutexRelease(dh.mutex); }

/* 2.3.0.24 0x5230ea. */
static uint32_t dh_send(const dual_heading_packet_t *pkt)
{
    return audio_uart_handshake_send(DH_APP_ID, pkt, sizeof *pkt, 0u, DH_PEER_EVENT);
}

/* 2.3.0.24 0x523100: forget the peer and leave fusion. */
static void dh_reset_peer(void)
{
    __builtin_memset(&dh.peer, 0, sizeof dh.peer);
    dh.peer_online = 0u;
    dh.peer_calibrated = 0u;
    dh.peer_sample_valid = 0u;
    dh.peer_sample_fresh = 0u;
    dh.agree_count = 0u;
    dh.reject_count = 0u;
    dh.fused = 0u;
    dh.target = 0;
    dh.peer_seq_valid = 0u;
    dh.peer_seq = 0u;
    dh.eval_seq_valid = 0u;
    dh.eval_seq = 0u;
    dh.peer_seen_tick = 0u;
    dh.peer_sample_tick = 0u;
}

/* 2.3.0.24 0x523160: slew the correction toward the target, 3 cdeg per ms (at least 1). */
static int32_t dh_slew(int32_t target, uint32_t now)
{
    uint32_t dt = now - dh.slew_tick;
    int32_t err = target - dh.correction;
    dh.slew_tick = now;
    if (dt == 0u) return dh.correction;
    int32_t step = (int32_t)(((uint64_t)dt * 3000u) / 1000u);
    if (step < 1) step = 1;
    if (step < err) err = step;
    else if (err + step < 0) err = -step;
    dh.correction += err;
    return dh.correction;
}

/* 2.3.0.24 0x5231ac: lease timer callback, handled on the sensor-hub thread. */
static void dh_lease_timer_cb(void *argument)
{
    (void)argument;
    hub_post_dual_heading_lease_check();
}

/* 2.3.0.24 0x5231b4 IMU_DualHeadingLeaseCheck (hub message 9): the slave drops the session when
 * the master has been silent for 3 s. */
void IMU_DualHeadingLeaseCheck(void)
{
    static const char fn[] = "IMU_DualHeadingLeaseCheck";
    if (audio_uart_device_role_get() != 2u) return;
    uint32_t now = osKernelGetTickCount();
    dh_lock();
    if (dh.active && now - dh.peer_seen_tick >= 3001u) {
        dh.active = 0u;
        dh.open = 0u;
        dh.correction = 0;
        dh_reset_peer();
        (void)osTimerStop(dh.lease_timer);
        DH_LOG(2u, fn, 219u, 0x08000000u, "master lease expired, close slave compass");
        hub_close_slave_compass();
    }
    dh_unlock();
}

/* 2.3.0.24 0x523246 IMU_DualHeadingStopClose (hub message 10): close the slave compass after the
 * master stopped this session. */
void IMU_DualHeadingStopClose(uint16_t session)
{
    static const char fn[] = "IMU_DualHeadingStopClose";
    if (audio_uart_device_role_get() != 2u) return;
    dh_lock();
    if (!dh.active && dh.session == session && dh.open) {
        dh.open = 0u;
        dh.correction = 0;
        dh_reset_peer();
        DH_LOG(2u, fn, 238u, 0x08400000u, "close stopped session=%u slave compass", (uint32_t)session);
        hub_close_slave_compass();
    }
    dh_unlock();
}

/* 2.3.0.24 0x5232d8 IMU_DualHeadingInit (hub_thread_entry): mutex and the periodic lease timer. */
void IMU_DualHeadingInit(void)
{
    static const char fn[] = "IMU_DualHeadingInit";
    if (dh.mutex == NULL) {
        dh.mutex = osMutexNew(NULL);
        if (dh.mutex == NULL)
            DH_LOG(1u, fn, 249u, 0x04000000u, "create mutex failed");
    }
    if (dh.lease_timer == NULL) {
        dh.lease_timer = osTimerNew(dh_lease_timer_cb, 1u, NULL, NULL);
        if (dh.lease_timer == NULL)
            DH_LOG(1u, fn, 258u, 0x04000000u, "create lease timer failed");
    }
}

/* 2.3.0.24 0x523396 IMU_DualHeadingOpen (compass FuncOpen): the master starts a new session. */
void IMU_DualHeadingOpen(void)
{
    static const char fn[] = "IMU_DualHeadingOpen";
    dual_heading_packet_t pkt;
    uint8_t send = 0u;
    __builtin_memset(&pkt, 0, sizeof pkt);
    IMU_DualHeadingInit();
    dh_lock();
    dh.open = 1u;
    dh.last_tx_tick = 0u;
    dh.last_sample_tick = 0u;
    dh.last_sample_valid = 0u;
    dh.last_control_tick = 0u;
    dh.slew_tick = osKernelGetTickCount();
    dh.correction = 0;
    dh.target = 0;
    if (audio_uart_device_role_get() == 1u) {
        dh.session++;
        if (dh.session == 0u) dh.session = 1u;
        dh.active = 1u;
        dh.tx_seq = 0u;
        dh_reset_peer();
        pkt.magic = DH_MAGIC;
        pkt.cmd = DH_CMD_START;
        pkt.session = dh.session;
        send = 1u;
    }
    dh_unlock();
    if (send && dh_send(&pkt) != 0u)
        DH_LOG(2u, fn, 296u, 0x08000000u, "send start failed");
}

/* 2.3.0.24 0x523470 IMU_DualHeadingClose (compass FuncClose): the master stops its session. */
void IMU_DualHeadingClose(void)
{
    static const char fn[] = "IMU_DualHeadingClose";
    dual_heading_packet_t pkt;
    uint8_t send = 0u;
    __builtin_memset(&pkt, 0, sizeof pkt);
    dh_lock();
    if (audio_uart_device_role_get() == 1u && dh.active) {
        pkt.magic = DH_MAGIC;
        pkt.cmd = DH_CMD_STOP;
        pkt.session = dh.session;
        send = 1u;
    }
    dh.open = 0u;
    dh.active = 0u;
    dh.correction = 0;
    dh_reset_peer();
    dh_unlock();
    if (dh.lease_timer != NULL) (void)osTimerStop(dh.lease_timer);
    if (send && dh_send(&pkt) != 0u)
        DH_LOG(2u, fn, 324u, 0x08000000u, "send stop failed");
}

/* 2.3.0.24 0x52352e DualHeading_ProcessMasterControl: once a second a keep-alive, or a new start
 * when the slave went quiet for 250 ms. */
static void dh_master_control(uint32_t now, dual_heading_packet_t *pkt, uint8_t *send)
{
    static const char fn[] = "DualHeading_ProcessMasterControl";
    if (now - dh.last_control_tick < 1000u) return;
    uint8_t alive = (uint8_t)(dh.peer_online && now - dh.peer_seen_tick < 251u);
    if (!alive) {
        if (dh.peer_online)
            DH_LOG(2u, fn, 342u, 0x08400000u, "peer offline session=%u, resend start", (uint32_t)dh.session);
        dh_reset_peer();
    }
    dh.last_control_tick = now;
    pkt->magic = DH_MAGIC;
    pkt->cmd = alive ? DH_CMD_KEEPALIVE : DH_CMD_START;
    pkt->session = dh.session;
    *send = 1u;
}

/* 2.3.0.24 0x5235e2 DualHeading_LeaveFusionLocked. */
static void dh_leave_fusion(const char *reason)
{
    static const char fn[] = "DualHeading_LeaveFusionLocked";
    if (dh.fused)
        DH_LOG(2u, fn, 356u, 0x08400000u, "leave fusion: %s", reason);
    dh.fused = 0u;
    dh.agree_count = 0u;
    dh.reject_count = 0u;
    dh.target = 0;
}

/* 2.3.0.24 0x523652: leave fusion when the peer link, the peer sample or the local sample is bad. */
static void dh_check_links(const dual_heading_sample_t *local, uint32_t now)
{
    if (!dh.peer_online || now - dh.peer_seen_tick >= 251u)
        dh_leave_fusion("peer link timeout");
    else if (!dh.peer_sample_valid || now - dh.peer_sample_tick >= 501u)
        dh_leave_fusion("peer sample stale");
    else if (!dh_sample_usable(local))
        dh_leave_fusion("local sample uncalibrated");
}

/* 2.3.0.24 0x5236a2 DualHeading_EvaluatePeerSampleLocked: each new peer sample either counts
 * toward fusion (|difference| < 45 deg, three in a row) or toward leaving it (three rejects). */
static void dh_evaluate_peer(const dual_heading_sample_t *local)
{
    static const char fn[] = "DualHeading_EvaluatePeerSampleLocked";
    int32_t diff = 0;
    uint8_t agree = 0u;
    if (!dh.peer_seq_valid) return;
    if (dh.eval_seq_valid && dh.eval_seq == dh.peer_seq) return;
    dh.eval_seq = dh.peer_seq;
    dh.eval_seq_valid = 1u;
    if (dh.peer_sample_fresh && dh_sample_usable(local)) {
        diff = dh_diff(local->heading, dh.peer.heading);
        agree = (uint8_t)(iar_abs_509694(diff) < 4501);
    }
    if (!agree) {
        dh.agree_count = 0u;
        if (dh.fused && dh.reject_count < 3u) {
            dh.reject_count++;
            if (dh.reject_count >= 3u) dh_leave_fusion("peer sample rejected");
        }
        return;
    }
    dh.reject_count = 0u;
    if (!dh.fused) {
        if (dh.agree_count < 3u) dh.agree_count++;
        if (dh.agree_count < 3u) return;
        dh.fused = 1u;
        DH_LOG(2u, fn, 428u, 0x08400000u, "enter fusion, difference=%d cdeg", diff);
    }
    dh.target = diff / -2;
}

/* 2.3.0.24 0x5237bc DualHeading_ProcessMasterSample: output = local heading + slewed correction. */
static uint8_t dh_master_sample(const dual_heading_sample_t *local, uint32_t now, int32_t *out)
{
    static const char fn[] = "DualHeading_ProcessMasterSample";
    *out = dh_wrap(local->heading);
    if (!local->valid) {
        dh.slew_tick = now;
        return 0u;
    }
    dh_check_links(local, now);
    dh_evaluate_peer(local);
    (void)dh_slew(dh.target, now);
    *out = dh_wrap(local->heading + dh.correction);
    if (now - dh.log_tick >= 1000u) {
        dh.log_tick = now;
        int32_t peer = dh.peer_sample_valid ? dh.peer.heading : -1;
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, dh_module, dh_path, fn, 465u,
                               "M st: local=%d peer=%d out=%d corr=%d tgt=%d fus=%u cnt=%u fail=%u lcal=%u/%u pcal=%u/%u seen=%u",
                               dh_wrap(local->heading), peer, *out, dh.correction, dh.target, dh.fused,
                               dh.agree_count, dh.reject_count, local->calibrated, local->accuracy,
                               dh.peer_calibrated, dh.peer.accuracy, dh.peer_online);
        /* 2.3.0.24 0x5238f0: stock computes this record's argument-count field from peer_calibrated
         * (13 arguments overflow the 4-bit count); kept as stock. */
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x08000000u | (((uint32_t)dh.peer_calibrated & 15u) << 22),
                                        "[imu.dual_heading]M st: local=%d peer=%d out=%d corr=%d tgt=%d fus=%u cnt=%u fail=%u lcal=%u/%u pcal=%u/%u seen=%u",
                                        "[imu.dual_heading]M st: local=%d peer=%d out=%d corr=%d tgt=%d fus=%u cnt=%u fail=%u lcal=%u/%u pcal=%u/%u seen=%u",
                                        dh_wrap(local->heading), peer, *out, dh.correction, dh.target, dh.fused,
                                        dh.agree_count, dh.reject_count, local->calibrated, local->accuracy,
                                        dh.peer_calibrated, dh.peer.accuracy, dh.peer_online);
    }
    return 1u;
}

/* 2.3.0.24 0x523908 DualHeading_ProcessSlaveSample: every 100 ms the local heading goes to the master. */
static void dh_slave_sample(const dual_heading_sample_t *local, uint32_t now, dual_heading_packet_t *pkt,
                            uint8_t *send)
{
    static const char fn[] = "DualHeading_ProcessSlaveSample";
    if (!dh.active) return;
    if (now - dh.last_tx_tick < 100u) return;
    dh.last_tx_tick = now;
    pkt->magic = DH_MAGIC;
    pkt->cmd = DH_CMD_SAMPLE;
    pkt->session = dh.session;
    dh.tx_seq++;
    pkt->seq = dh.tx_seq;
    pkt->heading = (uint16_t)dh_wrap(local->heading);
    pkt->tick = local->tick;
    uint8_t newer = (uint8_t)(!dh.last_sample_valid || dh_tick_after(local->tick, dh.last_sample_tick));
    uint8_t fresh = (uint8_t)(local->valid && newer && now - local->tick < 201u);
    if (local->valid && newer) {
        dh.last_sample_tick = local->tick;
        dh.last_sample_valid = 1u;
    }
    pkt->heading_valid = fresh;
    pkt->mag_valid = fresh ? local->mag_valid : 0u;
    pkt->calibrated = local->calibrated;
    pkt->accuracy = local->accuracy;
    pkt->anomaly = local->anomaly;
    *send = 1u;
    if (now - dh.log_tick >= 1000u) {
        dh.log_tick = now;
        DH_LOG(2u, fn, 516u, 0x0a400000u,
               "S tx: session=%u seq=%u heading=%u hv=%u mhv=%u cal=%u acc=%u anomaly=%u age=%u",
               (uint32_t)pkt->session, (uint32_t)pkt->seq, (uint32_t)pkt->heading, (uint32_t)pkt->heading_valid,
               (uint32_t)pkt->mag_valid, (uint32_t)pkt->calibrated, (uint32_t)pkt->accuracy,
               (uint32_t)pkt->anomaly, now - local->tick);
    }
}

/* 2.3.0.24 0x523a6e IMU_DualHeadingProcessLocal (DRV_IMUCheckCompassEvent): returns 1 with the
 * fused heading in *out on the master. */
uint8_t IMU_DualHeadingProcessLocal(const dual_heading_sample_t *local, int32_t *out)
{
    static const char fn[] = "IMU_DualHeadingProcessLocal";
    dual_heading_packet_t pkt;
    uint8_t send = 0u, ret = 0u;
    __builtin_memset(&pkt, 0, sizeof pkt);
    if (local == NULL || out == NULL) return 0u;
    uint32_t now = osKernelGetTickCount();
    dh_lock();
    if (!dh.open) {
        dh_unlock();
        return 0u;
    }
    if (audio_uart_device_role_get() == 1u) {
        dh_master_control(now, &pkt, &send);
        ret = dh_master_sample(local, now, out);
    } else if (audio_uart_device_role_get() == 2u) {
        dh_slave_sample(local, now, &pkt, &send);
    }
    dh_unlock();
    if (send && dh_send(&pkt) != 0u)
        DH_LOG(2u, fn, 548u, 0x08400000u, "send command=%u failed", (uint32_t)pkt.cmd);
    return ret;
}

/* 2.3.0.24 0x523b54 DualHeading_HandleStart (slave): (re)start the session, arm the 250 ms lease
 * check and open the local compass. */
static void dh_handle_start(const dual_heading_packet_t *pkt, uint32_t now)
{
    static const char fn[] = "DualHeading_HandleStart";
    if (audio_uart_device_role_get() != 2u) return;
    IMU_DualHeadingInit();
    dh_lock();
    if (!dh.active || dh.session != pkt->session) {
        DH_LOG(2u, fn, 565u, 0x08c00000u, "start session=%u (prev=%u active=%u)", (uint32_t)pkt->session,
               (uint32_t)dh.session, (uint32_t)dh.active);
        dh.session = pkt->session;
        dh.tx_seq = 0u;
        dh.last_tx_tick = 0u;
        dh.last_sample_tick = 0u;
        dh.last_sample_valid = 0u;
    }
    dh.active = 1u;
    dh.peer_seen_tick = now;
    uint8_t need_open = (uint8_t)(dh.open == 0u);
    dh_unlock();
    if (dh.lease_timer != NULL && osTimerStart(dh.lease_timer, 250u) != 0)
        DH_LOG(2u, fn, 579u, 0x08000000u, "start lease timer failed");
    if (need_open && semantic_get_state_20074678() == 0u)
        (void)HUB_Open(2u);
}

/* 2.3.0.24 0x523c70 (slave): keep-alive refreshes the lease. */
static void dh_handle_keepalive(const dual_heading_packet_t *pkt, uint32_t now)
{
    if (audio_uart_device_role_get() != 2u) return;
    dh_lock();
    if (dh.active && dh.session == pkt->session) dh.peer_seen_tick = now;
    dh_unlock();
}

/* 2.3.0.24 0x523cc4 DualHeading_HandleSample (master): keep the newest usable peer sample. */
static void dh_handle_sample(const dual_heading_packet_t *pkt, uint32_t now)
{
    static const char fn[] = "DualHeading_HandleSample";
    dual_heading_sample_t s;
    __builtin_memset(&s, 0, sizeof s);
    if (audio_uart_device_role_get() != 1u) return;
    s.tick = pkt->tick;
    s.heading = (int32_t)pkt->heading;
    s.valid = pkt->heading_valid;
    s.mag_valid = pkt->mag_valid;
    s.calibrated = pkt->calibrated;
    s.accuracy = pkt->accuracy;
    s.anomaly = pkt->anomaly;
    dh_lock();
    if (!dh.active || dh.session != pkt->session) {
        dh_unlock();
        return;
    }
    if (dh.peer_seq_valid && !dh_seq_after(pkt->seq, dh.peer_seq)) {
        dh_unlock();
        return;
    }
    dh.peer_seq = pkt->seq;
    dh.peer_seq_valid = 1u;
    if (!dh.peer_online)
        DH_LOG(2u, fn, 630u, 0x08800000u, "peer online session=%u seq=%u", (uint32_t)pkt->session,
               (uint32_t)pkt->seq);
    dh.peer_online = 1u;
    dh.peer_seen_tick = now;
    if ((dh_sample_usable(&s) ? 1u : 0u) != dh.peer_calibrated) {
        dh.peer_calibrated ^= 1u;
        DH_LOG(2u, fn, 642u, 0x09c00000u, "peer cal -> %u: hv=%u mhv=%u cal=%u acc=%u anomaly=%u heading=%d",
               (uint32_t)dh.peer_calibrated, (uint32_t)s.valid, (uint32_t)s.mag_valid, (uint32_t)s.calibrated,
               (uint32_t)s.accuracy, (uint32_t)s.anomaly, s.heading);
    }
    if (dh_sample_usable(&s)) {
        dh.peer = s;
        dh.peer_sample_valid = 1u;
        dh.peer_sample_fresh = 1u;
        dh.peer_sample_tick = now;
    } else {
        dh.peer_sample_fresh = 0u;
    }
    dh_unlock();
}

/* 2.3.0.24 0x523e90 (slave): the master's stop ends the session; the compass closes on the hub thread. */
static void dh_handle_stop(const dual_heading_packet_t *pkt)
{
    uint8_t stopped = 0u;
    if (audio_uart_device_role_get() != 2u) return;
    dh_lock();
    if (dh.active && dh.session == pkt->session) {
        dh.active = 0u;
        stopped = 1u;
    }
    dh_unlock();
    if (stopped && dh.lease_timer != NULL) (void)osTimerStop(dh.lease_timer);
    if (stopped) hub_post_dual_heading_stop_close(pkt->session);
}

/* 2.3.0.24 0x523f90: registry row 0x112 data handler, peer event 5 with a 17-byte packet. */
int32_t IMU_DualHeadingDataHandler(uint32_t event, const uint8_t *data, uint32_t len)
{
    dual_heading_packet_t pkt;
    if (event != DH_PEER_EVENT || data == NULL || len != sizeof pkt) return -1;
    __builtin_memcpy(&pkt, data, sizeof pkt);
    if (pkt.magic != DH_MAGIC) return -1;
    uint32_t now = osKernelGetTickCount();
    switch (pkt.cmd) {
    case DH_CMD_START: dh_handle_start(&pkt, now); break;
    case DH_CMD_KEEPALIVE: dh_handle_keepalive(&pkt, now); break;
    case DH_CMD_SAMPLE: dh_handle_sample(&pkt, now); break;
    case DH_CMD_STOP: dh_handle_stop(&pkt); break;
    default: return -1;
    }
    return 0;
}
#endif
