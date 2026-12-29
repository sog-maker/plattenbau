/* SPDX-License-Identifier: MPL-2.0 */

typedef struct {
    uint16_t on, off;
    uint8_t note[16];
    uint8_t vr[16];
} over_t;
static over_t over[NSONG + 1][NF];
static volatile uint32_t custom, new_due;
#define HOUSE (custom ? NSONG : song)
enum { AUTO, DARK, LIT };
static volatile uint8_t force[NF];

static volatile uint32_t playing, song, song_want, stay, fill, recording, moved;
static volatile uint32_t bpm = 86;
static volatile int32_t transp;
static volatile int8_t vol[NF];
enum { G_DUST, G_DRIVE, G_ECHO, G_HALL, G_SWING, G_HUMAN, G_PUMP, G_WOW, G_WEATHER, G_SKY, G_AIR, NG };
static volatile int8_t glob[NG];
static volatile uint32_t g_step;
static int32_t g_t;
static volatile uint8_t hit_n[NF], hit_note[NF];
static uint32_t skip[NF];

static volatile uint32_t load_due;
static void load_slot(void);

static uint8_t parts[NSONG];
static uint32_t form_len(const song_t *s) { return parts[s - SONGS]; }
static const char *part_at(const song_t *s, uint32_t step) { return s->form + 8u * ((step / 64u) % form_len(s)); }
static const chord_t *chord_at(const song_t *s, const char *part, uint32_t step) { return &s->prog[(part[6] | 32) == 'b'][step % 64u / 8u]; }
static int32_t root_of(const song_t *s) { return s->key + transp; }
static uint32_t degree(const song_t *s, uint32_t d) { return (uint32_t)(60 + root_of(s) + 12 * s->oct) + SCALES[s->scale][d % 7u] + 12u * (d / 7u); }
static int32_t low(int32_t n) { while (n > 39) n -= 12; while (n < 28) n += 12; return n; }

typedef struct { uint8_t n, note[4], open, roll, hold, slow, own; uint16_t len; float vel; } cell_t;
static uint32_t pat_of(const song_t *s, uint32_t f, uint32_t step)
{
    if (custom) return force[f] != DARK;
    uint32_t p = (uint32_t)(part_at(s, step)[f] - '0');
    return force[f] == DARK ? 0u : force[f] == LIT && !p ? 1u : p;
}
static void chord_notes(const song_t *s, const chord_t *c, uint8_t *out)
{
    uint32_t i, j;
    for (i = 0; i < 4u; i++) {
        int32_t n = 48 + root_of(s) + c->root + CIV[c->type][i];
        while (n > 65)
            n -= 12;
        while (n < 54)
            n += 12;
        for (j = i; j && out[j - 1u] > n; j--)
            out[j] = out[j - 1u];
        out[j] = (uint8_t)n;
    }
}
static int cell(const song_t *s, const over_t *ov, uint32_t f, uint32_t step, cell_t *c)
{
    const char *part = part_at(s, step), *row;
    const chord_t *ch = chord_at(s, part, step);
    uint32_t p = pat_of(s, f, step), at = step % PLEN[f], w = step % 16u;
    char x = '.';
    __builtin_memset(c, 0, sizeof *c);
    if (force[f] == DARK)
        return 0;
    if (p && !custom) {
        row = s->pat[f][p - 1u];
        x = row[at];
        if (FILL[f] && (fill || (part[6] >= 'a' && step % 64u >= 48u)))
            x = FILL[f][w];
        c->len = 1;
        if (f < F_HAT)
            while (at + c->len < PLEN[f] && row[at + c->len] == '-')
                c->len++;
    }
    if (ov->off >> w & 1u)
        x = '.';
    if (x == '-') {
        c->hold = 1;
        if (!(ov->on >> w & 1u))
            return 0;
        x = '.';
    }
    if (x == '.') {
        if (!(ov->on >> w & 1u))
            return 0;
        c->own = 1, c->len = 2;
        x = f == F_BASS ? '1' : f == F_KEYS ? 'x' : f == F_LEAD ? 0 : '7';
    }
    c->hold = 0, c->n = 1, c->vel = 0.8f;
    if (f >= F_HAT) {
        c->roll = x == 'r' ? 1 : x == 't' ? 2 : x == 'q' ? 3 : 0;
        c->open = x == 'o';
        c->vel = c->roll ? 0.62f : c->open ? 0.7f : (float)(x - '0') * 0.111f;
    } else if (f == F_BASS) {
        int32_t r = low(24 + root_of(s) + ch->root), t = ch->type;
        const chord_t *nx = chord_at(s, part_at(s, step + 8u), step + 8u);
        r += x == '3' ? C3RD[t] : x == '5' ? C5TH[t] : x == '6' ? C5TH[t] + 2 : x == '7' ? C7TH[t] : x == '8' ? 12 : x == 'l' ? -1 : 0;
        if (x == 'n')
            r = low(24 + root_of(s) + nx->root) - 1;
        c->note[0] = (uint8_t)r, c->vel = x == '1' || x == '8' ? 0.88f : 0.74f;
    } else if (f == F_KEYS) {
        chord_notes(s, ch, c->note);
        c->n = 4, c->vel = x == 'X' ? 0.80f : x == 'r' ? 0.72f : 0.55f, c->slow = x == 'r';
        if (x == 'h')
            c->note[0] = c->note[2], c->note[1] = c->note[3], c->n = 2;
    } else if (x) {
        c->note[0] = (uint8_t)degree(s, (uint32_t)((x | 32) - 'a')), c->vel = x < 'a' ? 0.92f : 0.70f;
    } else {
        chord_notes(s, ch, c->note);
        c->note[0] = (uint8_t)(c->note[(w * 3u + w / 4u) % 4u] + 12u);
    }
    if (f < F_HAT && ov->note[w])
        c->note[0] = ov->note[w], c->n = 1;
    if (ov->vr[w] & 15u)
        c->vel = (float)(ov->vr[w] & 15u) * 0.111f;
    if (ov->vr[w] >> 4)
        c->roll = ov->vr[w] >> 4;
    return 1;
}

static uint32_t age;

static uint32_t midi_block[128], midi_count, rendering_notes;
static void send_note(uint32_t ch, uint32_t note, float vel)
{
    uint32_t v = (uint32_t)(vel * 127.0f);
    uint32_t packet = (vel > 0.0f ? 0x09u | 0x90u << 8 : 0x08u | 0x80u << 8) | ch << 8 | note << 16 | (vel > 0.0f && !v ? 1u : v) << 24;
    if (!rendering_notes) plat_midi_send(packet, TO_USB);
    else if (midi_count < 128u) midi_block[midi_count++] = packet;
}
static void let_go(uint32_t f, voice_t *v)
{
    v->gate = 0;
    if (v->out)
        send_note(8u + f, v->note, 0.0f), v->out = 0;
}
static void note_on(uint32_t f, uint32_t note, float vel, int32_t len)
{
    voice_t *v = vo[f], *pick = v;
    uint32_t i, mono = f == F_BASS || (f == F_LEAD && kind[f] == L_WHISTLE);
    for (i = 0; i < NV[f] && !mono; i++) {
        if (v[i].on && v[i].note == note) {
            pick = &v[i];
            break;
        }
        if (!v[i].on ? pick->on : pick->on && (v[i].gate < pick->gate || (v[i].gate == pick->gate && v[i].age < pick->age)))
            pick = &v[i];
    }
    if (mono)
        for (i = 1; i < NV[f]; i++)
            if (v[i].gate)
                let_go(f, &v[i]);
    let_go(f, pick);
    if (!mono || !pick->on || (f == F_BASS && kind[f] != B_808) || (f == F_LEAD && pick->env < 0.05f))
        pick->pitch = (float)note - (f == F_LEAD ? 0.7f : 0.0f);
    if (!mono || !pick->on || f == F_BASS)
        pick->t = 0.0f;
    if (f == F_BASS)
        b_fall = 1.0f;
    pick->on = pick->gate = pick->rise = 1;
    pick->note = (uint8_t)note, pick->vel = vel, pick->left = len, pick->age = ++age;
    hit_n[f]++, hit_note[f] = (uint8_t)note;
    if (len >= 0)
        send_note(8u + f, note, vel), pick->out = 1;
}
static void note_off(uint32_t f, uint32_t note)
{
    uint32_t i;
    for (i = 0; i < NV[f]; i++)
        if (vo[f][i].gate && vo[f][i].left < 0 && vo[f][i].note == note)
            vo[f][i].gate = 0;
}
static const uint8_t GM[3] = {42, 38, 36};

static struct { int32_t in, len; float vel; uint8_t on, f, note; } pend[48];
static void later(int32_t in, uint32_t f, uint32_t note, float vel, int32_t len)
{
    uint32_t i;
    for (i = 0; i < sizeof pend / sizeof pend[0]; i++)
        if (!pend[i].on) {
            pend[i].on = 1, pend[i].in = in < 0 ? 0 : in, pend[i].f = (uint8_t)f, pend[i].note = (uint8_t)note;
            pend[i].vel = vel, pend[i].len = len;
            return;
        }
}
static void fire(uint32_t i)
{
    uint32_t f = pend[i].f, k;
    pend[i].on = 0;
    if (f >= F_HAT) {
        send_note(8u + f, pend[i].note, pend[i].vel);
        if (pend[i].vel > 0.0f)
            hit_n[f]++, pend[i].on = 1, pend[i].in = 2646, pend[i].vel = 0.0f;
        return;
    }
    if (f == F_KEYS && pend[i].len < 0) {
        for (k = 0; k < NV[f]; k++)
            if (vo[f][k].gate && vo[f][k].left >= 0)
                let_go(f, &vo[f][k]);
        pend[i].len = -pend[i].len;
    }
    note_on(f, note_clip(pend[i].note), pend[i].vel, pend[i].len);
}
static void hush(uint32_t f)
{
    uint32_t i;
    for (i = 0; i < sizeof pend / sizeof pend[0]; i++)
        if (pend[i].on && pend[i].f == f && !(f >= F_HAT && pend[i].vel == 0.0f))
            pend[i].on = 0;
    if (f < NMEL) {
        for (i = 0; i < NV[f]; i++)
            if (vo[f][i].left >= 0)
                let_go(f, &vo[f][i]);
    } else {
        for (i = 0; i < NHIT; i++)
            if (hits[i].f == f)
                hits[i].vel = 0.0f;
    }
}
static void hush_all(void) { uint32_t f; for (f = 0; f < NF; f++) hush(f); }

static const float LAG[NF][2] = {{14.0f, 9.0f}, {12.0f, 6.0f}, {7.0f, 4.0f}, {3.0f, 4.0f}, {13.0f, 3.0f}, {0.0f, 1.5f}};
static float g_drift;
static uint32_t g_rand = 0xB10Cu;
static float stray(uint32_t who)
{
    uint32_t h = ((g_step & 31u) * 37u + who * 101u + 7u) * 2654435761u;
    return 0.7f * ((float)(h >> 16) * (1.0f / 32768.0f) - 1.0f) + g_drift;
}
static int32_t ms(float x) { return (int32_t)(x * 44.1f); }

static void step_floor(uint32_t f, int32_t in)
{
    const song_t *s = &SONGS[song];
    float hum = (float)glob[G_HUMAN] * 0.02f, vel;
    uint32_t i, r, reps;
    int32_t at, gap;
    cell_t c;
    if (skip[f] == g_step + 1u) {
        skip[f] = 0;
        return;
    }
    if (!cell(s, &over[HOUSE][f], f, g_step, &c))
        return;
    at = in + ms((LAG[f][0] + LAG[f][1] * stray(f)) * hum);
    vel = fm_clampf(c.vel * (1.0f + 0.09f * hum * stray(f + 11u)), 0.06f, 1.0f);
    reps = c.roll + 1u, gap = (int32_t)(step_len / reps);
    for (r = 0; r < reps; r++) {
        float v = r ? vel * (0.72f + 0.10f * (float)r) : vel;
        if (f >= F_HAT) {
            drum_hit(f, v, at + (int32_t)r * gap, c.open);
            later(at + (int32_t)r * gap, f, c.open ? 46u : GM[f - F_HAT], v, 0);
            continue;
        }
        for (i = 0; i < c.n; i++) {
            int32_t len = (int32_t)((reps > 1u ? (uint32_t)gap : c.len * step_len) * (f == F_BASS ? 95u : 98u) / 100u);
            later(at + (int32_t)r * gap + ms((c.slow ? 30.0f : 4.0f) * (float)i), f, c.note[i], v * (1.0f - 0.03f * (float)i),
                  f == F_KEYS && !i ? -len : len);
        }
    }
}

static void play(uint32_t f, uint32_t note, float vel, uint32_t open)
{
    if (f < NMEL) note = note_clip(note);
    if (vel <= 0.0f) {
        if (f < NMEL)
            note_off(f, note);
        return;
    }
    if (f >= F_HAT)
        drum_hit(f, vel, 0, open), hit_n[f]++;
    else
        note_on(f, note, vel, -1);
    if (recording && playing && g_step) {
        uint32_t next = g_t < (int32_t)step_len / 2, w = (g_step - !next) % 16u;
        over_t *o = &over[HOUSE][f];
        o->on |= (uint16_t)(1u << w), o->off &= (uint16_t)~(1u << w);
        o->note[w] = (uint8_t)(f < NMEL ? note : 0u), o->vr[w] = (uint8_t)clamp((int32_t)(vel * 9.0f + 0.5f), 1, 9);
        if (next)
            skip[f] = g_step + 1u;
        if (force[f] == DARK)
            force[f] = AUTO;
    }
}

enum { INTERNAL, CLOCK_OUT, CLOCK_IN };
static volatile uint32_t sync_mode;
static void song_defaults(uint32_t keep_tempo)
{
    const song_t *s = &SONGS[song];
    uint32_t f, k;
    if (!keep_tempo && sync_mode != CLOCK_IN)
        bpm = s->bpm;
    for (f = 0; f < NF; f++) {
        kind[f] = s->kind[f], vol[f] = s->vol[f];
        for (k = 0; k < 4u; k++)
            kn[f][k] = s->kn[f][k];
    }
    glob[G_DUST] = (int8_t)s->dust, glob[G_ECHO] = (int8_t)s->echo, glob[G_HALL] = (int8_t)s->hall;
    glob[G_SWING] = (int8_t)s->swing, glob[G_PUMP] = (int8_t)s->pump, glob[G_WOW] = (int8_t)s->wow;
}
static void remember_studio(void);
static void select_house(uint32_t to);
static void move_in(uint32_t to)
{
    hush_all();
    if (custom) {
        remember_studio();
        __builtin_memset((void *)force, 0, sizeof force);
        transp = 0;
        stay = fx_on = 0;
        glob[G_AIR] = 50;
    }
    custom = 0;
    __builtin_memset(skip, 0, sizeof skip);
    song = song_want = to;
    song_defaults(0);
    g_step = 0, moved++;
}

static void new_house(void)
{
    move_in(0);
    custom = 1;
    song_want = NSONG;
    __builtin_memset(over[NSONG], 0, sizeof over[NSONG]);
    __builtin_memset((void *)force, 0, sizeof force);
    transp = 0;
    stay = fill = fx_on = recording = 0;
    glob[G_DUST] = glob[G_AIR] = 0;
    new_due = 0;
}

static uint32_t pulse, due_steps, clock_age, tick_span, ticks, resume_step, clock_phase, sending;
static void realtime(uint32_t status)
{
    if (sync_mode != CLOCK_IN) return;
    if (status == 0xFCu) {
        resume_step = g_step;
        playing = recording = due_steps = 0;
        hush_all();
    } else if (status == 0xFAu || status == 0xFBu) {
        hush_all();
        if (status == 0xFAu)
            resume_step = pulse = 0;
        g_step = resume_step;
        playing = 1;
        clock_age = due_steps = ticks = tick_span = 0;
    } else if (status == 0xF8u) {
        clock_age = 0;
        if (++ticks == 25u) {
            if (tick_span) bpm = (uint32_t)clamp((2646000u + tick_span / 2u) / tick_span, 50, 180);
            ticks = 1, tick_span = 0;
        }
        if (playing) {
            if (!pulse) due_steps++;
            pulse = (pulse + 1u) % 6u;
        }
    }
}

static void generate(uint32_t n)
{
    static uint32_t ran;
    uint32_t f;
    if (sync_mode == CLOCK_IN) {
        if (ticks) tick_span += n;
        if ((clock_age += n) > 22050u) {
            if (playing) realtime(0xFCu);
            clock_age = ticks = tick_span = 0;
        }
    }
    if (sending && (!playing || sync_mode != CLOCK_OUT)) {
        plat_midi_send(0xFC0Fu, TO_USB);
        sending = 0;
    }
    if (playing && sync_mode == CLOCK_OUT && !sending) {
        plat_midi_send(0xFA0Fu, TO_USB);
        sending = 1, clock_phase = 0;
    }

    if (!playing) {
        if (ran)
            hush_all();
        ran = 0, g_t = 0, g_step = 0, fill = 0;
        if (new_due)
            new_house();
        else if (load_due)
            load_slot();
        if (song_want != HOUSE)
            select_house(song_want);
        return;
    }
    ran = 1;
    if (sync_mode == CLOCK_IN && due_steps) g_t = 0;
    while (sync_mode == CLOCK_IN ? due_steps != 0 : g_t < (int32_t)n) {
        if (sync_mode == CLOCK_IN) due_steps--;
        int32_t in = g_t;
        if (g_step % 16u == 0u) {
            fill = 0;
            if (new_due)
                new_house();
            else if (load_due)
                load_slot();
            else if (song_want != HOUSE)
                select_house(song_want);
            else if (custom)
                g_step = 0;
            else if (g_step >= 64u * form_len(&SONGS[song]))
                move_in((song + 1u) % NSONG);
            else if (stay && g_step && g_step % 64u == 0u)
                g_step -= 64u;
        }
        step_len = 661500u / bpm;
        g_drift += ((float)(rnd(&g_rand) >> 8) * (1.2f / 16777216.0f) - 0.6f - g_drift) * 0.2f;
        if (g_step & 1u)
            in += (int32_t)(step_len * (uint32_t)glob[G_SWING] / 300u);
        for (f = 0; f < NF; f++)
            step_floor(f, in);
        g_step++;
        g_t += (int32_t)step_len;
    }
    if (sending) {
        uint32_t advance = n * bpm * 6u;
        if (clock_phase < advance) {
            plat_midi_send(0xF80Fu, TO_USB);
            clock_phase += 661500u;
        }
        clock_phase -= advance;
    }
    g_t = g_t > (int32_t)n ? g_t - (int32_t)n : 0;
}

static void melodic_block(void)
{
    uint8_t due[48];
    uint32_t count = 0, i, j, f;
    rendering_notes = 1;
    for (i = 0; i < 48u; ++i) {
        if (!pend[i].on) continue;
        if (pend[i].in >= (int32_t)APP_BLOCK) {
            pend[i].in -= APP_BLOCK;
            continue;
        }
        if (pend[i].f >= F_HAT) {
            int32_t offset = pend[i].in;
            fire(i);
            if (pend[i].on) pend[i].in += offset - (int32_t)APP_BLOCK;
            continue;
        }
        for (j = count++; j && pend[due[j-1]].in > pend[i].in; --j)
            due[j] = due[j-1];
        due[j] = (uint8_t)i;
    }
    for (f = 0; f < NMEL; ++f) {
        uint32_t pos = 0, next = 0;
        while (pos < HALF) {
            uint32_t end = HALF;
            while (next < count) {
                i = due[next];
                if (pend[i].f == f) {
                    uint32_t at = (uint32_t)pend[i].in / 2u;
                    if (at > pos) { end = at; break; }
                    fire(i);
                }
                next++;
            }
            for (j = 0; j < NV[f]; ++j) {
                voice_t *v = &vo[f][j];
                if (v->gate && v->left >= 0) {
                    uint32_t stop = pos + ((uint32_t)v->left + 1u) / 2u;
                    if (stop < end) end = stop;
                }
            }
            if (end > pos) {
                if (f == F_LEAD) lead_job(pos, end);
                else if (f == F_KEYS) keys_job(pos, end);
                else bass_job(pos, end);
            }
            for (j = 0; j < NV[f]; ++j) {
                voice_t *v = &vo[f][j];
                if (v->gate && v->left >= 0 && (v->left -= (int32_t)(2u * (end-pos))) <= 0)
                    v->left = 0, let_go(f, v);
            }
            pos = end;
        }
    }
    rendering_notes = 0;
}
