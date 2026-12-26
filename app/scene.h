/* SPDX-License-Identifier: MPL-2.0 */

static uint32_t *px;
static void span(int32_t x0, int32_t x1, uint32_t c) { for (x0 = x0 < 0 ? 0 : x0; x0 < x1 && x0 < 240; x0++) px[x0] = c; }
static void glowspan(int32_t x0, int32_t x1, uint32_t c, uint32_t t) { for (x0 = x0 < 0 ? 0 : x0; x0 < x1 && x0 < 240; x0++) px[x0] = light(px[x0], c, t); }
static void sprite(const char *const *art, int32_t rows, int32_t x, int32_t y, int32_t row, const uint32_t *col, uint32_t flip)
{
    const char *r;
    int32_t i, n = 0;
    if (row < y || row >= y + rows)
        return;
    r = art[row - y];
    while (r[n])
        n++;
    for (i = 0; i < n; i++)
        if (r[i] != ' ' && x + (flip ? n - 1 - i : i) >= 0 && x + (flip ? n - 1 - i : i) < 240)
            px[x + (flip ? n - 1 - i : i)] = col[r[i] - 'a'];
}

static const uint8_t FOLK[5][8] = {
    {0x18, 0x18, 0x3C, 0x5A, 0x5A, 0x18, 0x24, 0x24},
    {0x5A, 0x5A, 0x3C, 0x18, 0x18, 0x18, 0x24, 0x42},
    {0x30, 0x31, 0x3E, 0x58, 0x58, 0x18, 0x24, 0x22},
    {0x0C, 0x8C, 0x7C, 0x1A, 0x1A, 0x18, 0x24, 0x44},
    {0x3C, 0x18, 0x3C, 0x5A, 0x5A, 0x18, 0x24, 0x24}};
static const uint8_t PLANT[7] = {0x24, 0x5A, 0x3C, 0x5A, 0x18, 0x3C, 0x3C};
static const uint8_t WCAT[5] = {0x28, 0x38, 0x38, 0x3C, 0x3D};

static uint32_t pane(uint32_t s, uint32_t f, uint32_t w, uint32_t id, uint32_t dark, int32_t ix, int32_t iy)
{
    uint32_t b = wl[s][f][w], fl = wh[s][f][w], who = id % 9u, col = FCOL[f], c, bit = 0;
    c = mixc(mixc(col, 0xFFFFFF, iy < 4 ? 120u - (uint32_t)iy * 22u : 20u), 0x3A1430, (uint32_t)iy * 9u);
    if (who == 0u || who == 5u || who == 8u) {
        uint32_t pose = fl > 70u ? 1u : beat16 && (beat16 / 2u & 1u) ? 2u + ((beat16 / 4u + w) & 1u) : who == 5u ? 4u : 0u;
        int32_t r = iy - 5 + (fl > 150u ? 1 : 0);
        bit = r >= 0 && r < 8 && FOLK[pose][r] >> (7 - ix) & 1u;
    } else if (who == 1u) {
        bit = iy >= 6 && PLANT[iy - 6] >> (7 - ix) & 1u;
    } else if (who == 2u) {
        if (ix < 2 || ix > 5)
            c = mixc(c, 0x3A1830, 110u - (uint32_t)(iy & 1) * 20u);
    } else if (who == 3u) {
        bit = iy >= 8 && WCAT[iy - 8] >> (7 - ix) & 1u;
    } else if (who == 4u) {
        bit = (iy < 3 && ix == 4) || (iy == 3 && ix > 2 && ix < 6);
        if (iy == 4 && ix > 2 && ix < 6)
            c = 0xFFFFFF;
    } else if (who == 6u) {
        bit = iy == 7 || iy == 11 || (iy > 3 && iy < 7 && ix > 1 && ix != 4) || (iy > 8 && iy < 11 && ix < 6 && ix != 3);
    }
    if (bit)
        c = mixc(c, 0x140A1C, 215);
    c = mixc(dark, c, b + (b >> 7));
    return fl > 8u ? light(c, bit ? col : 0xFFF6E0, fl * 5u / 8u) : c;
}

static const char *const CAT_A[9] = {"  a a     ", "  aaa     ", "  bab     ", "  aaaa    ", "   aaaa   ", "   aaaaa  ", "   aaaaaa ", "   aa aaa ", "   aa aaa "};
static const char *const CROW_A[6] = {"  aa    ", " baaa   ", "  aaaaa ", "   aaaaa", "   aa aa", "   b b  "};

static void roof_row(uint32_t h, uint32_t s, int32_t x0, int32_t y)
{
    const look_t *l = &LOOK[h];
    int32_t x, i;
    float beat = hitv[F_KICK];
    uint32_t steel = mixc(l->wall, 0x0A0C16, 120), dawn = mixc(steel, 0, 40);

    uint32_t bad = hash2(now_ms / 90u, h) % 41u == 0u, on = dark_t > 0.5f || s != side ? 0u : bad ? 110u : 225u + (uint32_t)(beat * 31.0f);
    if (s != side)
        on = 60u;
    if (y >= 47 && y < 58)
        for (i = 0; i < 6; i++)
            span(x0 + 60 + i * 23, x0 + 62 + i * 23, steel);
    if (y == 47 || y == 52)
        span(x0 + 58, x0 + 180, steel);

    if (y >= 14 && y < 58)
        span(x0 + 30, x0 + 31, dawn);
    if (y == 18 || y == 22 || y == 27)
        span(x0 + 30 - (y - 12) / 2 - 2, x0 + 31 + (y - 12) / 2 + 2, dawn);
    if (y >= 11 && y < 14 && dark_t < 0.5f) {
        uint32_t t = playing ? (g_step - 1u) % 16u < 4u ? 230u : 60u : 90u;
        span(x0 + 29, x0 + 32, mixc(0x300810, 0xFF4038, t));
    }
    if (l->roof != R_TANK && y >= 46 && y < 58) {
        span(x0 + 196, x0 + 208, y < 48 ? mixc(l->wall, 0xFFFFFF, 24) : mixc(l->wall, 0, 50));
        if (y >= 48)
            span(x0 + 204, x0 + 208, mixc(l->wall, 0, 100));
    }
    if (l->roof == R_CAT || l->roof == R_SNOW) {
        uint32_t col[2] = {0x0C0A16, now_ms / 100u % 37u ? 0xFFE36A : 0x0C0A16};
        int32_t up = beat16 && beat16 / 4u & 1u, cy = 49, cx = x0 + 42;
        sprite(CAT_A, 9, cx, cy, y, col, 0);
        if (y >= cy + 1 && y < cy + 8)
            span(cx + 9 + (up ? (cy + 8 - y) / 3 : (cy + 8 - y) / 5), cx + 11 + (up ? (cy + 8 - y) / 3 : (cy + 8 - y) / 5), col[0]);
    }
    if (l->roof == R_CROW)
        for (i = 0; i < 3; i++) {
            uint32_t col[2] = {0x07050A, 0xC89A3A};
            sprite(CROW_A, 6, x0 + 38 + i * 9 + i * i * 60 % 120, 52 - (hitv[F_SNARE] > 0.4f && i != 1 ? 2 : 0), y, col, i & 1u);
        }
    if (l->roof == R_WASH && y >= 44 && y < 58) {
        int32_t sag;
        for (x = 190; x < 216; x++) {
            uint32_t k = (uint32_t)(x - 190) / 6u;
            sag = 46 + (x - 190) * (216 - x) / 60 + (int32_t)(1.4f * fm_sin_turns(t_s * 0.4f + (float)x * 0.03f));
            if (x0 + x < 0 || x0 + x >= 240)
                continue;
            if (y == sag || x == 190 || x == 215)
                px[x0 + x] = dawn;
            else if (y > sag && y < sag + 7 + (int32_t)(k & 1u) * 2 && (x - 190) % 6 > 0)
                px[x0 + x] = mixc(k & 1u ? 0x8A5A50 : 0xA8B0B0, 0x0A1420, 90);
        }
    }
    if (l->roof == R_TANK || l->roof == R_PARTY) {
        if (y >= 34 && y < 50)
            for (x = 192; x < 214; x++)
                span(x0 + x, x0 + x + 1, mixc(mixc(l->wall, 0x120C1C, 60), 0, (uint32_t)((x - 192) * 6 + (y % 5 == 0 ? 30 : 0))));
        if (y >= 29 && y < 34)
            span(x0 + 203 - (y - 28) * 5 / 2, x0 + 203 + (y - 28) * 5 / 2, mixc(l->wall, 0, 120));
        if (y >= 50 && y < 58)
            span(x0 + 194, x0 + 196, dawn), span(x0 + 210, x0 + 212, dawn);
    }
    if (l->roof == R_PARTY) {
        for (i = 0; i < 3; i++) {
            int32_t r = y - 50 + (hitv[F_SNARE] > 0.5f ? 1 : 0), bx = x0 + 38 + i * 9;
            uint32_t pose = hitv[F_SNARE] > 0.45f ? 1u : beat16 ? 2u + ((beat16 / 4u + (uint32_t)i) & 1u) : 0u;
            if (r >= 0 && r < 8)
                for (x = 0; x < 8; x++)
                    if (FOLK[pose][r] >> (7 - x) & 1u)
                        span(bx + x, bx + x + 1, 0x24122C);
        }
    }
    if (l->roof == R_SNOW && y >= 56 && y < 58)
        span(x0 + HX - 2, x0 + HX + HW + 2, mixc(0xDCE6F6, sky_tab[8], 60));
    if (y >= SGY && y < SGY + SGH)
        for (x = 0; x < SGW; x++) {
            uint32_t g = sign_px[s][y - SGY][x];
            int32_t at = x0 + SGX + x;
            if (g && at >= 0 && at < 240)
                px[at] = g == 255u ? mixc(mixc(l->sign, 0x181420, 200), mixc(l->sign, 0xFFFFFF, (y - SGY) % 2 ? 110 : 160), on)
                                   : light(px[at], l->sign, g * on * 3u >> 10);
        }
}

static void ground_row(uint32_t h, uint32_t s, int32_t x0, int32_t y)
{
    const look_t *l = &LOOK[h];
    int32_t x, r = y - 190;
    uint32_t lit = s == side && dark_t < 0.5f, base = mixc(l->wall, 0x0A0A12, 90), warm = lit ? 0xFFD9A0 : 0x1A1824;
    span(x0 + HX, x0 + HX + HW, r == 0 ? mixc(l->trim, 0, 40) : r > 11 ? mixc(base, 0, 90) : base);
    for (x = 0; x < HW; x += 34)
        span(x0 + HX + x, x0 + HX + x + 1, mixc(base, 0, 80));

    if (r >= 2 && r < 14) {
        span(x0 + 112, x0 + 130, 0x14121E);
        if (r > 2)
            span(x0 + 114, x0 + 120, mixc(0x1A1824, warm, 140u + (uint32_t)r * 4u)), span(x0 + 122, x0 + 128, mixc(0x1A1824, warm, 140u + (uint32_t)r * 4u));
        if (r == 8)
            span(x0 + 119, x0 + 123, 0x8A8078);
    }
    if (r == 1)
        span(x0 + 108, x0 + 134, l->trim);
    if (r == 2 && lit)
        span(x0 + 119, x0 + 123, 0xFFF6DC);
    switch (l->street) {
    case ST_KIOSK:
        if (r >= 1 && r < 5)
            for (x = 28; x < 92; x++)
                span(x0 + x - (r > 3), x0 + x + 1, (x / 6 & 1) ? mixc(0xE8475A, 0, 30) : 0xF2E6D4);
        if (r >= 5 && r < 10) {
            span(x0 + 31, x0 + 89, warm);
            for (x = 33; x < 88; x += 5)
                span(x0 + x, x0 + x + 3, lit ? FCOL[(x / 5 + r / 3) % NF] : 0x24202E);
            span(x0 + 56, x0 + 66, warm);
            if (r > 5)
                span(x0 + 59, x0 + 63, 0x3A2028);
            else
                span(x0 + 60, x0 + 62, 0x3A2028);
        }
        if (r >= 10)
            span(x0 + 30, x0 + 90, mixc(0x3E5A6A, 0, (uint32_t)(r - 9) * 20u));
        break;
    case ST_CELLAR:
        for (x = 26; x < 214; x += 22)
            if ((x < 100 || x > 134) && r >= 5 && r < 12) {
                uint32_t b = lit ? 50u + (uint32_t)(190.0f * (x / 22 & 1 ? hitv[F_KICK] : hitv[F_BASS])) : 0u;
                span(x0 + x, x0 + x + 14, mixc(0x0A0C10, x / 22 & 1 ? 0xFF4438 : 0x7CFF6B, r > 5 && r < 11 ? b : 0u));
                span(x0 + x + 4, x0 + x + 5, 0x08080C), span(x0 + x + 9, x0 + x + 10, 0x08080C);
            }
        break;
    case ST_YARD:
        for (x = 0; x < 3; x++)
            if (r >= 4)
                span(x0 + 154 + x * 13, x0 + 165 + x * 13, r == 4 ? 0x5A6A6A : r == 5 ? 0x0C1418 : mixc(x == 1 ? 0x8A7430 : 0x2E4A44, 0, 30));
        for (x = 0; x < 2; x++) {
            int32_t d, q = r - 10;
            for (d = -4; d <= 4; d++)
                if (d * d + q * q <= 18 && d * d + q * q >= 9)
                    span(x0 + 50 + x * 13 + d, x0 + 51 + x * 13 + d, 0x9AB0B0);
        }
        if (r >= 5 && r < 10)
            span(x0 + 53 + (r - 5), x0 + 54 + (r - 5), 0xC05040), span(x0 + 61 - (r - 5), x0 + 62 - (r - 5), 0xC05040);
        if (r == 5)
            span(x0 + 52, x0 + 62, 0xC05040);
        break;
    case ST_LIFT:
        for (x = 26; x < 210; x += 16)
            if ((x < 96 || x > 134) && r >= 3 && r < 12)
                span(x0 + x, x0 + x + 13, mixc(0x20244A, warm, lit ? 60u + (uint32_t)(r * 6) : 0u));
        break;
    case ST_STOP:
        if (r == 0)
            span(x0 + 34, x0 + 86, 0xC8D4E8);
        if (r >= 1 && r < 12)
            span(x0 + 36, x0 + 84, mixc(mixc(0x2A3650, 0x9FD8FF, lit ? 70u : 10u), 0, (uint32_t)r * 8u));
        if (r >= 1)
            span(x0 + 36, x0 + 38, 0x8A96B0), span(x0 + 82, x0 + 84, 0x8A96B0);
        if (r == 9)
            span(x0 + 42, x0 + 66, 0xA87848);
        if (r >= 1 && r < 9) {
            int32_t q = r - 1;
            for (x = 0; x < 8; x++)
                if (FOLK[4][q] >> (7 - x) & 1u)
                    span(x0 + 50 + x, x0 + 51 + x, 0x10131F);
        }
        break;
    default:
        for (x = 24; x < 214; x++) {
            int32_t top = 9 - (int32_t)(6.0f * vnoise((float)x * 0.16f, 77u));
            if ((x < 100 || x > 140) && r >= top && x0 + x >= 0 && x0 + x < 240)
                px[x0 + x] = mixc(0x2E5A46, r == top ? 0xC8E08A : 0x0E1C22, r == top ? 90u : (uint32_t)(hash2((uint32_t)x, (uint32_t)r) & 127u));
        }
    }
}

static void house_row(uint32_t h, uint32_t s, int32_t x0, int32_t y)
{
    const look_t *l = &LOOK[h];
    int32_t x, r, w, ix;
    uint32_t f, gl, back, dark, sheen;
    if (x0 <= -240 || x0 >= 240 || y < 10 || y >= KERB)
        return;
    if (y < 58) {
        roof_row(h, s, x0, y);
        return;
    }
    if (y >= 190) {
        ground_row(h, s, x0, y);
        return;
    }
    if (y < FTOP) {
        span(x0 + HX - 2, x0 + HX + HW + 2, y == 58 ? mixc(l->trim, sky_tab[14], 90) : y == 63 ? mixc(l->wall, 0, 110) : l->trim);
        for (w = 0; w < 16; w++) {
            uint32_t b = s == side ? (uint32_t)(bulb[w] * 256.0f) : 0u, c = w & 3 ? 0xFFD98A : 0xFFFFFF;
            int32_t cx = x0 + WX + w * 12 + 2;
            if (y >= 59 && y < 63)
                span(cx, cx + 4, mixc(w & 3 ? 0x5A4634 : 0x86684A, c, b));
            if (b > 20u)
                glowspan(cx - 4, cx + 8, c, b >> 2);
        }
        return;
    }
    f = (uint32_t)(y - FTOP) / FH, r = (y - FTOP) % FH;
    gl = y < 106 && s == side && dark_t < 0.5f ? (uint32_t)(106 - y) * (54u + (uint32_t)(hitv[F_KICK] * 40.0f)) / 42u : 0u;
    for (x = -6; x < HW; x += 24) {
        uint32_t k = hash2((uint32_t)(x + 6) / 24u + l->slab * 31u, f + l->slab), c, col = (uint32_t)(x + 6) / 24u;
        int32_t from = x < 0 ? 0 : x, to = x + 24 > HW ? HW : x + 24;
        c = l->slab == 1u ? (k & 3u ? l->wall : l->wall2) : l->slab == 3u ? (col & 1u ? l->wall : l->wall2) : k & 1u ? l->wall : l->wall2;
        if (l->slab == 0u && k % 7u == 0u)
            c = mixc(c, 0x8A4A5A, 60);
        if (l->slab == 5u && k % 5u == 0u)
            c = mixc(c, 0xE09A6A, 60);
        c = r == FH - 1 ? mixc(c, 0, 90) : r == 0 ? mixc(c, l->trim, 120) : c;
        if (gl) {
            int32_t m = (from + to) / 2 - HW / 2;
            c = light(c, l->sign, gl * (uint32_t)(HW / 2 - (m < 0 ? -m : m) + 30) / 132u);
        }
        span(x0 + HX + from, x0 + HX + to, c);
        if (r != FH - 1)
            span(x0 + HX + from, x0 + HX + from + 1, mixc(c, 0, x < 0 ? 0 : 90));
        k = hash2((uint32_t)y + h * 300u, col) % 48u;
        if (k < 22u)
            span(x0 + HX + from + (int32_t)k, x0 + HX + from + (int32_t)k + 1 + (int32_t)(k & 1u), mixc(c, 0, 40));
    }
    span(x0 + HX, x0 + HX + 3, mixc(l->wall, l->trim, 90)), span(x0 + HX + HW - 4, x0 + HX + HW, mixc(l->wall, 0, 90));
    if (r != 1) {
        int32_t dy = r < 3 ? 3 - r : r > 16 ? r - 16 : 0;
        uint32_t k = dy ? 40u - (uint32_t)dy * 7u : 52u;
        for (w = 0; w < 16; w++) {
            uint32_t nb = wl[s][f][w], p = w ? wl[s][f][w - 1] : 0u;
            int32_t wx = x0 + WX + w * 12;
            if (nb > 8u || p > 8u)
                glowspan(wx - 2, wx, FCOL[f], ((nb > p ? nb : p) + wh[s][f][w]) * k >> 8);
            if (nb > 8u)
                glowspan(wx + (dy ? 0 : 8), wx + 10, FCOL[f], (nb + wh[s][f][w]) * k >> 8);
        }
    }
    if (f == sel && s == side && r >= FH - 3 && r < FH - 1)
        span(x0 + HX + 1, x0 + HX + HW - 1, mixc(l->wall, FCOL[f], r == FH - 3 ? 240 : 130));
    if (f == sel && s == side && r >= 7 && r < 13) {
        int32_t d = r < 10 ? r - 7 : 12 - r;
        span(x0 + HX - 9, x0 + HX - 8 + d * 2, FCOL[f]), span(x0 + HX + HW + 8 - d * 2, x0 + HX + HW + 9, FCOL[f]);
    }
    dark = mixc(0x0B0E1C, sky_tab[6], 56), sheen = mixc(dark, sky_tab[12], 34);
    for (w = 0; w < 16; w++) {
        int32_t wx = x0 + WX + w * 12;
        uint32_t bal = hash2((uint32_t)w / 2u + h * 17u, f * 5u + 2u) % 4u == 0u;
        if (wx <= -12 || wx >= 242)
            continue;
        if (r >= 3 && r < 16) {
            if (wl[s][f][w] < 6u && wh[s][f][w] < 12u)
                span(wx, wx + 8, dark), span(9 - r < 0 ? wx : wx + 9 - r, wx + 11 - r < wx ? wx : wx + (11 - r > 8 ? 8 : 11 - r), sheen);
            else
                for (ix = 0; ix < 8; ix++)
                    if (wx + ix >= 0 && wx + ix < 240)
                        px[wx + ix] = pane(s, f, (uint32_t)w, hash2(h * 7u + f, (uint32_t)w * 13u + 5u), dark, ix, r - 3);
        }
        if (r == 2)
            span(wx - 1, wx + 9, mixc(l->wall, 0, 120));
        if (r == 16)
            span(wx - 1, wx + 9, light(l->trim, FCOL[f], wl[s][f][w] >> 1));
        if (r >= 12 && r < 18 && bal) {
            back = h == 0u ? 0x4A5E8A : h == 1u ? 0x4A2A30 : h == 2u ? 0x8A6A38 : h == 3u ? 0x6A70B8 : h == 4u ? 0x5E7A96 : 0xB8685A;
            span(wx - 2, wx + 10, light(r == 12 ? mixc(back, 0xFFFFFF, 60) : mixc(back, 0, r == 17 ? 120 : 40), FCOL[f], (wl[s][f][w] + wh[s][f][w]) >> 3));
            if (r > 12 && r < 17)
                for (ix = wx - 1; ix < wx + 10; ix += 3)
                    span(ix, ix + 1, mixc(back, 0, 90));
        }
    }
    if (h == 3u) {
        static float at = 140.0f;
        float to = at;
        for (f = 0; f < NF; f++)
            if (hitv[f] > 0.9f && f < F_HAT)
                to = (float)(FTOP + f * FH);
        if (y == FTOP && s == side)
            at += fm_clampf(to - at, -3.0f, 3.0f);
        span(x0 + HX + HW + 1, x0 + HX + HW + 13, mixc(0x20264E, sky_tab[12], 60));
        span(x0 + HX + HW + 1, x0 + HX + HW + 2, l->trim), span(x0 + HX + HW + 12, x0 + HX + HW + 13, l->trim);
        if (y >= (int32_t)at + 2 && y < (int32_t)at + 18)
            span(x0 + HX + HW + 3, x0 + HX + HW + 11, dark_t < 0.5f ? mixc(0xFFE9B0, 0xB07A40, (uint32_t)(y - (int32_t)at) * 9u) : 0x15172A);
    }
}

static void noise_row(uint8_t *o, uint32_t n, uint32_t at, uint32_t inc, uint32_t row)
{
    static const uint8_t SM[17] = {0, 3, 11, 24, 40, 59, 81, 104, 128, 152, 175, 197, 216, 232, 245, 253, 255};
    uint32_t i, last = ~0u;
    int32_t a = 0, b = 0;
    for (i = 0; i < n; i++, at += inc) {
        if (at >> 8 != last)
            last = at >> 8, a = (int32_t)(hash2(last, row) & 255u), b = (int32_t)(hash2(last + 1u, row) & 255u);
        o[i] = (uint8_t)(a + ((b - a) * SM[(at >> 4) & 15u] >> 8));
    }
}
static uint32_t shown(int32_t y, int32_t x) { return pan < 1.0f || y < 58 || x < HX || x >= HX + HW; }
static void sky_row(int32_t y)
{
    static uint32_t half[120];
    static int32_t half_y = -1;
    const look_t *a = &LOOK[glob[G_SKY] ? SKYSET[glob[G_SKY] % 5] : cur_h];
    int32_t x, i, sy = (y & ~1) * 17, b = sy >> 7, fr = (sy & 127) >> 3, sun = a == &LOOK[5];
    int32_t mx = a->mx, my = sun ? 78 - (int32_t)(44.0f * sun_up) : a->my, mr = a->mr;
    const look_t *o = &LOOK[glob[G_SKY] ? SKYSET[glob[G_SKY] % 5] : old_h];
    int32_t e = (int32_t)(ease(pan) * 256.0f);
    const uint8_t *by = BAYER[y >> 1 & 3];
    uint32_t moon = mixc(o->moon, a->moon, (uint32_t)e), cl = wea == W_CLEAR && fog < 0.02f ? 0u : 1u, bw = pan < 1.0f || y < 58;
    mx = o->mx + (mx - o->mx) * e / 256, my = o->my + (my - o->my) * e / 256, mr = o->mr + (mr - o->mr) * e / 256;
    if (b > 15)
        b = 15, fr = 15;
    if ((y & ~1) != half_y || y == 0) {
        uint8_t n1[120], n2[120];
        uint32_t cloud = y < 100 && (bw || y < 100);
        half_y = y & ~1;
        if (cloud) {
            uint32_t t = (uint32_t)(t_s * 256.0f);
            noise_row(n1, 120, t / 20u + (uint32_t)y * 10u + 65536u, 11u, (uint32_t)(y / 9) + 20u);
            noise_row(n2, 120, 6553600u - t / 33u, 28u, (uint32_t)(y / 5) + 90u);
        }
        for (i = 0; i < 120; i++) {
            uint32_t c;
            if (!bw && i >= HX / 2 && i < (HX + HW) / 2)
                continue;
            c = sky_tab[b + (fr > by[i & 3])];
            if (cloud) {
                int32_t th = (int32_t)(n1[i] * 62u + n2[i] * 38u) / 255 - (cl ? 46 : 60) - y / 9;
                if (th > 0 && th * 3 + by[i & 3] > 14)
                    c = mixc(c, sky_tab[15], th > 11 ? 92u : 52u);
            }
            half[i] = c;
        }
    }
    for (i = 0; i < 120; i++)
        px[2 * i] = px[2 * i + 1] = half[i];
    if (y < 108 && (wea != W_RAIN || dark_t > 0.5f))
        for (x = 0; x < 2; x++) {
            uint32_t h = hash2((uint32_t)y, 40u + (uint32_t)x), at = h % 240u;
            if ((h >> 9) % 3u == 0u)
                px[at] = light(px[at], 0xE8EEFF, (h >> 14 & 127u) + ((now_ms / 200u + h) % 7u ? 70u : 0u));
        }
    if (y > my - mr - 16 && y < my + mr + 16)
        for (x = mx - 34 < 0 ? 0 : mx - 34; x < mx + 34 && x < 240; x++) {
            int32_t d = (x - mx) * (x - mx) + (y - my) * (y - my), far2 = (mr + 15) * (mr + 15);
            uint32_t mc = sun ? mixc(o->moon, mixc(0xFF6A4A, a->moon, (uint32_t)(sun_up * 256.0f)), (uint32_t)e) : moon;
            if (d >= far2 || !shown(y, x))
                continue;
            if (d < mr * mr)
                px[x] = mixc(px[x], !sun && (hash2((uint32_t)(x - mx + 40) / 4u, (uint32_t)(y - my + 40) / 3u) & 7u) == 0u ? mixc(mc, 0x605A70, 60) : mc, cl && !sun ? 210u : 250u);
            else if ((far2 - d) * 16 / (far2 - mr * mr) > by[x >> 1 & 3])
                px[x] = light(px[x], mc, 34);
        }
    if (y > 24) {
        uint32_t far_c = mixc(sky_tab[11], 0x0C1020, 130), near_c = mixc(sky_tab[9], 0x080A14, 178);
        uint32_t far_l = mixc(0xFFD8A0, sky_tab[10], 130), near_l = mixc(0xFFC878, sky_tab[8], 90), far_y = y % 4 == 0 && dark_t < 0.5f, near_y = y % 5 < 2 && dark_t < 0.5f;
        for (x = 0; x < 240; x++) {
            uint32_t p;
            if (!bw && x == HX)
                x = HX + HW;
            if (y >= (int32_t)near_h[x]) {
                p = (uint32_t)(x + near_off + 4096);
                px[x] = near_y && p % 4u < 2u && (hash2(p / 4u, (uint32_t)y / 5u + 900u) & 255u) < 20u ? near_l : near_c;
            } else if (y >= (int32_t)far_h[x]) {
                p = (uint32_t)(x + far_off + 4096);
                px[x] = far_y && !(p & 3u) && (hash2(p >> 2, (uint32_t)y >> 2) & 255u) < 17u ? far_l : far_c;
            }
        }
    }
}

static void scene_row(int32_t y, uint32_t *out)
{
    int32_t e = (int32_t)(ease(pan) * (float)CELL), d = pan_dir > 0.0f ? 1 : -1;
    px = out;
    sky_row(y);
    if (pan < 1.0f)
        house_row(old_h, side ^ 1u, -d * e, y);
    house_row(cur_h, side, d * (CELL - e), y);
}

static const char *const CAR[13] = {
    "            aaaaaaaaaaaaaa              ",
    "          aabbbbbbabbbbbbbaa            ",
    "         aabbbbbbbabbbbbbbbaa           ",
    "        aabbbbbbbbabbbbbbbbbaa          ",
    "  ccccccccccccccccccccccccccccccccccc   ",
    " cdddddddddddddddddcddddddddddddddddcc  ",
    "ecdddddddddddddddddcddddfdddddddddddddcg ",
    "ecdddddddddddddddddcdddddddddddddddddcgg ",
    " cddddddddddddddddddcddddddddddddddddcc  ",
    " cchhhhhcccccccccccccccccccccchhhhhcccc  ",
    "  hhiiihh                    hhiiihh    ",
    "  hhiiihh                    hhiiihh    ",
    "   hhhhh                      hhhhh     "};

static void street_things(int32_t y)
{
    uint32_t h = cur_h, on = dark_t < 0.5f;
    int32_t x, slide = pan < 1.0f ? (int32_t)((1.0f - ease(pan)) * (float)CELL * pan_dir * 1.25f) : 0;

    if (y >= 128 && y < 212)
        span(5 + slide, 7 + slide, 0x11131E);
    if (y >= 126 && y < 129)
        span(5 + slide, 17 + slide, 0x11131E);
    if (y >= 129 && y < 132 && on)
        span(11 + slide, 18 + slide, 0xFFF0C0);
    if (y >= 132 && y < 214 && on) {
        int32_t half = 3 + (y - 132) / 4;
        for (x = 14 - half; x < 14 + half; x++)
            if (x + slide >= 0 && x + slide < 240 && (214 - y) * 16 / 82 + 3 > BAYER[y >> 1 & 3][x >> 1 & 3])
                px[x + slide] = light(px[x + slide], 0xFFD890, 30);
    }
    if (h == 4u) {
        float at = playing ? (float)(g_step % 128u) / 48.0f : 2.0f;
        int32_t bx = 250 - (int32_t)(at * 370.0f), r = y - 186;
        if (at < 1.0f && r >= 0 && r < 30) {
            uint32_t body = r < 3 ? 0xE8F0FA : r < 14 ? 0x3A6EA8 : 0x2C5486;
            span(bx + (r < 2), bx + 104 - (r < 2), body);
            if (r >= 4 && r < 14)
                for (x = 4; x < 98; x += 13)
                    span(bx + x, bx + x + 11, mixc(0xFFF0C8, 0xE8B870, (uint32_t)r * 12u));
            if (r >= 6 && r < 14)
                span(bx + 34, bx + 39, 0x2A2230), span(bx + 74, bx + 79, 0x2A2230);
            if (r >= 16 && r < 19)
                span(bx, bx + 5, 0xFFF6D0), glowspan(bx - 30, bx, 0xFFF0B0, 70);
            if (r >= 23)
                span(bx + 14, bx + 26, 0x0A0A10), span(bx + 78, bx + 90, 0x0A0A10);
        }
    } else {
        static const uint32_t PAINT[NSONG] = {0x7FA8A0, 0x5A1C22, 0xA89A6A, 0xD8D4C8, 0, 0xD07A4A};
        uint32_t c = PAINT[h], col[9];
        int32_t cx = (h == 1u ? 150 : h == 3u ? 34 : 168) + slide, cy = 199 - (hitv[F_KICK] > 0.75f);
        col[0] = mixc(c, 0, 70), col[1] = on ? 0x7A86A0 : 0x1C2030, col[2] = mixc(c, 0xFFFFFF, 60), col[3] = c, col[4] = 0xE03028;
        col[5] = 0x202028, col[6] = playing && on ? 0xFFF4C0 : 0x8A8470, col[7] = 0x0B0B11, col[8] = 0x7E8290;
        if (y >= 211 && y < 214)
            span(cx + 2, cx + 38, 0x06070C);
        sprite(CAR, 13, cx, cy, y, col, 0);
        if (y >= 204 && y < 209 && playing && on)
            for (x = 0; x < 34; x++)
                if (x / 4 >= (y > 206 ? y - 206 : 206 - y))
                    glowspan(cx + 40 + x, cx + 41 + x, 0xFFF0B0, (uint32_t)(34 - x) * (hitv[F_KICK] > 0.3f ? 4u : 2u));
    }
    if (h != 5u && h != 4u) {
        float at = t_s * 0.031f + 0.35f;
        int32_t wx = (int32_t)((at - fm_floorf(at)) * 330.0f) - 45 + slide, r = y - 193, leg = (int32_t)(t_s * 4.0f) & 1;
        if (r >= 0 && r < 5 && wea == W_RAIN)
            span(wx - 2 - r * 3 / 2, wx + 6 + r * 3 / 2, r == 0 ? 0x6A3048 : r == 4 ? 0x5A2038 : 0x9A3A58);
        if (r >= 3 && r < 16)
            span(wx + 1, wx + 4, r < 6 ? 0xC09078 : 0x1A1826);
        if (r >= 6 && r < 13)
            span(wx, wx + 5, 0x1E1C2C);
        if (r >= 13 && r < 18)
            span(wx + (leg ? 0 : 1), wx + (leg ? 1 : 2) + 1, 0x12111C), span(wx + (leg ? 4 : 3), wx + (leg ? 6 : 4), 0x12111C);
    }
}

static void full_row(int32_t y)
{
    static uint32_t back[240];
    int32_t x;
    uint32_t i, flash = now_ms - strike_ms < 260u && strike_ms ? (now_ms - strike_ms < 70u ? 200u : now_ms - strike_ms < 120u ? 20u : 150u - (now_ms - strike_ms - 120u)) : 0u;
    if (y < KERB) {
        scene_row(y, line_px);
    } else if (y < KERB + 4) {
        px = line_px;
        for (x = 0; x < 240; x++)
            px[x] = mixc(y == KERB ? 0x5E6278 : 0x34374A, sky_tab[8], ((x + near_off * 2) & 31) == 0 ? 150u : wea == W_SNOW ? 100u : 30u);
        if (wea == W_SNOW && y < KERB + 2)
            span(0, 240, mixc(0xDCE6F6, sky_tab[8], 80));
    } else {
        int32_t d = y - KERB - 4, sh;
        uint32_t wet_ = wea == W_RAIN ? 190u : wea == W_SNOW ? 70u : 110u;
        scene_row(KERB - 1 - d * 2, back);
        px = line_px;
        sh = (int32_t)(fm_sin_turns((float)y * 0.19f + t_s * 0.9f) * (0.6f + (float)d * 0.09f));
        {
            uint8_t pud[120], sn[120];
            uint32_t at = (uint32_t)(near_off * 2 + 65536) * 12u, ground = mixc(0x10121E, sky_tab[9], wet_ >> 2), sg = (uint32_t)(ease(pan) * 256.0f);
            noise_row(pud, 120, at, 23u, 300u + (uint32_t)(y / 7));
            if (wea == W_SNOW)
                noise_row(sn, 120, at, 26u, (uint32_t)y / 3u);
            for (x = 0; x < 240; x++) {
                uint32_t b = back[clamp(x + sh, 0, 239)], c = back[clamp(x + sh + 1, 0, 239)], g, p = pud[x >> 1];
                int32_t m = x < 120 ? 120 - x : x - 120;
                b = ((b >> 1) & 0x7F7F7Fu) + ((c >> 1) & 0x7F7F7Fu);
                g = b >> 8 & 255u, c = b >> 16 & 255u, b &= 255u;
                c = c > 62u ? c - 62u : 0u, g = g > 62u ? g - 62u : 0u, b = b > 72u ? b - 72u : 0u;
                px[x] = wea == W_SNOW ? mixc(0x9AA6BE, 0x4A5470, sn[x >> 1] * 200u >> 8) : ground;
                if (c | g | b)
                    px[x] = light(px[x], c << 16 | g << 8 | b, wet_ * (200u + p / 2u) >> 8);
                if (m < 64 && p > 67u && dark_t < 0.5f)
                    px[x] = light(px[x], LOOK[cur_h].sign, ((uint32_t)(64 - m) * wet_ >> 7) * (p > 201u ? 134u : p - 67u) * sg >> 15);
            }
        }
    }
    px = line_px;
    street_things(y);
    if (dark_t > 0.02f && y > 57)
        for (x = 0; x < 240; x++)
            px[x] = mixc(px[x], 0x06080E, (uint32_t)(dark_t * 120.0f));
    if (wea == W_RAIN)
        for (i = 0; i < NDROP; i++) {
            int32_t q = y - drop[i].y;
            if (q >= 0 && q < drop[i].len)
                x = drop[i].x - q / 4, glowspan(x, x + 1, 0xBFD0FF, drop[i].near ? 92u : 50u);
            if (drop[i].ring && y == drop[i].ring) {
                x = drop[i].ring_x, q = drop[i].ring_r;
                glowspan(x - q, x - q + 2, 0xBFD0FF, 80), glowspan(x + q, x + q + 2, 0xBFD0FF, 80);
            }
        }
    else if (wea == W_SNOW)
        for (i = 0; i < NDROP; i++)
            if (y >= drop[i].y && y < drop[i].y + drop[i].len)
                glowspan(drop[i].x, drop[i].x + drop[i].len, 0xFFFFFF, drop[i].near ? 220u : 130u);
    if (fog > 0.02f) {
        uint32_t fc = mixc(sky_tab[13], 0xB8BCD0, 90);
        float base = fog * (0.55f + (float)y * 0.0032f);
        uint8_t n1[120], n2[120];
        noise_row(n1, 120, 65536u + (uint32_t)(fog_t * 56.0f), 10u, (uint32_t)(y / 13) + 500u);
        noise_row(n2, 120, 6553600u - (uint32_t)(fog_t * 33.0f), 23u, (uint32_t)(y / 7) + 700u);
        for (x = 0; x < 240; x += 2) {
            uint32_t t = (uint32_t)(base * 256.0f) * (115u + (n1[x >> 1] * 146u + n2[x >> 1] * 97u) / 256u) >> 8;
            t = t > 238u ? 238u : t;
            px[x] = mixc(px[x], fc, t), px[x + 1] = mixc(px[x + 1], fc, t);
        }
    }
    if (flash)
        for (x = 0; x < 240; x++)
            px[x] = light(px[x], 0xD8E0FF, flash > 256u ? 0u : flash);
}
