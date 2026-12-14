/*
 * media_patch.c - START_CDDVD_PATCH .. CDDVD_IS_PS1  (mechacon bus)
 *
 * Every "snb IO_CDDVD_OE_A_1Q / clrb 1R / nop / setb 1R" edge wait of the
 * asm is one mech_read().  Writes go through the PIO writer, which applies a
 * nibble at the next OE edge exactly where the asm did `mov IO_CDDVD_BUS,w`
 * right after detecting the edge.
 */
#include "routines.h"
#include "mech_bus.h"
#include "console_io.h"
#include "patch_tables.h"
#include "config.h"
#include "debug_log.h"
#include "hardware/gpio.h"
#include "hardware/structs/sio.h"
#include "pico/time.h"

#define IB   (MECH_I | MECH_B)
#define IGB  (MECH_I | MECH_G | MECH_B)
#define IG   (MECH_I | MECH_G)

/* ---- fast sync reader -----------------------------------------------------
 * On the 75k the strobes inside the sync sequences are only 280-360 ns apart
 * (v7: ~770 ns).  The word for strobe k is pushed ~90 ns after A fell, so the
 * CPU has ~200 ns to see it, match it and fire the writer before strobe k+1
 * falls.  The general wait loops (function calls, ISR poll, heartbeat per
 * word) took longer, so every patch landed one strobe late (DSLogic capture
 * with v26: 1-byte patch on k+2 instead of k+1, region nibbles shifted by one).
 *
 * rd_fast() spins on the FIFO flag only and does the slow housekeeping only
 * every 64 empty spins.  *fresh = the word arrived while we were spinning on
 * an empty FIFO, i.e. it is at most a few ns old - only then is firing on it
 * safe; an older word (CPU behind) means the next strobe may already be
 * under way, and the match is skipped (the drive repeats its syncs). */
#define RD_CE_LOW 0x100u
static void rb_region_check(bool force);

/* fmask != 0: this is the last strobe of a sync.  If the word is fresh and
 * (w & fmask) == fval, the writer is fired right here, a few instructions
 * after the word arrived, before anything else (trace, return, compare).
 * The 75k gives ~230 ns from the push to the next strobe; the v35 capture
 * showed the 1-byte and region patches firing ~10 ns too late after the
 * general compare/branch code (the FC patch, fired with fewer instructions,
 * was on time). */
static inline __attribute__((always_inline)) uint32_t rd_fast_fire(bool ce, bool *fresh,
                                                                   uint32_t fmask, uint32_t fval)
{
    const uint32_t empty = 1u << (PIO_FSTAT_RXEMPTY_LSB + MECH_READ_SM);
    const uint32_t cem = 1u << BIOS_CE_PIN;
    io_ro_32 *fstat = &MECH_PIO->fstat;
    bool f = false;
    if (*fstat & empty) {
        for (;;) {
            for (int i = 0; i < 64; i++) {
                if (!(*fstat & empty)) { f = true; goto got; }
                if (ce && !(sio_hw->gpio_in & cem)) return RD_CE_LOW;
            }
            rb_region_check(false);
            mech_rise_poll();
            ice_isr_poll();
            mech_heartbeat();
            if (!(*fstat & empty)) goto got;      /* came in during the above */
        }
    }
got:;
    uint32_t w = MECH_PIO->rxf[MECH_READ_SM];
    if (fmask && f && (w & MECH_RAW(fmask)) == MECH_RAW(fval))
        hw_set_bits(&MECH_PIO->ctrl, 1u << (PIO_CTRL_SM_ENABLE_LSB + MECH_OUT_SM));
    w = MECH_GATHER(w);
    uint32_t n = mech_trace_n;
    mech_trace[n % MECH_TRACE_LEN] = (uint8_t)w;
    mech_trace_n = n + 1;
#if MECH_RISE_TRACE
    mech_rise_poll();
#endif
    *fresh = f;
    return w;
}
#define rd_fast(ce, fresh) rd_fast_fire((ce), (fresh), 0, 0)

/* V1toV8_CONSOLE_CDDVD_START: 4 consecutive edges with I=1,B=1 */
static void v1_to_v8_sync(void)
{
    mech_heartbeat_where("v1-v8 sync 4x I,B=1", false);
    for (;;) {
        int n = 4;
        while (n && (mech_read() & IB) == IB) n--;
        if (n == 0) return;
    }
}

/* V9toV14_CONSOLE_CDDVD_START .. V9toV12_AND_BYTE_SYNC2
 * returns false if the asm would sleep (DVD media in PSX mode)
 *
 * "patch bus first time" (FC path, DVD-R / DVD-RW / DVD9 media), asm:
 *     DC1 = 15 ; ... SYNC2 sees FC on edge k
 *     call MECHACON_WAIT_OE        ; edges k+1 .. k+15
 *     wait edge k+16 ; clrb 1R ; mov !rb,#$1f   ; G,H,I driven 0
 *     DC1 = 5 ; call MECHACON_WAIT_OE  ; edges k+17 .. k+21
 *     mov w,#$ff ; mov !rb,w       ; release
 * The release comes ~10 SX cycles (~200 ns) after the k+21 edge was seen,
 * i.e. ~250 ns after A fell - around the end of strobe k+21, so k+21 is
 * still driven when the mechacon latches it.  Here: drive from the k+16
 * edge, hold through k+21, release MECH_FC_RELEASE_NS after the k+21 edge.
 * The whole stream is pre-armed and fired on the FC match, so every word is
 * tied to a strobe count in the PIO and CPU latency cannot shift it. */
#ifndef MECH_FC_RELEASE_NS
#define MECH_FC_RELEASE_NS 250
#endif
#ifndef MECH_FC_SKIP
#define MECH_FC_SKIP  15                         /* asm: VAR_DC1 = 15 */
#endif
#ifndef MECH_FC_DRIVE
#define MECH_FC_DRIVE 6                          /* asm: byte #1 + 5 */
#endif
#define FC_SKIP   MECH_FC_SKIP
#define FC_DRIVE  MECH_FC_DRIVE                  /* asm: k+16 .. k+21 */
#define FC_EDGES  (FC_SKIP + FC_DRIVE)
#define FC_WORDS  (FC_EDGES + 1)
/* MECH_FC_SECOND (75k test): the backup's first copy of the disc-type bytes
 * sits on k+17..k+20 ("0F 25 0F 25", D5 = G cleared by the asm patch); the
 * 75k sends a second block where the backup still has D5 set on the odd
 * strobes k+33,35,37,39 (original: D5 clear there).  Clear I,H,G on just
 * those four strobes, each released on the next strobe. */
#ifndef MECH_FC_SECOND
#define MECH_FC_SECOND 0
#endif
#if MECH_FC_SECOND
#define FC2_FIRST 33
#define FC2_GAP   (FC2_FIRST - FC_EDGES - 1)     /* k+22 .. k+32 */
#define FC2_N     8                              /* k+33 .. k+40 */
#define FC_EDGES_ALL (FC_EDGES + FC2_GAP + FC2_N)
#define FC_WORDS_ALL (FC_WORDS + FC2_GAP + FC2_N)
#else
#define FC_EDGES_ALL FC_EDGES
#define FC_WORDS_ALL FC_WORDS
#endif
static uint32_t s_fc[FC_WORDS_ALL];
/* asm/FINAL.asm: !rb = %00011111 -> I,H,G driven 0, B left alone.
 * MECH_FC_DRIVE_B (test option): also drive B = 0.  On the 75k the I and G
 * lines are already 0 on k+16..k+21 for every disc captured, and only B
 * differs between an original (0 0 1 0 1 0) and the backup (0 1 1 1 1 0);
 * the old H2O v1.12 source drove rb.0 here too ("only F,G bit need patch",
 * with B/F swapped between the v9 kit and the final pinout). */
#ifndef MECH_FC_DRIVE_B
#define MECH_FC_DRIVE_B 0
#endif
#define FC_DIRS (MECH_NIB_G | MECH_NIB_H | MECH_NIB_I | (MECH_FC_DRIVE_B ? MECH_NIB_B : 0u))
const char *mech_v9_path = "-";

static void fc_build(void)
{
    size_t k = 0;
    while (k < FC_SKIP) s_fc[k++] = MECH_WORD(0, 0, false);            /* k+1..k+15: bus free */
    while (k < FC_EDGES)                                                /* k+16..k+21: G,H,I = 0 */
        s_fc[k++] = MECH_WORD(0, FC_DIRS, false);
    /* release, MECH_FC_RELEASE_NS after the k+21 edge (pre-delay is
     * (n+1) x 4 PIO cycles) */
    int d = (int)(ICE_NS_TO_CYCLES(MECH_FC_RELEASE_NS) / 4) - 1;
    if (d < 0) d = 0;
    if (d > 31) d = 31;
    s_fc[k++] = MECH_WORD_DLY(0, 0, true, (uint32_t)d);
#if MECH_FC_SECOND
    for (int i = 0; i < FC2_GAP; i++) s_fc[k++] = MECH_WORD(0, 0, false);
    for (int i = 0; i < FC2_N; i++)                /* odd: drive, even: release */
        s_fc[k++] = MECH_WORD(0, (i & 1) ? 0u : (uint32_t)FC_DIRS, false);
#endif
}

static void writer_idle(void) { mech_out_arm(NULL, 0); mech_out_fire(); }

static void fc_dump(void);

/* ICE_FC_LATE_FIRE: the FC word was already queued when the CPU got to it, so
 * firing the full stream now would start late.  The stream begins with
 * FC_SKIP do-nothing words: drop one for every strobe that has passed since FC
 * and the drive still lands on k+16..k+21 of THIS FC, instead of skipping to a
 * later one.  fc = mech_trace index of the FC strobe.  The writer is enabled
 * right after a newly arrived word (that strobe is still active), so its first
 * word applies on the next strobe.  false = too far behind. */
#ifndef MECH_FC_LATE_FIRE
#define MECH_FC_LATE_FIRE 0
#endif
#if MECH_FC_LATE_FIRE
static uint32_t s_fc_late;                       /* strobes dropped, for the log */

static bool __not_in_flash_func(fc_fire_late)(uint32_t fc)
{
    const uint32_t stall = 1u << (PIO_FDEBUG_RXSTALL_LSB + MECH_READ_SM);
    if (pio_sm_is_rx_fifo_full(MECH_PIO, MECH_READ_SM)) return false;  /* count unsafe */
    MECH_PIO->fdebug = stall;
    for (;;) {
        while (!mech_rx_empty()) (void)mech_take();           /* backlog */
        uint32_t skip = mech_trace_n - 1u - fc + 2u;          /* two strobes to arm */
        if (skip > FC_SKIP || (MECH_PIO->fdebug & stall)) return false;
        mech_out_arm(s_fc + skip, FC_WORDS_ALL - skip);
        while (mech_trace_n - 1u - fc < skip - 1u) {
            while (mech_rx_empty()) ice_isr_poll();
            (void)mech_take();
        }
        if (!mech_rx_empty()) continue;                       /* behind: again */
        while (mech_rx_empty()) ice_isr_poll();
        mech_out_fire();                      /* first, then the bookkeeping */
        (void)mech_take();
        s_fc_late = skip;
        mech_out_finish(FC_EDGES_ALL - skip);
        return true;
    }
}
#endif

static bool v9_to_v14_sync_and_first_patch(void)
{
    mech_heartbeat_where("v9-v14 sync FA-FC/FF", false);
    fc_build();
    bool fresh;
    for (;;) {
        /* arm at the top, not between the sync bytes */
        if (!st.psx_flag) mech_out_arm(s_fc, FC_WORDS_ALL);
        /* SYNC1: wait for I=1,G=1,B=0 ("FA-FC") */
        while ((rd_fast(false, &fresh) & IGB) != IG) { }
        /* L2: next must be all ones ("FF") or all zero ("00") */
        uint32_t v = rd_fast(false, &fresh) & IGB;
        if (v != IGB && v != 0) continue;
        /* SYNC2: "FC" fires inside the read */
        v = rd_fast_fire(false, &fresh, st.psx_flag ? 0u : IGB, IG) & IGB;
        if (v == IG && !st.psx_flag && fresh) {   /* fired: finish, log later */
            mech_out_finish(FC_EDGES_ALL);
            writer_idle();
            mech_v9_path = "FC (bus patched first time)";
            fc_dump();
            return true;
        }
        if (v == IGB) {                       /* "FF" -> PATCH1_POST */
            writer_idle();
            mech_v9_path = "FF (no first patch)";
            return true;
        }
        if (v != IG) continue;                /* not "FC" -> restart   */
        if (st.psx_flag) {                    /* PS2_MODE_RB_IO_SET_SLEEP */
            writer_idle();
            return false;
        }
#if MECH_FC_LATE_FIRE
        if (fc_fire_late(mech_trace_n - 1u)) {
            writer_idle();
            mech_v9_path = "FC (bus patched, caught up after a late match)";
            DBG("mech: FC seen late, patch started %u strobes in", (unsigned)s_fc_late);
            fc_dump();
            return true;
        }
#endif
        mech_late_skips++;                    /* FC seen too late: next one */
    }
}

/* one edge of ALL_CDDVD_PATCH1_GET_SYNC_BIT, with the BIOS-CS exit:
 *     sb IO_BIOS_CS ; jmp CDDVD_IS_PS1
 * leaves when CS is LOW (the BIOS is being read again = the disc is booting).
 * CS HIGH is the idle state while the drive spins up. */
typedef enum { EDGE_OK, EDGE_FAIL, EDGE_CS_LOW } edge_r;

/* ---- debug read-back of the mechacon patches ----------------------------
 * For each strobe around a patch: the bus at the sample point (what the asm
 * would read), the bus late in the strobe (what the mechacon latches), what
 * the patch wanted and which bits it drove.  One hex digit per strobe,
 * bit3..0 = I,H,G,B, 4 strobes per line.  "A-late" = MECH_READBACK_NS after
 * A fell, A still low: the Pico and the mechacon-side driver both on the bus.
 * If (A-late & drive) != (want & drive)
 * on a driven strobe, the Pico lost the bus to the mechacon side (drive
 * strength / series resistance) or wrote on the wrong strobe. */
#if MECH_PATCH_TRACE
#define RB_MAX 52
static uint8_t  s_rb_want[RB_MAX], s_rb_drv[RB_MAX];
static uint32_t s_rb_first, s_rb_n;
static bool     s_rb_pending;

static void rb_dump(const char *what, uint32_t first, uint32_t n)
{
    for (uint32_t o = 0; o < n; o += 4) {
        uint32_t sv = 0, rv = 0, wv = 0, dv = 0;
        for (uint32_t k = o; k < o + 4; k++) {
            uint32_t i = first + k;
            bool ok = k < n;
            sv = (sv << 4) | (ok ? mech_trace[i % MECH_TRACE_LEN] : 0);
#if MECH_RISE_TRACE
            rv = (rv << 4) | (ok ? mech_rise[i % MECH_TRACE_LEN] : 0);
#else
            (void)rv;
#endif
            wv = (wv << 4) | (ok ? s_rb_want[k] : 0);
            dv = (dv << 4) | (ok ? s_rb_drv[k] : 0);
        }
#if MECH_RISE_TRACE
        DBG("  %s +%02u: sample %04x  A-late %04x  want %04x  drive %04x",
            what, (unsigned)o, (unsigned)sv, (unsigned)rv, (unsigned)wv, (unsigned)dv);
#else
        /* flip-flop wiring: the writer drives at the /1Q edge, before the
         * +sample point, so "sample" on a driven strobe is what the Pico
         * holds on the bus (want) unless the drive side wins the bus */
        DBG("  %s +%02u: sample %04x  want %04x  drive %04x",
            what, (unsigned)o, (unsigned)sv, (unsigned)wv, (unsigned)dv);
#endif
    }
}

static void rb_wait_rise(uint32_t upto)
{
#if MECH_RISE_TRACE
    uint32_t t0 = time_us_32();
    while ((int32_t)(mech_rise_n - upto) < 0 && time_us_32() - t0 < 20) mech_rise_poll();
#else
    (void)upto;
#endif
}

static uint32_t rb_rise_n(void)
{
#if MECH_RISE_TRACE
    return mech_rise_n;
#else
    return mech_trace_n;
#endif
}

static void fc_dump(void)
{
    /* strobes k-2..k+21: k-2..k = FC sync, k+16..k+21 driven */
    uint32_t n = 3 + FC_EDGES_ALL, first = mech_trace_n - n;
    for (uint32_t o = 0; o < n; o++) { s_rb_want[o] = 0; s_rb_drv[o] = 0; }
    for (uint32_t o = 3 + FC_SKIP; o < 3 + FC_SKIP + FC_DRIVE; o++)
        s_rb_drv[o] = FC_DIRS;
#if MECH_FC_SECOND
    for (uint32_t m = FC2_FIRST; m < FC2_FIRST + FC2_N; m += 2) s_rb_drv[m + 2] = FC_DIRS;
#endif
    rb_wait_rise(mech_trace_n);
    DBG("mech: FC first patch read-back, strobes k-2..k+%u (k = FC, k+%u..k+%u driven 0%s)",
        (unsigned)FC_EDGES_ALL, (unsigned)(FC_SKIP + 1), (unsigned)FC_EDGES,
        MECH_FC_SECOND ? ", plus k+33/35/37/39" : "");
    rb_dump("fc    ", first, n);
}

static void rb_region_check(bool force)
{
    if (!s_rb_pending) return;
    uint32_t need = s_rb_first + s_rb_n;
    if (!force && ((int32_t)(mech_trace_n - need) < 0 || (int32_t)(rb_rise_n() - need) < 0))
        return;
    s_rb_pending = false;
    uint32_t n = s_rb_n;
    if (force) { uint32_t have = mech_trace_n - s_rb_first; if (have < n) n = have; }
    DBG("mech: region patch read-back, strobes j..j+%u (j+0..8 = 3x FA FF FF, "
        "j+9..24 = nibbles, j+25 = release)", (unsigned)(n - 1));
    rb_dump("region", s_rb_first, n);
}
#else
static inline void rb_region_check(bool force) { (void)force; }
static void fc_dump(void) { }
#endif

/* CDDVD_PATCH_POST_RB_INPUT does not reset /1R before "jmp
 * ALL_CDDVD_PATCH1_GET_SYNC_BIT" (SOFT_RST repeat), so /1Q is still low at the
 * top and the first FA test reads the bus of that last patch edge again
 * instead of waiting for a new one.  s_replay holds that edge. */
static int s_replay = -1;

ice_st_t __not_in_flash_func(start_cddvd_patch)(void)
{
    mech_rise_sync();                /* = mech_flush + read-back in step */
    s_replay = -1;
    mech_late_skips = 0;
    /* writer idle and running (an armed-but-unfired stream from a previous
     * pass, left when the CS exit was taken, is dropped here) */
    mech_out_arm(NULL, 0);
    mech_out_fire();

#if !MECH_PATCH
    /* test build: never drive the mechacon bus.  Only the BIOS patches run;
     * wait for the BIOS CE low exit as the region loop would. */
    DBG("START_CDDVD_PATCH: MECH_PATCH=OFF - mechacon bus left alone, waiting for BIOS CE low");
    mech_heartbeat_where("no mech patch, waiting for BIOS CE low", true);
    while (gpio_get(BIOS_CE_PIN)) {
        if (!mech_rx_empty()) (void)mech_take();
        mech_heartbeat();
    }
    goto is_ps1;
#endif

    /* which mechacon generation? */
    bool v9plus = st.v14_flag || st.jap_v8 || st.bios_rev == '0' || st.bios_rev >= '7';
    DBG("START_CDDVD_PATCH: %s mechacon path (rev '%c' v14=%u jap_v8=%u), psx=%u",
        v9plus ? "v9-v14" : "v1-v8", DBG_CH(st.bios_rev), st.v14_flag, st.jap_v8,
        st.psx_flag);
    if (!v9plus) {
        v1_to_v8_sync();
        DBG("mech: v1-v8 sync done");
    } else {
        if (!v9_to_v14_sync_and_first_patch()) {
            DBG("mech: DVD media in PS1 mode -> sleep");
            return ST_SLEEP;
        }
        DBG("mech: v9-v14 sync done, path %s, late matches skipped %u", mech_v9_path, (unsigned)mech_late_skips);
        /* V9toV12_CONSOLE_PATCH1_POST */
        if (st.psx_flag) return ST_PS1_MODE_START_PATCH;
    }

    /* the asm's only CS test in the mechacon code: top of
     * ALL_CDDVD_PATCH1_GET_SYNC_BIT ("sb IO_BIOS_CS ; jmp CDDVD_IS_PS1") */
    mech_heartbeat_where("region sync FA FF FF 01 00 00 01 / CS-low exit (asm)", true);

    /* 1-byte patch, armed before the sync, fired on the match.  The asm:
     *     mov w,#$90 ; mov IO_CDDVD_BUS,w ; mov w,#$6f
     *   ALL_CDDVD_PATCH1:  snb /1Q ; jmp ...        ; edge k+1
     *                      clrb /1R                 ; flip-flop reset
     *                      mov !IO_CDDVD_BUS,w      ; drive I,B = 1
     *                      setb /1R
     *   CDDVD_REGION:      snb /1Q ; jmp ...        ; waits for edge k+2
     *                      clrb /1R ; mov w,#$ff ; mov !IO_CDDVD_BUS,w ; setb /1R
     *   ALL_CDDVD_PATCH_SYNC2_BIT_L1: first FA candidate = edge k+3
     * I,B are driven from edge k+1 to edge k+2, so the mechacon reads them at
     * the end (A rising) of strobe k+1; SYNC2 starts on k+3. */
#if H2O75KJMPERS && ICE_DEBUG && !MECH_PARALLEL
    /* debug marker: in the jumper build H is only the JAP jumper input (not
     * on the mechacon bus), so the 1-byte patch also pulls H low on k+1 -
     * a logic probe on the Pico's H pin shows exactly when the patch is
     * driven (FC and region patches already drive H) */
#define W1_MARK MECH_NIB_H
#else
#define W1_MARK 0
#endif
    static const uint32_t w1[2] = {
        MECH_WORD(MECH_NIB_I | MECH_NIB_B, MECH_NIB_I | MECH_NIB_B | W1_MARK, false), /* edge k+1 */
        /* release keeps the driven level in the pin latch: the writer does
         * "out pins" before "out pindirs", so data 0 here pulled I,B low
         * for one PIO cycle (~4 ns) before letting go */
        MECH_WORD(MECH_NIB_I | MECH_NIB_B, 0, false),                       /* edge k+2 */
    };
    static uint32_t wr[1 + 16 + 1];                /* region patch words */

    for (;;) {
        /* ALL_CDDVD_PATCH1_GET_SYNC_BIT: FA FF FF 01 00 00 01 by I/B bits.
         * L4-L6 failures go via PATCH1_POST (psx check), the rest to top. */
        static const uint8_t rs[7] = {                   /* by I,B */
            MECH_I, MECH_I | MECH_B, MECH_I | MECH_B, 0, MECH_B, MECH_B, 0 };
        mech_out_arm(w1, 2);
      top:;
        int ms = 0;
        bool fresh = false;
        for (;;) {
            uint32_t v;
            if (ms == 0) {
                if (!gpio_get(BIOS_CE_PIN)) goto is_ps1;     /* sb IO_BIOS_CS */
                if (s_replay >= 0) { v = (uint32_t)s_replay; s_replay = -1; fresh = false; }
                else v = rd_fast(true, &fresh);
                if (v == RD_CE_LOW) goto is_ps1;
            } else if (ms == 6 && !st.psx_flag) {
                v = rd_fast_fire(false, &fresh, IB, 0);   /* "01": fires on match */
            } else {
                v = rd_fast(false, &fresh);
            }
            if ((v & IB) == rs[ms]) {
                if (++ms == 7) break;
            } else {
                /* L4-L6 failures go via PATCH1_POST (psx check), the rest to top */
                if (ms >= 4 && st.psx_flag) return ST_PS1_MODE_START_PATCH;
                ms = 0;
            }
        }
        /* matched on a word that was already queued: too late to hit k+1 */
        if (!fresh) { mech_late_skips++; goto top; }

#if H2O75KJMPERS
        if (!mech_pin_h()) st.jap_flag = true;   /* JAP v14 jumper on H */
#endif
        if (st.psx_flag) return ST_SLEEP;        /* V1-V8: DVD media in PSX mode */

        /* "NEW 1 time 1 BYTE patch": drive I=1,B=1 at the next edge, release
         * at the one after (ALL_CDDVD_PATCH1 / CDDVD_REGION).  If the CPU is
         * already a strobe behind, the patch would land on the wrong strobe:
         * skip this match and wait for the drive to send the sync again. */
        s_replay = -1;
        /* already fired inside rd_fast_fire() */
        mech_out_finish(2);                 /* k+1: drive I,B   k+2: release */
#if MECH_PATCH_TRACE
        {   /* strobes k-6..k = FA FF FF 01 00 00 01, k+1 patched, k+2 released */
            uint32_t first = mech_trace_n - 9;
            for (int o = 0; o < 9; o++) { s_rb_want[o] = 0; s_rb_drv[o] = 0; }
            s_rb_want[7] = MECH_I | MECH_B; s_rb_drv[7] = MECH_I | MECH_B;
            rb_wait_rise(mech_trace_n);
            DBG("mech: 1-byte patch read-back, strobes k-6..k+2 (k-6..k = FA FF FF 01 00 00 01, "
                "k+1 = I,B driven, k+2 = release)");
            rb_dump("1byte ", first, 9);
        }
#endif

        /* region table offset; build + arm the region words BEFORE SYNC2 */
        int off = st.jap_flag ? 16 : (st.uk_flag ? 8 : 0);
        {
            size_t k = 0;
            wr[k++] = MECH_WORD(0xf, 0xf, true);         /* !rb=$0f with rb=$ff latched */
            for (int i = 0; i < 8; i++) {
                uint8_t b = cddvd_patch_data[off + i];   /* high nibble first (rb4-7), */
                wr[k++] = MECH_WORD(b >> 4,  0xf, false); /* then swapped low nibble   */
                wr[k++] = MECH_WORD(b & 0xf, 0xf, false);
            }
            /* CDDVD_PATCH_POST_RB_INPUT: release with the last nibble kept in
             * the latch (no ~4 ns 0000 blip before the pins float) */
            wr[k++] = MECH_WORD(cddvd_patch_data[off + 7] & 0xf, 0, false);
            mech_out_arm(wr, k);
        }
        DBG("mech: region sync found, 1-byte patch sent (jap=%u uk=%u), region words armed, late matches skipped so far %u",
            st.jap_flag, st.uk_flag, (unsigned)mech_late_skips);

        /* ALL_CDDVD_PATCH_SYNC2_BIT: 3 x (FA FF FF), restart on any miss */
        {
            static const uint8_t s2[9] = { MECH_I, MECH_I | MECH_B, MECH_I | MECH_B,
                                           MECH_I, MECH_I | MECH_B, MECH_I | MECH_B,
                                           MECH_I, MECH_I | MECH_B, MECH_I | MECH_B };
            int ms = 0;
            for (;;) {
                uint32_t v = (ms == 8) ? rd_fast_fire(false, &fresh, IB, MECH_I | MECH_B)
                                       : rd_fast(false, &fresh);
                if ((v & IB) == s2[ms]) {
                    if (++ms == 9) {
                        if (fresh) break;            /* fired inside the read */
                        mech_late_skips++;           /* behind the bus: next 3x FA FF FF */
                        ms = 0;
                    }
                } else ms = 0;
            }
        }

        /* patch region: B,G,H,I outputs now ($ff latched), then 8 bytes as
         * high nibble / low nibble on the next 16 edges, release at edge 17 */
        /* already fired inside rd_fast_fire() */
        mech_out_finish(17);
        DBG("mech: region patch sent (8 bytes from table[%u]), soft_rst=%u, late matches skipped so far %u",
            off, st.soft_rst, (unsigned)mech_late_skips);
#if MECH_PATCH_TRACE
        {   /* j..j+8 = SYNC2 (j+8: $0f immediate, B,G,H,I driven 1), j+9..j+24
             * nibbles, j+25 release, then 24 strobes of the drive's answer */
            s_rb_n = 9 + 17 + 24;
            s_rb_first = mech_trace_n - 17 - 9;
            for (uint32_t o = 0; o < s_rb_n; o++) { s_rb_want[o] = 0; s_rb_drv[o] = 0; }
            s_rb_want[8] = 0xf; s_rb_drv[8] = 0xf;
            for (int i = 0; i < 8; i++) {
                uint8_t b = cddvd_patch_data[off + i];
                s_rb_want[9 + 2 * i] = b >> 4;  s_rb_drv[9 + 2 * i] = 0xf;
                s_rb_want[10 + 2 * i] = b & 0xf; s_rb_drv[10 + 2 * i] = 0xf;
            }
            s_rb_pending = true;
        }
#endif

        if (st.soft_rst) {                         /* another disk patch */
            s_replay = mech_trace[(mech_trace_n - 1) % MECH_TRACE_LEN];
            continue;
        }
        goto is_ps1;

    }

  is_ps1:
    rb_region_check(true);
    /* CDDVD_IS_PS1 */
    DBG("mech: BIOS CE low -> disc booting (CDDVD_IS_PS1), ej_flag=%u", st.ej_flag);
    st.soft_rst = false;
    if (st.ej_flag) return ST_IS_XCDVDMAN;
    return ST_PS2LOGO_LOOPZ;
}
