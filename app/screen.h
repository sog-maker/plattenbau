/* SPDX-License-Identifier: MPL-2.0 */

#define STRIP_H 80u
#define NSTRIP (240u / STRIP_H)
#define KERB 204
#define FTOP 64
#define FH 21
#define HX 18
#define HW 204
#define WX 24
#define CELL 262
#define BOARD_H 66

static uint32_t mixc(uint32_t a, uint32_t b, uint32_t t)
{
    uint32_t rb = a & 0xFF00FFu, g = a & 0x00FF00u;
    rb += (((b & 0xFF00FFu) - rb) * t) >> 8, g += (((b & 0x00FF00u) - g) * t) >> 8;
    return (rb & 0xFF00FFu) | (g & 0x00FF00u);
}
static uint32_t add(uint32_t a, uint32_t b)
{
    uint32_t rb = (a & 0xFF00FFu) + (b & 0xFF00FFu), g = (a & 0x00FF00u) + (b & 0x00FF00u), o = rb & 0x1000100u;
    rb |= o - (o >> 8), o = g & 1u << 16, g |= o - (o >> 8);
    return (rb & 0xFF00FFu) | (g & 0x00FF00u);
}
static uint32_t light(uint32_t a, uint32_t b, uint32_t t)
{
    return add(a, (((b & 0xFF00FFu) * t >> 8) & 0xFF00FFu) | (((b & 0x00FF00u) * t >> 8) & 0x00FF00u));
}
static uint32_t hash2(uint32_t a, uint32_t b)
{
    uint32_t h = a * 374761393u + b * 668265263u;
    h = (h ^ h >> 13) * 1274126177u;
    return h ^ h >> 16;
}
static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

typedef struct {
    uint32_t sky[4], wall, wall2, trim, sign, moon;
    int16_t mx, my;
    uint8_t mr, slab, roof, street;
} look_t;
enum { R_CAT, R_CROW, R_WASH, R_TANK, R_SNOW, R_PARTY };
enum { ST_KIOSK, ST_CELLAR, ST_YARD, ST_LIFT, ST_STOP, ST_GARDEN };
static const look_t LOOK[NSONG] = {
    {{0x0B0E2A, 0x2A1F52, 0x6E3466, 0xB9506C}, 0x3A3358, 0x443B66, 0x57497C, 0xFF5F8C, 0xFFE9C9, 188, 30, 12, 0, R_CAT, ST_KIOSK},
    {{0x08040A, 0x240914, 0x5A1220, 0xA32A2A}, 0x2B2630, 0x352C36, 0x4A3A42, 0x7CFF6B, 0xFF5A3C, 48, 34, 15, 1, R_CROW, ST_CELLAR},
    {{0x060B18, 0x0D2436, 0x1D4A58, 0x3F7A7A}, 0x2C3E46, 0x354A50, 0x4A6266, 0xFFB03A, 0xD8F0EA, 206, 22, 8, 2, R_WASH, ST_YARD},
    {{0x090C2C, 0x182262, 0x3A3E92, 0x7A68B4}, 0x34386A, 0x40457C, 0x5A5F9C, 0xFFD45A, 0xFFE28A, 30, 34, 17, 3, R_TANK, ST_LIFT},
    {{0x10162A, 0x26324E, 0x4C5A7C, 0x8C96B2}, 0x47506A, 0x525C78, 0x6C7692, 0x6FD8FF, 0xF2F6FF, 204, 24, 10, 4, R_SNOW, ST_STOP},
    {{0x232A62, 0x7A3F7C, 0xE4706A, 0xFFC071}, 0x6A4A5E, 0x7C566A, 0x9A6C78, 0xFFF0B8, 0xFFE9A8, 172, 70, 19, 5, R_PARTY, ST_GARDEN}};
static const uint8_t SKYSET[5] = {0, 0, 1, 3, 5};
static const uint32_t FCOL[NF] = {0xFF7FA6, 0xFFD27A, 0xB79BFF, 0x7FE3D0, 0xFF9D5C, 0xFF5F57};

static const uint8_t NEON[26][5] = {
    {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},
    {0x7F,0x09,0x09,0x01,0x01},{0x3E,0x41,0x41,0x51,0x32},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},
    {0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x04,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
    {0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x7F,0x20,0x18,0x20,0x7F},{0x63,0x14,0x08,0x14,0x63},{0x03,0x04,0x78,0x04,0x03},
    {0x61,0x51,0x49,0x45,0x43}};
#define SGW 132
#define SGH 28
#define SGX (120 - SGW / 2)
#define SGY 29
static uint8_t sign_px[2][SGH][SGW] PLAT_POOL;

static uint32_t fr_ms, now_ms, frames, fps, fps_at, fps_n;
static uint32_t cur_h, old_h, side, seen_moved, wea, strike_ms, far_h[240], near_h[240], sky_tab[17], beat16;
static float pan = 1.0f, pan_dir = 1.0f, fog, fog_t, dark_t, t_s, jump, roll_y, dim_all, hitv[NF], bulb[16], sun_up;
static uint8_t wl[2][NF][16], wh[2][NF][16];
static uint8_t hit_seen[NF];
static uint32_t line_px[240];

static void strike(void) { strike_ms = plat_ms(), thunder = 1.0f; }

static void sign_make(uint32_t s, const char *t)
{
    int32_t n = 0, i, x, y, w, dx, dy;
    while (t[n])
        n++;
    w = n * 12 - 2;
    __builtin_memset(sign_px[s], 0, sizeof sign_px[s]);
    for (i = 0; i < n; i++)
        for (x = 0; x < 10; x++)
            for (y = 0; y < 14; y++)
                if (NEON[t[i] - 'A'][x / 2] >> (y / 2) & 1u)
                    sign_px[s][7 + y][(SGW - w) / 2 + i * 12 + x] = 255;
    for (y = 0; y < SGH; y++)
        for (x = 0; x < SGW; x++) {
            int32_t g = 0;
            if (sign_px[s][y][x] == 255)
                continue;
            for (dy = -6; dy <= 6; dy++)
                for (dx = -6; dx <= 6; dx++)
                    if (y + dy >= 0 && y + dy < SGH && x + dx >= 0 && x + dx < SGW && sign_px[s][y + dy][x + dx] == 255 && dx * dx + dy * dy < 40)
                        g += 40 - dx * dx - dy * dy;
            sign_px[s][y][x] = (uint8_t)(g > 1900 ? 150 : g * 150 / 1900);
        }
}

enum { V_NONE, V_TEXT, V_KNOB, V_PAGE, V_FLOOR, V_SONG, V_BPM, V_LEVEL, V_WINDOW, V_SLOTS };
typedef struct { uint32_t v, k; const char *t; } show_t;
static show_t bd, bd_old;
static uint32_t bd_until, bd_swap;
static float bd_up;
static void board(uint32_t v, uint32_t k, const char *t)
{
    if (bd.v != v || bd.k != k || bd.t != t)
        bd_old = bd, bd_swap = plat_ms();
    bd.v = v, bd.k = k, bd.t = t;
    bd_until = plat_ms() + (v == V_SLOTS ? 6000u : v == V_PAGE ? 2600u : 1500u);
}
static void board_down(void) { bd_until = plat_ms(); }
#define TX(c) RGB((c) >> 16 & 255u, (c) >> 8 & 255u, (c) & 255u)

static void bars(int32_t x, int32_t y, int32_t n, int32_t w, int32_t h, int32_t v, uint32_t c)
{
    int32_t i;
    for (i = 0; i < n; i++) {
        uint32_t on = i * 100 < v * n, b = on ? c : 0x232742u;
        cv_rect(x + i * (w + 3), y, w, h, TX(mixc(b, 0, 60)));
        cv_rect(x + i * (w + 3), y, w, h / 2, TX(on ? mixc(b, 0xFFFFFF, 70) : b));
    }
}
static void centred(int32_t y, const felucca_font_t *f, const char *t, uint32_t c) { cv_text(120 - text_w(f, t) / 2, y, f, t, TX(c)); }
static const char *note_name(uint32_t n)
{
    return KEY_NAME[n % 12u];
}
static const char *choice(uint32_t pg, uint32_t k, int32_t *v)
{
    uint32_t g = (pg - 1u) * 4u + k;
    *v = 0;
    if (pg == PG_SEL)
        return k == 2u ? (sync_mode == CLOCK_IN ? "IN" : sync_mode == CLOCK_OUT ? "OUT" : "INT") : k ? KIND[sel][kind[sel]] : KEY_NAME[(uint32_t)(root_of(&SONGS[song]) + 24) % 12u];
    if (g == G_WEATHER)
        return WEATHER[glob[g] & 3];
    if (g == G_SKY)
        return SKYN[glob[g] % 5];
    *v = pg ? glob[g] : kn[sel][k];
    return 0;
}
static void show_draw(const show_t *s, int32_t y)
{
    uint32_t c = FCOL[sel], i;
    int32_t v = 0;
    const char *t;
    switch (s->v) {
    case V_TEXT:
        centred(y + 10, text_w(&FONT_L, s->t) > 210 ? &FONT_M : &FONT_L, s->t, 0xFFF3DC);
        break;
    case V_SONG:
        i = song_want;
        centred(y + 10, &FONT_L, i == NSONG ? "STUDIO" : SONGS[i].name, LOOK[i % NSONG].sign);
        break;
    case V_FLOOR:
        t = force[sel] == DARK ? "LIGHT OFF" : KIND[sel][kind[sel]];
        cv_text(16, y + 10, &FONT_L, F_NAME[sel], TX(c));
        cv_text(224 - text_w(&FONT_M, t), y + 16, &FONT_M, t, TX(force[sel] == DARK ? 0x7C82A0 : 0xFFF3DC));
        break;
    case V_BPM: {
        char b[8], *p = b;
        uint32_t n = bpm;
        if (n > 99u)
            *p++ = (char)('0' + n / 100u);
        *p++ = (char)('0' + n / 10u % 10u), *p++ = (char)('0' + n % 10u), *p = 0;
        v = 120 - (text_w(&FONT_L, b) + 8 + text_w(&FONT_M, "BPM")) / 2;
        v = cv_text(v, y + 10, &FONT_L, b, TX(0xFFF3DC));
        cv_text(v + 8, y + 16, &FONT_M, "BPM", TX(0x9AA0C4));
        break;
    }
    case V_KNOB: {
        uint32_t pg = page == PG_SLOT ? 0u : page;
        const char *nm = pg ? PAGE_NAME[pg][s->k] : K_NAME[s->k];
        if (!nm)
            break;
        t = choice(pg, s->k, &v);
        if (t) {
            cv_text(16, y + 16, &FONT_M, nm, TX(0x9AA0C4));
            cv_text(224 - text_w(text_w(&FONT_L, t) > 120 ? &FONT_M : &FONT_L, t), text_w(&FONT_L, t) > 120 ? y + 16 : y + 10,
                    text_w(&FONT_L, t) > 120 ? &FONT_M : &FONT_L, t, TX(0xFFF3DC));
        } else {
            cv_text(16, y + 2, &FONT_M, nm, TX(0xFFF3DC));
            if (!pg)
                cv_text(224 - text_w(&FONT_B, F_NAME[sel]), y + 7, &FONT_B, F_NAME[sel], TX(c));
            bars(17, y + 30, 16, 10, 16, v, pg ? 0xFFD27A : c);
        }
        break;
    }
    case V_LEVEL:
        cv_text(16, y + 2, &FONT_M, F_NAME[s->k], TX(FCOL[s->k]));
        bars(17, y + 30, 16, 10, 16, vol[s->k], FCOL[s->k]);
        break;
    case V_PAGE:
        for (i = 0; i < 4u && page && page < PG_SLOT; i++) {
            int32_t x = 16 + (int32_t)(i & 1u) * 110, yy = y + 1 + (int32_t)(i / 2u) * 25;
            if (!PAGE_NAME[page][i])
                continue;
            t = choice(page, i, &v);
            if (t) {
                cv_text(x, yy, &FONT_S, PAGE_NAME[page][i], TX(0x9AA0C4));
                cv_text(x + text_w(&FONT_S, PAGE_NAME[page][i]) + 6, yy, &FONT_B, t, TX(0xFFF3DC));
            } else {
                cv_text(x, yy - 1, &FONT_S, PAGE_NAME[page][i], TX(0x9AA0C4));
                bars(x, yy + 15, 14, 4, 7, v, 0xFFD27A);
            }
        }
        break;
    case V_WINDOW: {
        cell_t cl;
        uint32_t on = (uint32_t)cell(&SONGS[song], win_of(sel), sel, bar_step() + s->k, &cl);
        static const char *const RL[4] = {"ONCE", "TWICE", "TRIPLE", "FOUR"};
        if (!on)
            break;
        cv_text(16, y + 10, &FONT_L, sel < NMEL ? note_name(cl.note[cl.n - 1u]) : F_NAME[sel], TX(c));
        cv_text(224 - text_w(&FONT_M, RL[cl.roll & 3u]), y + 2, &FONT_M, RL[cl.roll & 3u], TX(cl.roll ? 0xFFF3DC : 0x7C82A0));
        bars(118, y + 32, 9, 9, 13, (int32_t)(cl.vel * 100.0f + 0.5f), c);
        break;
    }
    case V_SLOTS:
        for (i = 0; i < NSLOT; i++) {
            int32_t x = 16 + (int32_t)(i % 5u) * 28, yy = y + 4 + (int32_t)(i / 5u) * 23;
            uint32_t full = bank.slot[i].magic == SAVE_MAGIC;
            if (i == slot)
                cv_rect(x - 3, yy - 3, 28, 22, TX(0xFFF3DC));
            cv_rect(x - 1, yy - 1, 24, 18, TX(0x10121F));
            cv_rect(x, yy, 22, 16, TX(full ? LOOK[bank.slot[i].song % NSONG].sign : 0x2A2F4C));
        }
        t = bank.slot[slot].magic == SAVE_MAGIC ? bank.slot[slot].song == NSONG ? "STUDIO" : SONGS[bank.slot[slot].song % NSONG].name : "EMPTY";
        cv_text(224 - text_w(&FONT_B, t), y + 1, &FONT_B, t, TX(0xFFF3DC));
        cv_text(224 - text_w(&FONT_S, "K2 LOAD"), y + 18, &FONT_S, "K2 LOAD", TX(0x9AA0C4));
        cv_text(224 - text_w(&FONT_S, "K3 NEW"), y + 32, &FONT_S, "K3 NEW", TX(0xFFF3DC));
        break;
    default:
        break;
    }
}
static void board_draw(void)
{
    float u = bd_up * bd_up * (3.0f - 2.0f * bd_up), q = fm_minf((float)(now_ms - bd_swap) * (1.0f / 150.0f), 1.0f);
    int32_t top = 240 - (int32_t)(u * (float)(BOARD_H + 3) + 0.5f), y0 = cv_y0, y1 = cv_y1, i, o;
    if (bd_up <= 0.0f || bd.v == V_NONE)
        return;
    cv_rect(4, top - 1, 232, BOARD_H + 4, TX(0x06070C));
    cv_rect(5, top, 230, BOARD_H, TX(0x8A90B0));
    cv_rect(7, top + 2, 226, BOARD_H - 4, TX(0x0F1222));
    for (i = 0; i < 5; i++) {
        cv_rect(24 + i * 46, top - 5, 9, 4, TX(0xC8CCE0));
        cv_rect(25 + i * 46, top - 2, 7, 2, TX(0xFFF3C4));
        cv_rect(18 + i * 46, top + 2, 21, 1, TX(0x5A5668)), cv_rect(21 + i * 46, top + 3, 15, 1, TX(0x34344A));
    }
    cv_y0 = clamp(top + 4 + cv_oy, y0, y1), cv_y1 = clamp(top + BOARD_H - 3 + cv_oy, y0, y1);
    o = bd_old.v == V_NONE ? 0 : (int32_t)((1.0f - q) * (1.0f - q) * (float)(BOARD_H - 6));
    show_draw(&bd, top + 8 + o);
    if (o)
        show_draw(&bd_old, top + 8 + o - (BOARD_H - 6));
    cv_y0 = y0, cv_y1 = y1;
}

static float ease(float x) { x = fm_clampf(x, 0.0f, 1.0f); return x * x * (3.0f - 2.0f * x); }
static float vnoise(float x, uint32_t row)
{
    float i = fm_floorf(x), t = x - i, a = (float)(hash2((uint32_t)(int32_t)i, row) & 255u), b = (float)(hash2((uint32_t)(int32_t)i + 1u, row) & 255u);
    return (a + (b - a) * t * t * (3.0f - 2.0f * t)) * (1.0f / 255.0f);
}
#define NDROP 54u
static struct { int16_t x, y; uint8_t len, near, ring, ring_x, ring_r; } drop[NDROP];
static int32_t far_off, near_off;

static void frame_begin(void)
{
    uint32_t f, w, i, on = fx_on, first;
    float dt, e, x;
    const look_t *a, *b;
    now_ms = plat_ms();
    dt = fm_minf((float)(now_ms - fr_ms) * 0.001f, 0.2f), fr_ms = now_ms, frames++, fps_n++;
    if (now_ms - fps_at >= 1000u)
        fps = fps_n, fps_n = 0, fps_at = now_ms;
    if (moved != seen_moved) {
        seen_moved = moved, old_h = cur_h, cur_h = song, side ^= 1u, pan = 0.0f, pan_dir = moved_dir ? 1.0f : -1.0f, moved_dir = 1;
        sign_make(side, custom ? "STUDIO" : SONGS[cur_h].name);
        __builtin_memset(wl[side], 0, sizeof wl[side]), __builtin_memset(wh[side], 0, sizeof wh[side]);
    }
    if (pan < 1.0f)
        pan = fm_minf(pan + dt * 0.55f, 1.0f);
    e = ease(pan);
    fog += ((on >> X_FILTER & 1u ? 1.0f : 0.0f) - fog) * fm_minf(dt * (on >> X_FILTER & 1u ? 1.8f : 4.0f), 1.0f), fog_t += dt;
    dark_t += ((on >> X_POWER & 1u ? 1.0f : 0.0f) - dark_t) * fm_minf(dt * (on >> X_POWER & 1u ? 30.0f : 5.0f), 1.0f);
    x = on >> X_STOP & 1u ? stop_v : 1.0f;
    dim_all += ((on >> X_STOP & 1u ? 0.35f + 0.65f * stop_v : 1.0f) - dim_all) * fm_minf(dt * 12.0f, 1.0f);
    if (on >> X_STOP & 1u)
        roll_y += dt * 150.0f * (0.15f + stop_v), roll_y -= roll_y >= 240.0f ? 240.0f : 0.0f;
    else
        roll_y += (roll_y > 120.0f ? 240.0f - roll_y : -roll_y) * fm_minf(dt * 9.0f, 1.0f), roll_y = roll_y > 239.4f || roll_y < 0.6f ? 0.0f : roll_y;
    if (on >> X_STUTTER & 1u)
        jump = (float)(int32_t)(hash2(now_ms / 70u, 5u) % 13u) - 6.0f;
    else
        jump = 0.0f, t_s += dt * x;
    first = bar_step();
    for (f = 0; f < NF; f++) {
        hitv[f] *= fm_expf(-dt * 7.0f);
        if (hit_n[f] != hit_seen[f]) {
            hit_seen[f] = hit_n[f], hitv[f] = 1.0f;
            if (playing && g_step)
                wh[side][f][(g_step - 1u) % 16u] = 255;
        }
        for (w = 0; w < 16u; w++) {
            cell_t c;
            float to = cell(&SONGS[song], win_of(f), f, first + w, &c) ? 175.0f + 55.0f * c.vel : c.hold ? 74.0f : 0.0f, now = (float)wl[side][f][w];
            if (!playing)
                to *= 0.72f;
            if (mixer)
                to = (int32_t)(w * 100u / 16u) < vol[f] ? 235.0f : 0.0f;
            else if (c.hold && playing && g_step && (g_step - 1u) % 16u == w && f < NMEL && force[f] != DARK)
                to += 60.0f;
            if (cur_h != song)
                to = 0.0f;
            to *= 1.0f - dark_t;
            if (on >> X_ECHO & 1u && playing && w && !mixer)
                to = fm_maxf(to, (float)wh[side][f][w - 1u] * 0.8f);
            wl[side][f][w] = (uint8_t)(now + (to - now) * fm_minf(dt * (to > now ? 22.0f : 11.0f), 1.0f) + 0.5f);
            wh[side][f][w] = (uint8_t)((float)wh[side][f][w] * (1.0f - dark_t) * fm_expf(-dt * (on >> X_ECHO & 1u ? 2.2f : 5.0f)));
            wl[side ^ 1u][f][w] = (uint8_t)((float)wl[side ^ 1u][f][w] * fm_expf(-dt * 2.0f));
            wh[side ^ 1u][f][w] = 0;
        }
    }
    for (w = 0; w < 16u; w++)
        bulb[w] = playing && g_step && (g_step - 1u) % 16u == w ? 1.0f : bulb[w] * fm_expf(-dt * 6.0f);
    beat16 = playing ? g_step : 0u;
    wea = weather_now();

    a = &LOOK[glob[G_SKY] ? SKYSET[glob[G_SKY] % 5] : old_h], b = &LOOK[glob[G_SKY] ? SKYSET[glob[G_SKY] % 5] : cur_h];
    x = cur_h == 5u && !glob[G_SKY] ? (float)g_step / (float)(64u * form_len(&SONGS[5])) : glob[G_SKY] == 4 ? 1.0f : 0.6f;
    sun_up += (fm_minf(x, 1.0f) - sun_up) * fm_minf(dt * 1.5f, 1.0f);
    for (i = 0; i <= 16u; i++) {
        uint32_t k = i * 3u / 16u > 2u ? 2u : i * 3u / 16u, t = i * 48u - k * 256u;
        uint32_t c0 = mixc(a->sky[k], a->sky[k + 1u], t), c1 = mixc(b->sky[k], b->sky[k + 1u], t);
        if (b == &LOOK[5])
            c1 = mixc(0x131A44, c1, (uint32_t)(70.0f + 186.0f * sun_up));
        sky_tab[i] = mixc(mixc(c0, c1, (uint32_t)(e * 256.0f)), 0x06080F, (uint32_t)(dark_t * 130.0f));
    }
    x = ((float)moved - 1.0f + e) * (float)CELL;
    if (pan_dir < 0.0f)
        x = ((float)moved + 1.0f - e) * (float)CELL;
    far_off = (int32_t)(x * 0.22f), near_off = (int32_t)(x * 0.5f);
    for (i = 0; i < 240u; i++) {
        uint32_t p = i + (uint32_t)(far_off + 4096), q = i + (uint32_t)(near_off + 4096), bl = p / 17u, h = hash2(bl, 3u);
        far_h[i] = 38u + h % 52u - (p % 17u > 5u && p % 17u < 11u && (h >> 9 & 3u) == 0u ? 5u : 0u) + (p % 17u == 8u && (h >> 11 & 3u) == 1u ? (uint32_t)-11 : 0u);
        h = hash2(q / 23u, 8u);
        near_h[i] = 92u + h % 50u + (q % 23u == 0u ? 3u : 0u);
    }
    for (i = 0; i < NDROP; i++) {
        uint32_t near = i % 3u == 0u;
        float sp = wea == W_SNOW ? 13.0f + 9.0f * (float)(i % 5u) : near ? 420.0f : 300.0f, y = t_s * sp + (float)(hash2(i, 1u) % 2600u) * 0.1f;
        uint32_t turn = (uint32_t)(y * (1.0f / 260.0f));
        y -= (float)turn * 260.0f;
        x = (float)(hash2(i, turn + 2u) % 260u);
        if (wea == W_SNOW)
            x += 7.0f * fm_sin_turns(t_s * 0.17f + (float)i * 0.31f);
        else
            x -= y * 0.22f;
        drop[i].x = (int16_t)(x + (wea == W_SNOW ? 0.0f : 20.0f)), drop[i].y = (int16_t)(y - 14.0f), drop[i].near = (uint8_t)near;

        turn = now_ms / 40u + i * 7u, drop[i].ring_r = (uint8_t)(turn % 24u), drop[i].ring_x = (uint8_t)(hash2(i, turn / 24u) % 236u);
        drop[i].ring = drop[i].ring_r < 5u ? (uint8_t)(209u + hash2(i, 9u + turn / 24u) % 29u) : 0u;
        drop[i].len = (uint8_t)(wea == W_SNOW ? 1u + near : near ? 13u : 8u);
    }
    if ((int32_t)(bd_until - now_ms) > 0)
        bd_up = fm_minf(bd_up + dt * 5.5f, 1.0f);
    else if ((bd_up = fm_maxf(bd_up - dt * 4.5f, 0.0f)) == 0.0f)
        bd.v = bd_old.v = V_NONE;
}
#include "scene.h"

static void input(void);
static void draw_strip(uint32_t k)
{
    uint32_t grain[4];
    int32_t top = (int32_t)(k * STRIP_H), y, x, j = (int32_t)jump, r = (int32_t)roll_y;
    cv_begin(240, STRIP_H, C_BLACK);
    for (y = 0; y < (int32_t)STRIP_H; y++) {
        uint16_t *p = cv_px + (uint32_t)y * 240u;
        const uint8_t *by = BAYER[y & 3];
        int32_t sy = (y + top + 240 - r) % 240;
        if (y && y % 20 == 0)
            input();
        full_row(sy);
        if (r && sy < 7)
            __builtin_memset(line_px, 0, sizeof line_px);
        if (dim_all < 0.99f)
            for (x = 0; x < 240; x++)
                line_px[x] = mixc(0, line_px[x], (uint32_t)(dim_all * 256.0f));
        for (x = 0; x < 4; x++)
            grain[x] = (uint32_t)(by[x] >> 1) * (1u << 16 | 1u) | (uint32_t)(by[x] >> 2) << 8;
        for (x = 0; x < 240; x++) {
            uint32_t c = add(line_px[x], grain[x & 3]);
            p[x] = (uint16_t)((c >> 16 & 0xF8u) | (c >> 13 & 0x07u) | (c << 3 & 0xE000u) | (c << 5 & 0x1F00u));
        }
        if (j) {
            for (x = 0; x < 240; x++)
                line_px[(uint32_t)(x + j + 240) % 240u] = p[x];
            for (x = 0; x < 240; x++)
                p[x] = (uint16_t)line_px[x];
        }
    }
    cv_oy = -top;
    board_draw();
    cv_oy = 0;
    cv_blit(0, (uint32_t)top);
}
static void screen_init(void)
{
    cur_h = old_h = song, seen_moved = moved;
    sign_make(side, custom ? "STUDIO" : SONGS[song].name);
    fr_ms = plat_ms(), dim_all = 1.0f;
}
