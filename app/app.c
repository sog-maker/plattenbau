/* SPDX-License-Identifier: MPL-2.0 */
#include <stddef.h>
#include "fastmath.h"

#define SR 44100.0f
#define NWHITE 16u
#define NBLACK 11u
static const uint8_t WHITE[NWHITE] = PLAT_WHITE_KEYS, BLACK[NBLACK] = PLAT_BLACK_KEYS;
static uint32_t note_clip(uint32_t n) { return n > 115u ? 115u : n < 12u ? 12u : n; }

#include "songs.h"
#include "sound.h"
#include "player.h"

#ifndef APP_BARRIER
#define APP_BARRIER() __asm__ volatile("" ::: "memory")
#endif
static volatile uint32_t q_ev[64];
static volatile uint32_t q_w, q_r, release_all;
static void key_event(uint32_t f, uint32_t note, uint32_t vel, uint32_t open)
{

    if (vel && q_w - q_r >= 48u) return;
    if (q_w - q_r >= 64u) {
        release_all = 1;
        send_note(f, note, 0.0f);
        return;
    }
    q_ev[q_w % 64u] = note | f << 8 | vel << 16 | open << 24;
    APP_BARRIER();
    q_w++;
    send_note(f, note, (float)vel * 0.01f);
}
static void all_off(void)
{
    uint32_t f, i;
    for (f = 0; f < NMEL; f++)
        for (i = 0; i < NV[f]; i++)
            let_go(f, &vo[f][i]);
}
static volatile uint32_t midi_win;
static void events_in(void)
{
    uint32_t pkt;
    int port;
    for (; q_r != q_w; q_r++) {
        uint32_t e;
        APP_BARRIER();
        e = q_ev[q_r % 64u];
        play(e >> 8 & 0xFFu, e & 0xFFu, (float)(e >> 16 & 0xFFu) * 0.01f, e >> 24);
    }
    if (release_all) { release_all = 0; all_off(); }
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = pkt >> 8 & 0xF0u, ch = pkt >> 8 & 0x0Fu, d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu;
        if (st == 0xF0u) { realtime(st | ch); continue; }
        if (ch == 15u && d1 < 16u && (st == 0x90u || st == 0x80u))
            midi_win = st == 0x90u && d2 ? midi_win | 1u << d1 : midi_win & ~(1u << d1);
        if (ch >= NF)
            continue;
        if (st == 0xB0u && d1 == 123u)
            all_off();
        else if (st == 0x90u || st == 0x80u)
            play(ch, d1, st == 0x90u ? (float)d2 * (1.0f / 127.0f) : 0.0f, d1 == 46u);
    }
}

static volatile uint32_t load_avg, load_peak, late, two_cores;
static float duck = 1.0f, gain_now, last[NMEL][2], send_d, send_r, wet[2][2], bus_a[2], thunder, thun_a, thun_b, air_now;
static float lv[NF], cut[2], sd[NF], sr_[NF], drive_now;
static uint8_t dirt_key[NF], mixer_init;
#ifdef PLAT_HOST
static float drive_max;
#endif
static uint32_t weather_now(void) { return glob[G_WEATHER] ? (uint32_t)glob[G_WEATHER] - 1u : SONGS[song].weather; }

static volatile uint32_t save_due, save_ready;
static void capture_slot(void);

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t t0 = plat_ticks24(), i, f, pct, on;
    float gain = (float)master_q12 / 4096.0f * 8000000.0f, delta[NF], target[NF], pump, dusty, dd, air, fg, fq, fb, wd, wr, bus, busg, all, up;
    static const float SND[NF][2] = {{0.42f, 0.40f}, {0.10f, 0.42f}, {0.0f, 0.10f}, {0.06f, 0.22f}, {0.05f, 0.42f}, {0.0f, 0.12f}};
    int on2;
    if (save_due) capture_slot();
    events_in();
    plat_usb_audio_full(plat_usb_audio_rec() ? 2 : 0);
    generate(n);
    on = fx_on;
    for (f = 0; f < NF; f++) {
        float sp = (float)kn[f][3] * 0.02f;
        float v = (float)vol[f], blend = mixer_init ? 0.35f : 1.0f;
        uint8_t key = (uint8_t)kn[f][2] + 1u;
        target[f] = v * v * 0.0001f;
        if (!mixer_init) lv[f] = target[f];
        delta[f] = (target[f] - lv[f]) * (1.0f / APP_BLOCK);
        sd[f] += blend * (SND[f][0] * sp * (float)glob[G_ECHO] * 0.02f - sd[f]);
        sr_[f] += blend * (SND[f][1] * sp * (float)glob[G_HALL] * 0.02f - sr_[f]);
        update_tone(f);
        if (dirt_key[f] != key) {
            dirt_set(&dirt[f][0], key - 1u);
            if (f < NMEL) dirt_set(&dirt[f][1], key - 1u);
            dirt_key[f] = key;
        }
    }
    hall_set(0.5f + (float)glob[G_HALL] * 0.035f);
    pump = (float)glob[G_PUMP] * 0.008f;
    dusty = playing ? (float)glob[G_DUST] * 0.02f : 0.0f;
    air = weather_now() == W_RAIN ? 0.010f : weather_now() == W_SNOW ? 0.0025f : 0.0012f;
    air *= (float)glob[G_AIR] * 0.02f * (playing ? 1.0f : 0.0f) * (on >> X_POWER & 1u ? 1.8f : 1.0f);
    fb = 0.42f + 0.003f * (float)glob[G_ECHO];
    up = on >> X_ECHO & 1u ? 0.55f : 0.0f;
    if (up > 0.0f)
        fb = 0.88f;
    drive_now += (mixer_init ? 0.35f : 1.0f) * ((float)glob[G_DRIVE] * 0.03f - drive_now);
    mixer_init = 1;
    bus = drive_now, busg = 1.0f / (1.0f + 0.62f * bus);
    all = SONGS[song].gain;
    tricks_block(n);
    fg = 2.0f * fm_sin_turns(0.5f * fm_minf(fm_exp2f(14.0f - 6.3f * fl_amt), 6500.0f) / SR), fq = 0.95f - 0.35f * fl_amt;
    if (fl_amt == 0.0f)
        fg = 1.0f;
    on2 = two_cores && plat_cpu2_run(job2, 0);
    drums(n);
    if (!on2 || plat_cpu2_wait() != 0)
        job2(0);
    for (i = 0; i < midi_count; ++i) plat_midi_send(midi_block[i], TO_USB);
    midi_count = 0;
    {
        float w = (float)glob[G_WOW] * 0.02f;
        tape_ph = wrap1(tape_ph + 0.555f * (float)n / SR), flut_ph = wrap1(flut_ph + 6.1f * (float)n / SR);
        dd = (150.0f + w * (52.0f * fm_sin_turns(tape_ph) + 0.9f * fm_sin_turns(flut_ph)) - tape_d) / (float)n;
    }
    for (i = 0; i < n; i++) {
        float m[NMEL][2], d[3], l = 0.0f, r = 0.0f, mono, x, pw;
        uint32_t c;
        for (f = 0; f < NF; f++) lv[f] += delta[f];
        power += ((on >> X_POWER & 1u ? 0.0f : 1.0f) - power) * (on >> X_POWER & 1u ? 0.004f : 0.0007f);
        pw = power;
        duck += (1.0f - pump * k_env * lv[F_KICK] * 1.5f - duck) * 0.005f;
        for (f = 0; f < NMEL; f++)
            for (c = 0; c < 2u; c++) {
                float now = mel[f][c][i / 2u];
                m[f][c] = dirty(&dirt[f][c], i & 1u ? now : 0.5f * (last[f][c] + now)) * lv[f] * pw * (f == F_LEAD ? 0.5f + 0.5f * duck : duck);
                if (i & 1u)
                    last[f][c] = now;
            }
        for (f = 0; f < 3u; f++)
            d[f] = dirty(&dirt[F_HAT + f][0], drum_out[f][i]) * lv[F_HAT + f] * pw;
        for (f = 0; f < NMEL; f++) {
            mono = 0.5f * (m[f][0] + m[f][1]);
            l += m[f][0], r += m[f][1], send_d += mono * sd[f], send_r += mono * sr_[f];
        }
        for (f = 0; f < 3u; f++)
            send_d += d[f] * sd[F_HAT + f], send_r += d[f] * sr_[F_HAT + f];
        mono = d[1] + d[2];
        l += mono + d[0] * 1.12f, r += mono + d[0] * 0.88f;
        send_d += 0.5f * (l + r) * up;
        if (i & 1u) {
            wet[0][0] = wet[1][0], wet[0][1] = wet[1][1];
            sends(send_d * 0.5f, send_r * 0.5f, fb, &wet[1][0], &wet[1][1]);
            send_d = send_r = 0.0f;
        }
        wd = i & 1u ? wet[0][0] : 0.5f * (wet[0][0] + wet[1][0]), wr = i & 1u ? wet[0][1] : 0.5f * (wet[0][1] + wet[1][1]);
        l = (l + wd) * all, r = (r + wr) * all;
        l = soft(l * (1.0f + bus)) * busg * 1.25f, r = soft(r * (1.0f + bus)) * busg * 1.25f;
        tricks(&l, &r, fg, fq);
#ifdef PLAT_HOST
        drive_max = fm_maxf(drive_max, fm_maxf(fm_fabsf(l), fm_fabsf(r)));
#endif
        tape[0][tw] = l, tape[1][tw] = r;
        tape_d += dd;
        x = (float)tw - tape_d + (float)TLEN;
        c = (uint32_t)x;
        x -= (float)c;
        l = tape[0][c & (TLEN - 1u)], l += (tape[0][(c + 1u) & (TLEN - 1u)] - l) * x;
        r = tape[1][c & (TLEN - 1u)], r += (tape[1][(c + 1u) & (TLEN - 1u)] - r) * x;
        tw = (tw + 1u) & (TLEN - 1u);
        bus_a[0] += 0.72f * (l - bus_a[0]), bus_a[1] += 0.72f * (r - bus_a[1]);
        cut[0] += 0.0035f * (bus_a[0] - cut[0]), cut[1] += 0.0035f * (bus_a[1] - cut[1]);
        air_now += (air - air_now) * 0.0002f;
        x = dust_noise(dusty * pw, air_now);
        thunder *= 0.99994f;
        if (thunder > 0.001f) {
            thun_a += 0.012f * (white() - thun_a), thun_b += 0.012f * (thun_a - thun_b);
            x += thun_b * thunder * 3.2f;
        }
        gain_now += (gain - gain_now) * 0.004f;
        lr[2 * i] = (int32_t)(soft(bus_a[0] - 0.55f * cut[0] + x) * gain_now);
        lr[2 * i + 1] = (int32_t)(soft(bus_a[1] - 0.55f * cut[1] + x * 0.85f) * gain_now);
    }
    __builtin_memcpy(lv, target, sizeof lv);
    pct = (plat_ticks24() - t0) / PLAT_TICKS_PER_US * 100u / (n * 1000000u / 44100u);
    load_avg = (load_avg * 31u + pct * 16u) / 32u;
    if (pct > load_peak)
        load_peak = pct;
    if (pct >= 100u)
        late++;
}

void app_panic(void)
{
    uint32_t i;
    playing = 0, fx_on = 0;
    q_r = q_w;
    all_off();
    for (i = 0; i < NHIT; i++)
        hits[i].vel = 0.0f;
    __builtin_memset(pend, 0, sizeof pend);
    k_env = s_env = s_tail = h_env = o_env = 0.0f;
}

#define SAVE_MAGIC 0x31425450u
#define NSLOT 10u
typedef struct {
    uint32_t magic;
    uint8_t song, bpm, stay;
    int8_t transp, glob[NG], vol[NF], kn[NF][4];
    uint8_t kind[NF], force[NF];
    over_t over[NF];
} save_t;
static struct {
    uint32_t magic, last;
    save_t slot[NSLOT];
} bank;
_Static_assert(sizeof bank <= PLAT_STORE_MAX, "ten slots fit one store object");
static uint32_t slot;
static save_t snapshot;

static save_t studio;
static void capture_house(save_t *s)
{
    s->magic = SAVE_MAGIC, s->song = (uint8_t)HOUSE, s->bpm = (uint8_t)bpm, s->stay = (uint8_t)stay, s->transp = (int8_t)transp;
    __builtin_memcpy(s->glob, (const void *)glob, sizeof s->glob), __builtin_memcpy(s->vol, (const void *)vol, sizeof s->vol);
    __builtin_memcpy(s->kn, (const void *)kn, sizeof s->kn), __builtin_memcpy(s->kind, (const void *)kind, sizeof s->kind);
    __builtin_memcpy(s->force, (const void *)force, sizeof s->force), __builtin_memcpy(s->over, over[HOUSE], sizeof s->over);
}

static void remember_studio(void) { capture_house(&studio); }
static void capture_slot(void)
{
    capture_house(&snapshot);
    APP_BARRIER();
    save_ready = save_due;
    save_due = 0;
}
static const int8_t GTOP[NG] = {100, 100, 100, 100, 100, 100, 100, 100, 3, 4, 100};
static uint32_t kinds(uint32_t f) { uint32_t n = 0; while (n < NKIND && KIND[f][n]) n++; return n; }
static void restore_house(const save_t *s)
{
    uint32_t f, k;
    move_in(s->song % NSONG);
    custom = s->song == NSONG;
    song_want = HOUSE;
    stay = s->stay & 1u, transp = clamp(s->transp, -6, 5);
    for (k = 0; k < NG; k++)
        glob[k] = (int8_t)clamp(s->glob[k], 0, GTOP[k]);
    for (f = 0; f < NF; f++) {
        kind[f] = (uint8_t)(s->kind[f] % kinds(f)), vol[f] = (int8_t)clamp(s->vol[f], 0, 100), force[f] = s->force[f] % 3u;
        for (k = 0; k < 4u; k++)
            kn[f][k] = (int8_t)clamp(s->kn[f][k], 0, 100);
        over[HOUSE][f] = s->over[f];
        for (k = 0; k < 16u; k++)
            over[HOUSE][f].note[k] &= 127u, over[HOUSE][f].vr[k] = (uint8_t)(clamp(s->over[f].vr[k] & 15, 0, 9) | (s->over[f].vr[k] & 0x30));
    }
    if (sync_mode != CLOCK_IN) bpm = (uint32_t)clamp(s->bpm, 50, 180);
}

static void load_slot(void)
{
    restore_house(&bank.slot[load_due - 1u]);
    load_due = 0;
}

static void select_house(uint32_t to)
{
    if (to < NSONG) move_in(to);
    else if (studio.magic == SAVE_MAGIC) restore_house(&studio);
    else new_house();
}

void app_init(void)
{
    for (uint32_t i = 0; i < NSONG; ++i) {
        uint32_t n = 0;
        while (SONGS[i].form[n]) ++n;
        parts[i] = (uint8_t)((n + 1u) / 8u);
    }
    glob[G_HUMAN] = 50, glob[G_DRIVE] = 30, glob[G_AIR] = 50;
    song_defaults(0);
    if (plat_store_load(OBJ_SETTINGS, &bank, sizeof bank) == (int)sizeof bank && bank.magic == SAVE_MAGIC)
        slot = bank.last % NSLOT;
    else
        __builtin_memset(&bank, 0, sizeof bank);
    studio.magic = 0;
    load_due = 0;
    new_house();
    moved = 0;
    two_cores = plat_cpu2_set(1) == 0;
}

#include "controls.h"
