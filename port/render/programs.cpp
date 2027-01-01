#include "programs.h"
#include "neon.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

namespace render {
bool check = false;
float reach = 1000;
long done = 0, left = 0, wrong = 0;

namespace {
typedef float32x4_t V;

// Calculations run with the settings of Numbers (neon.h): every result is cut off, as in the VU; only division and square root round to the nearest number.
inline float nearest(double v)              // while the machine cuts off: half of the last place more (to an even number when it is exactly half), then cut off
{
    uint64_t b;
    memcpy(&b, &v, 8);
    b += 0x0FFFFFFF + (b >> 29 & 1);
    memcpy(&v, &b, 8);
    return float(v);
}
const float LARGEST = 3.4028234663852886e38f;
inline float inverse(float w) { return w == 0 ? std::signbit(w) ? -LARGEST : LARGEST : nearest(1.0 / double(w)); }
inline float inverseRoot(float x, float y) { return y == 0 ? LARGEST : nearest(double(x) / double(nearest(sqrt(fabs(double(y)))))); }

// The product is cut off before the sum, so these are two operations each.
inline V mul(V a, V b) { return vmulq_f32(a, b); }
template <int i> inline V mulBy(V a, V b) { return vmulq_laneq_f32(a, b, i); }
template <int i> inline V plus(V sum, V a, V b) { return vaddq_f32(sum, vmulq_laneq_f32(a, b, i)); }

struct Memory {
    uint8_t *d;
    uint8_t *at(uint32_t q) const { return d + (q & 1023) * 16; }
    V v(uint32_t q) const { return vld1q_f32((const float *)at(q)); }
    void put(uint32_t q, V x) const { vst1q_f32((float *)at(q), x); }
    uint16_t i(uint32_t q, int field) const { uint16_t n; memcpy(&n, at(q) + 4 * field, 2); return n; }
    int32_t w(uint32_t q, int field) const { int32_t n; memcpy(&n, at(q) + 4 * field, 4); return n; }
};
inline V withInt(V v, uint16_t n) { return vreinterpretq_f32_s32(vsetq_lane_s32(int16_t(n), vreinterpretq_s32_f32(v), 3)); }
inline V ints(const Memory &m, uint32_t q) { return vcvtq_f32_s32(vld1q_s32((const int32_t *)m.at(q))); }

const V OFFSET = {526336.0f, 526336.0f, 0x1p65f, 0.0f};

// The k rows behind the places: two more copies each. With a reflection its texture coordinates stand in front of the colour.
template <bool reflects> uint32_t trailing(const Memory &m, uint32_t row, uint16_t P)
{
    for (uint32_t k = m.i(row, 0), r = row + 1; k; k--, r++) {
        const uint16_t from2 = uint16_t(m.i(r, 2) + P), to1 = uint16_t(m.i(r, 1) + P), from1 = uint16_t(m.i(r, 0) + P), to2 = uint16_t(m.i(r, 3) + P);
        const V p2 = m.v(from2 + 2u), c2 = m.v(from2 + 1u), p1 = m.v(from1 + 2u), c1 = m.v(from1 + 1u);
        if (reflects) {
            const V u2 = m.v(from2), u1 = m.v(from1);
            m.put(to2, u2), m.put(to1, u1);
        }
        m.put(to2 + 1u, c2), m.put(to1 + 2u, withInt(p1, to1)), m.put(to1 + 1u, c1), m.put(to2 + 2u, withInt(p2, to2));
    }
    return row + 1 + m.i(row, 0);
}

// No triangle is cut: one with a corner outside is not drawn
void clip(const Memory &m, uint32_t at, uint32_t n, uint32_t apart)
{
    const V limit = {reach, reach, 1000, 0};
    uint32_t seen = 0;
    for (; n; n--, at += apart) {
        const V p = vsubq_f32(m.v(at), OFFSET);
        const uint32x4_t over = vcgtq_f32(p, limit), under = vcltq_f32(p, vnegq_f32(limit));
        const bool out = vgetq_lane_u32(over, 0) | vgetq_lane_u32(over, 1) | vgetq_lane_u32(under, 0) | vgetq_lane_u32(under, 1) | vgetq_lane_u32(under, 2);
        seen = (seen << 1 | out) & 7;
        const uint32_t w = m.i(at, 3) | (seen ? 0x8000u : 0x7FFFu);
        memcpy(m.at(at) + 12, &w, 4);
    }
}

template <bool reflects> void kick(ps2::Vu1 &vu, const Memory &m, uint32_t tag, uint16_t P)
{
    if (reflects) {                                 // the reflection first, then the texture over it
        m.put(P - 1u, m.v(tag + 1));
        if (vu.kick)
            vu.kick((P - 1u) & 1023);
    }
    m.put(P - 1u, m.v(tag));
    if (vu.kick)
        vu.kick((P - 1u) & 1023);
}

// What the reflection's texture coordinates replace: x and y, the rest stays
inline void putXY(const Memory &m, uint32_t q, V v) { vst1_f32((float *)m.at(q), vget_low_f32(v)); }

template <bool reflects> APART bool meshSkin(ps2::Vu1 &vu)
{
    const Memory m{vu.data};
    if (m.i(1019, 3))
        return false;                               // as a halo
    const uint32_t T = vu.top & 1023, N = vu.itop & 1023;
    const uint16_t P = T == 0x27B ? 0x181 : 0x2FC;
    const V *f = (const V *)vu.vf;
    const V d0 = vld1q_f32((const float *)&f[6]), d1 = vld1q_f32((const float *)&f[7]), d2 = vld1q_f32((const float *)&f[8]), c0 = vld1q_f32((const float *)&f[9]),
            c1 = vld1q_f32((const float *)&f[10]), c2 = vld1q_f32((const float *)&f[11]), c3 = vld1q_f32((const float *)&f[12]), ambient = vld1q_f32((const float *)&f[5]);
    float k[4];
    memcpy(k, m.at(1023), 16);                      // {0, 1/255, -, 8388863}
    const V most = vdupq_n_f32(k[3]);
    V M0 = vdupq_n_f32(0), M1 = M0, M2 = M0, M3 = M0;
    // three vertices are under way: the first pass turns them, the second divides and looks at the lights, the third gives them their colour and puts them down
    V place = M0, shown = M0, normal = M0, light = M0, mirror = M0;
    const V scale = vmulq_n_f32(m.v(1022), 64.0f), middle = vdupq_n_f32(524480.0f);
    uint32_t bones = T + 3 * N + 2, next = T + 1;
    float wy, ww;
    uint16_t a, b;
    auto fetch = [&] { wy = float(m.w(bones, 1)), ww = float(m.w(bones, 3)), a = m.i(bones, 0), b = m.i(bones, 2), bones++; };
    fetch();
    for (uint32_t r = 0; r < N + 2; r++) {
        V color = mulBy<0>(c0, light);
        color = plus<1>(color, c1, light), color = plus<2>(color, c2, light), color = plus<3>(color, c3, light);
        V l = mulBy<0>(d0, normal);
        l = plus<1>(l, d1, normal), l = plus<2>(l, d2, normal);
        const V out = vaddq_f32(shown, OFFSET);
        light = vmaxq_f32(l, vdupq_n_f32(0));
        shown = vmulq_n_f32(place, inverse(vgetq_lane_f32(place, 3)));
        const uint32_t row = T + 2 * N + r;
        const uint16_t to = uint16_t(m.i(row, 0) + P), from = uint16_t(m.i(row, 1) + P), copy = uint16_t(m.i(row, 2) + P);
        const V oldColor = m.v(from + 1u), oldPlace = m.v(from + 2u), oldMirror = m.v(from);
        const V seen = vaddq_f32(mirror, middle);
        mirror = mul(normal, scale);
        const uint32_t vertex = T + r + 1;
        if (vertex == next) {
            if (b == 255) {
                M0 = m.v(a), M1 = m.v(a + 1u), M2 = m.v(a + 2u), M3 = m.v(a + 3u);
                next = uint16_t(m.i(bones - 1, 3) + vertex);
                fetch();
            } else {
                const bool whole = ww + wy == 255.0f;
                float y = times(wy, k[1]), w = times(ww, k[1]);
                M3 = vaddq_f32(vmulq_n_f32(m.v(b + 3u), w), vmulq_n_f32(m.v(a + 3u), y));
                M1 = vaddq_f32(vmulq_n_f32(m.v(b + 1u), w), vmulq_n_f32(m.v(a + 1u), y));
                M0 = vaddq_f32(vmulq_n_f32(m.v(b), w), vmulq_n_f32(m.v(a), y));
                M2 = vaddq_f32(vmulq_n_f32(m.v(b + 2u), w), vmulq_n_f32(m.v(a + 2u), y));
                fetch();
                next = vertex + 1;
                if (!whole) {
                    const uint16_t c = a, d = b;
                    y = times(wy, k[1]), w = times(ww, k[1]);
                    fetch();
                    M2 = vaddq_f32(vmulq_n_f32(m.v(c + 2u), y), M2), M1 = vaddq_f32(vmulq_n_f32(m.v(c + 1u), y), M1);
                    M0 = vaddq_f32(vmulq_n_f32(m.v(c), y), M0), M3 = vaddq_f32(vmulq_n_f32(m.v(c + 3u), y), M3);
                    if (d != 255) {
                        M2 = vaddq_f32(vmulq_n_f32(m.v(d + 2u), w), M2), M1 = vaddq_f32(vmulq_n_f32(m.v(d + 1u), w), M1);
                        M0 = vaddq_f32(vmulq_n_f32(m.v(d), w), M0), M3 = vaddq_f32(vmulq_n_f32(m.v(d + 3u), w), M3);
                    }
                }
            }
        }
        const V p = vmulq_n_f32(ints(m, T + r), 1.0f / 16), n = vmulq_n_f32(ints(m, T + N + r), 1.0f / 32768);
        place = mulBy<0>(M0, p), place = plus<1>(place, M1, p), place = plus<2>(place, M2, p), place = vaddq_f32(place, M3);
        normal = mulBy<0>(M0, n), normal = plus<1>(normal, M1, n), normal = plus<2>(normal, M2, n);
        const V mine = vminq_f32(vaddq_f32(ambient, color), most);
        if (reflects) {
            m.put(to + 2u, withInt(out, to)), m.put(copy + 2u, withInt(oldPlace, copy)), m.put(copy, oldMirror);
            m.put(to + 1u, mine), m.put(copy + 1u, oldColor), putXY(m, to, seen);
        } else {
            m.put(copy + 1u, oldColor), m.put(copy + 2u, withInt(oldPlace, copy));
            m.put(to + 2u, withInt(out, to)), m.put(to + 1u, mine);
        }
    }
    const uint32_t tag = trailing<reflects>(m, bones - 1, P);
    if (m.i(1022, 3))
        clip(m, P + (reflects ? 3u : 2u), m.i(tag, 0) & 0x1FF, reflects ? 4 : 3);
    kick<reflects>(vu, m, tag, P);
    return true;
}

template <bool reflects> APART bool worldMesh(ps2::Vu1 &vu)
{
    const Memory m{vu.data};
    const uint32_t T = vu.top & 1023, N = vu.itop & 1023;
    const uint16_t P = T == 0x27B ? 0x181 : 0x2FC;
    auto f = [&](int i) { return vld1q_f32(vu.vf[i]); };
    const V v0 = f(1), v1 = f(2), v2 = f(3), v3 = f(4), R2 = f(5), lx = f(6), ly = f(7), lz = f(8), c0 = f(9), c1 = f(10), c2 = f(11), c3 = f(12), K = f(15), W = reflects ? m.v(1015) : f(18), ambient = m.v(1020), E = f(14), F = f(17);
    const V zero = vdupq_n_f32(0), one = vdupq_n_f32(1), most = vdupq_n_f32(8388863.0f), least = vdupq_n_f32(8388608.0f);
    const uint32_t rows = T + 2 * N;
    V shown = zero;
    // where the surface at a vertex sees the reflected picture: by its normal, and a little by its place on the screen
    const V E2 = vextq_f32(E, E, 2), F2 = vextq_f32(F, F, 2);
    auto seen = [&](uint32_t vertex) {
        const V n = vmulq_n_f32(ints(m, vertex), 1.0f / 16);
        V s = plus<2>(plus<0>(vaddq_f32(zero, F2), E, n), F, n);
        s = plus<1>(s, E2, n);
        return vreinterpretq_f32_s32(vcvtq_s32_f32(vmulq_n_f32(vaddq_f32(s, vmulq_n_f32(shown, 0.0700000003f)), 16.0f)));
    };
    if (vmaxvq_f32(vabsq_f32(vaddq_f32(R2, R2))) == 0) {            // no light
        V place = zero;
        for (uint32_t r = 0; r < N + 2; r++) {
            const V out = vaddq_f32(shown, OFFSET), mirror = reflects ? seen(T + N - 2 + r) : zero;
            shown = vmulq_n_f32(place, inverse(vgetq_lane_f32(place, 3)));
            const V p = vmulq_n_f32(ints(m, T + r), 1.0f / 16);
            place = mulBy<0>(v0, p), place = plus<1>(place, v1, p), place = plus<2>(place, v2, p), place = vaddq_f32(place, v3);
            const uint16_t to = uint16_t(m.i(rows + r, 0) + P), from = uint16_t(m.i(rows + r, 1) + P), copy = uint16_t(m.i(rows + r, 2) + P);
            const V old = m.v(from + 2u), oldMirror = m.v(from);
            if (reflects)
                m.put(copy, oldMirror);
            m.put(copy + 1u, ambient);
            if (reflects)
                m.put(to + 2u, withInt(out, to)), m.put(copy + 2u, withInt(old, copy)), m.put(to + 1u, ambient), putXY(m, to, mirror);
            else
                m.put(to + 1u, ambient), m.put(to + 2u, withInt(out, to)), m.put(copy + 2u, withInt(old, copy));
        }
    } else {
        const float sum = vgetq_lane_f32(c0, 3) + vgetq_lane_f32(c1, 3) + vgetq_lane_f32(c2, 3) + vgetq_lane_f32(c3, 3) + vgetq_lane_f32(ambient, 3) - 8388608.0f;
        const uint32_t usual = !reflects && sum < 0 ? 4 : 0, first = vu.vi[13];
        V place = zero, dx = zero, dy = zero, dz = zero, far = zero, strength = zero, normal = zero;
        for (uint32_t r = 0; r < N + 2; r++) {
            V color = mulBy<0>(c0, strength);
            color = plus<1>(color, c1, strength), color = plus<2>(color, c2, strength), color = plus<3>(color, c3, strength);
            V t = vsubq_f32(far, R2);
            const uint32x4_t negative = vshrq_n_u32(vreinterpretq_u32_f32(t), 31);
            const uint32_t inside = (vgetq_lane_u32(negative, 0) << 7 | vgetq_lane_u32(negative, 1) << 6 | vgetq_lane_u32(negative, 2) << 5 | vgetq_lane_u32(negative, 3) << 4) & first;
            t = vmaxq_f32(mul(t, K), zero);
            const V out = vaddq_f32(shown, OFFSET), mirror = reflects ? seen(T + N - 2 + r) : zero;
            const uint16_t to = uint16_t(m.i(rows + r, 0) + P), from = uint16_t(m.i(rows + r, 1) + P), copy = uint16_t(m.i(rows + r, 2) + P);
            if (inside != usual) {                                  // the angle counts, too
                float q[4] = {inverseRoot(255.0f, vgetq_lane_f32(far, 0)), 1, 1, 1};
                if (inside != 0x80) {
                    q[1] = inverseRoot(255.0f, vgetq_lane_f32(far, 1));
                    if (inside & 0x30)
                        q[2] = inverseRoot(255.0f, vgetq_lane_f32(far, 2));
                    if (inside & 0x10)
                        q[3] = inverseRoot(255.0f, vgetq_lane_f32(far, 3));
                }
                const V by = vld1q_f32(q);
                dx = mul(dx, by), dy = mul(dy, by), dz = mul(dz, by);
                if (!reflects)
                    color = vsubq_f32(vmaxq_f32(vaddq_f32(color, ambient), least), ambient);
                V cosine = mulBy<0>(dx, normal);
                cosine = plus<1>(cosine, dy, normal), cosine = plus<2>(cosine, dz, normal);
                t = mul(t, vminq_f32(vmaxq_f32(cosine, W), one));
            }
            strength = vminq_f32(t, one);
            shown = vmulq_n_f32(place, inverse(vgetq_lane_f32(place, 3)));
            const V p = vmulq_n_f32(ints(m, T + r), 1.0f / 16);
            dx = vsubq_f32(lx, vdupq_laneq_f32(p, 0)), dy = vsubq_f32(ly, vdupq_laneq_f32(p, 1)), dz = vsubq_f32(lz, vdupq_laneq_f32(p, 2));
            far = vaddq_f32(vaddq_f32(mul(dx, dx), mul(dy, dy)), mul(dz, dz));
            normal = vmulq_n_f32(ints(m, T + N + r), 1.0f / 32768);
            place = mulBy<0>(v0, p), place = plus<1>(place, v1, p), place = plus<2>(place, v2, p), place = vaddq_f32(place, v3);
            const V oldColor = m.v(from + 1u), oldPlace = m.v(from + 2u), oldMirror = m.v(from), mine = vminq_f32(vaddq_f32(color, ambient), most);
            if (reflects) {
                m.put(copy + 1u, oldColor), m.put(copy, oldMirror), m.put(to + 2u, withInt(out, to));
                m.put(to + 1u, mine), m.put(copy + 2u, withInt(oldPlace, copy)), putXY(m, to, mirror);
            } else {
                m.put(copy + 1u, oldColor), m.put(copy + 2u, withInt(oldPlace, copy));
                m.put(to + 2u, withInt(out, to)), m.put(to + 1u, mine);
            }
        }
    }
    const uint32_t tag = trailing<reflects>(m, rows + N + 2, P);
    if (vu.vi[11])
        clip(m, P + (reflects ? 3u : 2u), m.i(tag, 0) & 0x1FF, reflects ? 4 : 3);
    kick<reflects>(vu, m, tag, P);
    return true;
}

// A row of the water: what it needs of the rows before stays in the registers, as in the original.
APART bool drawWater(ps2::Vu1 &vu)
{
    const Memory m{vu.data};
    auto f = [&](int i) { return vld1q_f32(vu.vf[i]); };
    const uint32_t top = vu.itop & 1023;
    const V m0 = f(1), m1 = f(2), m2 = f(3), m3 = f(4), tag = f(14);
    const float cell = vu.vf[14][3];
    uint32_t heights = top, to = top + 0x80, before = vu.vi[4], old = before + 0x80;
    vu.vi[4] = uint16_t(top);
    V f21 = f(21), f22 = f(22), f23 = f(23), f24 = f(24), f25 = f(25), f26 = f(26), f27 = f(27), f28 = f(28), f29 = f(29), f31 = f(31);
    auto height = [&](uint32_t q) { return float(m.w(q, 0)) * (1.0f / 16); };
    f31 = vsetq_lane_f32(height(heights++), f31, 0);
    before++;
    float y = 0.0f - cell;
    for (int i = 0; i < 33; i++) {
        const V out = vsetq_lane_f32(vgetq_lane_f32(f24, 3), vaddq_f32(f24, OFFSET), 3);
        const float next = height(heights++);
        f26 = vsetq_lane_f32(vgetq_lane_f32(f22, 0) - vgetq_lane_f32(f31, 0), f26, 0);
        const float q = inverse(vgetq_lane_f32(f28, 3));
        y = add(y, cell);
        f31 = vsetq_lane_f32(y, f31, 1);
        f22 = m.v(before++);
        f26 = vsetq_lane_f32(0.0f + vgetq_lane_f32(f27, 0), f26, 1);
        f23 = f31;
        f31 = vsetq_lane_f32(next, f31, 0);
        f21 = m.v(old++);
        f29 = vreinterpretq_f32_s32(vcvtq_n_s32_f32(f29, 4));
        f25 = vsetq_lane_f32(vgetq_lane_f32(f25, 3), m.v(old), 3);
        old += 3;
        f22 = vsetq_lane_f32(float(vgetq_lane_s32(vreinterpretq_s32_f32(f22), 0)) * (1.0f / 16), f22, 0);
        f26 = vmulq_n_f32(f26, 0.0499200001f);
        V place = mulBy<0>(m0, f31);
        place = plus<1>(place, m1, f31), place = plus<2>(place, m2, f31);
        m.put(to++, f29), m.put(to++, out);
        f24 = vsetq_lane_f32(vgetq_lane_f32(out, 3), vmulq_n_f32(f28, q), 3);
        f28 = vaddq_f32(place, m3);
        m.put(to++, f21);
        f27 = vsetq_lane_f32(vgetq_lane_f32(f23, 0) - vgetq_lane_f32(f31, 0), f27, 0);
        f29 = vaddq_f32(f26, vdupq_n_f32(32));
        m.put(to++, f25);
    }
    const uint16_t start = uint16_t(top + 0x87);
    if (int16_t(vu.vi[9]) <= 0) {                   // the first two rows only fill the registers
        m.put(start, tag);
        if (vu.vi[13])
            clip(m, start + 2u, 62, 2);
        if (vu.kick)
            vu.kick(start & 1023);
    }
    vu.vi[9]--;
    f31 = vsetq_lane_f32(add(vgetq_lane_f32(f31, 2), cell), f31, 2);
    auto keep = [&](int i, V v) { vst1q_f32(vu.vf[i], v); };
    keep(21, f21), keep(22, f22), keep(23, f23), keep(24, f24), keep(25, f25), keep(26, f26), keep(27, f27), keep(28, f28), keep(29, f29), keep(31, f31);
    return true;
}

// Thirty particles. What the loops of the original calculate, in the same order; in the first one, as there, three are under way: a round reads one, turns the one before and puts down the
// one before that. So its first and last rounds write leftovers beside the packet, here the same ones.
inline V withW(V v, float w) { return vsetq_lane_f32(w, v, 3); }
inline bool outside(V p)
{
    const V size = vmaxq_f32(p, vnegq_f32(p)), w = vdupq_n_f32(vgetq_lane_f32(size, 3));
    const uint32x4_t over = vcgtq_f32(size, w);
    return vgetq_lane_u32(over, 0) | vgetq_lane_u32(over, 1) | vgetq_lane_u32(over, 2);
}
APART void sprites(ps2::Vu1 &vu, const Memory &m)
{
    auto f = [&](int i) { return vld1q_f32(vu.vf[i]); };
    const V m0 = f(1), m1 = f(2), m2 = f(3), m3 = f(4), least = vdupq_n_f32(vu.vf[5][1]), most = vdupq_n_f32(vu.vf[5][2]), corner = f(9);
    const V scale = vsetq_lane_f32(1, f(6), 3), offset = vsetq_lane_f32(0, f(7), 3);         // (w goes through both as it is)
    const float now = vu.vf[5][3];
    V f17 = f(17), f18 = f(18), f19 = f(19), f20 = f(20), f21 = f(21), f22 = f(22), f23 = f(23), f26 = f(26), f27 = f(27), f28 = f(28), f29 = f(29), f30 = f(30), f31 = f(31), sum = vld1q_f32(vu.acc), f24 = f(24);
    uint32_t from = vu.itop & 1023, to = from + 0x80;
    const uint32_t tag = to + 9;
    bool out = vu.vi[1] != 0;
    uint16_t kind = 0;
    for (int n = 0; n < 32; n++) {
        // the one before the last: its corners
        f24 = mulBy<3>(corner, f21);
        f26 = withInt(vaddq_f32(f21, f24), out ? vu.vi[8] : 0);
        const V low = vsubq_f32(f21, f24);
        f18 = vsetq_lane_f32(vgetq_lane_f32(low, 1), vsetq_lane_f32(vgetq_lane_f32(low, 0), f18, 0), 1);
        // the last one: its place on the screen, its size in w
        f29 = vaddq_f32(f29, f28);
        f17 = vminq_f32(f17, most);
        sum = vaddq_f32(sum, m3);
        f27 = plus<2>(sum, m2, f29);
        out = outside(f27);
        f22 = withW(vmulq_f32(f27, scale), vgetq_lane_f32(f29, 3));
        f21 = vaddq_f32(vmulq_n_f32(f22, inverse(vgetq_lane_f32(f27, 3))), offset);
        // a new one
        const V place = ints(m, from), speed = vmulq_n_f32(ints(m, from + 1), 1.0f / 4096);
        kind = m.i(from + 1, 3), from += 2, to += 5;
        const float age = now - vgetq_lane_f32(place, 3);
        f31 = withW(place, age), f30 = vmulq_n_f32(speed, age);
        f20 = m.v(kind + 2u), f19 = m.v(kind + 3u), f29 = m.v(kind), f28 = m.v(kind + 1u);
        m.put(to, f17);
        putXY(m, to + 6, f29), putXY(m, to + 8, f28);
        f17 = vmaxq_f32(vaddq_f32(f20, vmulq_n_f32(f19, age)), least);
        f23 = withW(vaddq_f32(f31, f30), vgetq_lane_f32(f23, 3));
        const float falls = vgetq_lane_f32(f29, 2) * age;
        f29 = vsetq_lane_f32(falls * age, withW(f29, vgetq_lane_f32(f29, 3) * age), 2);
        f28 = vsetq_lane_f32(vgetq_lane_f32(f23, 2), f28, 2);
        sum = plus<1>(mulBy<0>(m0, f23), m1, f23);
        m.put(to - 3, f18), m.put(to - 1, f26);
    }
    m.put(tag, f(8));
    const std::pair<int, V> kept[] = {{17, f17}, {18, f18}, {19, f19}, {20, f20}, {21, f21}, {22, f22}, {23, f23}, {24, f24}, {26, f26}, {27, f27}, {28, f28}, {29, f29}, {30, f30}, {31, f31}};
    for (const auto &[i, v] : kept)
        vst1q_f32(vu.vf[i], v);
    vst1q_f32(vu.acc, sum), vu.vi[1] = out, vu.vi[12] = kind;
    if (vu.kick)
        vu.kick(tag & 1023);
}
APART void streaks(ps2::Vu1 &vu, const Memory &m)
{
    auto f = [&](int i) { return vld1q_f32(vu.vf[i]); };
    const V m0 = f(1), m1 = f(2), m2 = f(3), m3 = f(4), least = vdupq_n_f32(vu.vf[5][1]), most = vdupq_n_f32(vu.vf[5][2]);
    const V scale = vsetq_lane_f32(1, f(6), 3), offset = vsetq_lane_f32(0, f(7), 3);
    const float now = vu.vf[5][3];
    uint32_t from = vu.itop & 1023, to = from + 0x80;
    const uint32_t tag = to - 1;
    for (int n = 0; n < 30; n++, from += 2, to += 4) {
        const V place = ints(m, from), speed = vmulq_n_f32(ints(m, from + 1), 1.0f / 4096);
        const uint16_t kind = m.i(from + 1, 3);
        const V about = m.v(kind);
        const float age = now - vgetq_lane_f32(place, 3), falls = vgetq_lane_f32(about, 0);
        auto after = [&](float time) {                  // where it is then, in the camera's numbers
            V at = vmulq_n_f32(speed, time);
            at = vaddq_f32(vsetq_lane_f32(add(vgetq_lane_f32(at, 2), falls * time * time), at, 2), place);
            V p = mulBy<0>(m0, at);
            p = plus<1>(p, m1, at), p = plus<2>(p, m2, at);
            return vaddq_f32(p, m3);
        };
        auto shown = [&](V p) { return vaddq_f32(vmulq_n_f32(vmulq_f32(p, scale), inverse(vgetq_lane_f32(p, 3))), offset); };
        const V head = after(age), end = after(age - vgetq_lane_f32(about, 3));
        const V color = vminq_f32(vmaxq_f32(vaddq_f32(m.v(kind + 2u), vmulq_n_f32(m.v(kind + 3u), age)), least), most);
        m.put(to, color), m.put(to + 1, shown(head)), m.put(to + 2, withW(color, 0)), m.put(to + 3, shown(end));
        const uint32_t w = outside(head) ? 0xFFFF : 0;
        memcpy(m.at(to + 3) + 12, &w, 4);
    }
    m.put(tag, f(11));
    if (vu.kick)
        vu.kick(tag & 1023);
}
bool particles(ps2::Vu1 &vu)
{
    const Memory m{vu.data};
    vu.vi[5] ? streaks(vu, m) : sprites(vu, m);
    return true;
}

// The same matrix for all 64 bones
void sameBones(const Memory &m, uint32_t to, const V (&matrix)[4])
{
    for (int i = 0; i < 64; i++)
        for (V row : matrix)
            m.put(to++, row);
}
// The pose: three rows of whole numbers for each bone
APART bool loadBones(ps2::Vu1 &vu)
{
    const Memory m{vu.data};
    uint32_t from = vu.top & 1023;
    const uint32_t n = m.i(from, 0);
    if (!n)
        return false;
    memcpy(m.at(1023) + 8, &n, 4);
    from++;
    const V parts = {1.0f / 4096, 1.0f / 4096, 1.0f / 4096, 1.0f / 64};
    for (uint32_t k = 0; k < n; k++)
        for (uint32_t row = 0; row < 3; row++)
            m.put(4 * k + row, vmulq_f32(ints(m, from++), parts));
    return true;
}
// Every bone, then the matrix
APART bool turnBones(const Memory &m, uint32_t to, const V (&matrix)[4])
{
    const uint32_t n = m.i(1023, 2);
    if (!n)
        return false;
    for (uint32_t k = 0; k < n; k++, to += 4) {
        const V a = m.v(4 * k), b = m.v(4 * k + 1), c = m.v(4 * k + 2);
        m.put(to, plus<0>(plus<0>(mulBy<0>(matrix[0], a), matrix[1], b), matrix[2], c));
        m.put(to + 1, plus<1>(plus<1>(mulBy<1>(matrix[0], a), matrix[1], b), matrix[2], c));
        m.put(to + 2, plus<2>(plus<2>(mulBy<2>(matrix[0], a), matrix[1], b), matrix[2], c));
        m.put(to + 3, vaddq_f32(plus<3>(plus<3>(mulBy<3>(matrix[0], a), matrix[1], b), matrix[2], c), matrix[3]));
    }
    return true;
}
bool bones(ps2::Vu1 &vu, int start)
{
    const Memory m{vu.data};
    const V view[4] = {vld1q_f32(vu.vf[1]), vld1q_f32(vu.vf[2]), vld1q_f32(vu.vf[3]), vld1q_f32(vu.vf[4])};
    if (start == 0x0C)
        return turnBones(m, 0, view);
    sameBones(m, 0, view);
    return true;
}
// The bones of a shadow lie behind the others
bool shadowBones(ps2::Vu1 &vu, int start)
{
    const Memory m{vu.data};
    const uint32_t from = vu.itop & 1023;
    const V flat[4] = {m.v(from), m.v(from + 1), m.v(from + 2), m.v(from + 3)}, tag = m.v(from + 4), size = m.v(from + 5);
    if (start == 0x2E)
        sameBones(m, 0x100, flat);
    else if (!turnBones(m, 0x100, flat))
        return false;
    vst1q_f32(vu.vf[14], tag), vst1q_f32(vu.vf[20], size);
    vu.vi[4] = 0x100, vu.vi[9] = 0x8000;
    return true;
}
// A shadow is made of discs, each on a bone
APART bool shadowList(ps2::Vu1 &vu)
{
    const Memory m{vu.data};
    const uint16_t half = ~vu.vi[4] & 0x100;
    uint32_t from = half + 0x201u, to = from + 0x32;
    const uint32_t tag = to - 1;
    const uint16_t n = m.i(from - 1, 0);
    if (!n)
        return false;
    vu.vi[4] = half;
    const int32_t first[4] = {64, 64, 64, 80}, second[4] = {416, 416, 416, 432};          // the corners in the texture, 4 and 26 texels
    const float scale = vu.vf[20][0];
    V row[4];
    for (uint32_t k = 0; k < n; k++, from++, to += 4) {
        const uint32_t bone = (m.i(from, 3) & 255u) + 256;
        for (uint32_t r = 0; r < 4; r++)
            row[r] = m.v(bone + r);
        const V ball = vmulq_n_f32(ints(m, from), 1.0f / 16);
        const V middle = vaddq_f32(plus<2>(plus<1>(mulBy<0>(row[0], ball), row[1], ball), row[2], ball), row[3]), size = vdupq_n_f32(times(vgetq_lane_f32(ball, 3), scale)), none = vdupq_n_f32(0);
        memcpy(m.at(to), first, 16), memcpy(m.at(to + 2), second, 16);
        m.put(to + 1, none), putXY(m, to + 1, vaddq_f32(middle, size));
        m.put(to + 3, none), putXY(m, to + 3, vsubq_f32(middle, size));
    }
    for (int r = 0; r < 4; r++)
        vst1q_f32(vu.vf[1 + r], row[r]);
    const uint32_t count = uint16_t(n | vu.vi[9]);
    memcpy(m.at(tag), &count, 4), memcpy(m.at(tag) + 4, &vu.vf[14][1], 12);
    if (vu.kick)
        vu.kick(tag & 1023);
    return true;
}

// A row of the map: a strip of two triangles for each tile. The colours of its upper corners are those that the row before has at its lower ones, so the first row draws nothing.
APART bool mapRow(ps2::Vu1 &vu)
{
    const Memory m{vu.data};
    auto f = [&](int i) { return vld1q_f32(vu.vf[i]); };
    const uint16_t width = vu.vi[13];
    if (!width)
        return false;
    const V across = f(31), down = f(30), right = f(28), below = f(29);
    const uint32_t start = vu.vi[12] + 0x40u;
    V upper = f(26), lower = vaddq_f32(upper, down);
    vst1q_f32(vu.vf[26], lower);
    upper = vaddq_f32(upper, vdupq_n_f32(0)), lower = vaddq_f32(lower, vdupq_n_f32(0));
    auto fixed = [](V v) { return vreinterpretq_f32_s32(vcvtq_n_s32_f32(v, 4)); };
    V before = vdupq_n_f32(0);                      // the colour of the tile on the left
    uint32_t at = start;
    for (uint32_t k = 0; k < width; k++, at += 12) {
        const int32_t tile = m.w(vu.vi[12] + k, 0);
        const uint16_t seen = m.i(vu.vi[12] + k, 1);
        const int32_t color[4] = {255, 255, 255, int16_t(seen)};
        const V mine = vreinterpretq_f32_s32(vld1q_s32(color));
        const uint32_t turned = 1004u + uint32_t(int32_t(add(times(float(tile), 0.03125f), 0.01f)));
        const V corner = {float((tile & 31) * 10), float((seen & 15) * 10), 0, 0};         // where the tile is in the texture
        m.put(at, m.v(at + 515)), m.put(at + 2, fixed(upper)), m.put(at + 3, before), m.put(at + 5, fixed(lower));
        upper = vaddq_f32(upper, across), lower = vaddq_f32(lower, across);
        const V next = m.v(at + 521), both = vaddq_f32(corner, right);
        m.put(at + m.i(turned, 2) + 1u, fixed(both)), m.put(at + m.i(turned, 1) + 1u, fixed(vaddq_f32(corner, below))), m.put(at + m.i(turned, 0) + 1u, fixed(corner));
        m.put(at + 6, next), m.put(at + 8, fixed(upper)), m.put(at + 9, mine), m.put(at + 11, fixed(lower));
        m.put(at + m.i(turned, 3) + 1u, fixed(vaddq_f32(both, below)));
        before = mine;
    }
    m.put(start + 11, f(27));
    if (!vu.vi[11] && vu.kick)
        vu.kick((start + 11) & 1023);
    vu.vi[11] = 0, vu.vi[12] += 0x200;
    return true;
}
// Three programs take turns at the end of the memory for code, and two of them start here: what stands there tells which
bool isMap(const ps2::Vu1 &vu)
{
    uint32_t jump, first;
    memcpy(&jump, vu.code + 0x79C * 8, 4), memcpy(&first, vu.code + 0x7B8 * 8, 4);
    return jump == 0x4000001B && first == 0x10016000;
}
}  // namespace

static bool run(ps2::Vu1 &vu, int start)
{
    Numbers n;
    switch (start) {
    case 0x0C: case 0x1E: return bones(vu, start);
    case 0x17: case 0x18: return particles(vu);
    case 0x2C: case 0x2E: return shadowBones(vu, start);
    case 0x30: return shadowList(vu);
    case 0x3A: return loadBones(vu);
    case 0x79C: return isMap(vu) && mapRow(vu);
    case 0x38: return drawWater(vu);
    case 0x42: return meshSkin<false>(vu);
    case 0x44: return meshSkin<true>(vu);
    case 0x46: return worldMesh<false>(vu);
    case 0x48: return worldMesh<true>(vu);
    }
    return false;
}

// The packets that a program sends, one behind the other, without the empty one it waits with
static void collect(ps2::Vu1 &vu, std::vector<uint32_t> &all)
{
    vu.kick = [&vu, &all](uint32_t a) {
        const uint32_t *p = (const uint32_t *)(vu.data + a * 16);
        const size_t words = 4 + size_t(p[0] & 0x7FFF) * (p[1] >> 28) * 4;
        if (words > 4 && a * 4 + words <= sizeof vu.data / 4)
            all.insert(all.end(), p, p + words);
    };
}

bool program(ps2::Vu1 &vu, int start)
{
    if (check) {      // the original first, both on copies
        static ps2::Vu1 other, mine;
        other = vu, mine = vu;
        std::vector<uint32_t> theirs, own;
        collect(other, theirs), collect(mine, own);
        other.run(start);
        if (run(mine, start) && theirs != own && wrong++ < 10) {
            size_t at = 0;
            while (at < theirs.size() && at < own.size() && theirs[at] == own[at])
                at++;
            printf("program %02x: %zu/%zu words, differs at %zu: %08x/%08x   T %x N %u clip %u\n", unsigned(start), own.size(), theirs.size(), at, at < own.size() ? own[at] : 0, at < theirs.size() ? theirs[at] : 0,
                   vu.top, vu.itop, vu.vi[11]);
        }
    }
    const bool here = run(vu, start);
    (here ? done : left)++;
    return here;
}
}  // namespace render
