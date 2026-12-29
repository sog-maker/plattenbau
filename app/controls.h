/* SPDX-License-Identifier: MPL-2.0 */

enum { PG_NONE, PG_FX, PG_ENV, PG_LFO, PG_SEL, PG_SLOT };
static uint32_t ui_keys, ui_btn, ui_win, page, mixer, sel = F_KEYS, notes, moved_dir = 1;
static uint32_t fx_short, fx_ms[NX], win_was, win_turned, last_note;
static int32_t octave;
static uint8_t key_note[NWHITE], key_floor[NWHITE];
static const char *const F_NAME[NF] = {"LEAD", "KEYS", "BASS", "HATS", "SNARE", "KICK"};
static const char *const X_NAME[NX] = {"FILTER", "STUTTER", "TAPE STOP", "ECHO", "BLACKOUT"};
static const char *const K_NAME[4] = {"TONE", "LENGTH", "DIRT", "SPACE"};
static const char *const PAGE_NAME[5][4] = {{0}, {"DUST", "DRIVE", "ECHO", "HALL"}, {"SWING", "HUMAN", "PUMP", "WOW"},
                                            {"WEATHER", "SKY", "RAIN SOUND", 0}, {"KEY", "SOUND", "CLOCK", 0}};
static const char *const WEATHER[4] = {"AUTO", "CLEAR", "RAIN", "SNOW"}, *const SKYN[5] = {"AUTO", "DUSK", "RED", "NIGHT", "DAWN"};
static const char *const KEY_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static over_t *win_of(uint32_t f) { return &over[HOUSE][f]; }
static over_t *win_held[NWHITE];
static uint32_t bar_step(void) { uint32_t s = g_step; return playing && s ? (s - 1u) & ~15u : 0u; }

#include "screen.h"

void app_say(const char *a, const char *b) { (void)a; (void)b; }

static int32_t turned(int32_t v, int32_t e, int32_t top) { return clamp(v + e * (top > 20 ? 2 : 1), 0, top); }
static void level(uint32_t f, int32_t v) { vol[f] = (int8_t)clamp(v, 0, 100); board(V_LEVEL, f, 0); }

static void window_press(uint32_t w)
{
    cell_t c;
    over_t *o = win_of(sel);
    win_turned &= ~(1u << w), win_held[w] = o;
    if (force[sel] == DARK)
        force[sel] = AUTO;
    if (cell(&SONGS[song], o, sel, bar_step() + w, &c)) {
        win_was |= 1u << w;
    } else {
        win_was &= ~(1u << w);
        o->on |= (uint16_t)(1u << w), o->off &= (uint16_t)~(1u << w);
    }
}
static void window_free(uint32_t w)
{
    over_t *o = win_held[w];
    win_held[w] = 0;
    if (!o || !(win_was >> w & 1u) || win_turned >> w & 1u)
        return;
    o->off |= (uint16_t)(1u << w), o->on &= (uint16_t)~(1u << w);
    o->note[w] = o->vr[w] = 0;
}
static void window_turn(uint32_t w, uint32_t k, int32_t e)
{
    over_t *o = win_of(sel);
    const song_t *s = &SONGS[song];
    cell_t c;
    int32_t d = e > 0 ? 1 : -1, n, i;
    if (win_held[w] != o)
        return;
    win_turned |= 1u << w;
    if (!cell(s, o, sel, bar_step() + w, &c))
        return;
    if (k == 0u && sel < NMEL) {
        n = c.note[c.n - 1u];
        for (i = 0; i < 4; i++) {
            uint32_t j, in = 0;
            n += d;
            for (j = 0; j < 7u; j++)
                in |= (uint32_t)(n + 120 - root_of(s)) % 12u == SCALES[s->scale][j];
            if (in)
                break;
        }
        o->note[w] = (uint8_t)clamp(n, sel == F_BASS ? 24 : 40, sel == F_BASS ? 55 : 100);
    } else if (k == 1u) {
        n = clamp((int32_t)(c.vel * 9.0f + 0.5f) + d, 1, 9);
        o->vr[w] = (uint8_t)((o->vr[w] & 0x30) | n);
    } else if (k == 2u) {
        n = clamp((o->vr[w] >> 4) + d, 0, 3);
        o->vr[w] = (uint8_t)((o->vr[w] & 15u) | n << 4);
    }
    board(V_WINDOW, w, 0);
}

static void fx_press(uint32_t x, uint32_t on)
{
    uint32_t b = 1u << x;
    if (on) {
        fx_short = fx_on & b ? fx_short | b : fx_short & ~b;
        fx_on |= b, fx_ms[x] = plat_ms();
        if (!(fx_short & b)) {
            board(V_TEXT, 0, X_NAME[x]);
            if (x == X_POWER)
                strike();
        }
    } else if (fx_short & b || plat_ms() - fx_ms[x] > 350u) {
        fx_on &= ~b;
    }
}
static void black(uint32_t k, uint32_t on)
{
    if (k >= NF) {
        fx_press(k - NF, on);
        return;
    }
    if (!on)
        return;
    if (sel == k) {
        uint32_t lit = force[k] == DARK ? 0u : pat_of(&SONGS[song], k, bar_step());
        force[k] = lit ? DARK : force[k] == DARK && (part_at(&SONGS[song], bar_step())[k] != '0') ? AUTO : LIT;
    }
    sel = k;
    board(V_FLOOR, 0, 0);
}
static void white_key(uint32_t k, uint32_t on)
{
    if (mixer && !notes) {
        if (on)
            level(sel, (int32_t)(k + 1u) * 100 / 16);
        return;
    }
    if (!notes) {
        on ? window_press(k) : window_free(k);
        return;
    }
    if (on) {
        const song_t *s = &SONGS[song];
        uint32_t f = sel, n;
        if (f >= F_HAT) {
            key_event(f, f == F_HAT && k > 7u ? 46u : GM[f - F_HAT], 45u + 18u * (k % 4u), f == F_HAT && k > 7u);
            key_floor[k] = NF;
            send_note(f, f == F_HAT && k > 7u ? 46u : GM[f - F_HAT], 0.0f);
            return;
        }
        n = SCALES[s->scale][k % 7u] + 12u * (k / 7u);
        key_note[k] = (uint8_t)note_clip((uint32_t)((f == F_BASS ? low(24 + root_of(s)) : 60 + root_of(s)) + 12 * octave) + n);
        key_floor[k] = (uint8_t)f, last_note = key_note[k];
        key_event(f, key_note[k], 80u, 0);
    } else if (key_floor[k] < NF) {
        key_event(key_floor[k], key_note[k], 0, 0), key_floor[k] = NF;
    }
}
static void keys_free(void)
{
    uint32_t k;
    for (k = 0; k < NWHITE; k++)
        if (ui_keys >> WHITE[k] & 1u)
            white_key(k, 0);
}

static void knob(uint32_t k, int32_t e)
{
    uint32_t i;
    if (page == PG_SLOT) {
        if (k == 2u && e > 0) {
            keys_free();
            load_due = 0;
            new_due = 1;
            page = notes = 0;
            board(V_TEXT, 0, "NEW HOUSE");
            return;
        }

        if (k == 0u)
            slot = (slot + NSLOT + (e > 0 ? 1u : NSLOT - 1u)) % NSLOT;
        if (k == 1u && e > 0 && bank.slot[slot].magic == SAVE_MAGIC) {
            new_due = 0;
            load_due = slot + 1u, page = PG_NONE;
            board(V_TEXT, 0, "LOADED");
            return;
        }
        board(V_SLOTS, 0, 0);
        return;
    }
    if (mixer) {
        level(k, vol[k] + e * 2);
        return;
    }
    if (!page)
        for (i = 0; i < NWHITE; i++)
            if ((!notes && ui_keys >> WHITE[i] & 1u) || ui_win >> i & 1u) {
                window_turn(i, k, e);
                return;
            }
    if (page == PG_SEL) {
        int32_t d = e > 0 ? 1 : -1;
        if (k == 0u)
            transp = clamp(transp + d, -6, 5);
        else if (k == 1u)
            kind[sel] = (uint8_t)((kind[sel] + kinds(sel) + (uint32_t)(d + (int32_t)kinds(sel))) % kinds(sel));
        else if (k == 2u) {
            if (playing) { board(V_TEXT, 0, "STOP FIRST"); return; }
            sync_mode = (uint32_t)clamp((int32_t)sync_mode + d, 0, 2);
            pulse = due_steps = resume_step = ticks = tick_span = clock_age = 0;
        } else
            return;
    } else if (page) {
        uint32_t g = (page - 1u) * 4u + k;
        if (!PAGE_NAME[page][k])
            return;
        glob[g] = (int8_t)turned(glob[g], GTOP[g] > 20 ? e : e > 0 ? 1 : -1, GTOP[g]);
    } else {
        kn[sel][k] = (int8_t)turned(kn[sel][k], e, 100);
    }
    board(V_KNOB, k, 0);
}

static void input(void)
{
    static const uint8_t PB[4] = {B_FX, B_ENV, B_LFO, B_SEL};
    uint32_t keys = plat_keys(), btn = plat_buttons(), k, down = btn & ~ui_btn, was = ui_keys, win = midi_win, win_ = ui_win;
    int32_t e;
    if (save_ready) {
        uint32_t dest = save_ready - 1u, prev = bank.last, magic = bank.magic;
        static save_t old;
        APP_BARRIER();
        old = bank.slot[dest];
        bank.slot[dest] = snapshot;
        bank.magic = SAVE_MAGIC, bank.last = dest;
        int ok = plat_store_save(OBJ_SETTINGS, &bank, sizeof bank) == 0;
        if (!ok)
            bank.slot[dest] = old, bank.last = prev, bank.magic = magic;
        save_ready = 0;
        board(V_TEXT, 0, ok ? "SAVED" : "NOT SAVED");
    }
    ui_keys = keys, ui_win = win;
    for (k = 0; k < NBLACK; k++)
        if ((keys ^ was) >> BLACK[k] & 1u)
            black(k, keys >> BLACK[k] & 1u);
    for (k = 0; k < NWHITE; k++)
        if ((keys ^ was) >> WHITE[k] & 1u)
            white_key(k, keys >> WHITE[k] & 1u);
    for (k = 0; k < NWHITE; k++)
        if ((win ^ win_) >> k & 1u)
            win >> k & 1u ? window_press(k) : window_free(k);
    for (k = 0; k < 2u; k++)
        if (down & 1u << (k ? B_OCTUP : B_OCTDN)) {
            if (notes) {
                octave = clamp(octave + (k ? 1 : -1), -1, 2);
                board(V_TEXT, 0, octave < 0 ? "LOWER" : octave ? octave > 1 ? "HIGHEST" : "HIGHER" : "MIDDLE");
            } else {
                sel = (uint32_t)clamp((int32_t)sel + (k ? -1 : 1), 0, NF - 1);
                board(V_FLOOR, 0, 0);
            }
        }
    if (down & 1u << B_PLAY) {
        if (sync_mode == CLOCK_IN) realtime(playing ? 0xFCu : 0xFAu);
        else playing = !playing;
        if (!playing)
            recording = 0;
    }
    if (down & 1u << B_REC) {
        recording = !recording;
        if (recording && !notes)
            keys_free(), notes = 1;
        if (recording && sync_mode != CLOCK_IN)
            playing = 1;
        board(V_TEXT, 0, recording ? "RECORDING" : "RECORDED");
    }
    if (down & 1u << B_SEQ) {
        keys_free(), notes = !notes, recording = 0;
        board(V_TEXT, 0, notes ? "NOTES" : "WINDOWS");
    }
    if (down & 1u << B_EDIT) {
        stay = !stay;
        board(V_TEXT, 0, stay ? "STAY HERE" : "MOVE ON");
    }
    if (down & 1u << B_ARP && playing)
        fill = !fill, board(V_TEXT, 0, "FILL");
    if (down & 1u << B_GLO) {
        keys_free(), mixer = !mixer, page = 0;
        if (mixer)
            board(V_TEXT, 0, "MIXER");
        else
            board_down();
    }
    for (k = 0; k < 4u; k++)
        if (down & 1u << PB[k]) {
            page = page == k + 1u ? PG_NONE : k + 1u, mixer = 0;
            if (page)
                board(V_PAGE, 0, 0);
            else
                board_down();
        }
    if (down & 1u << B_SAVE) {
        mixer = 0;
        if (page == PG_SLOT) {
            page = PG_NONE;
            if (!save_due && !save_ready && !load_due && !new_due)
                save_due = slot + 1u;
            else
                board(V_TEXT, 0, "BUSY");
        } else {
            page = PG_SLOT, board(V_SLOTS, 0, 0);
        }
    }
    if (down & 1u << B_HOME) {
        if (page || mixer) {
            page = mixer = 0, board_down();
        } else {
            for (k = 0; k < NF; k++)
                force[k] = AUTO, __builtin_memset(win_of(k), 0, sizeof(over_t));
            stay = fx_on = 0;
            board(V_TEXT, 0, "AS WRITTEN");
        }
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        sel = (sel + NF + (e > 0 ? 1u : NF - 1u)) % NF;
        page == PG_SEL ? board(V_KNOB, 1, 0) : board(V_FLOOR, 0, 0);
    }
    if ((e = plat_enc(EN_SELECT)) != 0) {
        if (mixer) {
            level(F_SNARE, vol[F_SNARE] + e * 2);
        } else {
            if (sync_mode != CLOCK_IN) bpm = (uint32_t)clamp((int32_t)bpm + e, 50, 180);
            board(V_BPM, 0, 0);
        }
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        if (mixer) {
            level(F_KICK, vol[F_KICK] + e * 2);
        } else {
            moved_dir = e > 0;
            song_want = (song_want + NSONG + (e > 0 ? 1u : NSONG - 1u)) % NSONG;
            board(V_SONG, 0, 0);
        }
    }
    for (k = 0; k < 4u; k++)
        if ((e = plat_enc(EN_K1 + (int)k)) != 0)
            knob(k, e);
    ui_btn = btn;
}

static void lights(void)
{
    uint32_t lit = 0, mid = 0, low_ = 0, w, b, dim, first = bar_step(), blink = plat_ms() / 160u & 1u;
    for (w = 0; w < NWHITE; w++) {
        uint32_t bit = 1u << WHITE[w];
        cell_t c;
        if (notes)
            w % 7u ? (low_ |= bit) : (mid |= bit);
        else if (mixer)
            (int32_t)(w * 100u / 16u) < vol[sel] ? (lit |= bit) : (low_ |= bit);
        else if (cell(&SONGS[song], win_of(sel), sel, first + w, &c))
            lit |= bit;
        else
            c.hold ? (mid |= bit) : (low_ |= bit);
        if (!notes && !mixer && playing && g_step && (g_step - 1u) % 16u == w)
            lit & bit ? (lit &= ~bit, mid |= bit) : (lit |= bit);
    }
    for (w = 0; w < NBLACK; w++) {
        uint32_t bit = 1u << BLACK[w];
        if (w < NF)
            w == sel ? (lit |= bit) : force[w] != DARK && pat_of(&SONGS[song], w, first) ? (mid |= bit) : (low_ |= bit);
        else
            fx_on >> (w - NF) & 1u ? (lit |= bit) : (low_ |= bit);
    }
    lit |= ui_keys;
    b = ui_btn | (playing ? 1u << B_PLAY : 0u) | (recording && blink ? 1u << B_REC : 0u) | (notes ? 1u << B_SEQ : 0u) | (stay ? 1u << B_EDIT : 0u) |
        (fill ? 1u << B_ARP : 0u) | (mixer ? 1u << B_GLO : 0u) | (page == PG_FX ? 1u << B_FX : page == PG_ENV ? 1u << B_ENV :
        page == PG_LFO ? 1u << B_LFO : page == PG_SEL ? 1u << B_SEL : page == PG_SLOT ? 1u << B_SAVE : 0u);
    dim = ((1u << NB) - 1u) & ~b;
    if (b & 1u << B_PLAY)
        b = (b & ~(1u << B_PLAY)) | LED_PLAY_GREEN;
    else
        dim = (dim & ~(1u << B_PLAY)) | LED_PLAY_GREEN;
    plat_glow(1);
    plat_lights(b, lit, dim, low_ & ~lit & ~mid, 2);
    plat_lights_mid(0, mid & ~lit);
}

void app_input_only(void) { input(); }

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    screen_init();
}

void app_frame(void)
{
    uint32_t k;
    input();
    frame_begin();
    for (k = 0; k < NSTRIP; k++)
        draw_strip(k), input();
    lights();
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    uint32_t f, i, v = 0;
    cell_t c;
    for (f = 0; f < NMEL; f++)
        for (i = 0; i < NV[f]; i++)
            v += vo[f][i].gate;
    if (!strcmp(what, "clock")) *got = (int)sync_mode;
    else if (!strcmp(what, "custom")) *got = (int)custom;
    else if (!strcmp(what, "gates"))
        *got = (int)v;
    else if (!strcmp(what, "owed")) {
        for (v = f = 0; f < NMEL; f++)
            for (i = 0; i < NV[f]; i++)
                v += vo[f][i].out;
        *got = (int)v;
    } else if (!strncmp(what, "win", 3)) {
        *got = cell(&SONGS[song], win_of(sel), sel, bar_step() + (uint32_t)atoi(what + 3), &c);
    } else if (!strncmp(what, "wnote", 5)) {
        cell(&SONGS[song], win_of(sel), sel, bar_step() + (uint32_t)atoi(what + 5), &c), *got = c.n ? c.note[c.n - 1u] : 0;
    } else if (!strncmp(what, "wvr", 3))
        *got = win_of(sel)->vr[atoi(what + 3) & 15];
    else if (!strcmp(what, "ons")) {
        for (v = f = 0; f < NF; f++)
            v += (uint32_t)__builtin_popcount(win_of(f)->on) + (uint32_t)__builtin_popcount(win_of(f)->off);
        *got = (int)v;
    } else if (!strcmp(what, "dark"))
        *got = force[sel] == DARK;
    else if (!strcmp(what, "floor"))
        *got = (int)sel;
    else if (!strcmp(what, "song"))
        *got = (int)song;
    else if (!strcmp(what, "part"))
        *got = (int)(g_step / 64u);
    else if (!strcmp(what, "step"))
        *got = (int)g_step;
    else if (!strcmp(what, "bpm"))
        *got = (int)bpm;
    else if (!strcmp(what, "fx"))
        *got = (int)fx_on;
    else if (!strcmp(what, "page"))
        *got = (int)page;
    else if (!strcmp(what, "mixer"))
        *got = (int)mixer;
    else if (!strcmp(what, "notes"))
        *got = (int)notes;
    else if (!strcmp(what, "rec"))
        *got = (int)recording;
    else if (!strcmp(what, "stay"))
        *got = (int)stay;
    else if (!strcmp(what, "fill"))
        *got = (int)fill;
    else if (!strcmp(what, "slot"))
        *got = (int)slot;
    else if (!strcmp(what, "tone"))
        *got = kn[sel][0];
    else if (!strcmp(what, "sound"))
        *got = kind[sel];
    else if (!strcmp(what, "vol"))
        *got = vol[sel];
    else if (!strcmp(what, "key"))
        *got = (int)transp;
    else if (!strcmp(what, "playing"))
        *got = (int)playing;
    else if (!strcmp(what, "drive"))
        *got = (int)(drive_max * 100.0f), drive_max = 0.0f;
    else
        return 0;
    return 1;
}
#endif
