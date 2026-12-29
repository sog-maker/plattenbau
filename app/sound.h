/* SPDX-License-Identifier: MPL-2.0 */

static uint32_t noise = 0x2F6Eu;
static uint32_t rnd(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
static float white(void) { return (float)(int32_t)rnd(&noise) * (1.0f / 2147483648.0f); }
static float soft(float x) { x = fm_clampf(x, -3.0f, 3.0f); return x * (27.0f + x * x) / (27.0f + 9.0f * x * x); }
static float wrap1(float x) { return x - fm_floorf(x); }
static float note_inc(float note, float rate) { return 440.0f * fm_exp2f((note - 69.0f) / 12.0f) / rate; }
static float saw(float *p, float inc)
{
    float t = *p, s = 2.0f * t - 1.0f;
    if (t < inc) {
        float x = t / inc;
        s -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - inc) {
        float x = (t - 1.0f) / inc;
        s -= x * x + x + x + 1.0f;
    }
    t += inc;
    *p = t >= 1.0f ? t - 1.0f : t;
    return s;
}

#define HR 22050.0f
#define HALF (APP_BLOCK / 2u)
typedef struct {
    uint8_t on, gate, note, rise, out;
    int32_t left;
    uint32_t age;
    float ph[4], env, pitch, vel, t, z[4];
} voice_t;
#define NMEL 3u
#define VMAX 8u
static const uint8_t NV[NMEL] = {4, VMAX, 1};
static voice_t vo[NMEL][VMAX];
static volatile uint8_t kind[NF];
static volatile int8_t kn[NF][4];
static float mel[NMEL][2][HALF], lfo_a, lfo_b;

static float tone[NF], tone_target[NF];
static uint8_t tone_key[NF];
static void update_tone(uint32_t f)
{
    uint8_t key = (uint8_t)kn[f][0] + 1u;
    if (tone_key[f] != key) {
        float hz = (f < NMEL ? 130.0f : f == F_KICK ? 260.0f : f == F_SNARE ? 420.0f : 800.0f)
                 * fm_exp2f((float)(key-1u) * (f < NMEL ? 0.075f : f == F_HAT ? 0.042f : 0.05f));
        tone_target[f] = 1.0f - fm_expf(-6.2831853f * (f < NMEL ? fm_minf(hz,10500.0f)/HR : hz/SR));
        if (!tone_key[f]) tone[f] = tone_target[f];
        tone_key[f] = key;
    }
    tone[f] += 0.35f * (tone_target[f] - tone[f]);
}

static float len_mul(uint32_t f) { return fm_exp2f((float)(50 - kn[f][1]) * 0.05f); }

static void lead_job(uint32_t begin, uint32_t end)
{
    float dt = 1.0f / HR, k = len_mul(F_LEAD), vib = fm_sin_turns(lfo_b);
    uint32_t kd = kind[F_LEAD], i, j;
    for (j = 0; j < NV[F_LEAD]; j++) {
        voice_t *v = &vo[F_LEAD][j];
        float inc, d1, d2, d3, a1, a2, a3, pan = 1.0f + ((float)(v->note % 5u) - 2.0f) * 0.20f, amp;
        if (!v->on)
            continue;
        if (kd == L_WHISTLE) {
            float want = (float)v->note + 0.18f * vib * fm_clampf(v->t * 2.0f - 0.6f, 0.0f, 1.0f), lp = v->z[0], bp = v->z[1], q;
            v->pitch += (want - v->pitch) * 0.16f;
            inc = note_inc(v->pitch, HR), q = 2.0f * fm_sin_turns(fm_minf(inc * 0.5f, 0.16f));
            d1 = v->gate ? 0.0035f : 0.0012f * k;
            for (i = begin; i < end; i++) {
                float w = white(), x;
                v->env += ((v->gate ? 1.0f : 0.0f) - v->env) * d1;
                v->ph[0] = wrap1(v->ph[0] + inc);
                lp += q * bp, bp += q * (w - lp - 0.12f * bp);
                x = fm_sin_turns(v->ph[0]);
                x = (x + 0.06f * x * x * x + bp * 0.09f) * v->env * v->vel * 0.30f;
                mel[F_LEAD][0][i] += x, mel[F_LEAD][1][i] += x;
            }
            v->z[0] = lp, v->z[1] = bp;
            v->t += dt * (float)(end - begin);
            v->on = v->gate || v->env > 0.0008f;
            continue;
        }
        inc = note_inc((float)v->note + (kd == L_COW ? 0.0f : 0.03f * vib), HR);
        amp = v->vel * (kd == L_COW ? 0.30f : kd == L_VIBES ? 0.34f : 0.27f);
        if (!v->gate)
            k *= kd == L_VIBES ? 5.0f : 2.0f;
        a1 = v->z[0], a2 = v->z[1], a3 = v->z[2];
        if (v->t == 0.0f)
            a1 = a2 = a3 = 1.0f, v->ph[0] = v->ph[1] = v->ph[2] = v->ph[3] = 0.0f;
        d1 = 1.0f - k * (kd == L_COW ? 9.0f : 1.5f) * dt;
        d2 = 1.0f - k * (kd == L_COW ? 26.0f : kd == L_VIBES ? 9.0f : 3.2f) * dt;
        d3 = 1.0f - k * 22.0f * dt;
        for (i = begin; i < end; i++) {
            float x;
            if (kd == L_COW) {
                v->ph[0] = wrap1(v->ph[0] + inc), v->ph[1] = wrap1(v->ph[1] + inc * 1.4815f);
                x = (v->ph[0] < 0.5f ? 0.5f : -0.5f) + (v->ph[1] < 0.5f ? 0.5f : -0.5f);
                x *= 0.55f * a1 + 0.6f * a2;
                v->z[3] += 0.35f * (x - v->z[3]);
                x = v->z[3];
            } else if (kd == L_VIBES) {
                v->ph[0] = wrap1(v->ph[0] + inc), v->ph[1] = wrap1(v->ph[1] + inc * 3.984f);
                x = fm_sin_turns(v->ph[0]) * a1 + (0.28f * a2 + 0.25f * a3) * v->vel * fm_sin_turns(v->ph[1]);
            } else {
                v->ph[0] = wrap1(v->ph[0] + inc), v->ph[1] = wrap1(v->ph[1] + inc * 3.5f), v->ph[2] = wrap1(v->ph[2] + inc * 5.41f);
                x = fm_sin_turns(v->ph[0] + 0.30f * a2 * v->vel * fm_sin_turns(v->ph[1])) * a1 + 0.22f * a3 * fm_sin_turns(v->ph[2])
                    + 0.3f * a1 * fm_sin_turns(wrap1(v->ph[0] * 0.5f));
            }
            a1 *= d1, a2 *= d2, a3 *= d3;
            x *= amp;
            mel[F_LEAD][0][i] += x * (2.0f - pan), mel[F_LEAD][1][i] += x * pan;
        }
        v->z[0] = a1, v->z[1] = a2, v->z[2] = a3, v->env = a1 * v->vel;
        v->t += dt * (float)(end - begin);
        v->on = a1 > 0.0012f;
    }
    if (kd == L_VIBES) {
        float g = 1.0f + 0.22f * fm_sin_turns(lfo_a * 5.0f);
        for (i = begin; i < end; i++)
            mel[F_LEAD][0][i] *= g, mel[F_LEAD][1][i] *= 2.0f - g;
    }
}

static float form_z[2][3][2];
static void keys_job(uint32_t begin, uint32_t end)
{
    uint32_t kd = kind[F_KEYS], i, j, m;
    float k = len_mul(F_KEYS), dt = 1.0f / HR, slow = kd == K_STRINGS || kd == K_VOICES, trem = fm_sin_turns(lfo_a * 4.0f);
    float at = slow ? (kd == K_STRINGS ? 0.0006f : 0.0010f) : 0.02f, rel = (slow ? 0.00035f : kd == K_ORGAN ? 0.004f : 0.0012f) * k;
    for (j = 0; j < NV[F_KEYS]; j++) {
        voice_t *v = &vo[F_KEYS][j];
        float inc, idx, lo, dk, pan = j & 1u ? 0.72f : 1.28f, a = v->env, vel = 0.35f + 0.65f * v->vel;
        if (!v->on)
            continue;
        inc = note_inc((float)v->note + (slow ? 0.05f * fm_sin_turns(lfo_a * 1.7f + (float)j * 0.29f) : 0.0f), HR);
        v->t += dt * (float)(end - begin);
        idx = kd == K_PIANO ? v->vel * (0.10f + 0.34f * fm_expf(-v->t * 5.0f)) : v->vel * (0.07f + 0.20f * fm_expf(-v->t * 3.2f));
        lo = (kd == K_PIANO ? 0.10f : 0.075f) * v->vel * fm_expf(-v->t * 16.0f);
        dk = (kd == K_PIANO ? 1.9f * fm_exp2f(((float)v->note - 60.0f) * 0.04f) : slow || kd == K_ORGAN ? 0.0f : 0.75f) * k * dt;
        for (i = begin; i < end; i++) {
            float l, r;
            if (v->rise) {
                a += (1.05f - a) * at;
                if (a >= 1.0f)
                    a = 1.0f, v->rise = 0;
            } else {
                a -= a * (v->gate ? dk : rel);
            }
            if (!v->gate)
                v->rise = 0;
            if (slow) {
                float mid = saw(&v->ph[0], inc);
                l = mid + 0.8f * saw(&v->ph[1], inc * 1.0062f), r = mid + 0.8f * saw(&v->ph[2], inc * 0.9940f);
                l *= a * vel * 0.085f, r *= a * vel * 0.085f;
            } else if (kd == K_ORGAN) {
                float s, c, s2;
                v->ph[0] = wrap1(v->ph[0] + inc), v->ph[1] = wrap1(v->ph[1] + inc * 0.5f);
                s = fm_sin_turns(v->ph[0]), c = fm_sin_turns(v->ph[0] + 0.25f), s2 = 2.0f * s * c;
                l = s * (0.8f + 0.1f * trem) + 0.42f * s2 + 0.26f * (s2 * c + (1.0f - 2.0f * s * s) * s);
                r = l + 0.10f * trem * s2, l += 0.55f * fm_sin_turns(v->ph[1]), r += 0.55f * fm_sin_turns(v->ph[1]);
                l *= a * vel * 0.10f * pan, r *= a * vel * 0.10f * (2.0f - pan);
            } else {
                float x;
                v->ph[0] = wrap1(v->ph[0] + inc), v->ph[3] = wrap1(v->ph[3] + inc * (kd == K_PIANO ? 4.02f : 7.0f));
                x = fm_sin_turns(v->ph[0] + idx * fm_sin_turns(v->ph[0])) + lo * fm_sin_turns(v->ph[3]);
                if (kd == K_PIANO) {
                    v->ph[1] = wrap1(v->ph[1] + inc * 1.0024f);
                    x = 0.62f * x + 0.5f * fm_sin_turns(v->ph[1] + idx * 0.8f * fm_sin_turns(wrap1(v->ph[1] * 2.0f)));
                }
                x *= a * vel * 0.145f;
                l = x * (kd == K_RHODES ? 1.0f + 0.30f * trem : pan), r = x * (kd == K_RHODES ? 1.0f - 0.30f * trem : 2.0f - pan);
            }
            mel[F_KEYS][0][i] += l, mel[F_KEYS][1][i] += r;
        }
        v->env = a;
        v->on = v->gate || a > 0.0012f;
    }
    if (kd == K_VOICES) {
        float mo = 0.5f + 0.5f * fm_sin_turns(lfo_a * 0.7f);
        float ff[3], g[3] = {1.0f, 0.62f, 0.16f};
        ff[0] = 2.0f * fm_sin_turns(0.5f * (430.0f + 260.0f * mo) / HR);
        ff[1] = 2.0f * fm_sin_turns(0.5f * (860.0f + 330.0f * mo) / HR);
        ff[2] = 2.0f * fm_sin_turns(0.5f * 2650.0f / HR);
        for (m = 0; m < 2u; m++)
            for (i = begin; i < end; i++) {
                float x = mel[F_KEYS][m][i], y = x * 0.10f;
                for (j = 0; j < 3u; j++) {
                    float *z = form_z[m][j];
                    z[0] += ff[j] * z[1];
                    z[1] += ff[j] * (x - z[0] - 0.20f * z[1]);
                    y += z[1] * g[j] * 0.42f;
                }
                mel[F_KEYS][m][i] = y * 1.5f;
            }
    }
}

static float b_fall, b_lad[3];
static void bass_job(uint32_t begin, uint32_t end)
{
    voice_t *v = &vo[F_BASS][0];
    uint32_t kd = kind[F_BASS], i;
    float k = len_mul(F_BASS), inc, g, dk = (kd == B_808 ? 1.1f : kd == B_ROUND ? 1.3f : kd == B_PICK ? 2.2f : 0.25f) * k / HR, fall;
    if (!v->on)
        return;
    v->pitch += ((float)v->note - v->pitch) * (kd == B_808 ? 0.11f : 0.45f);
    inc = note_inc(v->pitch, HR);
    g = 1.0f - fm_expf(-6.2831853f * (kd == B_PICK ? 260.0f + 1500.0f * fm_expf(-v->t * 9.0f) : 520.0f + 500.0f * fm_expf(-v->t * 14.0f)) / HR);
    fall = kd == B_808 ? 0.9975f : 0.0f;
    for (i = begin; i < end; i++) {
        float x;
        if (v->rise) {
            v->env += (1.06f - v->env) * 0.022f;
            if (v->env >= 1.0f)
                v->env = 1.0f, v->rise = 0;
        } else {
            v->env -= v->env * (v->gate ? dk : 0.0028f * (kd == B_808 ? 0.35f : 1.0f));
        }
        b_fall *= fall;
        v->ph[0] = wrap1(v->ph[0] + inc * (1.0f + 1.6f * b_fall));
        x = fm_sin_turns(v->ph[0]);
        if (kd == B_808) {
            x = soft(x * 2.7f + 0.35f * x * x) * 0.80f;
        } else if (kd == B_SUB) {
            x += 0.18f * x * x * x;
        } else {
            x = x * 0.75f + 0.42f * saw(&v->ph[1], inc);
            b_lad[0] += g * (x - b_lad[0]), b_lad[1] += g * (b_lad[0] - b_lad[1]), b_lad[2] += g * (b_lad[1] - b_lad[2]);
            x = b_lad[2] * 1.25f;
        }
        x *= v->env * (0.45f + 0.55f * v->vel) * 0.42f;
        mel[F_BASS][0][i] = mel[F_BASS][1][i] = x;
    }
    v->t += (float)(end - begin) / HR;
    v->on = v->gate || v->env > 0.0015f;
}
static float tone_z[NMEL][2][2];
static void melodic_block(void);
static void job2(uint32_t arg)
{
    uint32_t f, c, i;
    (void)arg;
    __builtin_memset(mel, 0, sizeof mel);
    lfo_a = wrap1(lfo_a + 1.02f * (float)HALF / HR * 1.0f), lfo_b = wrap1(lfo_b + 5.1f * (float)HALF / HR);
    melodic_block();
    for (f = 0; f < NMEL; f++) {
        float g = tone[f];
        for (c = 0; c < 2u; c++) {
            float a = tone_z[f][c][0], b = tone_z[f][c][1];
            for (i = 0; i < HALF; i++) {
                a += g * (mel[f][c][i] - a), b += g * (a - b);
                mel[f][c][i] = b;
            }
            tone_z[f][c][0] = a, tone_z[f][c][1] = b;
        }
    }
}

typedef struct { int32_t in; float vel; uint8_t f, open; } hit_t;
#define NHIT 16u
static hit_t hits[NHIT];
static float k_env, k_ph, k_fall, k_click, s_env, s_ph, s_tail, s_vel, s_t, h_env, o_env, r_ph[4], dz[8], drum_out[3][APP_BLOCK];
static float sp_at, sp_held[3];
static void drum_hit(uint32_t f, float vel, int32_t in, uint32_t open)
{
    uint32_t i;
    for (i = 0; i < NHIT; i++)
        if (hits[i].vel == 0.0f) {
            hits[i].in = in < 0 ? 0 : in, hits[i].f = (uint8_t)f, hits[i].open = (uint8_t)open;
            hits[i].vel = vel;
            return;
        }
}
static void drums(uint32_t n)
{
    static const float KF[3] = {48.0f, 43.0f, 55.0f}, KS[3] = {150.0f, 105.0f, 70.0f}, KD[3] = {8.5f, 2.6f, 11.0f};
    static const float RF[4] = {3217.0f, 4129.0f, 5381.0f, 6917.0f};
    uint32_t ki = kind[F_KICK], sn = kind[F_SNARE], ha = kind[F_HAT], i, j;
    float kd = 1.0f - KD[ki] * len_mul(F_KICK) / SR, lm = len_mul(F_SNARE), sd = 1.0f - (sn == SN_RIM ? 45.0f : 17.0f) * lm / SR;
    float st = 1.0f - 9.0f * lm / SR, hd = 1.0f - (ha == H_RIDE ? 7.0f : ha == H_SHAKER ? 30.0f : 48.0f) * len_mul(F_HAT) / SR;
    float od = 1.0f - 9.0f * len_mul(F_HAT) / SR;
    float gk = tone[F_KICK], gs = tone[F_SNARE], gh = tone[F_HAT];

    uint8_t due[NHIT];
    uint32_t count = 0, next = 0;
    for (i = 0; i < NHIT; i++) {
        if (!hits[i].vel) continue;
        if (hits[i].in >= (int32_t)n) {
            hits[i].in -= (int32_t)n;
            continue;
        }
        for (j = count++; j && hits[due[j-1]].in > hits[i].in; --j)
            due[j] = due[j-1];
        due[j] = (uint8_t)i;
    }
    for (i = 0; i < n; i++) {
        float x = white(), k, s, h, e;
        while (next < count && hits[due[next]].in == (int32_t)i) {
            j = due[next++];
            float v = hits[j].vel;
            hits[j].vel = 0.0f;
            if (hits[j].f == F_KICK)
                k_env = v, k_fall = 1.0f, k_ph = 0.0f, k_click = v;
            else if (hits[j].f == F_SNARE)
                s_env = s_tail = s_vel = v, s_ph = 0.0f, s_t = 0.0f;
            else if (hits[j].open)
                o_env = v, h_env = v * 0.5f;
            else
                h_env = v, o_env *= 0.1f;
        }

        k_ph = wrap1(k_ph + (KF[ki] + KS[ki] * k_fall * k_fall) / SR);
        k_fall *= 0.9987f, k_env *= kd, k_click *= 0.978f;
        k = soft(fm_sin_turns(k_ph) * k_env * (ki == KI_FELT ? 1.3f : 2.1f)) * 0.62f;
        dz[0] += 0.25f * (x - dz[0]);
        k += dz[0] * k_click * (ki == KI_FELT ? 0.35f : 0.95f);
        dz[1] += gk * (k - dz[1]);

        s_env *= sd, s_tail *= st, s_t += 1.0f / SR;
        dz[2] += 0.42f * (x - dz[2]), dz[3] += 0.075f * (dz[2] - dz[3]);
        if (sn == SN_CLAP) {
            float w = s_t < 0.030f ? 1.0f - wrap1(s_t * 100.0f) * 0.85f : 0.0f;
            s = (dz[2] - dz[3]) * (0.95f * w * s_vel * (s_t < 0.030f ? 1.0f : 0.0f) + (s_t >= 0.030f ? 1.1f * s_env : 0.0f) + 0.25f * s_tail);
        } else {
            float f0 = sn == SN_RIM ? 430.0f : 178.0f;
            s_ph = wrap1(s_ph + (f0 + 60.0f * s_env * s_env) / SR);
            s = sn == SN_RIM ? (fm_sin_turns(s_ph) * 0.6f + fm_sin_turns(wrap1(s_ph * 2.71f)) * 0.35f + dz[2] * 0.25f) * s_env
                             : fm_sin_turns(s_ph) * 0.52f * s_env + (dz[2] - dz[3]) * (0.75f * s_env + 0.42f * s_tail);
        }
        dz[4] += gs * (s - dz[4]);

        h_env *= hd, o_env *= od;
        e = h_env + o_env * 0.8f;
        h = x * (ha == H_SHAKER ? 1.0f : 0.55f);
        if (ha != H_SHAKER)
            for (j = 0; j < 4u; j++) {
                r_ph[j] = wrap1(r_ph[j] + RF[j] / SR);
                h += r_ph[j] < 0.5f ? 0.16f : -0.16f;
            }
        dz[5] += (ha == H_RIDE ? 0.62f : 0.50f) * (h - dz[5]);
        h = (h - dz[5]) * e * (ha == H_RIDE ? 1.9f : 2.4f);
        dz[6] += gh * (h - dz[6]);
        sp_at += 26040.0f / SR;
        if (sp_at >= 1.0f) {
            sp_at -= 1.0f;
            sp_held[0] = fm_floorf(dz[6] * 2048.0f + 0.5f) * (1.0f / 2048.0f);
            sp_held[1] = fm_floorf(dz[4] * 2048.0f + 0.5f) * (1.0f / 2048.0f);
            sp_held[2] = fm_floorf(dz[1] * 2048.0f + 0.5f) * (1.0f / 2048.0f);
        }
        drum_out[0][i] = sp_held[0], drum_out[1][i] = sp_held[1], drum_out[2][i] = sp_held[2];
    }
}

typedef struct { float drv, up, step, rate, held, at; } dirt_t;
static dirt_t dirt[NF][2];
static void dirt_set(dirt_t *d, int32_t v)
{
    float c = fm_maxf((float)v * 0.02f - 1.0f, 0.0f);
    d->drv = (float)v * 0.01f;
    d->up = 1.0f / (1.0f + 2.6f * d->drv);
    d->step = fm_exp2f(12.0f - 8.0f * c), d->rate = c > 0.0f ? 1.0f - 0.8f * c : 1.0f;
}
static float dirty(dirt_t *d, float x)
{
    if (d->drv > 0.0f)
        x += d->drv * (soft(x * (1.0f + 9.0f * d->drv)) * d->up - x);
    if (d->rate < 1.0f) {
        d->at += d->rate;
        if (d->at >= 1.0f)
            d->at -= 1.0f, d->held = fm_floorf(x * d->step + 0.5f) / d->step;
        x = d->held;
    }
    return x;
}

#define DLY 14000u
static int16_t dly[2][DLY] PLAT_POOL;
#define NHALL 8u
static const uint16_t HL[NHALL] = {1009, 1153, 1327, 1499, 1693, 1901, 2089, 2311};
static float hall[NHALL][2312] PLAT_POOL, hin[2][400] PLAT_POOL, hlp[NHALL], hgain[NHALL], echo_lp, echo_hp, hall_hp, hall_ph;
static uint32_t dw, hw[NHALL], hiw[2], step_len = 7692u;
static float hall_secs;
static void hall_set(float secs)
{
    uint32_t k;
    if (secs == hall_secs)
        return;
    hall_secs = secs;
    for (k = 0; k < NHALL; k++)
        hgain[k] = fm_expf(-6.9078f * (float)HL[k] / (HR * secs));
}
static float smear(uint32_t k, uint32_t len, float x)
{
    float d = hin[k][hiw[k]], y = d - 0.6f * x;
    hin[k][hiw[k]] = x + 0.6f * y;
    if (++hiw[k] >= len)
        hiw[k] = 0;
    return y;
}
static void sends(float xd, float xr, float fb, float *l, float *r)
{
    float dl = (float)dly[0][dw] * (1.0f / 16384.0f), dr = (float)dly[1][dw] * (1.0f / 16384.0f), y[NHALL], sum = 0.0f, a = 0.0f, b = 0.0f;
    uint32_t k = 3u * step_len / 2u;
    echo_lp += 0.32f * (dr - echo_lp), echo_hp += 0.03f * (echo_lp - echo_hp);
    dly[0][dw] = (int16_t)(soft(xd + (echo_lp - echo_hp) * fb) * 16384.0f);
    dly[1][dw] = (int16_t)(fm_clampf(dl * 0.9f, -1.9f, 1.9f) * 16384.0f);
    if (++dw >= (k > DLY ? (k * 2u / 3u > DLY ? DLY : k * 2u / 3u) : k))
        dw = 0;
    hall_hp += 0.025f * (xr - hall_hp);
    xr = smear(1, 379u, smear(0, 241u, xr - hall_hp));
    hall_ph = wrap1(hall_ph + 0.37f / HR);
    for (k = 0; k < NHALL; k++) {
        uint32_t at = hw[k];
        if (k < 2u) {
            float o = 8.0f + 7.0f * fm_sin_turns(hall_ph + (float)k * 0.5f);
            uint32_t oi = (uint32_t)o, i0 = (at + oi) % HL[k], i1 = (i0 + 1u) % HL[k];
            y[k] = hall[k][i0] + (hall[k][i1] - hall[k][i0]) * (o - (float)oi);
        } else {
            y[k] = hall[k][at];
        }
        hlp[k] += 0.45f * (y[k] - hlp[k]);
        y[k] = hlp[k] * hgain[k];
        sum += y[k];
    }
    sum *= 2.0f / (float)NHALL;
    for (k = 0; k < NHALL; k++) {
        hall[k][hw[k]] = (k & 2u ? -xr : xr) * 0.35f + y[k] - sum;
        if (++hw[k] >= HL[k])
            hw[k] = 0;
        *(k & 1u ? &a : &b) += k & 4u ? -y[k] : y[k];
    }
    *l = dl + a * 0.8f;
    *r = dr + b * 0.8f;
}

#define TLEN 512u
static float tape[2][TLEN], tape_ph, flut_ph, tape_d = 100.0f, pop_env, pop_lp, pop_hp, hiss_lp, air_lp;
static uint32_t tw;
static float dust_noise(float amount, float rain)
{
    float x = white(), drop;
    pop_env *= 0.93f;
    if (rnd(&noise) % 65536u < 6u)
        pop_env = 0.12f + 0.88f * x * x * x * x;
    pop_lp += 0.4f * (x * pop_env - pop_lp), pop_hp += 0.05f * (pop_lp - pop_hp);
    hiss_lp += 0.45f * (x - hiss_lp), air_lp += 0.16f * (hiss_lp - air_lp);
    drop = (noise & 1023u) < 3u ? x : 0.0f;
    return ((pop_lp - pop_hp) * 0.24f + hiss_lp * 0.007f) * amount + (air_lp * 0.7f + hiss_lp * 0.2f + drop * 0.6f) * rain;
}

enum { X_FILTER, X_STUTTER, X_STOP, X_ECHO, X_POWER, NX };
static volatile uint32_t fx_on;
#define LOOPBUF 24000u
static int16_t loopbuf[LOOPBUF][2] PLAT_POOL;
static uint32_t rw, st_len, st_at, st_from, st_n;
static float fl_amt, fl_z[2][2], stop_v = 1.0f, stop_lag, stop_mix, st_mix, power = 1.0f;
static float ring_at(float back, uint32_t c)
{
    uint32_t b = (uint32_t)back, i0 = (rw + 2u * LOOPBUF - 1u - b) % LOOPBUF, i1 = (i0 + LOOPBUF - 1u) % LOOPBUF;
    float t = back - (float)b;
    return ((float)loopbuf[i0][c] * (1.0f - t) + (float)loopbuf[i1][c] * t) * (1.0f / 16384.0f);
}
static void tricks_block(uint32_t n)
{
    float dt = (float)n / SR, want = fx_on >> X_FILTER & 1u ? 1.0f : 0.0f;
    fl_amt += (want - fl_amt) * (want > fl_amt ? 1.7f : 6.0f) * dt;
    if (fl_amt < 0.002f && want == 0.0f)
        fl_amt = 0.0f;
    if ((fx_on >> X_STUTTER & 1u) && !st_len)
        st_len = clamp((int32_t)(2u * step_len), 2000, (int32_t)LOOPBUF - 400), st_from = rw, st_at = st_n = 0;
}
static void tricks(float *l, float *r, float g, float q)
{
    float x[2] = {*l, *r}, s_on = st_len && (fx_on >> X_STUTTER & 1u) ? 1.0f : 0.0f;
    uint32_t c, frozen = st_len != 0u;
    if (!frozen) {
        loopbuf[rw][0] = (int16_t)(fm_clampf(x[0], -1.9f, 1.9f) * 16384.0f), loopbuf[rw][1] = (int16_t)(fm_clampf(x[1], -1.9f, 1.9f) * 16384.0f);
        rw = rw + 1u == LOOPBUF ? 0 : rw + 1u;
    } else {
        float w = fm_minf(fm_minf((float)st_at, (float)(st_len - st_at)) * (1.0f / 90.0f), 1.0f);
        uint32_t i = (st_from + LOOPBUF - st_len + st_at) % LOOPBUF;
        st_mix += (s_on - st_mix) * 0.01f;
        for (c = 0; c < 2u; c++)
            x[c] += (w * (float)loopbuf[i][c] * (1.0f / 16384.0f) - x[c]) * st_mix;
        if (++st_at >= st_len) {
            st_at = 0, st_n++;
            if (st_n == 2u || st_n == 6u)
                st_len /= 2u, st_from = (st_from + LOOPBUF - st_len) % LOOPBUF;
        }
        if (s_on == 0.0f && st_mix < 0.004f)
            st_len = 0, st_mix = 0.0f;
    }
    if (fx_on >> X_STOP & 1u) {
        if (stop_mix == 0.0f)
            stop_v = 1.0f, stop_lag = 1.0f;
        stop_mix = fm_minf(stop_mix + 0.004f, 1.0f);
        stop_v = fm_maxf(stop_v - 1.0f / (0.5f * SR), 0.0f);
        stop_lag = fm_minf(stop_lag + 1.0f - stop_v, (float)LOOPBUF - 4.0f);
    } else if (stop_mix > 0.0f) {
        stop_mix = fm_maxf(stop_mix - 0.002f, 0.0f), stop_lag = fm_minf(stop_lag + 1.0f - stop_v, (float)LOOPBUF - 4.0f);
    }
    if (stop_mix > 0.0f && !frozen) {
        float a = fm_minf(stop_v * 6.0f, 1.0f);
        for (c = 0; c < 2u; c++)
            x[c] += (ring_at(stop_lag, c) * a - x[c]) * stop_mix;
    }
    if (g < 0.999f)
        for (c = 0; c < 2u; c++) {
            fl_z[c][0] += g * fl_z[c][1];
            fl_z[c][1] += g * (x[c] - fl_z[c][0] - q * fl_z[c][1]);
            x[c] += (fl_z[c][0] - x[c]) * fm_minf(fl_amt * 8.0f, 1.0f);
        }
    *l = x[0], *r = x[1];
}
