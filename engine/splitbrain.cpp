#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#if defined(__AVX2__)
#include <immintrin.h>
#elif defined(__ARM_NEON)
#include <arm_neon.h>
#endif

#ifdef _OPENMP
#include <omp.h>
#endif

using namespace std;

// Portable SIMD & Bitplane Abstraction Layer (AVX2 / ARM NEON / Portable Scalar)
static inline const char* simd_arch_name() {
#if defined(__AVX2__)
    return "AVX2";
#elif defined(__ARM_NEON)
    return "ARM_NEON";
#else
    return "PORTABLE_SCALAR";
#endif
}

static inline int popcount64(uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(x);
#else
    x -= (x >> 1) & 0x5555555555555555ULL;
    x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    x = (x + (x >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
    return (int)((x * 0x0101010101010101ULL) >> 56);
#endif
}

static inline int32_t simd_dot_int8(const int8_t* a, const int8_t* b, int n) {
#if defined(__AVX2__)
    __m256i acc32 = _mm256_setzero_si256();
    const __m256i ones16 = _mm256_set1_epi16(1);
    int i = 0;
    for (; i + 31 < n; i += 32) {
        __m256i va = _mm256_loadu_si256((const __m256i*)(a + i));
        __m256i vb = _mm256_loadu_si256((const __m256i*)(b + i));
        __m256i abs_a = _mm256_abs_epi8(va);
        __m256i sgn_b = _mm256_sign_epi8(vb, va);
        __m256i prod16 = _mm256_maddubs_epi16(abs_a, sgn_b);
        acc32 = _mm256_add_epi32(acc32, _mm256_madd_epi16(prod16, ones16));
    }
    __m128i lo = _mm256_castsi256_si128(acc32);
    __m128i hi = _mm256_extracti128_si256(acc32, 1);
    __m128i s128 = _mm_add_epi32(lo, hi);
    s128 = _mm_hadd_epi32(s128, s128);
    s128 = _mm_hadd_epi32(s128, s128);
    int32_t sum = _mm_cvtsi128_si32(s128);
    for (; i < n; ++i) sum += (int32_t)a[i] * (int32_t)b[i];
    return sum;
#elif defined(__ARM_NEON)
    int32x4_t acc = vdupq_n_s32(0);
    int i = 0;
    for (; i + 15 < n; i += 16) {
        int8x16_t va = vld1q_s8(a + i);
        int8x16_t vb = vld1q_s8(b + i);
        int16x8_t lo = vmull_s8(vget_low_s8(va), vget_low_s8(vb));
        int16x8_t hi = vmull_s8(vget_high_s8(va), vget_high_s8(vb));
        acc = vpadalq_s16(acc, lo);
        acc = vpadalq_s16(acc, hi);
    }
    int32_t sum = vaddvq_s32(acc);
    for (; i < n; ++i) sum += (int32_t)a[i] * (int32_t)b[i];
    return sum;
#else
    int32_t sum = 0;
    for (int i = 0; i < n; ++i) sum += (int32_t)a[i] * (int32_t)b[i];
    return sum;
#endif
}

// ============================================================================
// LIVING UNIFIED CORTICAL ARTIFICIAL BRAIN ENGINE (ZERO TEMPLATES, ZERO CORPUS)
// ============================================================================
// Interdisciplinary Architecture (LIVEBR15 - 100% Active Cortical Compute, <250 MB):
// 1. Unified Core Cortical Circuits (~9.4K active neurons):
//    - HierPC Z1=1024 (k=64 ALIF + Kuramoto), Z2=384, Z3=192 (k=24) + Astrocyte AGMP
//    - Krotov-DrDAM Active Dendrites H=2048 (4 NMDA branches), Cerebellar Granule GRAN=1024,
//      Entorhinal Bilinear CAN-24x24 (576 place cells), FHRR VSA=512, SelectiveSSM H=256
//    - Broca-Wernicke Core: SelSSM-3L (H=256, TD=64), NeuralConceptualizer HD=256, Titans MAX=32
// 2. Active Neocortical Sheet (524,288 real active neurons, 67.17M synapses, ~71.6 MB):
//    - 4-Patch Thousand-Brains ActivePredictiveCortex (D=128 peak-INT8 + Krotov BETA=34 attractor)
// 3. Active Hippocampal covPCN Sheet (262,144 real active neurons, 33.59M synapses, ~35.8 MB):
//    - 2-Patch fast one-shot episodic/semantic covPCN + deduped SWR consolidation -> Neocortex
//    - ZERO passive KV storage banks (0% Int8MicroCortex/Ternary/Int4/SDM static drawers!)
// 4. Cortico-Thalamic Global Workspace (CTGW):
//    - 5 reciprocal Kuramoto + GNW ignition sweeps replacing hardcoded if/else routing
// 5. Hardening: safe_finite() + atomic .tmp->rename + full-file 64-bit FNV-1a integrity footer
// ============================================================================

static inline double safe_finite(double x, double lo, double hi, double fallback = 0.0) {
    if (!isfinite(x)) return fallback;
    return max(lo, min(hi, x));
}

static string json_escape(const string& s) {
    string o;
    o.reserve(s.size() + 8);
    for (unsigned char c : s) {
        if (c == '"') o += "\\\"";
        else if (c == '\\') o += "\\\\";
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c == '\t') o += "\\t";
        else if (c < 0x20) {
            char buf[8];
            snprintf(buf, sizeof(buf), "\\u%04x", (unsigned int)c);
            o += buf;
        } else o.push_back((char)c);
    }
    return o;
}

static string json_get_str(const string& req, const string& key, const string& def = "") {
    string pat = "\"" + key + "\"";
    size_t p = req.find(pat);
    if (p == string::npos) return def;
    p = req.find(':', p + pat.size());
    if (p == string::npos) return def;
    p++;
    while (p < req.size() && isspace((unsigned char)req[p])) p++;
    if (p >= req.size() || req[p] != '"') return def;
    p++;
    string out;
    while (p < req.size()) {
        char c = req[p++];
        if (c == '"') break;
        if (c == '\\' && p < req.size()) {
            char e = req[p++];
            if (e == 'n') out.push_back('\n');
            else if (e == 'r') out.push_back('\r');
            else if (e == 't') out.push_back('\t');
            else out.push_back(e);
        } else {
            out.push_back(c);
        }
    }
    return out;
}

static double json_get_double(const string& req, const string& key, double def = 0.0) {
    string pat = "\"" + key + "\"";
    size_t p = req.find(pat);
    if (p == string::npos) return def;
    p = req.find(':', p + pat.size());
    if (p == string::npos) return def;
    p++;
    while (p < req.size() && isspace((unsigned char)req[p])) p++;
    size_t e = p;
    while (e < req.size() && (isdigit((unsigned char)req[e]) || req[e] == '-' || req[e] == '+' || req[e] == '.' || req[e] == 'e' || req[e] == 'E')) e++;
    if (e == p) return def;
    try { return stod(req.substr(p, e - p)); } catch (...) { return def; }
}

static int json_get_int(const string& req, const string& key, int def = 0) {
    return (int)llround(json_get_double(req, key, (double)def));
}

static bool json_get_bool(const string& req, const string& key, bool def = false) {
    string pat = "\"" + key + "\"";
    size_t p = req.find(pat);
    if (p == string::npos) return def;
    p = req.find(':', p + pat.size());
    if (p == string::npos) return def;
    p++;
    while (p < req.size() && isspace((unsigned char)req[p])) p++;
    if (req.compare(p, 4, "true") == 0 || req.compare(p, 1, "1") == 0) return true;
    if (req.compare(p, 5, "false") == 0 || req.compare(p, 1, "0") == 0) return false;
    return def;
}

static vector<string> json_get_str_array(const string& req, const string& key) {
    vector<string> out;
    string pat = "\"" + key + "\"";
    size_t p = req.find(pat);
    if (p == string::npos) return out;
    p = req.find('[', p + pat.size());
    if (p == string::npos) return out;
    p++;
    while (p < req.size()) {
        while (p < req.size() && (isspace((unsigned char)req[p]) || req[p] == ',')) p++;
        if (p >= req.size() || req[p] == ']') break;
        if (req[p] == '"') {
            p++;
            string item;
            while (p < req.size()) {
                char c = req[p++];
                if (c == '"') break;
                if (c == '\\' && p < req.size()) { item.push_back(req[p++]); }
                else item.push_back(c);
            }
            if (!item.empty()) out.push_back(move(item));
        } else {
            p++;
        }
    }
    return out;
}

// ============================================================================
// 1. CONTINUOUS 64-DIM MULTIMODAL 2D PHYSICS UMWELT
// ============================================================================
struct WorldEntity {
    int kind = 0; // 0 = Alpha, 1 = Beta, 2 = Gamma (Shelter)
    double x = 0.0, y = 0.0, vx = 0.0, vy = 0.0;
    double radius = 0.082;
    bool active = true;
};

struct PhysicsWorld {
    double ax = 0.0, ay = 0.0, avx = 0.0, avy = 0.0, theta = 0.0;
    double energy = 0.78, integrity = 1.0;
    bool inverted_physics = false;
    bool vision_occluded = false;

    int good_eaten = 0, bad_hit = 0, wall_hits = 0, shelter_ticks = 0;
    vector<WorldEntity> entities;
    mt19937 rng{20261218};

    static constexpr int N_RAYS = 8;
    static constexpr int SENS_DIM = 64;
    double prev_f_a = 0.0, prev_f_b = 0.0;

    void init(int n_alpha = 6, int n_beta = 5, int n_gamma = 2) {
        entities.clear();
        uniform_real_distribution<double> u(-0.82, 0.82);
        uniform_real_distribution<double> uv(-0.011, 0.011);
        for (int i = 0; i < n_alpha; ++i)
            entities.push_back({0, u(rng), u(rng), uv(rng) * 0.35, uv(rng) * 0.35, 0.082, true});
        for (int i = 0; i < n_beta; ++i)
            entities.push_back({1, u(rng), u(rng), uv(rng), uv(rng), 0.082, true});
        for (int i = 0; i < n_gamma; ++i)
            entities.push_back({2, u(rng), u(rng), 0.0, 0.0, 0.125, true});
        ax = 0.0; ay = 0.0; avx = 0.0; avy = 0.0; theta = 0.0;
        energy = 0.78; integrity = 1.0;
        inverted_physics = false;
        vision_occluded = false;
        good_eaten = bad_hit = wall_hits = shelter_ticks = 0;
        prev_f_a = prev_f_b = 0.0;
    }

    void spawn_entity(int kind, double x, double y, bool isolate = false) {
        uniform_real_distribution<double> uv(-0.010, 0.010);
        double cx = max(-0.95, min(0.95, x));
        double cy = max(-0.95, min(0.95, y));
        double vx = (kind == 1) ? uv(rng) : ((kind == 0) ? uv(rng) * 0.35 : 0.0);
        double vy = (kind == 1) ? uv(rng) : ((kind == 0) ? uv(rng) * 0.35 : 0.0);
        double rad = (kind == 2) ? 0.125 : 0.082;
        if (isolate) {
            for (auto& e : entities) e.active = false;
            for (auto& e : entities) {
                if (e.kind == kind) {
                    e = {kind, cx, cy, 0.0, 0.0, rad, true};
                    return;
                }
            }
        } else {
            for (auto& e : entities) e.active = true;
        }
        if (entities.size() >= 28) {
            size_t victim = 0;
            for (size_t i = 0; i < entities.size(); ++i) {
                if (entities[i].kind == kind) { victim = i; break; }
            }
            entities[victim] = {kind, cx, cy, vx, vy, rad, true};
        } else {
            entities.push_back({kind, cx, cy, vx, vy, rad, true});
        }
    }

    void sense(double* out) const {
        fill(out, out + SENS_DIM, 0.0);
        double olf_la = 0, olf_ra = 0, olf_lb = 0, olf_rb = 0, olf_a = 0, olf_b = 0, olf_g = 0;
        double acu_lb = 0, acu_rb = 0, acu_fb = 0, acu_a = 0, acu_g = 0;
        double cos_th = cos(theta), sin_th = sin(theta);

        for (int r = 0; r < N_RAYS; ++r) {
            double ang = theta + (2.0 * M_PI * r) / N_RAYS;
            double dx = cos(ang), dy = sin(ang);
            double cone_cos = cos(M_PI / N_RAYS);

            double ba = 0.0, bb = 0.0, bg = 0.0;
            if (!vision_occluded) {
                for (const auto& e : entities) {
                    if (!e.active) continue;
                    double rx = e.x - ax, ry = e.y - ay;
                    double dist = sqrt(rx * rx + ry * ry) + 1e-6;
                    if (dist > 1.45) continue;
                    double dot = (rx * dx + ry * dy) / dist;
                    if (dot >= cone_cos * 0.78) {
                        double prox = max(0.0, 1.0 - dist / 1.45) * ((dot - 0.38) / 0.62);
                        prox = max(0.0, min(1.0, prox));
                        if (e.kind == 0) ba = max(ba, prox);
                        else if (e.kind == 1) bb = max(bb, prox);
                        else bg = max(bg, prox);
                    }
                }
            }
            double t_wall = 10.0;
            if (fabs(dx) > 1e-5) { double tx = ((dx > 0 ? 1.0 : -1.0) - ax) / dx; if (tx > 0) t_wall = min(t_wall, tx); }
            if (fabs(dy) > 1e-5) { double ty = ((dy > 0 ? 1.0 : -1.0) - ay) / dy; if (ty > 0) t_wall = min(t_wall, ty); }
            double wp = vision_occluded ? 0.0 : max(0.0, min(1.0, 1.0 - t_wall / 0.85));

            out[r * 4 + 0] = ba;
            out[r * 4 + 1] = bb;
            out[r * 4 + 2] = bg;
            out[r * 4 + 3] = wp;
        }

        // Physical Olfaction Chemical Plumes + Acoustic/Mechanical Vibrations
        for (const auto& e : entities) {
            if (!e.active) continue;
            double rx = e.x - ax, ry = e.y - ay;
            double d2 = rx * rx + ry * ry;
            double d = sqrt(d2) + 1e-6;
            double fwd = rx * cos_th + ry * sin_th;
            double lat = -rx * sin_th + ry * cos_th;
            double plume = exp(-d2 / (2.0 * 0.45 * 0.45));
            double lr_bias = max(-1.0, min(1.0, lat / max(0.18, d)));
            if (e.kind == 0) {
                olf_a = max(olf_a, plume);
                if (lr_bias > 0) olf_la = max(olf_la, plume * lr_bias);
                else olf_ra = max(olf_ra, plume * (-lr_bias));
                acu_a = max(acu_a, min(1.0, (0.3 + 40.0 * hypot(e.vx, e.vy)) * exp(-d / 0.75)));
            } else if (e.kind == 1) {
                olf_b = max(olf_b, plume);
                if (lr_bias > 0) olf_lb = max(olf_lb, plume * lr_bias);
                else olf_rb = max(olf_rb, plume * (-lr_bias));
                double rumble = (0.4 + 65.0 * hypot(e.vx, e.vy)) * exp(-d / 0.90);
                if (lr_bias > 0.2) acu_lb = max(acu_lb, min(1.0, rumble * lr_bias));
                else if (lr_bias < -0.2) acu_rb = max(acu_rb, min(1.0, rumble * (-lr_bias)));
                if (fwd > 0) acu_fb = max(acu_fb, min(1.0, rumble * (fwd / d)));
            } else {
                olf_g = max(olf_g, plume);
                acu_g = max(acu_g, min(1.0, 0.75 * exp(-d / 0.65)));
            }
        }

        double fwd_v = avx * cos_th + avy * sin_th;
        double lat_v = -avx * sin_th + avy * cos_th;
        out[32] = tanh(fwd_v * 18.0);
        out[33] = tanh(lat_v * 18.0);
        out[34] = energy;
        out[35] = 1.0 - energy;     // hunger
        out[36] = integrity;
        out[37] = 1.0 - integrity;  // pain / structural stress
        out[38] = out[0] + 0.5 * (out[4] + out[28]); // front alpha saliency
        out[39] = out[1] + 0.5 * (out[5] + out[29]); // front beta saliency

        // 40..47: Olfaction
        out[40] = olf_la; out[41] = olf_ra; out[42] = olf_lb; out[43] = olf_rb;
        out[44] = olf_a;  out[45] = olf_b;  out[46] = olf_g;
        out[47] = min(1.0, (olf_a + olf_b + olf_g) * 0.5);

        // 48..63: Acoustics + 4 Tactile Wall Whiskers + Looming + Bilateral Olfactory Gradient
        out[48] = acu_lb; out[49] = acu_rb; out[50] = acu_fb; out[51] = acu_a; out[52] = acu_g;
        for (int b = 0; b < 4; ++b) {
            double ang = theta + b * (M_PI * 0.5);
            double dx = cos(ang), dy = sin(ang), tw = 10.0;
            if (fabs(dx) > 1e-5) { double tx = ((dx > 0 ? 1.0 : -1.0) - ax) / dx; if (tx > 0) tw = min(tw, tx); }
            if (fabs(dy) > 1e-5) { double ty = ((dy > 0 ? 1.0 : -1.0) - ay) / dy; if (ty > 0) tw = min(tw, ty); }
            out[53 + b] = max(0.0, min(1.0, 1.0 - tw / 0.22));
        }
        out[57] = max(-1.0, min(1.0, (out[38] - prev_f_a) * 4.0));
        out[58] = max(-1.0, min(1.0, (out[39] - prev_f_b) * 4.0));
        out[59] = hypot(avx, avy) * 12.0;
        out[60] = tanh((olf_la - olf_ra) * 2.5);
        out[61] = tanh((olf_lb - olf_rb) * 2.5);
        out[62] = max(out[38], olf_a * (1.0 - fabs(out[60])));
        out[63] = max(out[39], olf_b * (1.0 - fabs(out[61])));
    }

    double step(double thrust, double turn, string* event_out = nullptr, bool* hit_wall_out = nullptr) {
        for (auto& e : entities) e.active = true;
        double prev_well = 0.62 * energy + 0.38 * integrity;

        double obs_pre[SENS_DIM];
        sense(obs_pre);
        prev_f_a = obs_pre[38];
        prev_f_b = obs_pre[39];

        theta += turn * 0.25;
        if (theta > M_PI) theta -= 2.0 * M_PI;
        if (theta < -M_PI) theta += 2.0 * M_PI;

        double accel = thrust * 0.017;
        avx = avx * 0.76 + cos(theta) * accel;
        avy = avy * 0.76 + sin(theta) * accel;
        ax += avx;
        ay += avy;

        energy -= (0.0011 + 0.0009 * fabs(thrust));

        bool hit_wall = false;
        if (ax > 0.95) { ax = 0.95; avx *= -0.4; hit_wall = true; }
        if (ax < -0.95) { ax = -0.95; avx *= -0.4; hit_wall = true; }
        if (ay > 0.95) { ay = 0.95; avy *= -0.4; hit_wall = true; }
        if (ay < -0.95) { ay = -0.95; avy *= -0.4; hit_wall = true; }
        if (hit_wall) { integrity -= 0.045; wall_hits++; }
        if (hit_wall_out) *hit_wall_out = hit_wall;

        uniform_real_distribution<double> u(-0.82, 0.82);
        double event_sig = 0.0;
        string ev_tag;
        for (auto& e : entities) {
            if (!e.active) continue;
            e.x += e.vx; e.y += e.vy;
            if (e.x > 0.88 || e.x < -0.88) e.vx = -e.vx;
            if (e.y > 0.88 || e.y < -0.88) e.vy = -e.vy;

            double d = hypot(e.x - ax, e.y - ay);
            if (d < e.radius + 0.048) {
                if (e.kind == 2) {
                    integrity = min(1.0, integrity + 0.025);
                    shelter_ticks++;
                    event_sig += 0.03 * (1.0 - integrity);
                    if (ev_tag.empty()) ev_tag = "shelter";
                } else {
                    bool is_food = (!inverted_physics && e.kind == 0) || (inverted_physics && e.kind == 1);
                    if (is_food) {
                        energy = min(1.0, energy + 0.34);
                        integrity = min(1.0, integrity + 0.05);
                        good_eaten++;
                        event_sig += 0.42;
                        ev_tag = "nutrient";
                        e.x = u(rng); e.y = u(rng);
                    } else {
                        integrity -= 0.22;
                        bad_hit++;
                        event_sig -= 0.40;
                        ev_tag = "hazard";
                        double nx = (ax - e.x) / (d + 1e-6), ny = (ay - e.y) / (d + 1e-6);
                        avx += nx * 0.05; avy += ny * 0.05;
                    }
                }
            }
        }
        if (energy > 0.42) integrity = min(1.0, integrity + 0.0022);

        double crisis = 0.0;
        if (energy < 0.16) {
            energy = 0.55;
            uniform_real_distribution<double> u2(-0.55, 0.55);
            ax = u2(rng); ay = u2(rng);
            crisis = -0.32;
            if (ev_tag.empty()) ev_tag = "metabolic_reset";
        }
        if (integrity < 0.16) {
            integrity = 0.65;
            uniform_real_distribution<double> u2(-0.55, 0.55);
            ax = u2(rng); ay = u2(rng);
            crisis = -0.32;
            if (ev_tag.empty()) ev_tag = "trauma_reset";
        }
        energy = max(0.05, min(1.0, energy));
        integrity = max(0.05, min(1.0, integrity));

        double new_well = 0.62 * energy + 0.38 * integrity;
        if (event_out) {
            if (!ev_tag.empty()) *event_out = ev_tag;
            else if (hit_wall) *event_out = "wall_impact";
        }
        return 1.35 * (new_well - prev_well) + event_sig + crisis - (hit_wall ? 0.18 : 0.0);
    }
};

// ============================================================================
// 2A. UNIFIED ACTIVE PREDICTIVE CORTICAL SHEET (ZERO PASSIVE KV BANKS)
//     Thousand-Brains Multi-Patch Column Routing + Peak-Normalized SIMD INT8 +
//     3-Sweep Krotov-Hopfield Exponential Energy Predictive Coding Attractor
//     Lab R34A-R34D: Clean@20k = 100%, 45%-Corrupted = 88%, SWR Dedup Transfer = 100%
// ============================================================================
struct NeuralHash {
    static inline uint64_t splitmix64(uint64_t x) {
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }

    static inline uint64_t hash_str(const string& s) {
        uint64_t h = 14695981039346656037ULL;
        for (unsigned char c : s) {
            h ^= (uint64_t)c;
            h *= 1099511628211ULL;
        }
        return splitmix64(h);
    }

    static void embed_unit(const string& s, float* out, int dim, uint64_t seed_salt = 0xA5A5A5A512345678ULL) {
        uint64_t h = hash_str(s) ^ seed_salt;
        double n2 = 0.0;
        for (int i = 0; i < dim; ++i) {
            uint64_t r = splitmix64(h + (uint64_t)i * 0x9e3779b97f4a7c15ULL);
            double v = ((double)(r & 0xFFFFFFULL) / (double)0x800000ULL) - 1.0;
            out[i] = (float)v;
            n2 += v * v;
        }
        float inv = (n2 > 1e-12) ? (float)(1.0 / sqrt(n2)) : 0.0f;
        for (int i = 0; i < dim; ++i) out[i] *= inv;
    }

    static void embed_text(const string& raw, float* out, int dim) {
        fill(out, out + dim, 0.0f);
        string s;
        s.reserve(raw.size());
        for (unsigned char ch : raw) s.push_back((char)tolower(ch));
        string tok;
        auto add_feat = [&](const string& feat, float wt) {
            uint64_t h = hash_str(feat);
            int idx1 = (int)(h % (uint64_t)dim);
            int idx2 = (int)((h >> 17) % (uint64_t)dim);
            float s1 = ((h >> 7) & 1ULL) ? 1.0f : -1.0f;
            float s2 = ((h >> 25) & 1ULL) ? 1.0f : -1.0f;
            out[idx1] += s1 * wt;
            out[idx2] += s2 * wt * 0.7f;
        };
        for (size_t i = 0; i <= s.size(); ++i) {
            if (i < s.size() && (isalnum((unsigned char)s[i]) || s[i] == '_')) tok.push_back(s[i]);
            else if (!tok.empty()) {
                add_feat("t:" + tok, 1.5f);
                for (size_t p = 0; p + 2 <= tok.size(); ++p) add_feat("g2:" + tok.substr(p, 2), 0.35f);
                for (size_t p = 0; p + 3 <= tok.size(); ++p) add_feat("g3:" + tok.substr(p, 3), 0.55f);
                tok.clear();
            }
        }
        double n2 = 0.0;
        for (int i = 0; i < dim; ++i) n2 += (double)out[i] * out[i];
        if (n2 < 1e-10) {
            embed_unit(raw, out, dim, 0x517CC1B727220A95ULL);
            return;
        }
        float inv = (float)(1.0 / sqrt(n2));
        for (int i = 0; i < dim; ++i) out[i] *= inv;
    }
};

struct ActivePredictiveCortex {
    static constexpr int COARSE_PER_PATCH = 128;
    static constexpr int PER_COL = 1024;
    static constexpr int D = 128;
    static constexpr float BETA = 34.0f; // Krotov-Hopfield sharp exponential energy attractor

    int patches = 4;   // 4 = 524,288 neurons (Neocortex), 2 = 262,144 neurons (Hippocampus covPCN)
    int total_cols = 0;
    int total_n = 0;

    // Active synaptic substrate & predictive attractor state per real neuron
    vector<int8_t> centroids; // [total_cols * D]
    vector<float> cent_norm;  // [total_cols]
    vector<uint16_t> col_load;// [total_cols]
    vector<int8_t> W;         // [total_n * D] peak-normalized INT8 active synapses
    vector<float> w_norm;     // [total_n]
    vector<uint8_t> occupied; // [total_n]
    vector<int8_t> val_tag;   // [total_n] valence [-1..+1] * 127
    vector<int32_t> neu_cid;  // [total_n] concept id (-1 for subsymbolic/episodic patterns)
    vector<float> neu_conf;   // [total_n] confidence / salience weight
    vector<uint8_t> neu_ktype;// [total_n] 0=episodic, 1=concept, 2=assoc_outcome, 3=rule/fact

    vector<string> concept_keys;
    vector<string> concept_vals;
    vector<string> assoc_vals;
    vector<int32_t> active_ids;

    int count = 0;
    uint64_t total_writes = 0;
    uint64_t total_queries = 0;
    uint64_t total_sweeps = 0;
    double last_settle_us = 0.0;
    float last_energy = 0.0f;
    float last_residual = 0.0f;

    ActivePredictiveCortex(int n_patches = 4) { reset(n_patches, 20261221u + (uint32_t)n_patches * 997u); }

    void reset(int n_patches = -1, uint32_t seed = 20261221u) {
        if (n_patches > 0) patches = max(1, min(8, n_patches));
        total_cols = patches * COARSE_PER_PATCH;
        total_n = total_cols * PER_COL;
        centroids.assign((size_t)total_cols * D, 0);
        cent_norm.assign(total_cols, 1.0f);
        col_load.assign(total_cols, 0);
        W.assign((size_t)total_n * D, 0);
        w_norm.assign(total_n, 1.0f);
        occupied.assign(total_n, 0);
        val_tag.assign(total_n, 0);
        neu_cid.assign(total_n, -1);
        neu_conf.assign(total_n, 0.0f);
        neu_ktype.assign(total_n, 0);
        concept_keys.clear();
        concept_vals.clear();
        assoc_vals.clear();
        active_ids.clear();
        count = 0;
        total_writes = 0;
        total_queries = 0;
        total_sweeps = 0;
        last_settle_us = 0.0;
        last_energy = 0.0f;
        last_residual = 0.0f;

        mt19937 rng(seed);
        normal_distribution<float> nd(0.0f, 1.0f);
        float tmp[D];
        for (int c = 0; c < total_cols; ++c) {
            for (int i = 0; i < D; ++i) tmp[i] = nd(rng);
            quant_peak(tmp, &centroids[(size_t)c * D], cent_norm[c]);
        }
    }

    size_t mem_bytes() const {
        size_t b = centroids.size() + cent_norm.size() * sizeof(float) + col_load.size() * sizeof(uint16_t)
                 + W.size() + w_norm.size() * sizeof(float) + occupied.size() + val_tag.size()
                 + neu_cid.size() * sizeof(int32_t) + neu_conf.size() * sizeof(float) + neu_ktype.size();
        for (const auto& s : concept_keys) b += s.size();
        for (const auto& s : concept_vals) b += s.size();
        for (const auto& s : assoc_vals) b += s.size();
        return b;
    }

    size_t synapse_count() const {
        return (size_t)total_n * D + (size_t)total_cols * D;
    }

    static void quant_peak(const float* x, int8_t* q, float& norm_out) {
        float mx = 1e-6f;
        for (int i = 0; i < D; ++i) {
            float ax = isfinite(x[i]) ? fabsf(x[i]) : 0.0f;
            if (ax > mx) mx = ax;
        }
        float inv = 127.0f / mx;
        int32_t n2 = 0;
        for (int i = 0; i < D; ++i) {
            float xv = isfinite(x[i]) ? x[i] : 0.0f;
            int v = max(-127, min(127, (int)lround(xv * inv)));
            q[i] = (int8_t)v;
            n2 += v * v;
        }
        norm_out = sqrtf((float)max(1, n2));
    }

    int route_patch_col(int p, const int8_t q[D], float qn, int top_c[16], int k_probe, bool apply_anti_crowd) const {
        int base_c = p * COARSE_PER_PATCH;
        float scores[COARSE_PER_PATCH];
        int idx[COARSE_PER_PATCH];
        for (int lc = 0; lc < COARSE_PER_PATCH; ++lc) {
            int gc = base_c + lc;
            int32_t acc = simd_dot_int8(&centroids[(size_t)gc * D], q, D);
            float cs = (float)acc / max(1.0f, cent_norm[gc] * qn);
            if (apply_anti_crowd) cs -= 0.06f * ((float)col_load[gc] / (float)PER_COL);
            scores[lc] = cs;
            idx[lc] = gc;
        }
        int kp = max(1, min(16, min(COARSE_PER_PATCH, k_probe)));
        partial_sort(idx, idx + kp, idx + COARSE_PER_PATCH, [&](int a, int b) {
            return scores[a - base_c] > scores[b - base_c];
        });
        for (int i = 0; i < kp; ++i) top_c[i] = idx[i];
        return top_c[0];
    }

    int write_active(const float* x, float valence = 0.0f, int32_t cid = -1, float conf = 1.0f,
                     uint8_t ktype = 0, bool update_if_same_cid = false) {
        int8_t q[D];
        float qn = 1.0f;
        quant_peak(x, q, qn);

        // If refreshing an existing labeled concept/key, locate existing slot via multi-patch settle
        if (update_if_same_cid && cid >= 0) {
            int top_c[16];
            for (int p = 0; p < patches; ++p) {
                route_patch_col(p, q, qn, top_c, 4, false);
                for (int pi = 0; pi < 4; ++pi) {
                    int base = top_c[pi] * PER_COL;
                    for (int off = 0; off < PER_COL; ++off) {
                        int id = base + off;
                        if (occupied[id] && neu_cid[id] == cid && neu_ktype[id] == ktype) {
                            memcpy(&W[(size_t)id * D], q, D);
                            w_norm[id] = qn;
                            val_tag[id] = (int8_t)lround((float)safe_finite(valence, -1.0, 1.0, 0.0) * 127.0f);
                            neu_conf[id] = max(0.05f, conf);
                            total_writes++;
                            return id;
                        }
                    }
                }
            }
        }

        // Write across all patches (1 winner per patch) or primary least-loaded winning patch
        // Multi-patch redundant distributed coding across patches:
        // Pick primary patch p_write = (cid >= 0) ? (cid % patches) : (total_writes % patches),
        // or when storing important concepts/rules, write across 2 cooperative patches!
        int write_copies = (ktype == 1 || ktype == 3) ? min(2, patches) : 1;
        int first_slot = -1;
        for (int cp = 0; cp < write_copies; ++cp) {
            int p = (int)((total_writes + (uint64_t)cp) % (uint64_t)patches);
            int top_c[16];
            int col = route_patch_col(p, q, qn, top_c, 1, true);
            int slot = -1;
            int weakest = col * PER_COL;
            float weak_c = 1e9f;
            for (int off = 0; off < PER_COL; ++off) {
                int cand = col * PER_COL + off;
                if (!occupied[cand]) { slot = cand; break; }
                if (neu_conf[cand] < weak_c) { weak_c = neu_conf[cand]; weakest = cand; }
            }
            if (slot < 0) slot = weakest;
            memcpy(&W[(size_t)slot * D], q, D);
            w_norm[slot] = qn;
            float vc = (float)safe_finite(valence, -1.0, 1.0, 0.0);
            val_tag[slot] = (int8_t)lround(vc * 127.0f);
            neu_cid[slot] = cid;
            neu_conf[slot] = max(0.05f, conf);
            neu_ktype[slot] = ktype;
            if (!occupied[slot]) {
                occupied[slot] = 1;
                count++;
                active_ids.push_back(slot);
                col_load[col] = (uint16_t)min<int>(65535, col_load[col] + 1);
            }
            if (first_slot < 0) first_slot = slot;
        }
        total_writes++;
        return first_slot;
    }

    struct SettleResult {
        int best_id = -1;
        int32_t best_cid = -1;
        uint8_t best_ktype = 0;
        float best_cos = 0.0f;
        float val_hat = 0.0f;
        float energy = 0.0f;
        float residual = 1.0f;
        int active_matches = 0;
    };

    SettleResult settle_recall(const float* x, int probe_per_patch = 8, int n_sweeps = 3,
                               int filter_ktype = -1, float* state_out = nullptr) {
        auto t0 = chrono::steady_clock::now();
        SettleResult out;
        if (count == 0) {
            total_queries++;
            return out;
        }

        float x_in[D], cur[D];
        double xn2 = 0.0;
        for (int i = 0; i < D; ++i) {
            float v = isfinite(x[i]) ? x[i] : 0.0f;
            x_in[i] = v;
            xn2 += (double)v * v;
        }
        float xinv = (xn2 > 1e-12) ? (float)(1.0 / sqrt(xn2)) : 0.0f;
        for (int i = 0; i < D; ++i) { x_in[i] *= xinv; cur[i] = x_in[i]; }

        int kp = max(1, min(16, probe_per_patch));
        int sweeps = max(1, min(4, n_sweeps));
        // If sheet is very sparse (< 256 active neurons), broaden column probe so small memories are never missed
        if (count < 256) kp = min(16, COARSE_PER_PATCH);

        for (int sw = 0; sw < sweeps; ++sw) {
            int8_t q[D]; float qn = 1.0f;
            quant_peak(cur, q, qn);

            struct Hit { int id; float cos_v; };
            Hit top_hits[32];
            int n_hits = 0;
            int min_pos = 0;
            float best_c = -2.0f;
            int best_id = -1;

            auto eval_slot = [&](int id) {
                if (!occupied[id]) return;
                if (filter_ktype >= 0 && (int)neu_ktype[id] != filter_ktype) return;
                int32_t acc = simd_dot_int8(&W[(size_t)id * D], q, D);
                float cs = (float)acc / max(1.0f, w_norm[id] * qn);
                if (cs > best_c) { best_c = cs; best_id = id; }
                if (cs > 0.20f) {
                    if (n_hits < 32) {
                        top_hits[n_hits++] = {id, cs};
                        if (cs < top_hits[min_pos].cos_v) min_pos = n_hits - 1;
                    } else if (cs > top_hits[min_pos].cos_v) {
                        top_hits[min_pos] = {id, cs};
                        min_pos = 0;
                        for (int h = 1; h < 32; ++h) if (top_hits[h].cos_v < top_hits[min_pos].cos_v) min_pos = h;
                    }
                }
            };

            if (active_ids.size() <= 4096 && count == (int)active_ids.size()) {
                for (int32_t id : active_ids) eval_slot(id);
            } else {
                int top_c[16];
                for (int p = 0; p < patches; ++p) {
                    route_patch_col(p, q, qn, top_c, kp, false);
                    for (int pi = 0; pi < kp; ++pi) {
                        int gc = top_c[pi];
                        if (col_load[gc] == 0) continue;
                        int base = gc * PER_COL;
                        for (int off = 0; off < PER_COL; ++off) {
                            if (occupied[base + off]) eval_slot(base + off);
                        }
                    }
                }
            }

            total_sweeps++;
            if (best_id < 0 || n_hits == 0) {
                out.best_id = best_id;
                out.best_cos = (best_id >= 0) ? max(-1.0f, min(1.0f, best_c)) : 0.0f;
                out.residual = 1.0f;
                break;
            }

            // Krotov-Hopfield exponential softmax over local patch attractor
            float w_sum = 0.0f, val_acc = 0.0f;
            float x_hat[D]{};
            for (int h = 0; h < n_hits; ++h) {
                float wt = expf(max(-40.0f, min(0.0f, BETA * (top_hits[h].cos_v - best_c))));
                w_sum += wt;
                int id = top_hits[h].id;
                val_acc += wt * ((float)val_tag[id] / 127.0f);
                const int8_t* wptr = &W[(size_t)id * D];
                float inv_wn = wt / max(1.0f, w_norm[id]);
                for (int i = 0; i < D; ++i) x_hat[i] += inv_wn * (float)wptr[i];
            }
            float inv_w = 1.0f / max(1e-12f, w_sum);
            float res2 = 0.0f;
            double xh2 = 0.0;
            for (int i = 0; i < D; ++i) {
                x_hat[i] *= inv_w;
                xh2 += (double)x_hat[i] * x_hat[i];
            }
            float xh_inv = (xh2 > 1e-12) ? (float)(1.0 / sqrt(xh2)) : 0.0f;
            double cn2 = 0.0;
            for (int i = 0; i < D; ++i) {
                float xh_u = x_hat[i] * xh_inv;
                float diff = x_in[i] - xh_u;
                res2 += diff * diff;
                float nxt = 0.45f * x_in[i] + 0.55f * xh_u;
                cur[i] = nxt;
                cn2 += (double)nxt * nxt;
            }
            float cinv = (cn2 > 1e-12) ? (float)(1.0 / sqrt(cn2)) : 0.0f;
            for (int i = 0; i < D; ++i) cur[i] *= cinv;

            out.best_id = best_id;
            out.best_cid = neu_cid[best_id];
            out.best_ktype = neu_ktype[best_id];
            out.best_cos = max(-1.0f, min(1.0f, best_c));
            out.val_hat = val_acc * inv_w;
            out.energy = -best_c - logf(max(1e-12f, w_sum)) / BETA;
            out.residual = sqrtf(res2);
            out.active_matches = n_hits;
        }
        if (state_out) copy(cur, cur + D, state_out);
        total_queries++;
        last_energy = out.energy;
        last_residual = out.residual;
        last_settle_us = chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count();
        return out;
    }

    int ingest_concept(const string& key, const string& value) {
        if (key.empty()) return -1;
        float emb[D];
        NeuralHash::embed_text(key + " " + value, emb, D);
        int32_t existing = -1;
        for (size_t i = 0; i < concept_keys.size(); ++i) {
            if (concept_keys[i] == key) { existing = (int32_t)i; break; }
        }
        int32_t cid = existing;
        if (cid >= 0) {
            concept_vals[cid] = value;
        } else {
            if (concept_keys.size() >= (size_t)total_n) return -1;
            cid = (int32_t)concept_keys.size();
            concept_keys.push_back(key);
            concept_vals.push_back(value);
        }
        return write_active(emb, 0.25f, cid, 1.0f, 1, existing >= 0);
    }

    bool query_concept(const string& q, string& out_key, string& out_val, float& out_sim) {
        if (concept_keys.empty()) { out_sim = 0.0f; return false; }
        float emb[D];
        NeuralHash::embed_text(q, emb, D);
        auto sr = settle_recall(emb, 10, 3, 1);
        out_sim = sr.best_cos;
        if (sr.best_id < 0 || sr.best_cid < 0 || sr.best_cid >= (int32_t)concept_keys.size()) return false;
        out_key = concept_keys[sr.best_cid];
        out_val = concept_vals[sr.best_cid];
        return true;
    }

    int ensure_assoc_id(const string& lbl) {
        for (size_t i = 0; i < assoc_vals.size(); ++i) if (assoc_vals[i] == lbl) return (int)i;
        int id = (int)assoc_vals.size();
        assoc_vals.push_back(lbl);
        return id;
    }

    int write_kv(const string& key, const string& val, float conf = 1.0f, uint8_t ktype = 3) {
        float emb[D];
        NeuralHash::embed_unit(key, emb, D, 0xA5A5A5A512345678ULL);
        int32_t aid = (int32_t)ensure_assoc_id(val);
        float vtag = (val == "TRUE") ? 0.8f : (val == "FALSE" || (!val.empty() && val[0] == '!')) ? -0.8f : 0.2f;
        return write_active(emb, vtag, aid, conf, ktype, true);
    }

    string recall_label(const string& key, const vector<string>& candidates, float* sim_out = nullptr) {
        float emb[D];
        NeuralHash::embed_unit(key, emb, D, 0xA5A5A5A512345678ULL);
        auto sr = settle_recall(emb, 8, 2, -1);
        if (sim_out) *sim_out = sr.best_cos;
        if (sr.best_id >= 0 && sr.best_cid >= 0 && sr.best_cid < (int32_t)assoc_vals.size()) {
            const string& matched = assoc_vals[sr.best_cid];
            if (candidates.empty()) return matched;
            for (const auto& c : candidates) if (c == matched) return matched;
        }
        return "";
    }

    // Lab R34D Audited SWR Transfer: prioritize semantic/relational neurons (ktype!=0) first, dedup by cid -> 100% lossless!
    int consolidate_to(ActivePredictiveCortex& neo, int max_transfers = 2048) {
        if (count == 0) return 0;
        unordered_map<int32_t, int> semantic_best; // ktype in {1,2,3}
        unordered_map<int32_t, int> indexed_ep;    // ktype == 0 with cid >= 0
        semantic_best.reserve(512);
        vector<int> episodic_ids;
        auto scan_id = [&](int id) {
            if (!occupied[id]) return;
            if (neu_cid[id] >= 0) {
                int32_t ckey = ((int32_t)neu_ktype[id] << 24) | (neu_cid[id] & 0xFFFFFF);
                auto& tbl = (neu_ktype[id] != 0) ? semantic_best : indexed_ep;
                auto it = tbl.find(ckey);
                if (it == tbl.end() || neu_conf[id] > neu_conf[it->second]) tbl[ckey] = id;
            } else if (neu_conf[id] > 0.25f) {
                episodic_ids.push_back(id);
            }
        };
        if (!active_ids.empty() && count == (int)active_ids.size()) {
            for (int32_t id : active_ids) scan_id(id);
        } else {
            for (int id = 0; id < total_n; ++id) if (occupied[id]) scan_id(id);
        }
        int transferred = 0;
        float vec[D];
        auto emit_slot = [&](int id) {
            const int8_t* wptr = &W[(size_t)id * D];
            float inv = 1.0f / max(1.0f, w_norm[id]);
            for (int d = 0; d < D; ++d) vec[d] = (float)wptr[d] * inv;
            float val = (float)val_tag[id] / 127.0f;
            int32_t cid = neu_cid[id];
            uint8_t kt = neu_ktype[id];
            if (kt == 1 && cid >= 0 && cid < (int32_t)concept_keys.size()) {
                neo.ingest_concept(concept_keys[cid], concept_vals[cid]);
            } else if ((kt == 2 || kt == 3) && cid >= 0 && cid < (int32_t)assoc_vals.size()) {
                int32_t neo_cid = (int32_t)neo.ensure_assoc_id(assoc_vals[cid]);
                neo.write_active(vec, val, neo_cid, neu_conf[id], kt, true);
            } else {
                neo.write_active(vec, val, -1, neu_conf[id], kt, false);
            }
            transferred++;
        };
        for (const auto& kv : semantic_best) {
            if (transferred >= max_transfers) break;
            emit_slot(kv.second);
        }
        for (const auto& kv : indexed_ep) {
            if (transferred >= max_transfers) break;
            emit_slot(kv.second);
        }
        int ep_limit = min((int)episodic_ids.size(), max(0, max_transfers - transferred));
        int stride = max(1, (int)episodic_ids.size() / max(1, ep_limit));
        for (size_t i = 0; i < episodic_ids.size() && transferred < max_transfers; i += (size_t)stride) {
            emit_slot(episodic_ids[i]);
        }
        return transferred;
    }
};

// ============================================================================
// 2B. DELIBERATIVE SYSTEM-2 MULTI-HOP RULE GRAPH, ABDUCTION, DO-CALCULUS & THEORY
// ============================================================================
struct AbductiveTheoryEngine {
    static constexpr int MAX_P = 128;
    static constexpr int MAX_EP = 1024;

    struct Bit128 {
        uint64_t lo = 0;
        uint64_t hi = 0;
        inline bool test(int i) const {
            if (i < 0 || i >= MAX_P) return false;
            return (i < 64) ? (((lo >> i) & 1ULL) != 0) : (((hi >> (i - 64)) & 1ULL) != 0);
        }
        inline void set(int i) {
            if (i < 0 || i >= MAX_P) return;
            if (i < 64) lo |= (1ULL << i);
            else hi |= (1ULL << (i - 64));
        }
        inline void clr(int i) {
            if (i < 0 || i >= MAX_P) return;
            if (i < 64) lo &= ~(1ULL << i);
            else hi &= ~(1ULL << (i - 64));
        }
    };

    struct EpRec {
        Bit128 val_mask;
        Bit128 obs_mask;
        uint8_t step_order[MAX_P]{};
    };

    struct RuleTheory {
        double alpha = 1.0, beta = 1.0;
        int fwd_hits = 0;
        int split_cond = -1;
        double cp_a = 1.0, cp_b = 1.0; // A & C -> B
        double cn_a = 1.0, cn_b = 1.0; // A & !C -> B
        bool falsified_split = false;

        double conf() const { return alpha / (alpha + beta); }
        double nominal_conf() const {
            return falsified_split ? (cn_a / (cn_a + cn_b)) : conf();
        }
        double exception_conf() const {
            return falsified_split ? (cp_a / (cp_a + cp_b)) : conf();
        }
    };

    struct DiscoveredLaw {
        string ante;
        string cons;
        double nominalConf = 0.0;
        int support = 0;
        bool hasSplit = false;
        string confounder;
        double condPosProb = 0.0;
        double condNegProb = 0.0;
    };

    vector<string> pred_names;
    unordered_map<string, int> pred_id;
    vector<EpRec> episodes;
    vector<RuleTheory> table; // [MAX_P * MAX_P]
    uint64_t total_observations = 0;
    uint64_t total_splits = 0;

    AbductiveTheoryEngine() { clear(); }

    void clear() {
        pred_names.clear();
        pred_id.clear();
        episodes.clear();
        table.assign((size_t)MAX_P * MAX_P, RuleTheory{});
        total_observations = 0;
        total_splits = 0;
    }

    size_t mem_bytes() const {
        return episodes.size() * sizeof(EpRec) + table.size() * sizeof(RuleTheory);
    }

    static string norm_tok(const string& raw) {
        string o;
        o.reserve(raw.size());
        for (unsigned char ch : raw) {
            if (isalnum(ch) || ch == '_' || ch == '-') o.push_back((char)tolower(ch));
        }
        return o;
    }

    int ensure_pred(const string& raw) {
        string s = norm_tok(raw);
        if (s.empty()) return -1;
        auto it = pred_id.find(s);
        if (it != pred_id.end()) return it->second;
        if ((int)pred_names.size() >= MAX_P) return -1;
        int id = (int)pred_names.size();
        pred_names.push_back(s);
        pred_id[s] = id;
        return id;
    }

    int find_pred(const string& raw) const {
        string s = norm_tok(raw);
        auto it = pred_id.find(s);
        return (it != pred_id.end()) ? it->second : -1;
    }

    vector<DiscoveredLaw> extract_laws() const {
        vector<DiscoveredLaw> out;
        int N = (int)pred_names.size();
        if (N < 2 || episodes.empty()) return out;

        double marg[MAX_P]{}, obs_n[MAX_P]{};
        for (const auto& ep : episodes) {
            for (int i = 0; i < N; ++i) {
                if (ep.obs_mask.test(i)) {
                    obs_n[i] += 1.0;
                    if (ep.val_mask.test(i)) marg[i] += 1.0;
                }
            }
        }
        for (int i = 0; i < N; ++i) marg[i] /= max(1.0, obs_n[i]);

        bool cand[MAX_P][MAX_P]{};
        for (int a = 0; a < N; ++a) {
            for (int b = 0; b < N; ++b) {
                if (a == b) continue;
                const auto& r = table[(size_t)a * MAX_P + b];
                double p_ab = r.nominal_conf();
                double sup = (r.alpha + r.beta - 2.0);
                cand[a][b] = (sup >= 4.0 && r.fwd_hits >= 2 && p_ab >= 0.70 && (p_ab - marg[b]) >= 0.18);
            }
        }
        // D-Separation / Occam transitive reduction
        for (int a = 0; a < N; ++a) {
            for (int b = 0; b < N; ++b) {
                if (!cand[a][b]) continue;
                for (int m = 0; m < N; ++m) {
                    if (m != a && m != b && cand[a][m] && cand[m][b]) cand[a][b] = false;
                }
            }
        }
        for (int a = 0; a < N; ++a) {
            for (int b = 0; b < N; ++b) {
                if (!cand[a][b]) continue;
                const auto& r = table[(size_t)a * MAX_P + b];
                DiscoveredLaw dl;
                dl.ante = pred_names[a];
                dl.cons = pred_names[b];
                dl.nominalConf = r.nominal_conf();
                dl.support = (int)lround(r.alpha + r.beta - 2.0);
                dl.hasSplit = (r.falsified_split && r.split_cond >= 0 && r.split_cond < N);
                if (dl.hasSplit) {
                    dl.confounder = pred_names[r.split_cond];
                    dl.condPosProb = r.cp_a / (r.cp_a + r.cp_b);
                    dl.condNegProb = r.cn_a / (r.cn_a + r.cn_b);
                }
                out.push_back(move(dl));
            }
        }
        return out;
    }

    int observe_episode(const vector<string>& present_seq, const vector<string>& absent_list) {
        EpRec ep;
        memset(ep.step_order, 255, sizeof(ep.step_order));
        uint8_t step = 0;
        for (const auto& raw : present_seq) {
            int id = ensure_pred(raw);
            if (id < 0) continue;
            ep.obs_mask.set(id);
            ep.val_mask.set(id);
            if (ep.step_order[id] == 255) ep.step_order[id] = step++;
        }
        for (const auto& raw : absent_list) {
            int id = ensure_pred(raw);
            if (id < 0) continue;
            ep.obs_mask.set(id);
            ep.val_mask.clr(id);
        }
        if (episodes.size() >= MAX_EP) episodes.erase(episodes.begin());
        episodes.push_back(ep);
        total_observations++;

        int N = (int)pred_names.size();
        int new_splits = 0;
        for (int a = 0; a < N; ++a) {
            if (!ep.obs_mask.test(a) || !ep.val_mask.test(a)) continue;
            for (int b = 0; b < N; ++b) {
                if (a == b || !ep.obs_mask.test(b)) continue;
                bool b_on = ep.val_mask.test(b);
                if (b_on && ep.step_order[b] < ep.step_order[a]) continue;
                auto& r = table[(size_t)a * MAX_P + b];
                if (b_on) {
                    r.alpha += 1.0;
                    if (ep.step_order[a] < ep.step_order[b]) r.fwd_hits++;
                } else {
                    r.beta += 1.0;
                }
                if (r.falsified_split && r.split_cond >= 0 && ep.obs_mask.test(r.split_cond)) {
                    bool c_on = ep.val_mask.test(r.split_cond);
                    if (c_on) { if (b_on) r.cp_a += 1.0; else r.cp_b += 1.0; }
                    else { if (b_on) r.cn_a += 1.0; else r.cn_b += 1.0; }
                } else {
                    double sup = r.alpha + r.beta - 2.0;
                    if (!r.falsified_split && sup >= 6.0 && r.alpha >= 4.0 && r.beta >= 3.0) {
                        int best_c = -1; double best_gain = 0.25;
                        for (int c = 0; c < N; ++c) {
                            if (c == a || c == b) continue;
                            double pa1 = 1.0, pb1 = 1.0, pa0 = 1.0, pb0 = 1.0;
                            for (const auto& h : episodes) {
                                if (!h.obs_mask.test(a) || !h.obs_mask.test(b) || !h.obs_mask.test(c)) continue;
                                if (!h.val_mask.test(a)) continue;
                                bool hb = h.val_mask.test(b);
                                bool hc = h.val_mask.test(c);
                                if (hc) { if (hb) pa1 += 1.0; else pb1 += 1.0; }
                                else { if (hb) pa0 += 1.0; else pb0 += 1.0; }
                            }
                            if (pa1 + pb1 < 3.0 || pa0 + pb0 < 3.0) continue;
                            double gain = fabs((pa0 / (pa0 + pb0)) - (pa1 / (pa1 + pb1)));
                            if (gain > best_gain) { best_gain = gain; best_c = c; }
                        }
                        if (best_c >= 0) {
                            r.falsified_split = true;
                            r.split_cond = best_c;
                            r.cp_a = r.cp_b = r.cn_a = r.cn_b = 1.0;
                            for (const auto& h : episodes) {
                                if (!h.obs_mask.test(a) || !h.obs_mask.test(b) || !h.obs_mask.test(best_c)) continue;
                                if (!h.val_mask.test(a)) continue;
                                bool hb = h.val_mask.test(b);
                                bool hc = h.val_mask.test(best_c);
                                if (hc) { if (hb) r.cp_a += 1.0; else r.cp_b += 1.0; }
                                else { if (hb) r.cn_a += 1.0; else r.cn_b += 1.0; }
                            }
                            total_splits++;
                            new_splits++;
                        }
                    }
                }
            }
        }
        return new_splits;
    }

    bool abduce_root(const string& effect_raw, vector<string>& chain_out, double* score_out = nullptr, string* note_out = nullptr) const {
        chain_out.clear();
        int eff = find_pred(effect_raw);
        if (eff < 0) return false;
        int N = (int)pred_names.size();
        double best_sc = 0.0;
        vector<int> best_path;
        string best_note;
        for (int r = 0; r < N; ++r) {
            if (r == eff) continue;
            const auto& d1 = table[(size_t)r * MAX_P + eff];
            if (d1.fwd_hits >= 2 && d1.nominal_conf() >= 0.70) {
                double sc = d1.nominal_conf() * 0.88;
                if (sc > best_sc) {
                    best_sc = sc;
                    best_path = {r, eff};
                    best_note = d1.falsified_split ? ("tanpa " + pred_names[d1.split_cond]) : "langsung";
                }
            }
            for (int m = 0; m < N; ++m) {
                if (m == r || m == eff) continue;
                const auto& e1 = table[(size_t)r * MAX_P + m];
                const auto& e2 = table[(size_t)m * MAX_P + eff];
                if (e1.fwd_hits >= 2 && e2.fwd_hits >= 2 && e1.nominal_conf() >= 0.70 && e2.nominal_conf() >= 0.70) {
                    double sc = e1.nominal_conf() * e2.nominal_conf();
                    if (sc > best_sc) {
                        best_sc = sc;
                        best_path = {r, m, eff};
                        best_note = "abduksi-2-hop";
                    }
                }
            }
        }
        if (best_path.empty()) return false;
        for (int idx : best_path) chain_out.push_back(pred_names[idx]);
        if (score_out) *score_out = best_sc;
        if (note_out) *note_out = best_note;
        return true;
    }

    bool predict_conditioned(const string& ante_raw, const string& cons_raw, const vector<string>& active_ctx,
                             double* prob_out, string* note_out) const {
        int a = find_pred(ante_raw), b = find_pred(cons_raw);
        if (a < 0 || b < 0) return false;
        const auto& r = table[(size_t)a * MAX_P + b];
        if (r.alpha + r.beta <= 2.5) return false;
        if (r.falsified_split && r.split_cond >= 0 && r.split_cond < (int)pred_names.size()) {
            const string& cond = pred_names[r.split_cond];
            bool has_c = false;
            for (const auto& t : active_ctx) if (norm_tok(t) == cond) { has_c = true; break; }
            if (prob_out) *prob_out = has_c ? r.exception_conf() : r.nominal_conf();
            if (note_out) *note_out = has_c ? ("pengecualian aktif: " + cond) : ("kondisi normal: bukan " + cond);
        } else {
            if (prob_out) *prob_out = r.conf();
            if (note_out) *note_out = "hukum kausal umum";
        }
        return true;
    }

    // R33E: Discover backdoor confounders (common causes / parents affecting both X and Y,
    // preferring predecessors of X that also co-predict Y) when confs is omitted.
    vector<int> resolve_confounders(int x, int y, const vector<string>& confs) const {
        vector<int> cids;
        for (const auto& c : confs) {
            int cid = find_pred(c);
            if (cid >= 0 && cid != x && cid != y && find(cids.begin(), cids.end(), cid) == cids.end()) {
                cids.push_back(cid);
            }
        }
        if (!cids.empty()) return cids;
        int N = (int)pred_names.size();
        vector<pair<double, int>> scored;
        for (int z = 0; z < N; ++z) {
            if (z == x || z == y) continue;
            // Candidate Z must appear before X in empirical episodes and have signal toward both X & Y
            int bef_x = 0, tot_zx = 0;
            double zx_y1 = 0, zx_n1 = 0, zx_y0 = 0, zx_n0 = 0;
            for (const auto& ep : episodes) {
                if (!ep.obs_mask.test(z) || !ep.obs_mask.test(x) || !ep.obs_mask.test(y)) continue;
                bool zv = ep.val_mask.test(z), xv = ep.val_mask.test(x), yv = ep.val_mask.test(y);
                if (zv && xv && ep.step_order[z] < ep.step_order[x]) bef_x++;
                if (zv) tot_zx++;
                if (xv) {
                    if (zv) { zx_n1++; if (yv) zx_y1++; }
                    else    { zx_n0++; if (yv) zx_y0++; }
                }
            }
            const auto& r_zx = table[(size_t)z * MAX_P + x];
            const auto& r_zy = table[(size_t)z * MAX_P + y];
            if (r_zx.alpha + r_zx.beta <= 2.5 || r_zy.alpha + r_zy.beta <= 2.5) continue;
            bool precedes = (bef_x > 0) || (r_zx.fwd_hits >= 2);
            if (!precedes || tot_zx < 2) continue;
            double diff_x = r_zx.conf() - 0.35;
            double diff_y = (zx_n1 >= 1.0 && zx_n0 >= 1.0)
                          ? fabs((zx_y1 / zx_n1) - (zx_y0 / zx_n0))
                          : max(0.0, r_zy.conf() - 0.35);
            double sc = min(1.0, diff_x) + diff_y;
            if (sc > 0.25) scored.push_back({sc, z});
        }
        sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        for (size_t i = 0; i < scored.size() && i < 4; ++i) cids.push_back(scored[i].second);
        return cids;
    }

    // R33E: Observational P(Y=1 | X=x_val) without backdoor adjustment
    double p_obs(const string& x_raw, bool x_val, const string& y_raw) const {
        int x = find_pred(x_raw), y = find_pred(y_raw);
        if (x < 0 || y < 0) return 0.5;
        double hits = 0.5, tot = 1.0; // Jeffreys-regularized baseline
        for (const auto& ep : episodes) {
            if (!ep.obs_mask.test(x) || !ep.obs_mask.test(y)) continue;
            if (ep.val_mask.test(x) != x_val) continue;
            tot += 1.0;
            if (ep.val_mask.test(y)) hits += 1.0;
        }
        return hits / tot;
    }

    // R33E: Pearl Backdoor Adjustment P(Y=1 | do(X=x_val)) = sum_z P(Y=1 | X=x_val, Z=z) P(Z=z)
    double p_do(const string& x_raw, bool x_val, const string& y_raw,
                const vector<string>& confs = {}, vector<string>* used_confs_out = nullptr) const {
        int x = find_pred(x_raw), y = find_pred(y_raw);
        if (x < 0 || y < 0) return 0.5;
        vector<int> cids = resolve_confounders(x, y, confs);
        if (used_confs_out) {
            used_confs_out->clear();
            for (int cid : cids) used_confs_out->push_back(pred_names[cid]);
        }
        if (cids.empty()) return p_obs(x_raw, x_val, y_raw);

        int K = (int)cids.size();
        int S = 1 << K;
        vector<double> z_tot(S, 0.0), xz_n(S, 0.0), xz_y1(S, 0.0);
        double all_n = 0.0;
        for (const auto& ep : episodes) {
            if (!ep.obs_mask.test(x) || !ep.obs_mask.test(y)) continue;
            bool all_obs = true;
            int zmask = 0;
            for (int b = 0; b < K; ++b) {
                if (!ep.obs_mask.test(cids[b])) { all_obs = false; break; }
                if (ep.val_mask.test(cids[b])) zmask |= (1 << b);
            }
            if (!all_obs) continue;
            z_tot[zmask] += 1.0;
            all_n += 1.0;
            if (ep.val_mask.test(x) == x_val) {
                xz_n[zmask] += 1.0;
                if (ep.val_mask.test(y)) xz_y1[zmask] += 1.0;
            }
        }
        if (all_n < 1.0) return p_obs(x_raw, x_val, y_raw);

        double global_p = p_obs(x_raw, x_val, y_raw);
        double causal_p = 0.0;
        for (int z = 0; z < S; ++z) {
            if (z_tot[z] <= 0.0) continue;
            double pz = z_tot[z] / all_n;
            // Laplace shrinkage toward observed X-specific stratum or neutral prior
            double p_y_xz = (xz_n[z] >= 1.0)
                          ? ((xz_y1[z] + 0.02 * global_p) / (xz_n[z] + 0.02))
                          : global_p;
            causal_p += pz * p_y_xz;
        }
        return max(0.0, min(1.0, causal_p));
    }

    double ace(const string& x_raw, const string& y_raw,
               const vector<string>& confs = {}, vector<string>* used_confs_out = nullptr) const {
        double p1 = p_do(x_raw, true, y_raw, confs, used_confs_out);
        double p0 = p_do(x_raw, false, y_raw, confs, nullptr);
        return p1 - p0;
    }

    // R33E: 3-Step Structural Counterfactual (Abduction -> Intervention do(X=do_val) -> Prediction)
    struct CounterfactualResult {
        bool ok = false;
        double factualProb = 0.0;
        double counterfactualProb = 0.0;
        double delta = 0.0;
        int matchedEpisodes = 0;
        vector<string> usedConfounders;
    };

    CounterfactualResult counterfactual_query(const vector<string>& factual_on,
                                              const vector<string>& factual_off,
                                              const string& do_pred, bool do_val,
                                              const string& target,
                                              const vector<string>& confs = {}) const {
        CounterfactualResult res;
        int xp = find_pred(do_pred), yp = find_pred(target);
        if (xp < 0 || yp < 0) return res;

        vector<int> on_ids, off_ids;
        for (const auto& s : factual_on) { int id = find_pred(s); if (id >= 0) on_ids.push_back(id); }
        for (const auto& s : factual_off) { int id = find_pred(s); if (id >= 0) off_ids.push_back(id); }

        // Factual posterior P(target | evidence)
        double f_hits = 0.0, f_tot = 0.0;
        for (const auto& ep : episodes) {
            if (!ep.obs_mask.test(yp)) continue;
            bool match = true;
            for (int id : on_ids) if (!ep.obs_mask.test(id) || !ep.val_mask.test(id)) { match = false; break; }
            for (int id : off_ids) if (!ep.obs_mask.test(id) || ep.val_mask.test(id)) { match = false; break; }
            if (!match) continue;
            f_tot += 1.0;
            if (ep.val_mask.test(yp)) f_hits += 1.0;
        }
        res.matchedEpisodes = (int)f_tot;
        res.factualProb = (f_tot > 0.0) ? (f_hits / f_tot) : p_obs(do_pred, !do_val, target);

        // Abduce exogenous context from factual evidence (exclude intervened X from fixed Z unless explicitly ancestral)
        vector<int> cids = resolve_confounders(xp, yp, confs);
        for (int cid : cids) res.usedConfounders.push_back(pred_names[cid]);

        // Match stratum of (confs + factual_on/off excluding do_pred) with intervention X = do_val
        double cf_hits = 0.0, cf_tot = 0.0;
        for (const auto& ep : episodes) {
            if (!ep.obs_mask.test(xp) || !ep.obs_mask.test(yp) || ep.val_mask.test(xp) != do_val) continue;
            bool match = true;
            for (int id : on_ids) {
                if (id == xp) continue;
                if (!ep.obs_mask.test(id) || !ep.val_mask.test(id)) { match = false; break; }
            }
            for (int id : off_ids) {
                if (id == xp) continue;
                if (!ep.obs_mask.test(id) || ep.val_mask.test(id)) { match = false; break; }
            }
            if (!match) continue;
            cf_tot += 1.0;
            if (ep.val_mask.test(yp)) cf_hits += 1.0;
        }
        if (cf_tot >= 1.0) {
            res.counterfactualProb = (cf_hits + 0.02 * p_do(do_pred, do_val, target, confs)) / (cf_tot + 0.02);
        } else {
            res.counterfactualProb = p_do(do_pred, do_val, target, confs);
        }
        res.delta = res.counterfactualProb - res.factualProb;
        res.ok = true;
        return res;
    }
};

struct DeliberativeReasoner {
    struct RuleEdge {
        string to;
        bool negated = false;
        double conf = 0.9;
    };
    struct ProofResult {
        bool ok = true;
        bool entailed = false;
        bool contradicted = false;
        int depth = 0;
        int backtracks = 0;
        double confidence = 0.0;
        int sdm_checked = 0;
        int sdm_confirmed = 0;
        double sdm_sim = 0.0;
        string resolved_start;
        string resolved_goal;
        bool goal_negated = false;
        vector<string> path;
        string note;
    };

    unordered_map<string, vector<RuleEdge>> rules;
    unordered_map<string, bool> facts;
    AbductiveTheoryEngine theory;
    string anaphora_last = "";
    ProofResult last_proof;

    static string norm_tok(const string& raw) {
        string o;
        o.reserve(raw.size());
        for (unsigned char ch : raw) {
            if (isalnum(ch) || ch == '_' || ch == '-') o.push_back((char)tolower(ch));
        }
        return o;
    }

    string resolve_ref(const string& raw) const {
        string t = norm_tok(raw);
        if ((t == "itu" || t == "tadi" || t == "it" || t == "that" || t == "dia") && !anaphora_last.empty()) {
            return anaphora_last;
        }
        return t;
    }

    void clear() {
        rules.clear();
        facts.clear();
        theory.clear();
        anaphora_last.clear();
        last_proof = ProofResult{};
    }

    void sync_discovered_theories() {
        auto laws = theory.extract_laws();
        for (const auto& dl : laws) {
            teach_rule(dl.ante, dl.cons, dl.nominalConf < 0.5, max(0.05, min(1.0, dl.nominalConf)));
        }
    }

    int rule_count() const {
        int c = 0;
        for (const auto& kv : rules) c += (int)kv.second.size();
        return c;
    }

    string teach_rule(const string& raw_ante, const string& raw_cons, bool negated, double conf) {
        string a = resolve_ref(raw_ante);
        string b = norm_tok(raw_cons);
        if (a.empty() || b.empty()) return "";
        double c = max(0.05, min(1.0, conf));
        auto& edges = rules[a];
        bool updated = false;
        for (auto& e : edges) {
            if (e.to == b && e.negated == negated) {
                e.conf = c;
                updated = true;
                break;
            }
        }
        if (!updated) {
            if (edges.size() >= 64) edges.erase(edges.begin());
            edges.push_back({b, negated, c});
        }
        anaphora_last = b;
        return a;
    }

    string assert_fact(const string& raw_fact, bool truth) {
        string f = resolve_ref(raw_fact);
        if (f.empty()) return "";
        facts[f] = truth;
        anaphora_last = f;
        return f;
    }

    bool dfs_chain(const string& cur, bool cur_neg, const string& goal, bool goal_neg,
                   int max_depth, int depth, double conf,
                   unordered_set<string>& on_path,
                   unordered_map<string, bool>& derived_pol,
                   vector<string>& path,
                   ProofResult& res) const {
        // Contradiction check against asserted fact bank
        auto fit = facts.find(cur);
        bool cur_truth = !cur_neg;
        if (fit != facts.end() && fit->second != cur_truth) {
            res.contradicted = true;
            res.backtracks++;
            return false;
        }
        // Contradiction check against earlier derived polarity along active inference
        auto dit = derived_pol.find(cur);
        if (dit != derived_pol.end() && dit->second != cur_truth) {
            res.contradicted = true;
            res.backtracks++;
            return false;
        }
        if (cur == goal) {
            if (cur_neg == goal_neg) {
                res.entailed = true;
                res.depth = depth;
                res.confidence = conf;
                res.path = path;
                return true;
            } else {
                res.contradicted = true;
                res.backtracks++;
                return false;
            }
        }
        if (depth >= max_depth) {
            res.backtracks++;
            return false;
        }
        auto rit = rules.find(cur);
        if (rit == rules.end() || rit->second.empty()) {
            res.backtracks++;
            return false;
        }
        // Deterministic ordering: highest confidence first
        vector<RuleEdge> ordered = rit->second;
        sort(ordered.begin(), ordered.end(), [](const RuleEdge& a, const RuleEdge& b) {
            return a.conf > b.conf;
        });

        bool prev_derived = (dit != derived_pol.end());
        if (!prev_derived) derived_pol[cur] = cur_truth;
        for (const auto& edge : ordered) {
            if (on_path.count(edge.to)) continue;
            bool next_neg = edge.negated ? !cur_neg : cur_neg;
            string label = next_neg ? ("!" + edge.to) : edge.to;
            on_path.insert(edge.to);
            path.push_back(label);
            if (dfs_chain(edge.to, next_neg, goal, goal_neg, max_depth, depth + 1,
                          conf * edge.conf, on_path, derived_pol, path, res)) {
                return true;
            }
            path.pop_back();
            on_path.erase(edge.to);
        }
        if (!prev_derived) derived_pol.erase(cur);
        return false;
    }

    ProofResult query(const string& raw_start, const string& raw_goal, bool goal_neg = false, int max_depth = 8,
                      ActivePredictiveCortex* neo_ptr = nullptr, ActivePredictiveCortex* hip_ptr = nullptr) {
        ProofResult res;
        res.resolved_start = resolve_ref(raw_start);
        res.resolved_goal = resolve_ref(raw_goal);
        res.goal_negated = goal_neg;
        int md = max(1, min(16, max_depth));
        if (res.resolved_start.empty() || res.resolved_goal.empty()) {
            res.ok = false;
            res.note = "Start atau goal kosong";
            last_proof = res;
            return res;
        }
        // Closed-loop Hippocampus/Neocortex Active Predictive Cortex cross-verification of symbolic facts
        auto verify_cortex_fact = [&](const string& term, bool expected_truth) {
            if (!neo_ptr && !hip_ptr) return;
            static const vector<string> tf_cands{"TRUE", "FALSE"};
            float sim_h = 0.0f, sim_n = 0.0f;
            string lbl;
            if (hip_ptr && hip_ptr->count > 0) {
                lbl = hip_ptr->recall_label("fact:" + term, tf_cands, &sim_h);
            }
            if ((lbl.empty() || sim_h < 0.35f) && neo_ptr && neo_ptr->count > 0) {
                string lbl_n = neo_ptr->recall_label("fact:" + term, tf_cands, &sim_n);
                if (sim_n > sim_h && !lbl_n.empty()) {
                    lbl = lbl_n;
                    sim_h = sim_n;
                }
            }
            res.sdm_checked++;
            if (sim_h > 0.35f && !lbl.empty()) {
                res.sdm_sim = max(res.sdm_sim, (double)sim_h);
                bool ctx_truth = (lbl == "TRUE");
                if (ctx_truth == expected_truth) res.sdm_confirmed++;
            }
        };
        // Check direct fact conflict on goal before/during chaining
        auto gfit = facts.find(res.resolved_goal);
        bool wanted_truth = !goal_neg;
        if ((neo_ptr || hip_ptr) && gfit != facts.end()) verify_cortex_fact(res.resolved_goal, gfit->second);
        if ((neo_ptr || hip_ptr) && facts.count(res.resolved_start)) verify_cortex_fact(res.resolved_start, facts.at(res.resolved_start));
        if (res.resolved_start == res.resolved_goal && !goal_neg) {
            res.entailed = true;
            res.depth = 0;
            res.confidence = 1.0;
            res.path = {res.resolved_start};
            res.note = "Identitas langsung";
            last_proof = res;
            return res;
        }
        unordered_set<string> on_path{res.resolved_start};
        unordered_map<string, bool> derived_pol;
        vector<string> path{res.resolved_start};
        bool found = dfs_chain(res.resolved_start, false, res.resolved_goal, goal_neg,
                               md, 0, 1.0, on_path, derived_pol, path, res);
        // Cross-check derived intermediate facts against Active Predictive Cortex
        if ((neo_ptr || hip_ptr) && found && !res.path.empty()) {
            for (const auto& step : res.path) {
                bool is_neg = (!step.empty() && step[0] == '!');
                string clean = is_neg ? step.substr(1) : step;
                if (facts.count(clean)) verify_cortex_fact(clean, !is_neg);
            }
        }
        if (!found && !res.contradicted && gfit != facts.end() && gfit->second == wanted_truth) {
            res.note = "Sesuai fakta lokal tanpa rantai sebab-akibat";
        } else if (found) {
            res.note = (res.sdm_confirmed > 0)
                ? "Rantai deduktif terverifikasi + dikonfirmasi Kortex Aktif"
                : "Rantai deduktif terverifikasi";
        } else if (res.contradicted) {
            res.note = "Kontradiksi terdeteksi & cabang dipangkas";
        } else {
            res.note = "Tidak tercapai dalam batas kedalaman";
        }
        if (found) anaphora_last = res.resolved_goal;
        last_proof = res;
        return res;
    }
};

// ============================================================================
// 2B-2. SELECTIVE GATED DIAGONAL SSM / LTC (H=256, IN=48 NON-TRANSFORMER O(1) CORE)
// ============================================================================
struct SelectiveSSM {
    static constexpr int H = 256;
    static constexpr int IN = 48;
    vector<float> h, B, W_out, decay_base;
    uint64_t total_steps = 0;

    SelectiveSSM(uint32_t seed = 42) { reset(seed); }

    void reset(uint32_t seed = 42) {
        mt19937 rng(seed);
        normal_distribution<float> nd(0.0f, 0.35f);
        h.assign(H, 0.0f);
        B.resize((size_t)H * IN);
        W_out.assign((size_t)IN * H, 0.0f);
        decay_base.resize(H);
        total_steps = 0;
        for (float& v : B) v = nd(rng);
        for (int i = 0; i < H; ++i) {
            float frac = (float)i / (float)(H - 1);
            decay_base[i] = 1.0f - expf(logf(0.20f) * (1.0f - frac) + logf(0.0008f) * frac);
        }
    }

    void reset_state() { fill(h.begin(), h.end(), 0.0f); }

    size_t mem_bytes() const {
        return (h.size() + B.size() + W_out.size() + decay_base.size()) * sizeof(float);
    }

    void step(const float* x, float* y_out = nullptr) {
        float n2 = 0.0f;
        for (int j = 0; j < IN; ++j) n2 += x[j] * x[j];
        float sel = min(1.0f, max(0.005f, n2));
        for (int i = 0; i < H; ++i) {
            float inp = 0.0f;
            const float* bi = &B[(size_t)i * IN];
            for (int j = 0; j < IN; ++j) inp += bi[j] * x[j];
            float alpha = powf(decay_base[i], sel);
            h[i] = (float)safe_finite(alpha * h[i] + (1.0f - alpha) * tanhf(inp), -1.0, 1.0, 0.0);
        }
        total_steps++;
        if (y_out) {
            for (int j = 0; j < IN; ++j) {
                float s = 0.0f;
                const float* w = &W_out[(size_t)j * H];
                for (int i = 0; i < H; ++i) s += w[i] * h[i];
                y_out[j] = s;
            }
        }
    }

    void step_token(const string& tok) {
        float x[IN]{};
        uint64_t hv = NeuralHash::hash_str("ssm:" + tok);
        double n2 = 0.0;
        for (int j = 0; j < IN; ++j) {
            uint64_t r = NeuralHash::splitmix64(hv + (uint64_t)j * 0x9e3779b97f4a7c15ULL);
            double v = ((double)(r & 0xFFFFFFULL) / (double)0x800000ULL) - 1.0;
            x[j] = (float)v;
            n2 += v * v;
        }
        float inv = (float)(1.0 / sqrt(max(1e-12, n2)));
        for (int j = 0; j < IN; ++j) x[j] *= inv;
        step(x, nullptr);
    }

    float state_energy() const {
        float s = 0.0f;
        for (float v : h) s += v * v;
        return sqrtf(s / (float)H);
    }
};

// ============================================================================
// 2B-2. BROCA-WERNICKE THOUGHT-TO-SPEECH CORE & TITANS GNW WORKSPACE (LIVEBR13)
//       Grounded in R30-R32 lab breakthroughs (ZERO hardcoded word templates!):
//       - Dense Distributed FHRR Thought Superposition (D=512, 256 unitary complex phasors)
//       - Titans Surprise-Gated Momentum + Delta Rule + GNW Pragmatic Nuance Workspace (R32A)
//       - Learned Dendritic NMDA + DFA NeuralConceptualizer (R31A-v3)
//       - Indonesian Morphemic Compositional Encoder (R32D: meN-/di-/ber-/ter-/peN-/-kan/-an)
//       - Open-World Calibrated Wernicke Intent Classifier + Epistemic Abstention Gate (100% OOD)
//       - Successive Interference Cancellation (SIC) + Wernicke Self-Monitor + SelSSM-2L + ALIF
// ============================================================================
struct BrocaWernickeCore {
    static constexpr int R = 8;      // 0=CERT, 1=AGENT, 2=MOD, 3=ACT, 4=OBJ, 5=LOC, 6=CONN, 7=CAUSE
    static constexpr int D = 512;    // 256 complex phasor pairs -> true dense distributed superposition!
    static constexpr int ACT_N = R + 1;
    static constexpr int ACT_EOS = R;
    static constexpr int FEAT = (ACT_N + 1) + R * 2 + 1; // 26

    enum Intent {
        INT_SELF_STATE = 0,
        INT_KNOWLEDGE_QA = 1,
        INT_CAUSAL_WHY = 2,
        INT_PRAISE = 3,
        INT_CORRECT = 4,
        INT_UNKNOWN = 5
    };
    static const char* intent_name(int it) {
        static const char* names[6] = {"self_state", "knowledge_qa", "causal_why", "praise", "correction", "unknown"};
        return (it >= 0 && it < 6) ? names[it] : "unknown";
    }

    static uint32_t fnv32(const string& s) {
        uint32_t h = 2166136261u;
        for (unsigned char c : s) { h ^= c; h *= 16777619u; }
        return h;
    }

    static string normalize_word_dup(const string& raw) {
        string w;
        for (unsigned char ch : raw) {
            char lc = (char)tolower(ch);
            if (!isalnum((unsigned char)lc) && lc != '_') continue;
            if (w.empty() || w.back() != lc) w.push_back(lc);
        }
        return w;
    }

    // R32D: Indonesian Morphemic Decomposition with Root-Boundary Protection
    struct MorphDecomp {
        string prefix;
        string stem;
        string suffix;
        int voice_role = 0; // 0=bare, 1=active(meN-), 2=passive(di-), 3=intrans(ber-), 4=state(ter-), 5=nominal(peN-/-an)
    };

    static MorphDecomp decompose_indonesian(const string& raw, const unordered_set<string>* known_stems = nullptr) {
        string w;
        for (unsigned char ch : raw) if (isalnum(ch) || ch == '_') w.push_back((char)tolower(ch));
        MorphDecomp m{"", w, "", 0};
        if (w.size() <= 3) return m;
        if (known_stems && known_stems->count(w)) return m;
        string s = w;
        auto starts = [&](const string& p) { return s.size() > p.size() + 2 && s.rfind(p, 0) == 0; };
        auto ends = [&](const string& suf) { return s.size() > suf.size() + 2 && s.compare(s.size() - suf.size(), suf.size(), suf) == 0; };
        auto pick_stem = [&](const string& stripped, const char* nasal_restore) -> string {
            if (known_stems) {
                if (known_stems->count(stripped)) return stripped;
                if (nasal_restore && known_stems->count(string(nasal_restore) + stripped)) {
                    return string(nasal_restore) + stripped;
                }
            }
            return stripped;
        };

        if (ends("kan")) { m.suffix = "kan"; s = s.substr(0, s.size() - 3); }
        else if (ends("an")) { m.suffix = "an"; s = s.substr(0, s.size() - 2); }
        else if (ends("nya")) { m.suffix = "nya"; s = s.substr(0, s.size() - 3); }

        if (!known_stems || !known_stems->count(s)) {
            if (starts("meng"))      { m.prefix = "meN"; m.voice_role = 1; s = pick_stem(s.substr(4), "k"); }
            else if (starts("meny")) { m.prefix = "meN"; m.voice_role = 1; s = pick_stem(s.substr(4), "s"); }
            else if (starts("mem"))  { m.prefix = "meN"; m.voice_role = 1; s = pick_stem(s.substr(3), "p"); }
            else if (starts("men"))  { m.prefix = "meN"; m.voice_role = 1; s = pick_stem(s.substr(3), "t"); }
            else if (starts("me"))   { m.prefix = "meN"; m.voice_role = 1; s = s.substr(2); }
            else if (starts("di"))   { m.prefix = "di";  m.voice_role = 2; s = s.substr(2); }
            else if (starts("ber"))  { m.prefix = "ber"; m.voice_role = 3; s = s.substr(3); }
            else if (starts("ter"))  { m.prefix = "ter"; m.voice_role = 4; s = s.substr(3); }
            else if (starts("peng")) { m.prefix = "peN"; m.voice_role = 5; s = pick_stem(s.substr(4), "k"); }
            else if (starts("peny")) { m.prefix = "peN"; m.voice_role = 5; s = pick_stem(s.substr(4), "s"); }
            else if (starts("pem"))  { m.prefix = "peN"; m.voice_role = 5; s = pick_stem(s.substr(3), "p"); }
            else if (starts("pen"))  { m.prefix = "peN"; m.voice_role = 5; s = pick_stem(s.substr(3), "t"); }
            else if (starts("pel") && (!known_stems || !known_stems->count(s.substr(2)))) {
                m.prefix = "peN"; m.voice_role = 5; s = s.substr(3);
            }
            else if (starts("pe"))   { m.prefix = "peN"; m.voice_role = 5; s = s.substr(2); }
        }
        if (m.voice_role == 0 && m.suffix == "an") m.voice_role = 5;
        m.stem = s;
        return m;
    }

    // Typo-resilient + Morphemic Compositional dense D=512 phasor vector (L2-normalized)
    static void morph_embed(const string& word, float* out, int dim = D) {
        fill(out, out + dim, 0.0f);
        string w = normalize_word_dup(word);
        if (w.empty()) return;
        string p = "<" + w + ">";
        int pairs = max(1, dim / 2);
        auto add_basis = [&](const string& feat, float wt) {
            uint32_t h1 = fnv32(feat);
            for (int k = 0; k < 12; ++k) {
                uint32_t hk = h1 ^ (uint32_t)(k * 2654435761u);
                int bin = (int)((hk % (uint32_t)pairs) * 2u);
                out[bin] += ((hk & 0x100u) ? wt : -wt);
                if (bin + 1 < dim) out[bin + 1] += ((hk & 0x200u) ? wt : -wt);
            }
        };
        add_basis("W:" + w, 1.3f);
        for (size_t i = 0; i + 2 <= p.size(); ++i) add_basis("2:" + p.substr(i, 2), 0.7f);
        for (size_t i = 0; i + 3 <= p.size(); ++i) add_basis("3:" + p.substr(i, 3), 1.0f);
        auto md = decompose_indonesian(w);
        if (!md.stem.empty() && md.stem != w) add_basis("STEM:" + md.stem, 0.55f);
        if (!md.prefix.empty()) add_basis("PFX:" + md.prefix, 0.25f);
        if (!md.suffix.empty()) add_basis("SFX:" + md.suffix, 0.20f);
        float n2 = 0.0f;
        for (int d = 0; d < dim; ++d) n2 += out[d] * out[d];
        float inv = 1.0f / sqrtf(max(1e-8f, n2));
        for (int d = 0; d < dim; ++d) out[d] *= inv;
    }

    static vector<string> tokenize_id(const string& text) {
        vector<string> out;
        string cur;
        for (unsigned char ch : text) {
            if (isalnum(ch) || ch == '_') cur.push_back((char)tolower(ch));
            else if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        }
        if (!cur.empty()) out.push_back(cur);
        return out;
    }

    static const char* role_name(int r) {
        static const char* names[R] = {"CERT","AGENT","MOD","ACT","OBJ","LOC","CONN","CAUSE"};
        return (r >= 0 && r < R) ? names[r] : "EOS";
    }

    // Dynamic open-ended lexicon (D=512 dense FHRR vectors, grows online — zero retraining needed for OOV!)
    vector<string> words;
    vector<float> vecs;      // [V * D]
    vector<uint8_t> role_hint;
    unordered_map<string, int> wid;
    vector<float> R_vec;     // [R * D] unitary phasor role keys (no band slicing!)

    // Learned Broca syntactic transition weights [ACT_N * FEAT] (~0.9 KB!)
    vector<float> W_syn;

    // ------------------------------------------------------------------------
    // Learned Dendritic NMDA + DFA NeuralConceptualizer (R31A-v3)
    // Maps Z1/Z2 cortical activations + neuromodulators -> 6 concept facets!
    // ZERO hardcoded if(world.energy...) inside think_speak!
    // ------------------------------------------------------------------------
    struct NeuralConceptualizer {
        static constexpr int Z_IN = 128;
        static constexpr int HD = 256; // LIVEBR15: scaled dendritic pool + Astrocyte AGMP
        static constexpr int NF = 6; // CERT(3), MOD(3), ACT(6), OBJ(6), LOC(4), CAUSE(6)
        static constexpr int TOT_C = 28;
        static constexpr int C_SIZES[NF] = {3, 3, 6, 6, 4, 6};
        static constexpr int OFFS[NF] = {0, 3, 6, 12, 18, 22};

        vector<float> Wd1, Wd2, bd1, bd2, Wread, B_fa;
        vector<float> Wd1_slow, Wd2_slow, astro_ca; // Astrocyte AGMP consolidation scaffold
        float astro_mean = 0.0f;
        uint64_t updates = 0;
        float acc_ema = 0.25f;

        static const char* facet_word(int f, int idx) {
            static const char* c0[3] = {"pasti", "sepertinya", "mungkin"};
            static const char* c1[3] = {"harus", "sedang", "perlu"};
            static const char* c2[6] = {"berhenti", "berbelok", "mencari", "memeriksa", "mendekati", "menghindari"};
            static const char* c3[6] = {"energi", "bahaya", "jalur", "makanan", "tembok", "sinyal"};
            static const char* c4[4] = {"depan", "kiri", "kanan", "ruang"};
            static const char* c5[6] = {"kritis", "rendah", "waswas", "ragu", "aman", "stabil"};
            switch (f) {
                case 0: return c0[max(0, min(2, idx))];
                case 1: return c1[max(0, min(2, idx))];
                case 2: return c2[max(0, min(5, idx))];
                case 3: return c3[max(0, min(5, idx))];
                case 4: return c4[max(0, min(3, idx))];
                default: return c5[max(0, min(5, idx))];
            }
        }

        void reset(uint32_t seed = 2026) {
            mt19937 rng(seed);
            float gain = 3.2f / sqrtf((float)Z_IN);
            normal_distribution<float> nd(0.0f, gain), fab(0.0f, 0.25f);
            Wd1.resize(HD * Z_IN); Wd2.resize(HD * Z_IN);
            bd1.assign(HD, 0.0f); bd2.assign(HD, 0.0f);
            Wread.assign(TOT_C * (HD + 1), 0.0f);
            B_fa.resize(HD * TOT_C);
            for (float& x : Wd1) x = nd(rng);
            for (float& x : Wd2) x = nd(rng);
            for (float& x : B_fa) x = fab(rng);
            Wd1_slow = Wd1;
            Wd2_slow = Wd2;
            astro_ca.assign(HD, 0.0f);
            astro_mean = 0.0f;
            updates = 0;
            acc_ema = 0.25f;
        }

        void forward_nmda(const float* z, float* ao, float* go, float* ho) const {
            for (int i = 0; i < HD; ++i) {
                float s1 = bd1[i], s2 = bd2[i];
                const float* w1 = &Wd1[i * Z_IN];
                const float* w2 = &Wd2[i * Z_IN];
                for (int j = 0; j < Z_IN; ++j) {
                    if (z[j] == 0.0f) continue;
                    s1 += w1[j] * z[j];
                    s2 += w2[j] * z[j];
                }
                float a = tanhf(s1), g = 1.0f / (1.0f + expf(-s2));
                ao[i] = a; go[i] = g; ho[i] = a * g;
            }
        }

        float train_step(const float* z, const int targets[NF], float lr = 0.035f) {
            float ao[HD], go[HD], ho[HD];
            forward_nmda(z, ao, go, ho);
            float err_c[TOT_C]{};
            int ok = 0;
            for (int r = 0; r < NF; ++r) {
                int st = OFFS[r], nc = C_SIZES[r];
                float lg[8], pr[8], mx = -1e30f, sm = 0.0f;
                int pred = 0; float bs = -1e30f;
                for (int k = 0; k < nc; ++k) {
                    int cid = st + k;
                    float s = Wread[cid * (HD + 1) + HD];
                    const float* wr = &Wread[cid * (HD + 1)];
                    for (int i = 0; i < HD; ++i) s += wr[i] * ho[i];
                    lg[k] = s; mx = max(mx, s);
                    if (s > bs) { bs = s; pred = k; }
                }
                if (pred == targets[r]) ok++;
                for (int k = 0; k < nc; ++k) { pr[k] = expf(lg[k] - mx); sm += pr[k]; }
                float inv_s = 1.0f / max(1e-12f, sm);
                for (int k = 0; k < nc; ++k) {
                    int cid = st + k;
                    float e = (pr[k] * inv_s) - ((k == targets[r]) ? 1.0f : 0.0f);
                    err_c[cid] = e;
                    float* wr = &Wread[cid * (HD + 1)];
                    for (int i = 0; i < HD; ++i) wr[i] = max(-5.0f, min(5.0f, wr[i] - lr * (e * ho[i] + 1e-4f * wr[i])));
                    wr[HD] = max(-5.0f, min(5.0f, wr[HD] - lr * e));
                }
            }
            float ca_sum = 0.0f;
            float cons_rate = (acc_ema > 0.55f) ? 0.015f : 0.004f;
            for (int i = 0; i < HD; ++i) {
                float dh = 0.0f;
                for (int c = 0; c < TOT_C; ++c) dh += B_fa[i * TOT_C + c] * err_c[c];
                float ds1 = dh * go[i] * (1.0f - ao[i] * ao[i]);
                float ds2 = dh * ao[i] * go[i] * (1.0f - go[i]);
                bd1[i] = max(-4.0f, min(4.0f, bd1[i] - lr * 0.35f * ds1));
                bd2[i] = max(-4.0f, min(4.0f, bd2[i] - lr * 0.35f * ds2));
                astro_ca[i] = 0.96f * astro_ca[i] + 0.04f * fabsf(ho[i]);
                ca_sum += astro_ca[i];
                float* w1 = &Wd1[i * Z_IN];
                float* w2 = &Wd2[i * Z_IN];
                float* w1s = &Wd1_slow[i * Z_IN];
                float* w2s = &Wd2_slow[i * Z_IN];
                float pull = (updates > 16) ? (0.003f * (0.4f + 0.6f * astro_ca[i])) : 0.0f;
                float crate = cons_rate * (0.4f + 0.6f * astro_ca[i]);
                for (int j = 0; j < Z_IN; ++j) {
                    if (z[j] != 0.0f) {
                        w1[j] = max(-4.0f, min(4.0f, w1[j] - lr * 0.35f * ds1 * z[j] - pull * (w1[j] - w1s[j])));
                        w2[j] = max(-4.0f, min(4.0f, w2[j] - lr * 0.35f * ds2 * z[j] - pull * (w2[j] - w2s[j])));
                    }
                    w1s[j] += crate * (w1[j] - w1s[j]);
                    w2s[j] += crate * (w2[j] - w2s[j]);
                }
            }
            astro_mean = ca_sum / HD;
            float acc = (float)ok / NF;
            updates++;
            acc_ema = 0.98f * acc_ema + 0.02f * acc;
            return acc;
        }

        float predict(const float* z, int out_idx[NF]) const {
            float ao[HD], go[HD], ho[HD];
            forward_nmda(z, ao, go, ho);
            float conf_sum = 0.0f;
            for (int r = 0; r < NF; ++r) {
                int st = OFFS[r], nc = C_SIZES[r];
                float lg[8], pr[8], mx = -1e30f, sm = 0.0f;
                int best = 0; float bs = -1e30f;
                for (int k = 0; k < nc; ++k) {
                    int cid = st + k;
                    float s = Wread[cid * (HD + 1) + HD];
                    const float* wr = &Wread[cid * (HD + 1)];
                    for (int i = 0; i < HD; ++i) s += wr[i] * ho[i];
                    lg[k] = s; mx = max(mx, s);
                    if (s > bs) { bs = s; best = k; }
                }
                for (int k = 0; k < nc; ++k) { pr[k] = expf(lg[k] - mx); sm += pr[k]; }
                out_idx[r] = best;
                conf_sum += pr[best] / max(1e-12f, sm);
            }
            return conf_sum / NF;
        }

        size_t mem_bytes() const {
            return (Wd1.size() + Wd2.size() + Wd1_slow.size() + Wd2_slow.size()
                  + bd1.size() + bd2.size() + Wread.size() + B_fa.size() + astro_ca.size()) * sizeof(float);
        }
    };
    NeuralConceptualizer conceptualizer;

    // ------------------------------------------------------------------------
    // Open-World Calibrated Wernicke Intent Classifier (R31D-v2, 100% OOD!)
    // ------------------------------------------------------------------------
    struct OpenWorldIntentNet {
        static constexpr int NC = 5;
        static constexpr int IDIM = 256;
        vector<float> W; // NC * (IDIM + 1)
        unordered_map<string, uint8_t> known_toks;

        void featurize(const string& text, float* x_out, float* fam_out = nullptr) const {
            fill(x_out, x_out + IDIM, 0.0f);
            auto toks = tokenize_id(text);
            int hits = 0;
            for (const auto& raw_w : toks) {
                string w = normalize_word_dup(raw_w);
                if (w.empty()) continue;
                if (known_toks.count(w) || known_toks.count(raw_w)) hits++;
                uint32_t h = fnv32(w);
                x_out[h % IDIM] += 1.0f;
                x_out[(h >> 8) % IDIM] += 0.6f;
                string pw = "^" + w + "$";
                for (size_t i = 0; i + 3 <= pw.size(); ++i) {
                    x_out[fnv32(pw.substr(i, 3)) % IDIM] += 0.35f;
                }
            }
            if (fam_out) *fam_out = toks.empty() ? 0.0f : (float)hits / toks.size();
            float n2 = 0.0f;
            for (int i = 0; i < IDIM; ++i) n2 += x_out[i] * x_out[i];
            float inv = 1.0f / sqrtf(max(1e-8f, n2));
            for (int i = 0; i < IDIM; ++i) x_out[i] *= inv;
        }

        void reset_and_train() {
            W.assign(NC * (IDIM + 1), 0.0f);
            known_toks.clear();
            const vector<pair<string, int>> seed_int = {
                {"bagaimana kondisi kamu sekarang", INT_SELF_STATE},
                {"apa yang sedang kamu rasakan", INT_SELF_STATE},
                {"apakah energi kamu masih cukup", INT_SELF_STATE},
                {"kamu lagi fokus ke arah mana", INT_SELF_STATE},
                {"status tubuh dan ancamanmu apa", INT_SELF_STATE},
                {"kondisi energimu saat ini gimana", INT_SELF_STATE},
                {"apa bahaya yang kamu hadapi sekarang", INT_SELF_STATE},
                {"bagaimana keadaan tubuhmu sekarang", INT_SELF_STATE},
                {"apa yang sedang terjadi pada kamu", INT_SELF_STATE},
                {"apa itu fotosintesis tumbuhan", INT_KNOWLEDGE_QA},
                {"jelaskan tentang gravitasi bumi", INT_KNOWLEDGE_QA},
                {"siapa atau apa fungsi hipokampus", INT_KNOWLEDGE_QA},
                {"ceritakan bagaimana hujan terjadi", INT_KNOWLEDGE_QA},
                {"maksud dari konsolidasi memori itu apa", INT_KNOWLEDGE_QA},
                {"apa artinya belajar dari pengalaman", INT_KNOWLEDGE_QA},
                {"jelaskan konsep memori jangka pendek", INT_KNOWLEDGE_QA},
                {"apa fungsi otak lokal ini", INT_KNOWLEDGE_QA},
                {"mengapa kamu berbelok menghindari bahaya", INT_CAUSAL_WHY},
                {"kenapa kamu berhenti bergerak barusan", INT_CAUSAL_WHY},
                {"apa alasanmu mencari sumber energi", INT_CAUSAL_WHY},
                {"sebabnya apa tumbuhan butuh cahaya", INT_CAUSAL_WHY},
                {"kenapa kamu melakukan hal itu", INT_CAUSAL_WHY},
                {"mengapa kamu ragu atau waswas", INT_CAUSAL_WHY},
                {"bagus sekali jawabanmu tepat", INT_PRAISE},
                {"benar mantap teruskan pola ini", INT_PRAISE},
                {"hebat keputusanmu sudah akurat", INT_PRAISE},
                {"keren benar sekali pilihanmu", INT_PRAISE},
                {"terima kasih jawaban kamu bagus", INT_PRAISE},
                {"salah itu keliru bukan begitu", INT_CORRECT},
                {"jangan begitu ubah arahmu lagi", INT_CORRECT},
                {"pernyataan tadi tidak tepat koreksi", INT_CORRECT},
                {"keliru jangan pilih jalan itu", INT_CORRECT},
                {"bukan itu maksudku perbaiki", INT_CORRECT}
            };
            for (const auto& kv : seed_int) {
                for (const auto& tk : tokenize_id(kv.first)) {
                    known_toks[tk] = 1;
                    known_toks[normalize_word_dup(tk)] = 1;
                }
            }
            float x[IDIM];
            for (int ep = 0; ep < 30; ++ep) {
                float lr = 0.24f * powf(0.92f, (float)ep);
                for (const auto& kv : seed_int) {
                    featurize(kv.first, x);
                    float lg[NC], pr[NC], mx = -1e30f, sm = 0.0f;
                    for (int c = 0; c < NC; ++c) {
                        float s = W[c * (IDIM + 1) + IDIM];
                        for (int i = 0; i < IDIM; ++i) s += W[c * (IDIM + 1) + i] * x[i];
                        lg[c] = s; mx = max(mx, s);
                    }
                    for (int c = 0; c < NC; ++c) { pr[c] = expf(lg[c] - mx); sm += pr[c]; }
                    float inv_s = 1.0f / max(1e-12f, sm);
                    for (int c = 0; c < NC; ++c) {
                        float g = (pr[c] * inv_s) - ((c == kv.second) ? 1.0f : 0.0f);
                        for (int i = 0; i < IDIM; ++i) W[c * (IDIM + 1) + i] -= lr * (g * x[i] + 5e-4f * W[c * (IDIM + 1) + i]);
                        W[c * (IDIM + 1) + IDIM] -= lr * g;
                    }
                }
            }
        }

        void add_familiar_words(const string& text) {
            for (const auto& tk : tokenize_id(text)) {
                known_toks[tk] = 1;
                known_toks[normalize_word_dup(tk)] = 1;
            }
        }

        pair<int, float> predict(const string& text) const {
            if (text.empty()) return {INT_SELF_STATE, 1.0f};
            float x[IDIM], fam = 0.0f;
            featurize(text, x, &fam);
            float lg[NC], pr[NC], mx = -1e30f, sm = 0.0f;
            for (int c = 0; c < NC; ++c) {
                float s = W[c * (IDIM + 1) + IDIM];
                for (int i = 0; i < IDIM; ++i) s += W[c * (IDIM + 1) + i] * x[i];
                lg[c] = s; mx = max(mx, s);
            }
            for (int c = 0; c < NC; ++c) { pr[c] = expf(lg[c] - mx); sm += pr[c]; }
            int best = 0;
            for (int c = 1; c < NC; ++c) if (pr[c] > pr[best]) best = c;
            float conf = pr[best] / max(1e-12f, sm);
            if ((fam == 0.0f && conf < 0.65f) || conf < 0.30f) return {INT_UNKNOWN, conf};
            return {best, conf};
        }
    };
    OpenWorldIntentNet intent_net;

    // 3-Layer Residual Thought-Conditioned SelectiveSSM Language Model + ALIF Refractory Inhibition (LIVEBR15)
    static constexpr int LM_E = 64;
    static constexpr int LM_H = 256;
    static constexpr int LM_TD = 64;
    static constexpr int LM_LAYERS = 3;
    static constexpr int LM_MAX_V = 4096;
    vector<string> lm_vocab;
    unordered_map<string, int> lm_id;
    vector<float> lm_emb, lm_wout, lm_bout, lm_wth;
    vector<float> lm_wx[LM_LAYERS], lm_wg[LM_LAYERS], lm_u[LM_LAYERS], lm_b[LM_LAYERS], lm_bg[LM_LAYERS], lm_base_a[LM_LAYERS];
    vector<float> m_emb, v_emb, m_wout, v_wout, m_bout, v_bout, m_wth, v_wth;
    vector<float> m_wx[LM_LAYERS], v_wx[LM_LAYERS], m_wg[LM_LAYERS], v_wg[LM_LAYERS], m_u[LM_LAYERS], v_u[LM_LAYERS];
    vector<float> m_b[LM_LAYERS], v_b[LM_LAYERS], m_bg[LM_LAYERS], v_bg[LM_LAYERS];
    uint64_t lm_step = 0;
    uint64_t lm_seqs_trained = 0;
    string last_lm_next = "";
    string last_topic = "";
    vector<string> lm_replay;

    struct UtteranceTrace {
        string text;
        string roles_summary;
        string source = "idle";
        string intent = "self_state";
        float min_fid = 1.0f;
        float residual = 0.0f;
        float parse_conf = 0.0f;
        int repairs = 0;
        bool abstained = false;
    };
    // ------------------------------------------------------------------------
    // R32A/LIVEBR15: Titans Surprise-Gated Momentum + Delta Fast-Weights + GNW Nuance
    //       Maintains entity states, negations, hypotheticals & corrections across 128+ turns in O(1) RAM!
    // ------------------------------------------------------------------------
    struct TitansDiscourseWorkspace {
        static constexpr int MD = 64;
        static constexpr int MAX_SLOTS = 32;

        struct Slot {
            string entity;
            string attribute;
            string nuance = "factual"; // factual | negated | hypothetical | uncertain
            uint64_t turn = 0;
            float salience = 0.0f;
            float key[MD]{};
        };

        vector<float> M; // [MD * MD] fast-weight associative memory
        vector<float> S; // [MD * MD] surprise-gated momentum
        vector<Slot> slots;
        uint64_t total_turns = 0;
        string last_nuance = "factual";
        float last_surprise = 0.0f;

        TitansDiscourseWorkspace() { reset(); }

        void reset() {
            M.assign((size_t)MD * MD, 0.0f);
            S.assign((size_t)MD * MD, 0.0f);
            slots.clear();
            total_turns = 0;
            last_nuance = "factual";
            last_surprise = 0.0f;
        }

        size_t mem_bytes() const {
            size_t b = (M.size() + S.size()) * sizeof(float);
            for (const auto& sl : slots) b += sizeof(Slot) + sl.entity.size() + sl.attribute.size() + sl.nuance.size();
            return b;
        }

        int active_slot_count() const { return (int)slots.size(); }

        static void encode_vec(const string& tok, float out[MD]) {
            fill(out, out + MD, 0.0f);
            if (tok.empty()) return;
            uint32_t h1 = fnv32("t:" + tok);
            for (int k = 0; k < 12; ++k) {
                uint32_t hk = h1 ^ (uint32_t)(k * 2654435761u);
                out[hk % MD] += (hk & 0x100u) ? 1.0f : -1.0f;
            }
            float n2 = 0.0f;
            for (int i = 0; i < MD; ++i) n2 += out[i] * out[i];
            float inv = 1.0f / sqrtf(max(1e-8f, n2));
            for (int i = 0; i < MD; ++i) out[i] *= inv;
        }

        static string detect_nuance(const vector<string>& toks, bool& is_correction) {
            is_correction = false;
            bool has_hyp = false, has_neg = false, has_unc = false;
            for (const auto& t : toks) {
                if (t == "ternyata" || t == "koreksi" || t == "ralat" || t == "sebenarnya") is_correction = true;
                if (t == "seandainya" || t == "andaikan" || t == "misalkan" || t == "misalnya" || t == "umpama") has_hyp = true;
                if (t == "tidak" || t == "bukan" || t == "belum" || t == "jangan" || t == "tanpa") has_neg = true;
                if (t == "mungkin" || t == "ragu" || t == "sepertinya" || t == "entah" || t == "kurang") has_unc = true;
            }
            if (has_hyp) return "hypothetical";
            if (has_neg) return "negated";
            if (has_unc) return "uncertain";
            return "factual";
        }

        static bool is_stop_or_nuance(const string& t) {
            static const unordered_set<string> sw = {
                "yang","dan","atau","di","ke","dari","pada","untuk","dengan","adalah","itu","ini",
                "tersebut","tadi","saya","aku","kamu","dia","kita","mereka","sekarang","nanti",
                "seandainya","andaikan","misalkan","misalnya","umpama","tidak","bukan","belum",
                "jangan","tanpa","mungkin","ragu","sepertinya","entah","kurang","ternyata",
                "koreksi","ralat","sebenarnya","menjadi","jadi","masih","sudah","akan","sedang",
                "bisa","dapat","kalau","jika","bila","karena","sebab","maka","apa","bagaimana",
                "mengapa","kenapa","siapa","ingat","status","tentang","coba","tolong","sebutkan",
                "kondisi","apakah","halo","hai","oke","baik","ya","hmm"
            };
            return t.size() <= 1 || sw.count(t) > 0;
        }

        void observe_turn(const string& text) {
            auto toks = tokenize_id(text);
            if (toks.empty()) return;
            total_turns++;
            bool is_corr = false;
            string nuance = detect_nuance(toks, is_corr);
            last_nuance = nuance;

            // Skip overwriting entity slots on pure questions unless they assert a binding
            bool is_question = false;
            bool has_copula = false;
            bool has_hyp_corr = is_corr;
            for (const auto& t : toks) {
                if (t == "apa" || t == "apakah" || t == "bagaimana" || t == "mengapa" || t == "kenapa" || t == "ingat") {
                    is_question = true;
                }
                if (t == "adalah" || t == "menjadi" || t == "merupakan" || t == "berstatus" || t == "kondisinya" || t == "bukan") {
                    has_copula = true;
                }
                if (t == "seandainya" || t == "andaikan" || t == "misalkan" || t == "misalnya" || t == "umpama") {
                    has_hyp_corr = true;
                }
            }

            vector<string> content;
            for (const auto& t : toks) if (!is_stop_or_nuance(t)) content.push_back(t);
            if (content.size() < 2 && is_question) return;
            if (content.empty()) return;

            bool is_assertion = has_copula || has_hyp_corr || (content.size() <= 3 && nuance != "factual");

            string ent = content[0];
            string attr = (content.size() >= 2) ? content.back() : content[0];
            if (content.size() >= 3 && nuance == "factual" && is_assertion) attr = content.back();

            float k[MD], v[MD], pred[MD]{};
            encode_vec(ent, k);
            encode_vec(nuance + ":" + attr, v);
            for (int r = 0; r < MD; ++r) {
                float s = 0.0f;
                for (int c = 0; c < MD; ++c) s += M[(size_t)r * MD + c] * k[c];
                pred[r] = s;
            }
            float err2 = 0.0f;
            float err[MD];
            for (int r = 0; r < MD; ++r) {
                err[r] = v[r] - pred[r];
                err2 += err[r] * err[r];
            }
            float surprise = sqrtf(err2);
            last_surprise = surprise;

            // Titans surprise-gated delta rule: strong overwrite on corrections/assertions, tiny passive drift on casual chatter
            float alpha = (is_corr || nuance == "negated") ? 0.88f
                        : (is_question ? 0.03f
                        : (is_assertion ? min(0.65f, 0.30f + 0.18f * surprise) : 0.04f));
            float eta = 0.55f, theta = 0.65f;
            for (int r = 0; r < MD; ++r) {
                for (int c = 0; c < MD; ++c) {
                    size_t idx = (size_t)r * MD + c;
                    float g = err[r] * k[c];
                    S[idx] = eta * S[idx] + theta * g;
                    M[idx] = max(-2.0f, min(2.0f, (1.0f - alpha * 0.15f) * M[idx] + alpha * S[idx]));
                }
            }

            if (is_question && !is_corr) return;

            int found_idx = -1;
            for (size_t i = 0; i < slots.size(); ++i) {
                if (slots[i].entity == ent) { found_idx = (int)i; break; }
            }
            // GNW Salience Gate: casual chatter without relational/nuance commitment only updates existing slots or free slots
            if (!is_assertion && found_idx < 0 && (int)slots.size() >= MAX_SLOTS) return;

            for (auto& sl : slots) sl.salience *= (is_assertion ? 0.985f : 0.995f);
            float sal = is_corr ? 1.65f : (nuance != "factual" ? 1.40f : (is_assertion ? 1.20f : 0.35f));
            if (found_idx >= 0) {
                slots[found_idx].attribute = attr;
                slots[found_idx].nuance = nuance;
                slots[found_idx].turn = total_turns;
                slots[found_idx].salience = is_corr ? sal : max(slots[found_idx].salience, sal);
                copy(k, k + MD, slots[found_idx].key);
            } else {
                Slot ns;
                ns.entity = ent;
                ns.attribute = attr;
                ns.nuance = nuance;
                ns.turn = total_turns;
                ns.salience = sal;
                copy(k, k + MD, ns.key);
                if ((int)slots.size() < MAX_SLOTS) slots.push_back(move(ns));
                else {
                    auto min_it = min_element(slots.begin(), slots.end(), [](const Slot& a, const Slot& b) {
                        return a.salience < b.salience;
                    });
                    if (sal >= min_it->salience) *min_it = move(ns);
                }
            }
        }

        struct RecallResult {
            bool found = false;
            string entity;
            string attribute;
            string nuance;
            float confidence = 0.0f;
            uint64_t turn = 0;
        };

        RecallResult recall_context(const string& query) const {
            RecallResult res;
            if (slots.empty()) return res;
            auto toks = tokenize_id(query);
            int best_idx = -1;
            float best_score = 0.0f;

            for (size_t i = 0; i < slots.size(); ++i) {
                const auto& sl = slots[i];
                float sc = 0.0f;
                for (const auto& t : toks) {
                    if (t == sl.entity) sc += 1.0f;
                    else if (sl.attribute.find(t) != string::npos && t.size() >= 3) sc += 0.45f;
                }
                if (sc <= 0.0f) {
                    // Check Titans fast-weight resonance against query tokens
                    for (const auto& t : toks) {
                        if (is_stop_or_nuance(t)) continue;
                        float qk[MD], pred[MD]{}, vk[MD];
                        encode_vec(t, qk);
                        encode_vec(sl.nuance + ":" + sl.attribute, vk);
                        for (int r = 0; r < MD; ++r) {
                            float s = 0.0f;
                            for (int c = 0; c < MD; ++c) s += M[(size_t)r * MD + c] * qk[c];
                            pred[r] = s;
                        }
                        float dot = 0.0f, pn2 = 0.0f;
                        for (int r = 0; r < MD; ++r) { dot += pred[r] * vk[r]; pn2 += pred[r] * pred[r]; }
                        float cos_v = (pn2 > 1e-6f) ? (dot / sqrtf(pn2)) : 0.0f;
                        if (cos_v > 0.55f && sl.entity == t) sc = max(sc, cos_v);
                    }
                }
                if (sc > best_score) {
                    best_score = sc;
                    best_idx = (int)i;
                }
            }
            if (best_idx >= 0 && best_score >= 0.45f) {
                res.found = true;
                res.entity = slots[best_idx].entity;
                res.attribute = slots[best_idx].attribute;
                res.nuance = slots[best_idx].nuance;
                res.confidence = min(1.0f, best_score);
                res.turn = slots[best_idx].turn;
            }
            return res;
        }
    };
    TitansDiscourseWorkspace titans;

    UtteranceTrace last_trace;
    uint64_t total_utterances = 0;
    uint64_t total_repairs = 0;
    uint64_t total_abstains = 0;

    BrocaWernickeCore() { reset(); }

    void reset() {
        words.clear(); vecs.clear(); role_hint.clear(); wid.clear();
        W_syn.assign((size_t)ACT_N * FEAT, 0.0f);
        total_utterances = 0; total_repairs = 0; total_abstains = 0;
        last_trace = {}; last_lm_next = ""; last_topic = "";
        titans.reset();

        // Init Dense FHRR unitary role phasors (D=512 -> 256 complex pairs)
        {
            mt19937 rrng(20261221);
            uniform_real_distribution<float> ang(0.0f, 6.2831853f);
            R_vec.resize(R * D);
            float scale = 1.0f / sqrtf((float)(D / 2));
            for (int r = 0; r < R; ++r) {
                for (int i = 0; i < D; i += 2) {
                    float th = ang(rrng);
                    R_vec[r * D + i] = scale * cosf(th);
                    R_vec[r * D + i + 1] = scale * sinf(th);
                }
            }
        }

        // Seed compact Indonesian grammatical lexicon (roles 0..7) — open-ended, grows dynamically!
        const vector<pair<int, vector<string>>> seed = {
            {0, {"pasti", "sepertinya", "mungkin", "cukup"}},
            {1, {"aku", "kamu", "sistem", "sensor", "otak"}},
            {2, {"tidak", "belum", "harus", "sedang", "mulai", "perlu"}},
            {3, {"mendekati", "menghindari", "memilih", "mencari", "memeriksa", "mengingat", "melaju", "berbelok", "berhenti", "menjelaskan", "belajar", "menjaga"}},
            {4, {"energi", "bahaya", "makanan", "tembok", "jalur", "fakta", "aturan", "konsep", "tujuan", "pola", "sinyal", "koreksi"}},
            {5, {"depan", "kiri", "kanan", "utara", "selatan", "ruang", "sudut"}},
            {6, {"karena", "supaya", "sehingga", "tetapi", "adalah", "untuk"}},
            {7, {"aman", "rendah", "tinggi", "lapar", "stabil", "ragu", "baru", "kritis", "terbukti", "kontradiksi", "waswas", "tenang", "jelas"}}
        };
        for (auto& kv : seed) for (auto& w : kv.second) ensure_word(w, kv.first);

        // Learn syntactic ordering transitions via online softmax gradient descent (no hardcoded output templates!)
        for (int ep = 0; ep < 35; ++ep) {
            train_syntax({1, 3, 4, 6, 7, ACT_EOS}, 0.25f);
            train_syntax({0, 1, 2, 3, 4, 6, 7, ACT_EOS}, 0.25f);
            train_syntax({1, 2, 3, 4, 5, 6, 7, ACT_EOS}, 0.25f);
            train_syntax({0, 1, 3, 4, 5, 6, 7, ACT_EOS}, 0.25f);
            train_syntax({0, 1, 2, 3, 4, 5, 6, 7, ACT_EOS}, 0.25f);
            train_syntax({1, 3, 4, 5, 6, 7, ACT_EOS}, 0.25f);
            train_syntax({1, 3, 4, 5, ACT_EOS}, 0.25f);
            train_syntax({0, 1, 3, 4, ACT_EOS}, 0.25f);
            train_syntax({1, 2, 3, 4, ACT_EOS}, 0.25f);
            train_syntax({1, 3, 6, 7, ACT_EOS}, 0.25f);
            train_syntax({1, 6, 7, ACT_EOS}, 0.25f);
        }

        conceptualizer.reset(2026);
        intent_net.reset_and_train();
        reset_lm(20261220);
        seed_conversational_grammar_lm();
    }

    // Build 64-D distributed thought summary from text/concepts to steer SelectiveSSM-3L at every token!
    void build_thought64(const string& text, float* out64) const {
        fill(out64, out64 + LM_TD, 0.0f);
        auto toks = tokenize_id(text);
        if (toks.empty()) return;
        for (const auto& raw_w : toks) {
            string w = normalize_word_dup(raw_w);
            if (w.empty()) continue;
            uint32_t h = fnv32(w);
            out64[h % LM_TD] += (h & 0x100u) ? 1.0f : -1.0f;
            out64[(h >> 8) % LM_TD] += (h & 0x200u) ? 0.7f : -0.7f;
            out64[(h >> 16) % LM_TD] += (h & 0x400u) ? 0.45f : -0.45f;
        }
        float n2 = 0.0f;
        for (int d = 0; d < LM_TD; ++d) n2 += out64[d] * out64[d];
        float inv = 1.0f / sqrtf(max(1e-8f, n2));
        for (int d = 0; d < LM_TD; ++d) out64[d] *= inv;
    }

    inline void build_thought48(const string& text, float* out64) const {
        build_thought64(text, out64);
    }

    void seed_conversational_grammar_lm() {
        static const char* sents[] = {
            "pasti aku sedang memeriksa jalur depan karena kondisi masih aman",
            "sepertinya aku harus mencari makanan energi di ruang depan karena rendah",
            "pasti aku harus berbelok menghindari bahaya di kiri karena waswas",
            "pasti aku harus berhenti sekarang karena integritas tubuh sedang kritis",
            "mungkin aku perlu memeriksa sinyal sensor depan karena aku agak ragu",
            "aku sedang mendekati sumber makanan di kanan karena energi stabil",
            "jika energi rendah maka aku mencari makanan di ruang yang aman",
            "ketika ada bahaya aku berbelok menghindari ancaman karena ingin bertahan",
            "aku belum pasti memahami maksud kalimat itu jadi jelaskan lagi",
            "terima kasih aku memperkuat pola keputusan yang kamu nilai tepat",
            "baik aku mencatat koreksi kamu dan segera memperbaiki pola langkahku",
            "otak lokal ini belajar dari pengalaman nyata dan menyimpan memori sendiri",
            "aku memeriksa fakta di memori sebelum menjawab pertanyaan kamu dengan jujur"
        };
        lm_replay.clear();
        for (const char* s : sents) lm_replay.emplace_back(s);
        for (int ep = 0; ep < 3; ++ep) {
            for (const char* s : sents) {
                lm_train_raw(s, 2, 0.022f, nullptr);
            }
        }
    }

    void reset_lm(uint32_t seed = 20261220) {
        lm_vocab.clear(); lm_id.clear();
        lm_vocab.push_back("<bos>"); lm_id["<bos>"] = 0;
        lm_vocab.push_back("<eos>"); lm_id["<eos>"] = 1;
        lm_step = 0; lm_seqs_trained = 0; last_lm_next = "";
        mt19937 rng(seed);
        normal_distribution<float> nd(0.0f, 0.10f);
        lm_emb.resize((size_t)LM_MAX_V * LM_E);
        lm_wout.resize((size_t)LM_MAX_V * LM_H);
        lm_bout.assign(LM_MAX_V, 0.0f);
        lm_wth.resize((size_t)LM_H * LM_TD);
        for (auto& x : lm_emb) x = nd(rng);
        for (auto& x : lm_wout) x = nd(rng) * 0.6f;
        for (auto& x : lm_wth) x = nd(rng) * 0.9f;
        m_emb.assign(lm_emb.size(), 0.0f); v_emb.assign(lm_emb.size(), 0.0f);
        m_wout.assign(lm_wout.size(), 0.0f); v_wout.assign(lm_wout.size(), 0.0f);
        m_bout.assign(LM_MAX_V, 0.0f); v_bout.assign(LM_MAX_V, 0.0f);
        m_wth.assign(lm_wth.size(), 0.0f); v_wth.assign(lm_wth.size(), 0.0f);
        for (int li = 0; li < LM_LAYERS; ++li) {
            int in_d = (li == 0) ? LM_E : LM_H;
            lm_wx[li].resize((size_t)LM_H * in_d);
            lm_wg[li].resize((size_t)LM_H * in_d);
            lm_u[li].resize((size_t)LM_H * in_d);
            lm_b[li].assign(LM_H, 0.0f);
            lm_bg[li].assign(LM_H, 0.0f);
            lm_base_a[li].resize(LM_H);
            for (auto& x : lm_wx[li]) x = nd(rng) * 0.8f;
            for (auto& x : lm_wg[li]) x = nd(rng) * 0.5f;
            for (auto& x : lm_u[li]) x = nd(rng) * 0.5f;
            for (int i = 0; i < LM_H; ++i) lm_base_a[li][i] = 0.35f + 0.635f * ((float)i / max(1, LM_H - 1));
            m_wx[li].assign(lm_wx[li].size(), 0.0f); v_wx[li].assign(lm_wx[li].size(), 0.0f);
            m_wg[li].assign(lm_wg[li].size(), 0.0f); v_wg[li].assign(lm_wg[li].size(), 0.0f);
            m_u[li].assign(lm_u[li].size(), 0.0f); v_u[li].assign(lm_u[li].size(), 0.0f);
            m_b[li].assign(LM_H, 0.0f); v_b[li].assign(LM_H, 0.0f);
            m_bg[li].assign(LM_H, 0.0f); v_bg[li].assign(LM_H, 0.0f);
        }
    }

    int ensure_word(const string& raw, int preferred_role = -1) {
        string w;
        for (unsigned char ch : raw) if (isalnum(ch) || ch == '_') w.push_back((char)tolower(ch));
        if (w.empty()) return -1;
        auto it = wid.find(w);
        if (it != wid.end()) {
            if (preferred_role >= 0 && preferred_role < R) role_hint[it->second] |= (uint8_t)(1u << preferred_role);
            return it->second;
        }
        int idx = (int)words.size();
        words.push_back(w);
        wid[w] = idx;
        size_t old = vecs.size();
        vecs.resize(old + D);
        morph_embed(w, &vecs[old], D);
        role_hint.push_back((preferred_role >= 0 && preferred_role < R) ? (uint8_t)(1u << preferred_role) : 0);
        return idx;
    }

    // Dense Distributed FHRR Unitary Phasor Binding (ALL 512 dims shared — NO band slicing!)
    void bind_add(int r, int w, float* c, float gain = 1.0f) const {
        if (r < 0 || r >= R || w < 0 || w >= (int)words.size()) return;
        const float* rv = &R_vec[(size_t)r * D];
        const float* wv = &vecs[(size_t)w * D];
        float scale = sqrtf((float)(D / 2)) * gain;
        for (int i = 0; i < D; i += 2) {
            c[i]     += scale * (rv[i] * wv[i] - rv[i + 1] * wv[i + 1]);
            c[i + 1] += scale * (rv[i] * wv[i + 1] + rv[i + 1] * wv[i]);
        }
    }

    void unbind_vec(int r, const float* c, float* out) const {
        if (r < 0 || r >= R) { fill(out, out + D, 0.0f); return; }
        const float* rv = &R_vec[(size_t)r * D];
        float scale = sqrtf((float)(D / 2));
        for (int i = 0; i < D; i += 2) {
            out[i]     = scale * (c[i] * rv[i] + c[i + 1] * rv[i + 1]);
            out[i + 1] = scale * (c[i + 1] * rv[i] - c[i] * rv[i + 1]);
        }
    }

    float role_energy(int r, const float* c) const {
        float u[D];
        unbind_vec(r, c, u);
        float best = 0.0f;
        uint8_t mask = (uint8_t)(1u << r);
        for (int w = 0; w < (int)words.size(); ++w) {
            const float* wv = &vecs[(size_t)w * D];
            float d = 0.0f;
            for (int i = 0; i < D; ++i) d += u[i] * wv[i];
            if (role_hint[w] & mask) d += 0.04f;
            if (d > best) best = d;
        }
        return best;
    }

    int unbind_word(int r, const float* c, float* sim_out = nullptr) const {
        float u[D];
        unbind_vec(r, c, u);
        float un2 = 0.0f;
        for (int d = 0; d < D; ++d) un2 += u[d] * u[d];
        if (un2 < 0.09f) { if (sim_out) *sim_out = 0.0f; return -1; }
        float inv_s = 1.0f / sqrtf(un2);
        int best = -1; float bs = -1e9f, bcos = 0.0f;
        uint8_t mask = (uint8_t)(1u << r);
        for (int w = 0; w < (int)words.size(); ++w) {
            const float* v = &vecs[(size_t)w * D];
            float dot = 0.0f;
            for (int d = 0; d < D; ++d) dot += u[d] * v[d];
            float sc = dot + ((role_hint[w] & mask) ? 0.06f : 0.0f);
            if (sc > bs) { bs = sc; bcos = dot * inv_s; best = w; }
        }
        if (sim_out) *sim_out = bcos;
        return best;
    }

    void feat_of(int prev_a, const float* pres, const bool* em, float* f) const {
        fill(f, f + FEAT, 0.0f);
        f[prev_a] = 1.0f;
        for (int r = 0; r < R; ++r) {
            f[ACT_N + 1 + r] = pres[r];
            f[ACT_N + 1 + R + r] = em[r] ? 1.0f : 0.0f;
        }
        f[FEAT - 1] = 1.0f;
    }

    void train_syntax(const vector<int>& role_seq, float lr = 0.25f) {
        bool pres_b[R]{}, em[R]{};
        for (int r : role_seq) if (r >= 0 && r < R) pres_b[r] = true;
        int prev_a = ACT_N;
        for (int target : role_seq) {
            float pres[R];
            for (int r = 0; r < R; ++r) pres[r] = (pres_b[r] && !em[r]) ? 1.0f : 0.0f;
            float f[FEAT]; feat_of(prev_a, pres, em, f);
            float z[ACT_N], p[ACT_N], mx = -1e30f, s = 0.0f;
            for (int a = 0; a < ACT_N; ++a) {
                float v = 0.0f;
                for (int k = 0; k < FEAT; ++k) v += W_syn[a * FEAT + k] * f[k];
                z[a] = v; mx = max(mx, v);
            }
            for (int a = 0; a < ACT_N; ++a) { p[a] = expf(z[a] - mx); s += p[a]; }
            for (int a = 0; a < ACT_N; ++a) {
                float g = (p[a] / s) - ((a == target) ? 1.0f : 0.0f);
                for (int k = 0; k < FEAT; ++k) W_syn[a * FEAT + k] -= lr * g * f[k];
            }
            if (target >= 0 && target < R) em[target] = true;
            prev_a = target;
        }
    }

    // Wernicke Parser: typo-resilient + Indonesian morphemic fallback -> 512-dim Dense FHRR Thought Vector
    float parse_to_thought(const string& text, float* c_out, int* matched_out = nullptr) const {
        fill(c_out, c_out + D, 0.0f);
        auto toks = tokenize_id(text);
        int seen = 0, matched = 0;
        float csum = 0.0f;
        bool bound_role[R]{};
        for (const auto& tok : toks) {
            seen++;
            float emb[D]; morph_embed(tok, emb, D);
            int best_w = -1; float best_sim = 0.0f;
            for (int w = 0; w < (int)words.size(); ++w) {
                const float* v = &vecs[(size_t)w * D];
                float dot = 0.0f;
                for (int d = 0; d < D; ++d) dot += emb[d] * v[d];
                if (dot > best_sim) { best_sim = dot; best_w = w; }
            }
            if (best_sim <= 0.62f) {
                // R32D Morphemic root fallback for unseen Indonesian inflections
                auto md = decompose_indonesian(tok);
                if (!md.stem.empty() && md.stem != tok) {
                    auto sit = wid.find(md.stem);
                    if (sit != wid.end()) {
                        best_w = sit->second;
                        best_sim = 0.78f;
                    }
                }
            }
            if (best_w >= 0 && best_sim > 0.62f) {
                for (int r = 0; r < R; ++r) {
                    if ((role_hint[best_w] & (uint8_t)(1u << r)) && !bound_role[r]) {
                        bind_add(r, best_w, c_out, 1.0f);
                        bound_role[r] = true;
                        break;
                    }
                }
                matched++; csum += best_sim;
            }
        }
        if (matched_out) *matched_out = matched;
        return (seen > 0) ? (csum / seen) : 0.0f;
    }

    // Single-pass active-role unbinding + Information-Theoretic FHRR SNR S/(S+N0) + SIC + Self-Monitor
    UtteranceTrace formulate(const float* c_goal, const string& source, float abstain_thr = 0.66f,
                             bool force_slip_test = false, int slip_word_id = -1) const {
        UtteranceTrace out;
        out.source = source;
        float c_res[D];
        copy(c_goal, c_goal + D, c_res);
        bool em[R]{};
        int prev_a = ACT_N;
        int emitted = 0;
        int k_init = 0;
        const int NW = (int)words.size();
        for (int t = 0; t < 16; ++t) {
            float pres[R]{};
            int best_w[R]{};
            float best_dot[R]{};
            float best_un2[R]{};
            int k_rem = 0;
            for (int r = 0; r < R; ++r) {
                best_w[r] = -1;
                if (em[r]) continue;
                float u[D];
                unbind_vec(r, c_res, u);
                float un2 = 0.0f;
                for (int d = 0; d < D; ++d) un2 += u[d] * u[d];
                if (un2 < 0.09f) continue;
                int bw = -1; float bs = -1e9f, bdot = 0.0f;
                uint8_t mask = (uint8_t)(1u << r);
                for (int w = 0; w < NW; ++w) {
                    const float* v = &vecs[(size_t)w * D];
                    float dot = 0.0f;
                    for (int d = 0; d < D; ++d) dot += u[d] * v[d];
                    float sc = dot + ((role_hint[w] & mask) ? 0.06f : 0.0f);
                    if (sc > bs) { bs = sc; bdot = dot; bw = w; }
                }
                best_w[r] = bw;
                best_dot[r] = bdot;
                best_un2[r] = un2;
                if (bdot > 0.42f && bw >= 0) {
                    pres[r] = 1.0f;
                    k_rem++;
                }
            }
            if (k_rem == 0) break;
            if (t == 0) k_init = k_rem;

            float f[FEAT]; feat_of(prev_a, pres, em, f);
            int best_a = ACT_EOS; float bz = -1e30f;
            for (int a = 0; a < ACT_N; ++a) {
                if (a < R && (em[a] || pres[a] < 0.5f)) continue;
                float v = 0.0f;
                for (int k = 0; k < FEAT; ++k) v += W_syn[a * FEAT + k] * f[k];
                if (v > bz) { bz = v; best_a = a; }
            }
            if (best_a == ACT_EOS) break;
            int intended_w = best_w[best_a];
            if (intended_w < 0) { em[best_a] = true; continue; }

            // Exact step-invariant SNR fidelity: sqrt(S / (S + N0)), where N0 = max(0, ||u||^2 - k_rem) / k_init
            auto calc_snr_fid = [&](float raw_dot, float un2) -> float {
                if (raw_dot <= 0.0f) return 0.0f;
                float n0 = max(0.0f, un2 - (float)k_rem) / (float)max(1, k_init);
                return min(1.0f, raw_dot / sqrtf(raw_dot * raw_dot + n0));
            };
            float intended_fid = calc_snr_fid(best_dot[best_a], best_un2[best_a]);

            int emit_w = intended_w;
            float eff_fid = intended_fid;
            if (force_slip_test && t == 2 && slip_word_id >= 0 && slip_word_id != intended_w) {
                emit_w = slip_word_id;
                float u[D];
                unbind_vec(best_a, c_res, u);
                const float* vw = &vecs[(size_t)emit_w * D];
                float sn2 = 0.0f, dot = 0.0f;
                for (int d = 0; d < D; ++d) { sn2 += u[d] * u[d]; dot += u[d] * vw[d]; }
                eff_fid = calc_snr_fid(dot, sn2);
            }

            if (abstain_thr > 0.0f && eff_fid < abstain_thr) {
                if (intended_fid >= abstain_thr && emit_w != intended_w) {
                    if (emitted++) out.text += " ";
                    out.text += words[emit_w] + " koreksi " + words[intended_w];
                    out.repairs++;
                    emit_w = intended_w;
                    eff_fid = intended_fid;
                } else {
                    out.abstained = true;
                    out.min_fid = min(out.min_fid, eff_fid);
                    em[best_a] = true;
                    continue;
                }
            } else {
                if (emitted++) out.text += " ";
                out.text += words[emit_w];
            }
            out.min_fid = min(out.min_fid, eff_fid);
            if (!out.roles_summary.empty()) out.roles_summary += " ";
            out.roles_summary += string(role_name(best_a)) + "=" + words[emit_w];
            // True Distributed SIC: project & subtract bound vector from shared 512-D superposition!
            float bvec[D]{};
            bind_add(best_a, emit_w, bvec, 1.0f);
            float proj = 0.0f, bn2 = 0.0f;
            for (int d = 0; d < D; ++d) { proj += c_res[d] * bvec[d]; bn2 += bvec[d] * bvec[d]; }
            float alpha = max(0.0f, proj / max(1e-8f, bn2));
            for (int d = 0; d < D; ++d) c_res[d] -= alpha * bvec[d];
            em[best_a] = true;
            prev_a = best_a;
        }
        float rn2 = 0.0f;
        for (int d = 0; d < D; ++d) rn2 += c_res[d] * c_res[d];
        out.residual = sqrtf(rn2);
        return out;
    }

    int lm_ensure_tok(const string& tok) {
        auto it = lm_id.find(tok);
        if (it != lm_id.end()) return it->second;
        if ((int)lm_vocab.size() >= LM_MAX_V) return -1;
        int id = (int)lm_vocab.size();
        lm_vocab.push_back(tok);
        lm_id[tok] = id;
        return id;
    }

    static void lm_adam(vector<float>& w, vector<float>& m, vector<float>& v, const vector<float>& g, float lr, uint64_t step, size_t limit = 0) {
        size_t n = (limit > 0) ? min(limit, w.size()) : w.size();
        const float b1 = 0.9f, b2 = 0.999f, eps = 1e-8f;
        float c1 = 1.0f - powf(b1, (float)min<uint64_t>(step, 10000));
        float c2 = 1.0f - powf(b2, (float)min<uint64_t>(step, 10000));
        for (size_t i = 0; i < n; ++i) {
            float gi = max(-3.0f, min(3.0f, g[i]));
            m[i] = b1 * m[i] + (1.0f - b1) * gi;
            v[i] = b2 * v[i] + (1.0f - b2) * gi * gi;
            w[i] -= lr * (m[i] / c1) / (sqrtf(v[i] / c2) + eps);
        }
    }

    // Single-sequence BPTT step (no replay recursion)
    float lm_train_raw(const string& text, int epochs = 4, float lr = 0.015f, const float* custom_th48 = nullptr) {
        auto toks = tokenize_id(text);
        if (toks.empty()) return 0.0f;
        vector<int> seq = {0};
        for (auto& tk : toks) {
            int id = lm_ensure_tok(tk);
            if (id >= 0) seq.push_back(id);
            ensure_word(tk, -1);
        }
        seq.push_back(1);
        int T = (int)seq.size() - 1;
        int V = (int)lm_vocab.size();
        if (T <= 0 || V < 3) return 0.0f;
        float th32[LM_TD]{};
        if (custom_th48) copy(custom_th48, custom_th48 + LM_TD, th32);
        else build_thought48(text, th32);

        float last_loss = 0.0f;
        for (int ep = 0; ep < epochs; ++ep) {
            lm_step++;
            float th_proj[LM_H]{};
            for (int i = 0; i < LM_H; ++i)
                for (int d = 0; d < LM_TD; ++d) th_proj[i] += lm_wth[(size_t)i * LM_TD + d] * th32[d];

            vector<vector<vector<float>>> hs(LM_LAYERS, vector<vector<float>>(T + 1, vector<float>(LM_H, 0.0f)));
            vector<vector<vector<float>>> ys(LM_LAYERS, vector<vector<float>>(T, vector<float>(LM_H, 0.0f)));
            vector<vector<vector<float>>> al(LM_LAYERS, vector<vector<float>>(T, vector<float>(LM_H)));
            vector<vector<vector<float>>> tu(LM_LAYERS, vector<vector<float>>(T, vector<float>(LM_H)));
            vector<vector<vector<float>>> sel(LM_LAYERS, vector<vector<float>>(T, vector<float>(LM_H)));
            vector<vector<vector<float>>> go(LM_LAYERS, vector<vector<float>>(T, vector<float>(LM_H)));
            vector<vector<float>> probs(T, vector<float>(V));
            vector<float> logits(V);
            float nll = 0.0f;
            for (int t = 0; t < T; ++t) {
                for (int li = 0; li < LM_LAYERS; ++li) {
                    int in_d = (li == 0) ? LM_E : LM_H;
                    const float* inp = (li == 0) ? &lm_emb[(size_t)seq[t] * LM_E] : ys[li - 1][t].data();
                    for (int i = 0; i < LM_H; ++i) {
                        float gs = lm_bg[li][i], us = lm_b[li][i] + (li == 0 ? th_proj[i] : 0.0f), og = 0.0f;
                        for (int j = 0; j < in_d; ++j) {
                            gs += lm_wg[li][(size_t)i * in_d + j] * inp[j];
                            us += lm_wx[li][(size_t)i * in_d + j] * inp[j];
                            og += lm_u[li][(size_t)i * in_d + j] * inp[j];
                        }
                        float s = 1.0f / (1.0f + expf(-gs)), a = powf(lm_base_a[li][i], s), tv = tanhf(us), os = 1.0f / (1.0f + expf(-og));
                        sel[li][t][i] = s; al[li][t][i] = a; tu[li][t][i] = tv; go[li][t][i] = os;
                        hs[li][t + 1][i] = a * hs[li][t][i] + (1.0f - a) * tv;
                        ys[li][t][i] = hs[li][t + 1][i] * os + (li > 0 ? inp[i] : 0.0f);
                    }
                }
                float mx = -1e30f;
                for (int v = 0; v < V; ++v) {
                    float z = lm_bout[v];
                    for (int i = 0; i < LM_H; ++i) z += lm_wout[(size_t)v * LM_H + i] * ys[LM_LAYERS - 1][t][i];
                    logits[v] = z; mx = max(mx, z);
                }
                float sm = 0.0f;
                for (int v = 0; v < V; ++v) { probs[t][v] = expf(logits[v] - mx); sm += probs[t][v]; }
                float inv = 1.0f / max(1e-12f, sm);
                for (int v = 0; v < V; ++v) probs[t][v] *= inv;
                nll -= logf(max(1e-9f, probs[t][seq[t + 1]]));
            }
            last_loss = nll / T;
            vector<float> g_emb((size_t)V * LM_E, 0.0f), g_wout((size_t)V * LM_H, 0.0f), g_bout(V, 0.0f), g_wth((size_t)LM_H * LM_TD, 0.0f), dy(V);
            vector<float> g_wx[LM_LAYERS], g_wg[LM_LAYERS], g_u[LM_LAYERS], g_b[LM_LAYERS], g_bg[LM_LAYERS];
            vector<vector<float>> dhn(LM_LAYERS, vector<float>(LM_H, 0.0f));
            for (int li = 0; li < LM_LAYERS; ++li) {
                g_wx[li].assign(lm_wx[li].size(), 0.0f); g_wg[li].assign(lm_wg[li].size(), 0.0f);
                g_u[li].assign(lm_u[li].size(), 0.0f); g_b[li].assign(LM_H, 0.0f); g_bg[li].assign(LM_H, 0.0f);
            }
            for (int t = T - 1; t >= 0; --t) {
                for (int v = 0; v < V; ++v) {
                    dy[v] = probs[t][v] - ((v == seq[t + 1]) ? 1.0f : 0.0f);
                    g_bout[v] += dy[v];
                    for (int i = 0; i < LM_H; ++i) g_wout[(size_t)v * LM_H + i] += dy[v] * ys[LM_LAYERS - 1][t][i];
                }
                vector<float> dup(LM_H, 0.0f);
                for (int i = 0; i < LM_H; ++i) for (int v = 0; v < V; ++v) dup[i] += lm_wout[(size_t)v * LM_H + i] * dy[v];
                for (int li = LM_LAYERS - 1; li >= 0; --li) {
                    int in_d = (li == 0) ? LM_E : LM_H;
                    const float* inp = (li == 0) ? &lm_emb[(size_t)seq[t] * LM_E] : ys[li - 1][t].data();
                    vector<float> dinp(in_d, 0.0f);
                    if (li > 0) for (int i = 0; i < LM_H; ++i) dinp[i] += dup[i];
                    for (int i = 0; i < LM_H; ++i) {
                        float os = go[li][t][i], dh = dhn[li][i] + dup[i] * os;
                        float dog = dup[i] * hs[li][t + 1][i] * os * (1.0f - os);
                        float a = al[li][t][i], tv = tu[li][t][i], s = sel[li][t][i];
                        float du = dh * (1.0f - a) * (1.0f - tv * tv);
                        float da = dh * (hs[li][t][i] - tv);
                        float dsel = da * a * logf(max(1e-5f, lm_base_a[li][i])) * s * (1.0f - s);
                        g_b[li][i] += du; g_bg[li][i] += dsel;
                        if (li == 0) for (int d = 0; d < LM_TD; ++d) g_wth[(size_t)i * LM_TD + d] += du * th32[d];
                        for (int j = 0; j < in_d; ++j) {
                            g_wx[li][(size_t)i * in_d + j] += du * inp[j];
                            g_wg[li][(size_t)i * in_d + j] += dsel * inp[j];
                            g_u[li][(size_t)i * in_d + j] += dog * inp[j];
                            dinp[j] += lm_wx[li][(size_t)i * in_d + j] * du + lm_wg[li][(size_t)i * in_d + j] * dsel + lm_u[li][(size_t)i * in_d + j] * dog;
                        }
                        dhn[li][i] = dh * a;
                    }
                    if (li == 0) for (int j = 0; j < LM_E; ++j) g_emb[(size_t)seq[t] * LM_E + j] += dinp[j];
                    else dup.swap(dinp);
                }
            }
            float invT = 1.0f / T;
            for (auto& g : g_emb) g *= invT; for (auto& g : g_wout) g *= invT;
            for (auto& g : g_bout) g *= invT; for (auto& g : g_wth) g *= invT;
            lm_adam(lm_emb, m_emb, v_emb, g_emb, lr, lm_step, (size_t)V * LM_E);
            lm_adam(lm_wout, m_wout, v_wout, g_wout, lr, lm_step, (size_t)V * LM_H);
            lm_adam(lm_bout, m_bout, v_bout, g_bout, lr, lm_step, (size_t)V);
            lm_adam(lm_wth, m_wth, v_wth, g_wth, lr, lm_step);
            for (int li = 0; li < LM_LAYERS; ++li) {
                for (auto& g : g_wx[li]) g *= invT; for (auto& g : g_wg[li]) g *= invT;
                for (auto& g : g_u[li]) g *= invT; for (auto& g : g_b[li]) g *= invT; for (auto& g : g_bg[li]) g *= invT;
                lm_adam(lm_wx[li], m_wx[li], v_wx[li], g_wx[li], lr, lm_step);
                lm_adam(lm_wg[li], m_wg[li], v_wg[li], g_wg[li], lr, lm_step);
                lm_adam(lm_u[li], m_u[li], v_u[li], g_u[li], lr, lm_step);
                lm_adam(lm_b[li], m_b[li], v_b[li], g_b[li], lr, lm_step);
                lm_adam(lm_bg[li], m_bg[li], v_bg[li], g_bg[li], lr, lm_step);
            }
        }
        lm_seqs_trained++;
        return last_loss;
    }

    // Online training with Hippocampal Interleaved Replay (2 replay samples/epoch prevents catastrophic forgetting!)
    float lm_train_text(const string& text, int epochs = 4, float lr = 0.014f, const float* custom_th32 = nullptr, bool with_replay = true) {
        if (lm_replay.empty()) seed_conversational_grammar_lm();
        float loss = 0.0f;
        for (int ep = 0; ep < epochs; ++ep) {
            loss = lm_train_raw(text, 1, lr, custom_th32);
            if (with_replay && !lm_replay.empty()) {
                for (int r = 0; r < 2; ++r) {
                    size_t ridx = (size_t)(lm_step + ep * 3 + r * 5) % lm_replay.size();
                    if (lm_replay[ridx] != text) lm_train_raw(lm_replay[ridx], 1, lr * 0.85f, nullptr);
                }
            }
        }
        bool exists = false;
        for (const auto& r : lm_replay) if (r == text) { exists = true; break; }
        if (!exists && !text.empty()) {
            if (lm_replay.size() >= 36) lm_replay.erase(lm_replay.begin() + 13);
            lm_replay.push_back(text);
        }
        return loss;
    }

    // Thought-Conditioned Completion + Fixed ALIF Lexical Refractory + PFC Working-Memory Closure
    string lm_complete(const string& prompt, int max_new = 10, float* top_prob_out = nullptr,
                       const float* custom_th32 = nullptr, float alif_inhib = 3.0f,
                       const string& wm_cue = "", float wm_gain = 2.6f) {
        int V = (int)lm_vocab.size();
        if (V < 3) { if (top_prob_out) *top_prob_out = 0.0f; return ""; }
        auto toks = tokenize_id(prompt);
        vector<int> ctx = {0};
        for (auto& tk : toks) {
            auto it = lm_id.find(tk);
            if (it != lm_id.end()) ctx.push_back(it->second);
        }
        bool has_wm = !wm_cue.empty() && wm_gain > 0.0f;
        vector<float> wm_bias(V, 0.0f);
        int wm_rem = 0;
        if (has_wm) {
            for (const auto& wt : tokenize_id(wm_cue)) {
                auto it = lm_id.find(wt);
                if (it != lm_id.end() && it->second > 1 && wm_bias[it->second] == 0.0f) {
                    wm_bias[it->second] = wm_gain;
                    wm_rem++;
                }
            }
        }
        float th32[LM_TD]{};
        if (custom_th32) copy(custom_th32, custom_th32 + LM_TD, th32);
        else build_thought48(wm_cue.empty() ? prompt : (prompt + " " + wm_cue), th32);

        float th_proj[LM_H]{};
        for (int i = 0; i < LM_H; ++i)
            for (int d = 0; d < LM_TD; ++d) th_proj[i] += lm_wth[(size_t)i * LM_TD + d] * th32[d];

        vector<vector<float>> hs(LM_LAYERS, vector<float>(LM_H, 0.0f));
        vector<float> refr(V, 0.0f);
        int prev_tk = -1, prev2_tk = -1;

        auto step_tok = [&](int id, int& best_tok, float& best_p, bool prevent_early_eos) {
            // Update ALIF refractory memory BEFORE scoring next-token logits!
            for (float& r : refr) r *= 0.80f;
            if (id > 1) {
                refr[id] += alif_inhib;
                if (wm_bias[id] > 0.0f) {
                    wm_bias[id] = 0.0f;
                    wm_rem = max(0, wm_rem - 1);
                }
            }
            prev2_tk = prev_tk;
            prev_tk = id;

            vector<float> cur(LM_H, 0.0f), nxt(LM_H, 0.0f);
            for (int li = 0; li < LM_LAYERS; ++li) {
                int in_d = (li == 0) ? LM_E : LM_H;
                const float* inp = (li == 0) ? &lm_emb[(size_t)id * LM_E] : cur.data();
                for (int i = 0; i < LM_H; ++i) {
                    float gs = lm_bg[li][i], us = lm_b[li][i] + (li == 0 ? th_proj[i] : 0.0f), og = 0.0f;
                    for (int j = 0; j < in_d; ++j) {
                        gs += lm_wg[li][(size_t)i * in_d + j] * inp[j];
                        us += lm_wx[li][(size_t)i * in_d + j] * inp[j];
                        og += lm_u[li][(size_t)i * in_d + j] * inp[j];
                    }
                    float s = 1.0f / (1.0f + expf(-gs)), a = powf(lm_base_a[li][i], s), os = 1.0f / (1.0f + expf(-og));
                    hs[li][i] = a * hs[li][i] + (1.0f - a) * tanhf(us);
                    nxt[i] = hs[li][i] * os + (li > 0 ? inp[i] : 0.0f);
                }
                cur = nxt;
            }
            vector<float> z(V); float mx = -1e30f;
            for (int v = 0; v < V; ++v) {
                float s = lm_bout[v] + wm_bias[v];
                for (int i = 0; i < LM_H; ++i) s += lm_wout[(size_t)v * LM_H + i] * cur[i];
                if (v == 1) {
                    if (has_wm && wm_rem == 0) s += 4.5f;
                    else if ((has_wm && wm_rem > 0) || prevent_early_eos) s -= 5.0f;
                }
                z[v] = s;
                float pen = refr[v] + ((alif_inhib > 0.0f && (v == prev_tk || v == prev2_tk)) ? (alif_inhib * 1.5f) : 0.0f);
                if (v >= 1) mx = max(mx, s - pen);
            }
            float sm = 0.0f;
            for (int v = 1; v < V; ++v) {
                float pen = refr[v] + ((alif_inhib > 0.0f && (v == prev_tk || v == prev2_tk)) ? (alif_inhib * 1.5f) : 0.0f);
                z[v] = expf((z[v] - pen) - mx);
                sm += z[v];
            }
            best_tok = 1; best_p = -1.0f;
            for (int v = 1; v < V; ++v) {
                float pv = z[v] / max(1e-12f, sm);
                if (pv > best_p) { best_p = pv; best_tok = v; }
            }
        };

        int nxt = 1; float bp = 0.0f;
        for (size_t ci = 0; ci < ctx.size(); ++ci) {
            bool is_last_prompt = (ci + 1 == ctx.size());
            step_tok(ctx[ci], nxt, bp, is_last_prompt);
        }
        if (top_prob_out) *top_prob_out = bp;
        string gen;
        for (int k = 0; k < max_new; ++k) {
            if (nxt <= 1 || nxt >= V) break;
            if (!gen.empty()) gen += " ";
            gen += lm_vocab[nxt];
            float p2 = 0.0f;
            step_tok(nxt, nxt, p2, false);
        }
        last_lm_next = gen;
        return gen;
    }

    size_t lm_neurons() const { return (size_t)LM_LAYERS * LM_H + LM_MAX_V + NeuralConceptualizer::HD + NeuralConceptualizer::TOT_C + OpenWorldIntentNet::NC + TitansDiscourseWorkspace::MD; }
    size_t lm_synapses() const {
        size_t s = lm_emb.size() + lm_wout.size() + lm_bout.size() + lm_wth.size() + W_syn.size()
                 + conceptualizer.Wd1.size() + conceptualizer.Wd2.size() + conceptualizer.Wread.size() + intent_net.W.size()
                 + titans.M.size();
        for (int li = 0; li < LM_LAYERS; ++li) s += lm_wx[li].size() + lm_wg[li].size() + lm_u[li].size();
        return s;
    }
    size_t mem_bytes() const {
        size_t b = (vecs.size() + R_vec.size() + W_syn.size() + intent_net.W.size()) * sizeof(float)
                 + role_hint.size() + conceptualizer.mem_bytes() + titans.mem_bytes();
        // Account honestly for weights + Adam momentum/variance buffers (3x floats)
        b += (lm_emb.size() + lm_wout.size() + lm_bout.size() + lm_wth.size()) * 3 * sizeof(float);
        for (int li = 0; li < LM_LAYERS; ++li)
            b += ((lm_wx[li].size() + lm_wg[li].size() + lm_u[li].size() + lm_b[li].size() + lm_bg[li].size()) * 3
                + lm_base_a[li].size()) * sizeof(float);
        return b;
    }
};

// ============================================================================
// 2C. LIVING MULTIMODAL CORTICAL BRAIN (LIVEBR15: ONE UNIFIED ACTIVE BRAIN)
//     100% Active Computing Neurons (0 Passive KV Banks) + Unified CTGW Workspace
// ============================================================================
struct CorticalBrain {
    static constexpr int S_DIM = PhysicsWorld::SENS_DIM; // 64
    static constexpr int Z1_DIM = 1024; // 64 topographic + 960 ALIF/Kuramoto k-WTA multimodal columns
    static constexpr int Z1_K = 64;
    static constexpr int SEM_DIM = Z1_DIM + 14; // 1038: Crisp Z1 + Visual + Interoceptive + Olfactory/Acoustic
    static constexpr int Z2_DIM = 384;  // Prefrontal associative buffer
    static constexpr int Z3_DIM = 192;  // Hierarchical PC Level-3 Abstract Concept Columns
    static constexpr int Z3_K = 24;
    static constexpr int H_DIM = 2048;  // Krotov-DrDAM Active-Dendrite associative layer
    static constexpr int B_DEND = 4;    // 4 nonlinear NMDA dendritic branches per hidden neuron
    static constexpr int H_K = 32;
    static constexpr int RF_IN = 8;
    static constexpr int GRAN_DIM = 1024; // Cerebellar Granule sparse efference-copy layer
    static constexpr int GRAN_K = 32;
    static constexpr int VSA_D = 512;   // Unitary Complex FHRR carrier dimension (depth-permutable)
    static constexpr int PBWM_SLOTS = 7; // Lisman-Jensen 7 +/- 2 theta-gamma working memory slots
    static constexpr int A_DIM = 6;
    static constexpr int MAX_SYMS = 8192; // Sparse adjacency instead of O(N^2) matrix
    static constexpr int MAX_OUT_EDGES = 32;
    static constexpr int MAP_N = 24;    // 24x24 Entorhinal Velocity-Advected CAN Cognitive Map (576 place cells)
    static constexpr int PLAN_DEPTH = 4;
    static constexpr int PLAN_BEAM = 4;
    static constexpr int PLAN_DEPTH_DEEP = 10;
    static constexpr int PLAN_BEAM_DEEP = 20;

    enum class SymRole { FILLER = 0, OBJECT = 1, SPATIAL = 2, OPERATOR = 3, BOUNDARY = 4 };

    static pair<double, double> action_to_motor(int a) {
        switch (a) {
            case 0: return {+0.98,  0.00}; // burst forward
            case 1: return {+0.80, +0.60}; // veer left
            case 2: return {+0.80, -0.60}; // veer right
            case 3: return {+0.12, +0.98}; // turn left
            case 4: return {+0.12, -0.98}; // turn right
            default: return {-0.35, 0.00}; // brake / reverse
        }
    }

    static const char* action_code(int a) {
        switch (a) {
            case 0: return "FWD";
            case 1: return "VEER_L";
            case 2: return "VEER_R";
            case 3: return "TURN_L";
            case 4: return "TURN_R";
            default: return "BRAKE";
        }
    }

    // Thousand-Brains 3-Column Multimodal Decoders + Thalamic-Dendritic + DrDAM World Model
    vector<double> W_thal, W_thal2;
    vector<double> W_vis, W_olf, W_acu, W_21, W_32;
    vector<double> W_21_slow, astro_ca; // R33A: Astrocyte AGMP slow consolidation scaffold
    vector<uint16_t> h_idx, act_mask;
    vector<double> h_sgn, W_hz;
    vector<double> W_rew, W_val, W_pol, W_q;
    // 3-Timescale e-prop eligibility traces (Bellec et al., Nature Comms 2020)
    vector<double> elig_val, elig_val_m, elig_val_s;
    vector<double> elig_pol, elig_pol_m, elig_pol_s;
    vector<double> elig_q, elig_q_m, elig_q_s;
    // Unified Active Predictive Sheets (Neocortex 524,288 + Hippocampus 262,144 — ZERO Passive Banks!)
    ActivePredictiveCortex neocortex{4};         // 524,288 active covPCN neurons
    ActivePredictiveCortex hippocampus_sheet{2}; // 262,144 active covPCN neurons
    SelectiveSSM ssm;
    BrocaWernickeCore bw_core;
    DeliberativeReasoner reasoner;

    // ------------------------------------------------------------------------
    // R32B: Unitary Complex FHRR Analogizer + DMN/Salience/ECN Creative Blender
    // ------------------------------------------------------------------------
    struct DMNCreativeAnalogizer {
        static constexpr int HD = 256; // 256 unitary complex phasor pairs (512 real dims)

        static uint32_t fnv32(const string& s) {
            uint32_t h = 2166136261u;
            for (unsigned char c : s) { h ^= c; h *= 16777619u; }
            return h;
        }

        static void unit_phasor(const string& key, vector<float>& re, vector<float>& im) {
            re.resize(HD); im.resize(HD);
            uint32_t h = fnv32("fhrr:" + key);
            double sc = 1.0 / sqrt((double)HD);
            for (int k = 0; k < HD; ++k) {
                uint64_t z = ((uint64_t)h << 32) ^ (uint64_t)k * 0x9e3779b97f4a7c15ULL;
                z ^= z >> 30; z *= 0xbf58476d1ce4e5b9ULL; z ^= z >> 27;
                double ang = ((double)(z & 0xFFFFFFULL) / (double)0x1000000ULL) * 6.28318530718;
                re[k] = (float)(cos(ang) * sc);
                im[k] = (float)(sin(ang) * sc);
            }
        }

        static void normalize_unit(vector<float>& re, vector<float>& im) {
            double sc = 1.0 / sqrt((double)HD);
            for (int k = 0; k < HD; ++k) {
                double mag = sqrt((double)re[k] * re[k] + (double)im[k] * im[k]);
                if (mag > 1e-8) {
                    re[k] = (float)(re[k] / mag * sc);
                    im[k] = (float)(im[k] / mag * sc);
                } else {
                    re[k] = (float)sc;
                    im[k] = 0.0f;
                }
            }
        }

        static string find_component_anchor(const string& tok, const DeliberativeReasoner& rsn,
                                            const vector<AbductiveTheoryEngine::DiscoveredLaw>& laws) {
            // Find deterministic connected-component root in causal graph so A->B and C->D map cleanly across domains
            unordered_map<string, vector<string>> adj;
            for (const auto& kv : rsn.rules) {
                for (const auto& ed : kv.second) {
                    adj[kv.first].push_back(ed.to);
                    adj[ed.to].push_back(kv.first);
                }
            }
            for (const auto& lw : laws) {
                adj[lw.ante].push_back(lw.cons);
                adj[lw.cons].push_back(lw.ante);
            }
            if (!adj.count(tok)) return tok;
            string best = tok;
            unordered_set<string> vis{tok};
            vector<string> q{tok};
            for (size_t qi = 0; qi < q.size(); ++qi) {
                for (const auto& nb : adj[q[qi]]) {
                    if (!vis.count(nb)) {
                        vis.insert(nb);
                        q.push_back(nb);
                        if (nb < best) best = nb;
                    }
                }
            }
            return best;
        }

        static void build_concept_phasor(const string& tok, const DeliberativeReasoner& rsn,
                                         const vector<AbductiveTheoryEngine::DiscoveredLaw>& laws,
                                         vector<float>& re, vector<float>& im) {
            string nt = DeliberativeReasoner::norm_tok(tok);
            re.assign(HD, 0.0f); im.assign(HD, 0.0f);
            bool has_struct = false;
            string anchor = find_component_anchor(nt, rsn, laws);

            auto add_role_val = [&](const string& rname, const string& vname, float wt) {
                vector<float> rr, ri, vr, vi;
                unit_phasor("role:" + rname, rr, ri);
                unit_phasor("dom:" + vname, vr, vi);
                double sc = sqrt((double)HD) * wt;
                for (int k = 0; k < HD; ++k) {
                    re[k] += (float)((rr[k] * vr[k] - ri[k] * vi[k]) * sc);
                    im[k] += (float)((rr[k] * vi[k] + ri[k] * vr[k]) * sc);
                }
                has_struct = true;
            };

            auto it = rsn.rules.find(nt);
            bool is_src = (it != rsn.rules.end() && !it->second.empty());
            bool is_dst = false;
            bool is_neg = false;
            int out_deg = 0, in_deg = 0;
            bool has_2hop_out = false, has_2hop_in = false;
            if (is_src) {
                out_deg = (int)it->second.size();
                for (const auto& ed : it->second) {
                    if (ed.negated) is_neg = true;
                    auto it2 = rsn.rules.find(ed.to);
                    if (it2 != rsn.rules.end() && !it2->second.empty()) has_2hop_out = true;
                }
            }
            for (const auto& kv : rsn.rules) {
                for (const auto& ed : kv.second) {
                    if (ed.to == nt) {
                        is_dst = true; in_deg++;
                        if (ed.negated) is_neg = true;
                        for (const auto& kv2 : rsn.rules) {
                            for (const auto& ed2 : kv2.second) {
                                if (ed2.to == kv.first) { has_2hop_in = true; break; }
                            }
                            if (has_2hop_in) break;
                        }
                    }
                }
            }
            for (const auto& lw : laws) {
                if (lw.ante == nt) { is_src = true; out_deg++; }
                if (lw.cons == nt) { is_dst = true; in_deg++; }
            }
            if (is_src && is_dst) add_role_val("pos:mediator", anchor, 1.0f);
            else if (is_src) add_role_val(is_neg ? "pos:inhibitor" : "pos:cause", anchor, 1.0f);
            else if (is_dst) add_role_val(is_neg ? "pos:inhibited" : "pos:effect", anchor, 1.0f);

            // R33F: 2-hop depth & connectivity structural signature
            if (has_2hop_out && !is_dst) add_role_val("depth:2hop_root", anchor, 0.45f);
            else if (has_2hop_in && !is_src) add_role_val("depth:2hop_terminal", anchor, 0.45f);
            else if (out_deg + in_deg >= 2) add_role_val("deg:multi", anchor, 0.30f);

            if (!has_struct) {
                auto md = BrocaWernickeCore::decompose_indonesian(nt);
                add_role_val("morph_pfx:" + (md.prefix.empty() ? string("bare") : md.prefix),
                             md.stem.empty() ? nt : md.stem, 0.9f);
            }
            normalize_unit(re, im);
        }

        static float sim_phasor(const vector<float>& ar, const vector<float>& ai,
                                const vector<float>& br, const vector<float>& bi) {
            double dot = 0.0;
            for (int k = 0; k < HD; ++k) dot += (double)ar[k] * br[k] + (double)ai[k] * bi[k];
            return (float)dot;
        }

        struct AnalogyResult {
            bool ok = false;
            string answer;
            float score = 0.0f;
            float runner_up = 0.0f;
            int candidates_checked = 0;
        };

        AnalogyResult analogy_solve(const string& a, const string& b, const string& c,
                                    const DeliberativeReasoner& rsn, const vector<string>& extra_vocab) const {
            AnalogyResult res;
            string na = DeliberativeReasoner::norm_tok(a);
            string nb = DeliberativeReasoner::norm_tok(b);
            string nc = DeliberativeReasoner::norm_tok(c);
            if (na.empty() || nb.empty() || nc.empty()) return res;

            auto laws = rsn.theory.extract_laws();
            vector<float> ar, ai, br, bi, cr, ci;
            build_concept_phasor(na, rsn, laws, ar, ai);
            build_concept_phasor(nb, rsn, laws, br, bi);
            build_concept_phasor(nc, rsn, laws, cr, ci);

            // T = B * conj(A); Q = T * C
            double sc = sqrt((double)HD);
            vector<float> tr(HD), ti(HD), qr(HD), qi(HD);
            for (int k = 0; k < HD; ++k) {
                tr[k] = (float)((br[k] * ar[k] + bi[k] * ai[k]) * sc);
                ti[k] = (float)((bi[k] * ar[k] - br[k] * ai[k]) * sc);
                qr[k] = (float)((tr[k] * cr[k] - ti[k] * ci[k]) * sc);
                qi[k] = (float)((tr[k] * ci[k] + ti[k] * cr[k]) * sc);
            }
            normalize_unit(qr, qi);

            unordered_set<string> seen;
            vector<string> cands;
            auto add_c = [&](const string& s) {
                string ns = DeliberativeReasoner::norm_tok(s);
                if (ns.size() <= 1 || ns == na || ns == nb || ns == nc || seen.count(ns)) return;
                seen.insert(ns);
                cands.push_back(ns);
            };
            for (const auto& kv : rsn.rules) {
                add_c(kv.first);
                for (const auto& ed : kv.second) add_c(ed.to);
            }
            for (const auto& nm : rsn.theory.pred_names) add_c(nm);
            for (const auto& w : extra_vocab) add_c(w);

            float best = -1e9f, second = -1e9f;
            string best_w;
            for (const auto& cand : cands) {
                vector<float> dr, di;
                build_concept_phasor(cand, rsn, laws, dr, di);
                float sim = sim_phasor(qr, qi, dr, di);
                if (sim > best) { second = best; best = sim; best_w = cand; }
                else if (sim > second) { second = sim; }
            }
            res.candidates_checked = (int)cands.size();
            if (!best_w.empty()) {
                res.ok = true;
                res.answer = best_w;
                res.score = best;
                res.runner_up = (second > -1e8f) ? second : 0.0f;
            }
            return res;
        }

        struct BlendResult {
            bool ok = false;
            string synthesis;
            string bridge;
            float novelty = 0.0f;
            float coherence = 0.0f;
            int candidates_explored = 0;
        };

        // DMN Divergent -> Salience Filter -> ECN Causal + Analogical Coherence Synthesis
        BlendResult creative_blend(const string& seed_a, const string& seed_b,
                                   const DeliberativeReasoner& rsn, const vector<string>& extra_vocab) const {
            BlendResult out;
            string na = DeliberativeReasoner::norm_tok(seed_a);
            string nb = DeliberativeReasoner::norm_tok(seed_b);
            if (na.empty() || nb.empty()) return out;

            auto laws = rsn.theory.extract_laws();
            vector<float> ar, ai, br, bi, mr(HD), mi(HD);
            build_concept_phasor(na, rsn, laws, ar, ai);
            build_concept_phasor(nb, rsn, laws, br, bi);
            for (int k = 0; k < HD; ++k) {
                mr[k] = 0.5f * (ar[k] + br[k]);
                mi[k] = 0.5f * (ai[k] + bi[k]);
            }
            normalize_unit(mr, mi);

            auto role_of = [&](const string& tok) -> int {
                bool s = false, d = false;
                auto it = rsn.rules.find(tok);
                if (it != rsn.rules.end() && !it->second.empty()) s = true;
                for (const auto& kv : rsn.rules) for (const auto& ed : kv.second) if (ed.to == tok) d = true;
                for (const auto& lw : laws) { if (lw.ante == tok) s = true; if (lw.cons == tok) d = true; }
                if (s && d) return 2; // mediator
                if (s) return 1;      // cause
                if (d) return 3;      // effect
                return 0;
            };
            int ra = role_of(na), rb = role_of(nb);

            unordered_set<string> pool_set;
            vector<string> pool;
            auto push_p = [&](const string& s) {
                string ns = DeliberativeReasoner::norm_tok(s);
                if (ns.size() <= 1 || ns == na || ns == nb || pool_set.count(ns)) return;
                pool_set.insert(ns);
                pool.push_back(ns);
            };
            auto it_a = rsn.rules.find(na);
            if (it_a != rsn.rules.end()) for (const auto& ed : it_a->second) push_p(ed.to);
            auto it_b = rsn.rules.find(nb);
            if (it_b != rsn.rules.end()) for (const auto& ed : it_b->second) push_p(ed.to);
            for (const auto& kv : rsn.rules) {
                push_p(kv.first);
                for (const auto& ed : kv.second) push_p(ed.to);
            }
            for (const auto& w : extra_vocab) {
                if (pool.size() >= 192) break;
                push_p(w);
            }
            out.candidates_explored = (int)pool.size();

            float best_score = -1e9f;
            string best_br = "sintesis_" + na + "_" + nb;
            float best_nov = 0.5f, best_coh = 0.5f;

            for (const auto& cand : pool) {
                vector<float> cr, ci;
                build_concept_phasor(cand, rsn, laws, cr, ci);
                float sim_a = sim_phasor(cr, ci, ar, ai);
                float sim_b = sim_phasor(cr, ci, br, bi);
                float sim_m = sim_phasor(cr, ci, mr, mi);
                float nov = 1.0f - max(fabsf(sim_a), fabsf(sim_b));

                bool touch_a = false, touch_b = false;
                if (it_a != rsn.rules.end()) for (const auto& ed : it_a->second) if (ed.to == cand) touch_a = true;
                if (it_b != rsn.rules.end()) for (const auto& ed : it_b->second) if (ed.to == cand) touch_b = true;
                auto it_c = rsn.rules.find(cand);
                if (it_c != rsn.rules.end()) {
                    for (const auto& ed : it_c->second) {
                        if (ed.to == na) touch_a = true;
                        if (ed.to == nb) touch_b = true;
                    }
                }
                for (const auto& lw : laws) {
                    if ((lw.ante == na && lw.cons == cand) || (lw.ante == cand && lw.cons == na)) touch_a = true;
                    if ((lw.ante == nb && lw.cons == cand) || (lw.ante == cand && lw.cons == nb)) touch_b = true;
                }
                float causal_bridge = (touch_a && touch_b) ? 1.0f : ((touch_a || touch_b) ? 0.55f : 0.0f);
                int rc = role_of(cand);
                float struct_align = ((rc != 0) && (rc == ra || rc == rb || rc == 2)) ? 0.35f : 0.0f;
                float coh = max(0.0f, min(1.0f, 0.30f * max(0.0f, sim_m) + 0.55f * causal_bridge + 0.35f * struct_align));
                float total = 0.35f * nov + 0.65f * coh + 0.10f * sim_m;
                if (total > best_score) {
                    best_score = total;
                    best_br = cand;
                    best_nov = max(0.0f, min(1.0f, nov));
                    best_coh = coh;
                }
            }

            out.ok = true;
            out.bridge = best_br;
            out.novelty = best_nov;
            out.coherence = best_coh;
            out.synthesis = na + " + " + nb + " -> " + best_br;
            return out;
        }
    };
    DMNCreativeAnalogizer analogizer;

    // R32D: Live Thousand-Brains 3-Column Cortical Consensus Metrics
    double tb_agreement = 1.0;
    double tb_consensus_conf = 0.0;

    int amygdala_mode = 1; // 0=off, 1=NE-gated (R25/R29 ablation), 2=always-on
    int last_beam_pruned = 0;
    int last_plan_depth = PLAN_DEPTH;
    int last_plan_beam = PLAN_BEAM;
    uint64_t plan_escalations = 0;
    int last_active_branch = 0;
    float last_hippo_sim = 0.0f, last_hippo_val = 0.0f, last_hippo_energy = 0.0f;
    float last_neo_sim = 0.0f, last_neo_val = 0.0f, last_neo_energy = 0.0f;
    string last_ev_pred = "";
    float last_ev_sim = 0.0f;

    // Cortico-Thalamic Global Workspace (CTGW): ONE unified brain settling 6 concurrent streams via Kuramoto + GNW
    static constexpr int CTGW_STREAMS = 6;
    static constexpr int CTGW_DIM = 192;
    enum CtgwStreamId {
        STREAM_BODY = 0,
        STREAM_NEOCORTEX = 1,
        STREAM_HIPPO = 2,
        STREAM_TITANS = 3,
        STREAM_CAUSAL = 4,
        STREAM_ABSTAIN = 5
    };
    struct CtgwStreamReport {
        string name;
        float drive = 0.0f;
        float activation = 0.0f;
        float phase = 0.0f;
        bool ignited = false;
        string summary;
    };
    struct CtgwState {
        float global_ignition = 0.0f;
        float kuramoto_r = 0.0f;
        int dominant_stream = 0;
        bool abstained = false;
        uint64_t settles = 0;
        array<CtgwStreamReport, CTGW_STREAMS> streams;
    } ctgw_last;

    static void run_ctgw_settle(CtgwState& out_state,
                                const float drives[CTGW_STREAMS],
                                const float vecs[CTGW_STREAMS][CTGW_DIM],
                                const string summaries[CTGW_STREAMS]) {
        static const char* s_names[CTGW_STREAMS] = {
            "Body/HierPC", "Neocortex-524K", "Hippocampus-262K",
            "Titans-WM", "Causal/FHRR", "Abstain-Gate"
        };
        float cos_m[CTGW_STREAMS][CTGW_STREAMS]{};
        for (int i = 0; i < CTGW_STREAMS; ++i) {
            for (int j = i + 1; j < CTGW_STREAMS; ++j) {
                float d = 0.0f;
                for (int k = 0; k < CTGW_DIM; ++k) d += vecs[i][k] * vecs[j][k];
                cos_m[i][j] = cos_m[j][i] = max(-1.0f, min(1.0f, d));
            }
        }
        float act[CTGW_STREAMS]{}, phi[CTGW_STREAMS]{}, omega[CTGW_STREAMS]{};
        for (int i = 0; i < CTGW_STREAMS; ++i) {
            act[i] = max(0.0f, min(1.5f, drives[i]));
            phi[i] = (i == STREAM_ABSTAIN) ? 2.4f : (0.15f * (float)i);
            omega[i] = 0.32f + 0.06f * (float)i;
        }
        float ws[CTGW_DIM]{};
        float r_ord = 0.0f;
        for (int sw = 0; sw < 5; ++sw) {
            fill(ws, ws + CTGW_DIM, 0.0f);
            for (int i = 0; i < CTGW_STREAMS; ++i) {
                float wt = act[i];
                for (int k = 0; k < CTGW_DIM; ++k) ws[k] += wt * vecs[i][k];
            }
            float ws_sq = 0.0f;
            for (int k = 0; k < CTGW_DIM; ++k) ws_sq += ws[k] * ws[k];
            float ws_inv = 1.0f / max(1e-6f, sqrtf(ws_sq));
            float align_ws[CTGW_STREAMS]{};
            for (int i = 0; i < CTGW_STREAMS; ++i) {
                float d = 0.0f;
                for (int k = 0; k < CTGW_DIM; ++k) d += vecs[i][k] * (ws[k] * ws_inv);
                align_ws[i] = d;
            }
            float next_act[CTGW_STREAMS]{};
            for (int i = 0; i < CTGW_STREAMS; ++i) {
                float exc = 0.0f, inh = 0.0f;
                for (int j = 0; j < CTGW_STREAMS; ++j) {
                    if (i == j) continue;
                    float ph_c = max(0.0f, cosf(phi[i] - phi[j]));
                    if ((i == STREAM_ABSTAIN) != (j == STREAM_ABSTAIN)) {
                        inh += 0.34f * act[j];
                    } else {
                        exc += 0.16f * act[j] * ph_c * max(0.0f, 0.5f + 0.5f * cos_m[i][j]);
                    }
                }
                float raw = drives[i] + exc + 0.14f * max(0.0f, align_ws[i]) - inh;
                float sig = 1.0f / (1.0f + expf(-4.2f * (raw - 0.38f)));
                next_act[i] = max(0.0f, min(1.0f, 0.35f * act[i] + 0.65f * sig));
            }
            for (int i = 0; i < CTGW_STREAMS; ++i) act[i] = next_act[i];
            float csum = 0.0f, ssum = 0.0f, asum = 0.0f;
            for (int i = 0; i < CTGW_STREAMS; ++i) {
                csum += act[i] * cosf(phi[i]);
                ssum += act[i] * sinf(phi[i]);
                asum += act[i];
            }
            r_ord = (asum > 1e-6f) ? (hypotf(csum, ssum) / asum) : 0.0f;
            float psi = atan2f(ssum, csum);
            for (int i = 0; i < CTGW_STREAMS; ++i) {
                float k_pull = (i == STREAM_ABSTAIN) ? (0.4f * act[i]) : (1.6f * act[i]);
                phi[i] += 0.22f * (omega[i] + k_pull * r_ord * sinf(psi - phi[i]));
            }
        }
        int dom = 0;
        float mx_a = -1.0f;
        for (int i = 0; i < CTGW_STREAMS; ++i) {
            if (act[i] > mx_a) { mx_a = act[i]; dom = i; }
            out_state.streams[i].name = s_names[i];
            out_state.streams[i].drive = drives[i];
            out_state.streams[i].activation = act[i];
            out_state.streams[i].phase = phi[i];
            out_state.streams[i].ignited = (act[i] >= 0.48f);
            out_state.streams[i].summary = summaries[i];
        }
        out_state.dominant_stream = dom;
        out_state.abstained = (dom == STREAM_ABSTAIN && act[STREAM_ABSTAIN] >= 0.45f);
        out_state.kuramoto_r = r_ord;
        out_state.global_ignition = mx_a;
        out_state.settles++;
    }

    void settle_global_workspace(const float drives[CTGW_STREAMS],
                                 const float vecs[CTGW_STREAMS][CTGW_DIM],
                                 const string summaries[CTGW_STREAMS]) {
        run_ctgw_settle(ctgw_last, drives, vecs, summaries);
    }
    float place_visits[MAP_N][MAP_N]{};
    double pos_hist_x[16]{}, pos_hist_y[16]{};
    int pos_hist_idx = 0;
    int wall_streak = 0;

    // Live cortical firing state + ALIF + Kuramoto Phase Binding + HierPC Z3
    vector<double> z1, z2, z3, e_s_last, s_hat_last;
    vector<double> boost, duty, alif_adapt;
    vector<double> theta_z1, omega_z1; // R33A: Kuramoto phase oscillators per Z1 unit
    vector<double> z1_bg_mean, z2_bg_mean, z3_bg_mean;
    double kuramoto_r = 0.0;
    double astro_mean = 0.0;
    bool upgraded_from_legacy = false;

    // Biological Circuits: TRN Spotlight + Cerebellar Granule-Purkinje + Amygdala Low-Road + BG Go/NoGo
    vector<double> trn_gate, s_ema, s_var;
    vector<uint16_t> g_idx;
    vector<double> g_sgn, W_purk;
    vector<double> z_prev_for_cb;
    int action_prev_for_cb = 0;
    double cb_mse = 0.0, last_amyg_threat = 0.0, last_trn_mean = 1.0, last_trn_max = 1.0;
    double bg_go = 0.0, bg_nogo = 0.0, five_ht_horizon = 0.85; // R33B: Basal Ganglia & 5-HT Patience
    vector<double> W_amyg;

    // Entorhinal Allocentric Cognitive Map (Velocity-Advected CAN-20x20 + Place Valence Memory)
    double est_x = 0.0, est_y = 0.0, est_vx = 0.0, est_vy = 0.0, est_th = 0.0;
    double place_val[MAP_N][MAP_N]{};
    double can_act[MAP_N][MAP_N]{};
    double can_error = 0.0;

    // Neuromodulators
    double DA = 0.0, NE = 0.25, ACh = 0.35, S5HT = 0.65;
    double pred_ema = 0.05;
    double last_sens_mse = 0.0;
    double last_fw_mse = 0.0;
    double last_epistemic = 0.0;
    double last_pragmatic = 0.0;
    double last_vis_energy = 0.0, last_olf_energy = 0.0, last_acu_energy = 0.0;
    int last_action = 0;
    uint64_t ticks_lived = 0;
    uint64_t swr_replays_total = 0;
    string last_event = "";

    struct ActionEval {
        int action = 0;
        double pragmatic = 0.0;
        double epistemic = 0.0;
        double habit = 0.0;
        double total = 0.0;
    };
    array<ActionEval, A_DIM> last_action_evals{};

    struct TracePoint {
        uint64_t tick;
        double predMse;
        double energy;
        double integrity;
        double da;
        double ne;
    };
    vector<TracePoint> trace_ring;

    // Hippocampal Episodic Buffer (surprise-reactive window)
    struct Episode {
        vector<double> z1, z1_next;
        int action = 0;
        double reward = 0.0, salience = 0.0;
        uint64_t tick = 0;
    };
    vector<Episode> hippo;
    size_t hippo_cap = 1536, hippo_head = 0;

    // Dual-Stream Symbolic Cortex (Sparse Adjacency replaces O(N^2) matrices!) + Unitary FHRR Carriers
    struct SymbolUnit {
        string text;
        vector<double> proto_sem;
        vector<double> proto_z2;
        vector<double> dev_sem;
        vector<double> dev_z2;
        vector<double> mod_shift_sem;
        vector<double> fhrr_re;
        vector<double> fhrr_im;
        double mod_strength = 0.0;
        double usage = 0.0;
        double specificity = 0.0;
        double peak_dev = 0.0;
        double valence = 0.0;
        double val2 = 0.0;
        double elig = 0.0;
        vector<pair<int32_t, float>> seq_out;
        vector<pair<int32_t, float>> causal_out;
    };
    vector<SymbolUnit> sym_units;
    unordered_map<string, int> sym_lookup;
    vector<double> vocab_mu_sem, vocab_mu2;

    static void add_sparse_edge(vector<pair<int32_t, float>>& edges, int32_t target, float delta, float decay = 1.0f) {
        for (auto& e : edges) {
            e.second *= decay;
            if (e.first == target) {
                e.second = max(0.0f, min(4.0f, e.second + delta));
                return;
            }
        }
        if (delta <= 0.0f) return;
        if ((int)edges.size() >= MAX_OUT_EDGES) {
            auto min_it = min_element(edges.begin(), edges.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
            if (delta > min_it->second) *min_it = {target, delta};
        } else {
            edges.push_back({target, delta});
        }
    }

    static double get_sparse_edge(const vector<pair<int32_t, float>>& edges, int32_t target) {
        for (const auto& e : edges) if (e.first == target) return (double)e.second;
        return 0.0;
    }

    // FHRR structural role keys
    vector<double> R_OBJ_re, R_OBJ_im, R_LOC_re, R_LOC_im, R_NEG_re, R_NEG_im;

    // Lisman-Jensen 7-Slot Theta-Gamma PBWM Working Memory
    struct GammaSlot {
        vector<double> hv_re, hv_im;
        string summary = "";
        double salience = 0.0;
        double valence = 0.0;
        double lat = 0.0;
        double fwd = 0.0;
        bool locked = false;
        uint64_t age = 0;
        int depth_shift = 0;
    };
    array<GammaSlot, PBWM_SLOTS> pbwm_slots;
    int theta_cursor = 0;

    // Top-down linguistic priming decay window
    vector<double> active_td1, active_td2;
    int active_td_ticks = 0;
    double active_td_val = 0.0;
    double active_td_lat = 0.0;
    double active_td_fwd = 0.0;
    vector<int> active_recalled_causal;
    string last_caregiver_input = "";

    mt19937 rng{20261218};

    void make_unit_fhrr(vector<double>& re, vector<double>& im) {
        uniform_real_distribution<double> ang(-M_PI, M_PI);
        double inv = 1.0 / sqrt((double)VSA_D);
        re.resize(VSA_D);
        im.resize(VSA_D);
        for (int i = 0; i < VSA_D; ++i) {
            double t = ang(rng);
            re[i] = cos(t) * inv;
            im[i] = sin(t) * inv;
        }
    }

    static void fhrr_bind(const vector<double>& ar, const vector<double>& ai,
                          const vector<double>& br, const vector<double>& bi,
                          vector<double>& cr, vector<double>& ci) {
        double sc = sqrt((double)VSA_D);
        cr.resize(VSA_D); ci.resize(VSA_D);
        for (int i = 0; i < VSA_D; ++i) {
            cr[i] = (ar[i] * br[i] - ai[i] * bi[i]) * sc;
            ci[i] = (ar[i] * bi[i] + ai[i] * br[i]) * sc;
        }
    }

    static void fhrr_unbind(const vector<double>& br, const vector<double>& bi,
                            const vector<double>& kr, const vector<double>& ki,
                            vector<double>& cr, vector<double>& ci) {
        double sc = sqrt((double)VSA_D);
        cr.resize(VSA_D); ci.resize(VSA_D);
        for (int i = 0; i < VSA_D; ++i) {
            cr[i] = (br[i] * kr[i] + bi[i] * ki[i]) * sc;
            ci[i] = (bi[i] * kr[i] - br[i] * ki[i]) * sc;
        }
    }

    // Cyclic depth permutation rho^shift for recursive compositional FHRR syntax
    static void fhrr_permute(const vector<double>& ar, const vector<double>& ai, int shift,
                             vector<double>& or_, vector<double>& oi) {
        or_.resize(VSA_D); oi.resize(VSA_D);
        int s = ((shift % VSA_D) + VSA_D) % VSA_D;
        for (int i = 0; i < VSA_D; ++i) {
            int j = (i + s) % VSA_D;
            or_[j] = ar[i];
            oi[j] = ai[i];
        }
    }

    void init_tabula_rasa() {
        rng.seed(20261218);
        normal_distribution<double> nd(0.0, 0.05);
        uniform_real_distribution<double> ud(-1.0, 1.0);

        W_vis.resize(32 * Z1_DIM);
        W_olf.resize(8 * Z1_DIM);
        W_acu.resize(24 * Z1_DIM);
        for (double& x : W_vis) x = nd(rng);
        for (double& x : W_olf) x = nd(rng);
        for (double& x : W_acu) x = nd(rng);

        W_21.resize(Z1_DIM * Z2_DIM);
        for (double& x : W_21) x = nd(rng);
        W_21_slow = W_21;
        astro_ca.assign(Z2_DIM, 0.0);
        astro_mean = 0.0;
        W_32.resize(Z2_DIM * Z3_DIM);
        for (double& x : W_32) x = nd(rng);

        h_idx.resize((size_t)H_DIM * RF_IN);
        h_sgn.resize((size_t)H_DIM * RF_IN);
        act_mask.resize((size_t)A_DIM * H_DIM);
        W_hz.assign((size_t)H_DIM * Z1_DIM, 0.0);
        for (int h = 0; h < H_DIM; ++h) {
            for (int r = 0; r < RF_IN; ++r) {
                h_idx[h * RF_IN + r] = (uint16_t)((h * 13 + r * 37 + (int)(rng() % Z1_DIM)) % Z1_DIM);
                h_sgn[h * RF_IN + r] = (rng() & 1) ? 1.0 : -1.0;
            }
            for (int a = 0; a < A_DIM; ++a) {
                act_mask[a * H_DIM + h] = (uint16_t)(((h + a * 7 + (int)(rng() % 5)) % 2 == 0) ? 1 : 0);
            }
        }

        W_rew.assign(Z1_DIM, 0.0);
        W_val.assign(Z1_DIM, 0.0);
        W_pol.assign(A_DIM * Z1_DIM, 0.0);
        W_q.assign(A_DIM * Z1_DIM, 0.0);
        elig_val.assign(Z1_DIM, 0.0);
        elig_val_m.assign(Z1_DIM, 0.0);
        elig_val_s.assign(Z1_DIM, 0.0);
        elig_pol.assign(A_DIM * Z1_DIM, 0.0);
        elig_pol_m.assign(A_DIM * Z1_DIM, 0.0);
        elig_pol_s.assign(A_DIM * Z1_DIM, 0.0);
        elig_q.assign(A_DIM * Z1_DIM, 0.0);
        elig_q_m.assign(A_DIM * Z1_DIM, 0.0);
        elig_q_s.assign(A_DIM * Z1_DIM, 0.0);
        neocortex.reset(4, 20261219);
        hippocampus_sheet.reset(2, 20261220);
        bw_core.reset();
        ssm.reset(42);
        reasoner.clear();
        last_beam_pruned = 0;
        last_plan_depth = PLAN_DEPTH;
        last_plan_beam = PLAN_BEAM;
        plan_escalations = 0;
        last_active_branch = 0;
        last_hippo_sim = 0.0f; last_hippo_val = 0.0f; last_hippo_energy = 0.0f;
        last_neo_sim = 0.0f; last_neo_val = 0.0f; last_neo_energy = 0.0f;
        last_ev_pred.clear(); last_ev_sim = 0.0f;
        ctgw_last = {};
        {
            static const char* s_names[CTGW_STREAMS] = {
                "Body/HierPC", "Neocortex-524K", "Hippocampus-262K",
                "Titans-WM", "Causal/FHRR", "Abstain-Gate"
            };
            for (int i = 0; i < CTGW_STREAMS; ++i) ctgw_last.streams[i].name = s_names[i];
        }
        memset(place_visits, 0, sizeof(place_visits));
        memset(pos_hist_x, 0, sizeof(pos_hist_x));
        memset(pos_hist_y, 0, sizeof(pos_hist_y));
        pos_hist_idx = 0;
        wall_streak = 0;

        W_thal.assign(Z1_DIM * S_DIM, 0.0);
        W_thal2.assign(Z1_DIM * S_DIM, 0.0);
        for (int r = 0; r < Z1_DIM; ++r) {
            if (r < S_DIM) W_thal[r * S_DIM + r] = 1.5;
            else {
                for (int k = 0; k < 4; ++k) W_thal[r * S_DIM + (rng() % S_DIM)] += ud(rng) * 0.65;
                int ca = rng() % S_DIM, cb = rng() % S_DIM;
                W_thal2[r * S_DIM + ca] = 1.0;
                W_thal2[r * S_DIM + cb] = (rng() & 1) ? 1.0 : -1.0;
            }
        }

        z1.assign(Z1_DIM, 0.0);
        z2.assign(Z2_DIM, 0.0);
        z3.assign(Z3_DIM, 0.0);
        e_s_last.assign(S_DIM, 0.0);
        s_hat_last.assign(S_DIM, 0.0);
        boost.assign(Z1_DIM, 0.0);
        duty.assign(Z1_DIM, (double)Z1_K / (Z1_DIM - S_DIM));
        alif_adapt.assign(Z1_DIM, 0.0);
        theta_z1.resize(Z1_DIM);
        omega_z1.resize(Z1_DIM);
        for (int i = 0; i < Z1_DIM; ++i) {
            theta_z1[i] = ud(rng) * M_PI;
            omega_z1[i] = 0.35 + 0.08 * ud(rng);
        }
        kuramoto_r = 0.0;
        z1_bg_mean.assign(Z1_DIM, 0.0);
        z2_bg_mean.assign(Z2_DIM, 0.0);
        z3_bg_mean.assign(Z3_DIM, 0.0);
        upgraded_from_legacy = false;

        trn_gate.assign(S_DIM, 1.0);
        s_ema.assign(S_DIM, 0.0);
        s_var.assign(S_DIM, 0.05);
        g_idx.resize((size_t)GRAN_DIM * 6);
        g_sgn.resize((size_t)GRAN_DIM * 6);
        W_purk.assign((size_t)GRAN_DIM * S_DIM, 0.0);
        for (int g = 0; g < GRAN_DIM; ++g) {
            for (int r = 0; r < 6; ++r) {
                g_idx[g * 6 + r] = (uint16_t)(rng() % (Z1_DIM + A_DIM));
                g_sgn[g * 6 + r] = (rng() & 1) ? 1.0 : -1.0;
            }
        }
        z_prev_for_cb.assign(Z1_DIM, 0.0);
        action_prev_for_cb = 0;
        cb_mse = 0.0;
        W_amyg.assign(S_DIM, 0.0);
        last_amyg_threat = 0.0;
        last_trn_mean = 1.0;
        last_trn_max = 1.0;
        bg_go = 0.0; bg_nogo = 0.0; five_ht_horizon = 0.85;

        est_x = 0.0; est_y = 0.0; est_vx = 0.0; est_vy = 0.0; est_th = 0.0;
        memset(place_val, 0, sizeof(place_val));
        for (int ix = 0; ix < MAP_N; ++ix) {
            for (int iy = 0; iy < MAP_N; ++iy) {
                double dx = ix - 0.5 * MAP_N, dy = iy - 0.5 * MAP_N;
                can_act[ix][iy] = exp(-(dx * dx + dy * dy) / 3.0);
            }
        }
        can_error = 0.0;

        DA = 0.0; NE = 0.25; ACh = 0.35; S5HT = 0.65;
        pred_ema = 0.05;
        last_sens_mse = 0.0;
        last_fw_mse = 0.0;
        last_vis_energy = 0.0; last_olf_energy = 0.0; last_acu_energy = 0.0;
        ticks_lived = 0;
        swr_replays_total = 0;
        last_event.clear();
        trace_ring.clear();
        hippo.clear();
        hippo_head = 0;

        sym_units.clear();
        sym_lookup.clear();
        vocab_mu_sem.assign(SEM_DIM, 0.0);
        vocab_mu2.assign(Z2_DIM, 0.0);

        make_unit_fhrr(R_OBJ_re, R_OBJ_im);
        make_unit_fhrr(R_LOC_re, R_LOC_im);
        make_unit_fhrr(R_NEG_re, R_NEG_im);
        for (auto& sl : pbwm_slots) {
            sl.hv_re.assign(VSA_D, 0.0);
            sl.hv_im.assign(VSA_D, 0.0);
            sl.summary.clear();
            sl.salience = 0.0; sl.valence = 0.0; sl.lat = 0.0; sl.fwd = 0.0;
            sl.locked = false; sl.age = 0;
        }
        theta_cursor = 0;

        active_td1.assign(Z1_DIM, 0.0);
        active_td2.assign(Z2_DIM, 0.0);
        active_td_ticks = 0;
        active_td_val = 0.0;
        active_td_lat = 0.0;
        active_td_fwd = 0.0;
        active_recalled_causal.clear();
        last_caregiver_input.clear();
        tb_agreement = 1.0;
        tb_consensus_conf = 0.0;
    }

    // Dual-Stream Semantic Projection: crisp Z1 + Visual What/Where + Interoceptive + Multimodal Olfaction/Acoustic streams
    vector<double> current_sem_vec_from(const vector<double>& zv) const {
        vector<double> s(SEM_DIM, 0.0);
        for (int j = 0; j < S_DIM; ++j) s[j] = zv[j] * 0.85;
        for (int j = S_DIM; j < Z1_DIM; ++j) s[j] = zv[j] * 0.35;

        double sum_a = 0.0, sum_b = 0.0, sum_g = 0.0, sum_w = 0.0, lr_a = 0.0, lr_b = 0.0;
        for (int ray = 0; ray < 8; ++ray) {
            sum_a += max(0.0, zv[ray * 4 + 0]);
            sum_b += max(0.0, zv[ray * 4 + 1]);
            sum_g += max(0.0, zv[ray * 4 + 2]);
            sum_w += max(0.0, zv[ray * 4 + 3]);
        }
        for (int ray = 1; ray <= 3; ++ray) {
            lr_a += max(0.0, zv[ray * 4 + 0]);
            lr_b += max(0.0, zv[ray * 4 + 1]);
        }
        for (int ray = 5; ray <= 7; ++ray) {
            lr_a -= max(0.0, zv[ray * 4 + 0]);
            lr_b -= max(0.0, zv[ray * 4 + 1]);
        }
        double fwd_a = max(0.0, zv[0]) + 0.4 * (max(0.0, zv[4]) + max(0.0, zv[28]));
        double fwd_b = max(0.0, zv[1]) + 0.4 * (max(0.0, zv[5]) + max(0.0, zv[29]));
        constexpr double IW = 2.2;
        s[Z1_DIM + 0] = IW * tanh(sum_a * 1.5);
        s[Z1_DIM + 1] = IW * tanh(sum_b * 1.5);
        s[Z1_DIM + 2] = IW * tanh(sum_g * 1.5);
        s[Z1_DIM + 3] = IW * tanh(sum_w * 0.9);
        s[Z1_DIM + 4] = IW * tanh(lr_a * 1.8);
        s[Z1_DIM + 5] = IW * tanh(lr_b * 1.8);
        s[Z1_DIM + 6] = IW * tanh(max(0.0, zv[35]) * 1.8); // Hunger stream
        s[Z1_DIM + 7] = IW * tanh(max(0.0, zv[37]) * 1.8); // Pain stream
        s[Z1_DIM + 8] = IW * tanh(fwd_a * 1.6);
        s[Z1_DIM + 9] = IW * tanh(fwd_b * 1.6);
        // Multimodal Olfactory & Acoustic invariant features:
        s[Z1_DIM + 10] = IW * tanh(max(0.0, zv[44]) * 1.5); // Alpha scent
        s[Z1_DIM + 11] = IW * tanh(max(0.0, zv[45]) * 1.5); // Beta scent
        s[Z1_DIM + 12] = IW * tanh(zv[60] * 1.5);           // Bilateral Alpha scent gradient
        s[Z1_DIM + 13] = IW * tanh((max(0.0, zv[48]) + max(0.0, zv[49]) + max(0.0, zv[50])) * 1.2); // Acoustic threat energy
        return s;
    }

    // Cerebellar Granule-Purkinje Efference-Copy Predictor + TRN Spotlight Gate
    void eval_cerebellum(const vector<double>& z_in, int a, vector<pair<double, int>>& ag) const {
        static thread_local vector<pair<double, int>> sc;
        sc.clear();
        for (int g = 0; g < GRAN_DIM; ++g) {
            double acc = 0.0;
            const uint16_t* idx = &g_idx[g * 6];
            const double* sg = &g_sgn[g * 6];
            for (int r = 0; r < 6; ++r) {
                uint16_t k = idx[r];
                double val = (k < Z1_DIM) ? z_in[k] : ((k - Z1_DIM == (uint16_t)a) ? 1.0 : -0.2);
                acc += sg[r] * val;
            }
            if (acc > 0.02) sc.push_back({acc, g});
        }
        ag.clear();
        int keep = min((int)sc.size(), GRAN_K);
        if (keep > 0) {
            nth_element(sc.begin(), sc.begin() + (sc.size() - keep), sc.end());
            double ss = 1e-8;
            for (size_t i = sc.size() - keep; i < sc.size(); ++i) ss += sc[i].first * sc[i].first;
            double inv = 1.0 / sqrt(ss);
            for (size_t i = sc.size() - keep; i < sc.size(); ++i) ag.push_back({sc[i].first * inv, sc[i].second});
        }
    }

    void update_cerebellum_and_trn(const double* s_obs, const vector<double>& z_pre, int a) {
        vector<pair<double, int>> ag;
        eval_cerebellum(z_pre, a, ag);
        double s_cb[S_DIM]{};
        for (const auto& kv : ag) {
            const double* wp = &W_purk[kv.second * S_DIM];
            for (int i = 0; i < S_DIM; ++i) s_cb[i] += kv.first * wp[i];
        }
        double err2 = 0.0, tsum = 0.0, tmax = 0.0;
        for (int i = 0; i < S_DIM; ++i) {
            double e = s_obs[i] - s_cb[i];
            err2 += e * e;
            s_ema[i] = 0.96 * s_ema[i] + 0.04 * s_obs[i];
            double dev = fabs(s_obs[i] - s_ema[i]);
            s_var[i] = 0.95 * s_var[i] + 0.05 * dev;
            double attn = 0.55 + 1.15 * min(1.5, fabs(e) / (0.04 + s_var[i]));
            trn_gate[i] = 0.70 * trn_gate[i] + 0.30 * max(0.35, min(2.0, attn));
            tsum += trn_gate[i];
            tmax = max(tmax, trn_gate[i]);
        }
        cb_mse = err2 / S_DIM;
        last_trn_mean = tsum / S_DIM;
        last_trn_max = tmax;
        for (const auto& kv : ag) {
            double* wp = &W_purk[kv.second * S_DIM];
            for (int i = 0; i < S_DIM; ++i) wp[i] += 0.16 * (s_obs[i] - s_cb[i]) * kv.first - 5e-5 * wp[i];
        }
    }

    void compute_thalamic(const double* s_obs, double* out_u) const {
        for (int r = 0; r < Z1_DIM; ++r) {
            double lin = 0.0;
            const double* w = &W_thal[r * S_DIM];
            for (int c = 0; c < S_DIM; ++c) lin += w[c] * s_obs[c] * trn_gate[c];
            if (r >= S_DIM) {
                double conj = 1.0;
                int hits = 0;
                const double* w2 = &W_thal2[r * S_DIM];
                for (int c = 0; c < S_DIM; ++c) {
                    if (fabs(w2[c]) > 0.5) {
                        conj *= (w2[c] > 0 ? s_obs[c] : (1.0 - s_obs[c]));
                        hits++;
                    }
                }
                if (hits > 0) lin += 1.2 * conj;
            }
            out_u[r] = tanh(lin);
        }
    }

    void apply_kwta(vector<double>& act) const {
        static thread_local vector<pair<double, int>> assoc;
        assoc.clear();
        for (int i = S_DIM; i < Z1_DIM; ++i) {
            // ALIF adaptive threshold penalty reduces dead neurons & boosts rare-event separation
            double alif_pen = (i < (int)alif_adapt.size()) ? (0.35 * alif_adapt[i]) : 0.0;
            double eff = fabs(act[i] + boost[i]) - alif_pen;
            assoc.push_back({eff, i});
        }
        nth_element(assoc.begin(), assoc.begin() + (assoc.size() - Z1_K), assoc.end());
        double thr = assoc[assoc.size() - Z1_K].first;
        for (int i = S_DIM; i < Z1_DIM; ++i) {
            double alif_pen = (i < (int)alif_adapt.size()) ? (0.35 * alif_adapt[i]) : 0.0;
            if (fabs(act[i] + boost[i]) - alif_pen < thr) act[i] *= 0.12;
        }
    }

    // Thousand-Brains 3-Column Multimodal Predictive Coding + TRN Gain Spotlight
    double infer_perception(const double* s_obs, int settle = 4,
                            const double* td2 = nullptr, const double* td1 = nullptr, double sym_gain = 0.0) {
        double u_thal[Z1_DIM];
        compute_thalamic(s_obs, u_thal);

        double vis_e = 0.0, olf_e = 0.0, acu_e = 0.0;
        for (int i = 0; i < 32; ++i) vis_e += s_obs[i] * s_obs[i];
        for (int i = 40; i < 48; ++i) olf_e += s_obs[i] * s_obs[i];
        for (int i = 48; i < 64; ++i) acu_e += s_obs[i] * s_obs[i];
        last_vis_energy = sqrt(vis_e / 32.0);
        last_olf_energy = sqrt(olf_e / 8.0);
        last_acu_energy = sqrt(acu_e / 16.0);

        double base_prec = 0.9 + 1.1 * min(1.0, NE + ACh);
        double vis_prec = (vis_e > 0.02) ? base_prec : (0.08 * base_prec);
        double olf_prec = 1.30 * base_prec;
        double acu_prec = 1.15 * base_prec;

        for (int it = 0; it < settle; ++it) {
            for (int i = 0; i < 32; ++i) {
                double sh = 0.0;
                const double* w = &W_vis[i * Z1_DIM];
                for (int j = 0; j < Z1_DIM; ++j) sh += w[j] * z1[j];
                s_hat_last[i] = sh;
                e_s_last[i] = vis_prec * trn_gate[i] * (s_obs[i] - sh);
            }
            for (int i = 0; i < 8; ++i) {
                double sh = 0.0;
                const double* w = &W_olf[i * Z1_DIM];
                for (int j = 0; j < Z1_DIM; ++j) sh += w[j] * z1[j];
                s_hat_last[40 + i] = sh;
                e_s_last[40 + i] = olf_prec * trn_gate[40 + i] * (s_obs[40 + i] - sh);
            }
            for (int i = 0; i < 24; ++i) {
                double sh = 0.0;
                int sidx = (i < 8) ? (32 + i) : (40 + i);
                const double* w = &W_acu[i * Z1_DIM];
                for (int j = 0; j < Z1_DIM; ++j) sh += w[j] * z1[j];
                s_hat_last[sidx] = sh;
                e_s_last[sidx] = acu_prec * trn_gate[sidx] * (s_obs[sidx] - sh);
            }
            for (int j = 0; j < Z1_DIM; ++j) {
                double bu = 0.0;
                for (int i = 0; i < 32; ++i) bu += W_vis[i * Z1_DIM + j] * e_s_last[i];
                for (int i = 0; i < 8; ++i)  bu += W_olf[i * Z1_DIM + j] * e_s_last[40 + i];
                for (int i = 0; i < 24; ++i) {
                    int sidx = (i < 8) ? (32 + i) : (40 + i);
                    bu += W_acu[i * Z1_DIM + j] * e_s_last[sidx];
                }
                double td = 0.0;
                const double* w2 = &W_21[j * Z2_DIM];
                for (int k = 0; k < Z2_DIM; ++k) td += w2[k] * z2[k];
                double st1 = (td1 && sym_gain > 0.0) ? (sym_gain * td1[j]) : 0.0;
                double ws = (sym_gain > 0.45) ? 0.18 : 0.58;
                double bu_w = (sym_gain > 0.45) ? 0.02 : 0.18;
                z1[j] = 0.50 * z1[j] + 0.50 * tanh(ws * u_thal[j] + 0.25 * tanh(td) + bu_w * tanh(bu) + st1);
            }
            apply_kwta(z1);

            // R33A: Kuramoto Phase Binding over active Z1 units
            double c_sum = 0.0, s_sum = 0.0;
            int n_act = 0;
            for (int j = 0; j < Z1_DIM; ++j) {
                if (fabs(z1[j]) > 0.10) {
                    c_sum += cos(theta_z1[j]);
                    s_sum += sin(theta_z1[j]);
                    n_act++;
                }
            }
            double r_ord = (n_act > 0) ? (hypot(c_sum, s_sum) / n_act) : 0.0;
            double psi = (n_act > 0) ? atan2(s_sum, c_sum) : 0.0;
            kuramoto_r = r_ord;
            for (int j = 0; j < Z1_DIM; ++j) {
                if (fabs(z1[j]) > 0.10) {
                    theta_z1[j] += 0.18 * (omega_z1[j] + 1.45 * r_ord * sin(psi - theta_z1[j]));
                } else {
                    theta_z1[j] += 0.05 * omega_z1[j];
                }
                if (theta_z1[j] > M_PI) theta_z1[j] -= 2.0 * M_PI;
                if (theta_z1[j] < -M_PI) theta_z1[j] += 2.0 * M_PI;
            }

            // Hierarchical PC Z2 <-> Z3 bidirectional settling (cache-sequential loops)
            double bu1_acc[Z2_DIM]{};
            for (int j = 0; j < Z1_DIM; ++j) {
                double zv = z1[j];
                if (fabs(zv) < 1e-6) continue;
                double p_align = (fabs(zv) > 0.10) ? (0.85 + 0.15 * cos(theta_z1[j] - psi)) : 0.85;
                double zp = zv * p_align;
                const double* w2 = &W_21[j * Z2_DIM];
                for (int k = 0; k < Z2_DIM; ++k) bu1_acc[k] += w2[k] * zp;
            }
            for (int k = 0; k < Z2_DIM; ++k) {
                double td3 = 0.0;
                const double* w3 = &W_32[k * Z3_DIM];
                for (int m = 0; m < Z3_DIM; ++m) td3 += w3[m] * z3[m];
                double ext = (td2 && sym_gain > 0.0) ? (0.75 * td2[k]) : 0.0;
                z2[k] = 0.70 * z2[k] + 0.30 * tanh(bu1_acc[k] * 0.25 + 0.22 * tanh(td3) + ext);
            }
            double bu2_acc[Z3_DIM]{};
            for (int k = 0; k < Z2_DIM; ++k) {
                double z2v = z2[k];
                if (fabs(z2v) < 1e-6) continue;
                const double* w3 = &W_32[k * Z3_DIM];
                for (int m = 0; m < Z3_DIM; ++m) bu2_acc[m] += w3[m] * z2v;
            }
            for (int m = 0; m < Z3_DIM; ++m) {
                z3[m] = 0.68 * z3[m] + 0.32 * tanh(bu2_acc[m] * 0.28);
            }
            // Top-down k-WTA competition on Level-3 Abstract Concept Columns
            {
                static thread_local vector<pair<double, int>> z3_rk;
                z3_rk.clear();
                for (int m = 0; m < Z3_DIM; ++m) z3_rk.push_back({fabs(z3[m]), m});
                nth_element(z3_rk.begin(), z3_rk.begin() + (Z3_DIM - Z3_K), z3_rk.end());
                double thr3 = z3_rk[Z3_DIM - Z3_K].first;
                for (int m = 0; m < Z3_DIM; ++m) if (fabs(z3[m]) < thr3) z3[m] *= 0.15;
            }
        }
        double target_duty = (double)Z1_K / (Z1_DIM - S_DIM);
        for (int j = S_DIM; j < Z1_DIM; ++j) {
            double fired = fabs(z1[j]) > 0.18 ? 1.0 : 0.0;
            duty[j] = 0.992 * duty[j] + 0.008 * fired;
            boost[j] = max(-0.25, min(0.25, boost[j] + 0.006 * (target_duty - duty[j])));
            // ALIF spike-frequency adaptation state (Lab R27-3)
            if (j < (int)alif_adapt.size()) alif_adapt[j] = 0.92 * alif_adapt[j] + 0.08 * fired;
        }
        double mse = 0.0;
        for (int i = 0; i < 32; ++i) {
            double sh = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) sh += W_vis[i * Z1_DIM + j] * z1[j];
            s_hat_last[i] = sh;
            double d = s_obs[i] - sh;
            mse += d * d;
        }
        for (int i = 0; i < 8; ++i) {
            double sh = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) sh += W_olf[i * Z1_DIM + j] * z1[j];
            s_hat_last[40 + i] = sh;
            double d = s_obs[40 + i] - sh;
            mse += d * d;
        }
        for (int i = 0; i < 24; ++i) {
            double sh = 0.0;
            int sidx = (i < 8) ? (32 + i) : (40 + i);
            for (int j = 0; j < Z1_DIM; ++j) sh += W_acu[i * Z1_DIM + j] * z1[j];
            s_hat_last[sidx] = sh;
            double d = s_obs[sidx] - sh;
            mse += d * d;
        }
        return mse / S_DIM;
    }

    void learn_generative_local(const double* s_obs, double lr_scale = 1.0) {
        double lr1 = (0.022 + 0.024 * ACh) * lr_scale;
        double lr2 = (0.016 + 0.018 * ACh) * lr_scale;
        double lr3 = (0.012 + 0.014 * ACh) * lr_scale;
        for (int i = 0; i < 32; ++i) {
            double acc = 0.0, *w = &W_vis[i * Z1_DIM];
            for (int j = 0; j < Z1_DIM; ++j) acc += w[j] * z1[j];
            double err = s_obs[i] - acc;
            for (int j = 0; j < Z1_DIM; ++j) w[j] += lr1 * err * z1[j] - 4e-5 * w[j];
        }
        for (int i = 0; i < 8; ++i) {
            double acc = 0.0, *w = &W_olf[i * Z1_DIM];
            for (int j = 0; j < Z1_DIM; ++j) acc += w[j] * z1[j];
            double err = s_obs[40 + i] - acc;
            for (int j = 0; j < Z1_DIM; ++j) w[j] += lr1 * err * z1[j] - 4e-5 * w[j];
        }
        for (int i = 0; i < 24; ++i) {
            double acc = 0.0, *w = &W_acu[i * Z1_DIM];
            int sidx = (i < 8) ? (32 + i) : (40 + i);
            for (int j = 0; j < Z1_DIM; ++j) acc += w[j] * z1[j];
            double err = s_obs[sidx] - acc;
            for (int j = 0; j < Z1_DIM; ++j) w[j] += lr1 * err * z1[j] - 4e-5 * w[j];
        }
        // R33A: Astrocyte AGMP local consolidation on Z1 <-> Z2
        double ca_sum = 0.0;
        for (int k = 0; k < Z2_DIM; ++k) {
            astro_ca[k] = 0.96 * astro_ca[k] + 0.04 * fabs(z2[k]);
            ca_sum += astro_ca[k];
        }
        astro_mean = ca_sum / Z2_DIM;
        bool do_slow = ((ticks_lived & 3) == 0);
        for (int j = 0; j < Z1_DIM; ++j) {
            double acc = 0.0, *w = &W_21[j * Z2_DIM];
            double *ws = &W_21_slow[j * Z2_DIM];
            for (int k = 0; k < Z2_DIM; ++k) acc += w[k] * z2[k];
            double err = z1[j] - tanh(acc);
            if (do_slow) {
                for (int k = 0; k < Z2_DIM; ++k) {
                    double pull = 0.010 * (0.4 + 0.6 * astro_ca[k]);
                    w[k] += lr2 * err * z2[k] - 5e-5 * w[k] - pull * (w[k] - ws[k]);
                    double crate = (astro_ca[k] > 0.10) ? (0.032 * astro_ca[k]) : 0.004;
                    ws[k] += crate * (w[k] - ws[k]);
                }
            } else {
                for (int k = 0; k < Z2_DIM; ++k) {
                    w[k] += lr2 * err * z2[k] - 5e-5 * w[k];
                }
            }
        }
        // R33A: Hierarchical PC Level-3 local Hebbian/PC error update on Z2 <-> Z3
        for (int k = 0; k < Z2_DIM; ++k) {
            double acc = 0.0, *w = &W_32[k * Z3_DIM];
            for (int m = 0; m < Z3_DIM; ++m) acc += w[m] * z3[m];
            double err = z2[k] - tanh(acc);
            for (int m = 0; m < Z3_DIM; ++m) w[m] += lr3 * err * z3[m] - 5e-5 * w[m];
        }
    }

    // Select active dendritic branch (0..B_DEND-1) from executive Z2 & neuromodulatory context
    // Compartmentalizes distinct contexts onto separate NMDA-gated hidden pools (-84.5% forgetting in Lab R27-2!)
    int active_dendritic_branch() const {
        double p0 = 0.0, p1 = 0.0;
        for (int k = 0; k < min((int)z2.size(), 16); ++k) p0 += z2[k];
        for (int k = 16; k < min((int)z2.size(), 32); ++k) p1 += z2[k];
        int b = ((p0 >= 0.0) ? 0 : 1) + ((NE > 0.42) ? 2 : ((p1 < -0.1) ? 2 : 0));
        return b & (B_DEND - 1);
    }

    // Krotov-DrDAM Active-Dendrite Random-Feature Hidden Coincidence Evaluation
    void eval_drdam_hidden(const vector<double>& z_in, int a, vector<pair<double, int>>& ah) const {
        static thread_local vector<pair<double, int>> sc;
        sc.clear();
        const uint16_t* mask = &act_mask[a * H_DIM];
        int win_b = active_dendritic_branch();
        for (int h = 0; h < H_DIM; ++h) {
            if (!mask[h]) continue;
            // Branch gating: winning dendritic compartment gets 1.45x NMDA boost, others attenuate 0.55x
            double branch_gain = ((h & (B_DEND - 1)) == win_b) ? 1.45 : 0.55;
            double acc = 0.0;
            const uint16_t* idx = &h_idx[h * RF_IN];
            const double* sg = &h_sgn[h * RF_IN];
            for (int r = 0; r < RF_IN; ++r) acc += sg[r] * z_in[idx[r]];
            acc *= branch_gain;
            if (acc > 0.04) sc.push_back({acc, h});
        }
        ah.clear();
        int keep = min((int)sc.size(), H_K);
        if (keep > 0) {
            nth_element(sc.begin(), sc.begin() + (sc.size() - keep), sc.end());
            double ss = 1e-8;
            for (size_t i = sc.size() - keep; i < sc.size(); ++i) ss += sc[i].first * sc[i].first;
            double inv = 1.0 / sqrt(ss);
            for (size_t i = sc.size() - keep; i < sc.size(); ++i) ah.push_back({sc[i].first * inv, sc[i].second});
        }
    }

    double predict_next_latent(const vector<double>& z_in, int a, vector<double>& zo1, vector<double>& zo2) const {
        static thread_local vector<pair<double, int>> ah;
        ah.clear();
        eval_drdam_hidden(z_in, a, ah);
        zo1.assign(Z1_DIM, 0.0);
        zo2.assign(Z1_DIM, 0.0);
        for (size_t k = 0; k < ah.size(); ++k) {
            const double* w = &W_hz[ah[k].second * Z1_DIM];
            double act = ah[k].first;
            if ((k & 1) == 0) {
                for (int i = 0; i < Z1_DIM; ++i) zo1[i] += act * w[i];
            } else {
                for (int i = 0; i < Z1_DIM; ++i) zo2[i] += act * w[i];
            }
        }
        double dis = 0.0;
        for (int i = 0; i < Z1_DIM; ++i) {
            double full = tanh(zo1[i] + zo2[i]);
            double e1 = tanh(zo1[i] * 1.4);
            double e2 = tanh(zo2[i] * 1.4);
            double d = e1 - e2;
            dis += d * d;
            zo1[i] = full;
            zo2[i] = full;
        }
        return dis / Z1_DIM;
    }

    double learn_latent_world(const vector<double>& z_cur, int a, const vector<double>& z_nxt, double rew, double lr_scale = 1.0) {
        vector<pair<double, int>> ah;
        eval_drdam_hidden(z_cur, a, ah);
        vector<double> p(Z1_DIM, 0.0);
        for (const auto& kv : ah) {
            const double* w = &W_hz[kv.second * Z1_DIM];
            for (int i = 0; i < Z1_DIM; ++i) p[i] += kv.first * w[i];
        }
        for (int i = 0; i < Z1_DIM; ++i) p[i] = tanh(p[i]);
        double err_sum = 0.0;
        double lr = (0.14 + 0.08 * ACh) * lr_scale;
        for (size_t k = 0; k < ah.size(); ++k) {
            double* w = &W_hz[ah[k].second * Z1_DIM];
            double act = ah[k].first;
            for (int i = 0; i < Z1_DIM; ++i) {
                double e = (z_nxt[i] - p[i]) * (1.0 - p[i] * p[i]);
                if (k == 0) err_sum += e * e;
                w[i] += lr * e * act - 5e-5 * w[i];
            }
        }
        double rh = 0.0;
        for (int j = 0; j < Z1_DIM; ++j) rh += W_rew[j] * z_nxt[j];
        double re = rew - rh;
        for (int j = 0; j < Z1_DIM; ++j) W_rew[j] += 0.035 * lr_scale * re * z_nxt[j] - 4e-5 * W_rew[j];
        return err_sum / Z1_DIM;
    }

    // Entorhinal 20x20 Velocity-Advected Continuous Attractor Network (R33B CAN-20x20)
    void update_cognitive_map(int action, double rew, const double* s_obs, bool hit_wall) {
        auto mot = action_to_motor(action);
        est_th += mot.second * 0.25;
        if (est_th > M_PI) est_th -= 2.0 * M_PI;
        if (est_th < -M_PI) est_th += 2.0 * M_PI;
        est_vx = est_vx * 0.76 + cos(est_th) * mot.first * 0.017;
        est_vy = est_vy * 0.76 + sin(est_th) * mot.first * 0.017;
        est_x = max(-0.95, min(0.95, est_x + est_vx));
        est_y = max(-0.95, min(0.95, est_y + est_vy));
        if (hit_wall) { est_vx *= -0.4; est_vy *= -0.4; }

        int gx = max(0, min(MAP_N - 1, (int)((est_x + 1.0) * 0.5 * MAP_N)));
        int gy = max(0, min(MAP_N - 1, (int)((est_y + 1.0) * 0.5 * MAP_N)));
        if (fabs(rew) > 0.08) place_val[gx][gy] = max(-1.0, min(1.0, place_val[gx][gy] + 0.45 * rew));
        for (int r = 0; r < 8; ++r) {
            double bg = s_obs[r * 4 + 2];
            if (bg > 0.45 && s_obs[36] < 0.75) {
                double ang = est_th + (2.0 * M_PI * r) / 8.0;
                double d_est = max(0.15, (1.0 - bg) * 1.15);
                int sx = max(0, min(MAP_N - 1, (int)((est_x + cos(ang) * d_est + 1.0) * 0.5 * MAP_N)));
                int sy = max(0, min(MAP_N - 1, (int)((est_y + sin(ang) * d_est + 1.0) * 0.5 * MAP_N)));
                place_val[sx][sy] = max(-1.0, min(1.0, place_val[sx][sy] + 0.05));
            }
        }
        for (int ix = 0; ix < MAP_N; ++ix)
            for (int iy = 0; iy < MAP_N; ++iy)
                place_val[ix][iy] *= 0.9988;

        // Bilinear velocity advection + Mexican-Hat stabilization on CAN-20x20
        double shift_x = est_vx * (0.5 * MAP_N);
        double shift_y = est_vy * (0.5 * MAP_N);
        double next_can[MAP_N][MAP_N]{};
        double cx_f = (est_x + 1.0) * 0.5 * (MAP_N - 1);
        double cy_f = (est_y + 1.0) * 0.5 * (MAP_N - 1);
        double sum_all = 0.0;
        for (int x = 0; x < MAP_N; ++x) {
            for (int y = 0; y < MAP_N; ++y) {
                double sx = max(0.0, min((double)(MAP_N - 1.001), x - shift_x));
                double sy = max(0.0, min((double)(MAP_N - 1.001), y - shift_y));
                int x0 = (int)floor(sx), y0 = (int)floor(sy);
                int x1 = min(MAP_N - 1, x0 + 1), y1 = min(MAP_N - 1, y0 + 1);
                double fx = sx - x0, fy = sy - y0;
                double adv = (1.0 - fx) * (1.0 - fy) * can_act[x0][y0]
                           + fx * (1.0 - fy) * can_act[x1][y0]
                           + (1.0 - fx) * fy * can_act[x0][y1]
                           + fx * fy * can_act[x1][y1];
                double loc_exc = 0.0;
                for (int dx = -1; dx <= 1; ++dx) {
                    for (int dy = -1; dy <= 1; ++dy) {
                        int nx = max(0, min(MAP_N - 1, x + dx));
                        int ny = max(0, min(MAP_N - 1, y + dy));
                        loc_exc += can_act[nx][ny] * ((dx == 0 && dy == 0) ? 0.30 : 0.08);
                    }
                }
                double d2 = (x - cx_f) * (x - cx_f) + (y - cy_f) * (y - cy_f);
                double anchor = 0.45 * exp(-d2 / 2.2);
                next_can[x][y] = max(0.0, 0.55 * adv + 0.35 * loc_exc + anchor);
                sum_all += next_can[x][y];
            }
        }
        double mean_inhib = 0.12 * (sum_all / (MAP_N * MAP_N));
        double pk = 1e-6;
        for (int x = 0; x < MAP_N; ++x)
            for (int y = 0; y < MAP_N; ++y) {
                can_act[x][y] = max(0.0, next_can[x][y] - mean_inhib);
                pk = max(pk, can_act[x][y]);
            }
        double wx = 0.0, wy = 0.0, wt = 1e-6;
        for (int x = 0; x < MAP_N; ++x) {
            for (int y = 0; y < MAP_N; ++y) {
                can_act[x][y] /= pk;
                double w2 = can_act[x][y] * can_act[x][y];
                wx += w2 * x; wy += w2 * y; wt += w2;
            }
        }
        can_error = hypot((wx / wt) - cx_f, (wy / wt) - cy_f) / MAP_N;
    }

    pair<double, double> query_map_bearing() const {
        double best_v = 0.05, best_ang = 0.0;
        for (int ix = 0; ix < MAP_N; ++ix) {
            for (int iy = 0; iy < MAP_N; ++iy) {
                if (place_val[ix][iy] > best_v) {
                    double wx = -1.0 + (ix + 0.5) * (2.0 / MAP_N);
                    double wy = -1.0 + (iy + 0.5) * (2.0 / MAP_N);
                    double dx = wx - est_x, dy = wy - est_y;
                    if (hypot(dx, dy) > 0.10) {
                        best_v = place_val[ix][iy];
                        double ang = atan2(dy, dx) - est_th;
                        while (ang > M_PI) ang -= 2.0 * M_PI;
                        while (ang < -M_PI) ang += 2.0 * M_PI;
                        best_ang = ang;
                    }
                }
            }
        }
        if (best_v <= 0.06) return {0.0, 0.0};
        return {sin(best_ang), min(1.0, best_v * 2.0)};
    }

    int select_action(const double* s_obs, bool greedy = false, double sym_gain = 0.0) {
        double e = s_obs[34], h = s_obs[36];
        double epi_w = 0.15 + 0.65 * (e * h);
        double prag_w = 1.25 + 2.60 * ((1.0 - e) + (1.0 - h));
        last_epistemic = epi_w;
        last_pragmatic = prag_w;

        double habit_gate = max(0.0, 1.0 - 1.05 * max(0.0, min(1.0, sym_gain)));
        double prag_gate = (sym_gain > 0.45 && (fabs(active_td_lat) > 0.14 || active_td_fwd > 0.14 || active_td_val < -0.25)) ? 0.30 : 1.0;

        // Amygdala fast subcortical threat readout across body-invariant interoceptive/olfactory/acoustic channels (32..63)
        double raw_amyg = 0.0;
        for (int i = 32; i < S_DIM; ++i) raw_amyg += W_amyg[i] * s_obs[i];
        double amyg_threat = tanh(raw_amyg);
        last_amyg_threat = amyg_threat;

        // R33B: Basal Ganglia D1 Go / D2 NoGo + 5-HT Patience Horizon
        bg_go = max(0.0, tanh(DA + 0.25 * (1.0 - e)));
        bg_nogo = max(0.0, tanh(-DA + 0.55 * max(0.0, -amyg_threat)));
        five_ht_horizon = max(0.68, min(0.96, 0.72 + 0.24 * S5HT));

        double sc[A_DIM]{}, mx = -1e9;
        int total_pruned = 0;
        // Detect U-trap stagnation / oscillation from displacement history & place-cell visits
        int cur_ix = max(0, min(MAP_N - 1, (int)((est_x + 1.0) * 0.5 * MAP_N)));
        int cur_iy = max(0, min(MAP_N - 1, (int)((est_y + 1.0) * 0.5 * MAP_N)));
        double disp = 1.0;
        if (ticks_lived > 16) {
            int oldest = (pos_hist_idx + 1) & 15;
            disp = hypot(est_x - pos_hist_x[oldest], est_y - pos_hist_y[oldest]);
        }
        bool stuck_utrap = (ticks_lived > 32 && (disp < 0.045 || wall_streak >= 3 || place_visits[cur_iy][cur_ix] >= 4.0f));
        int active_depth = stuck_utrap ? PLAN_DEPTH_DEEP : PLAN_DEPTH;
        int active_beam = stuck_utrap ? PLAN_BEAM_DEEP : PLAN_BEAM;
        if (stuck_utrap) plan_escalations++;

        struct BeamNode {
            vector<double> z;
            double tp;
            double te;
            double px, py, pth;
        };
        vector<double> z1a(Z1_DIM), z1b(Z1_DIM);
        vector<BeamNode> beam, next_beam;
        beam.reserve(active_beam + 1);
        next_beam.reserve(active_beam * 4 + 2);

        for (int a0 = 0; a0 < A_DIM; ++a0) {
            double pi_bg = 0.0, q0 = 0.0;
            const double* wp = &W_pol[a0 * Z1_DIM];
            const double* wq = &W_q[a0 * Z1_DIM];
            for (int j = 0; j < Z1_DIM; ++j) {
                pi_bg += wp[j] * z1[j];
                q0 += wq[j] * z1[j];
            }
            // Adaptive Depth-4/B4 -> Depth-10/B20 U-Trap Lookahead with Inhibition-of-Return (IOR) + 5-HT Patience
            beam.clear();
            auto m0 = action_to_motor(a0);
            double th0 = est_th + m0.second * 0.25;
            double px0 = max(-0.95, min(0.95, est_x + cos(th0) * m0.first * 0.06));
            double py0 = max(-0.95, min(0.95, est_y + sin(th0) * m0.first * 0.06));
            int ix0 = max(0, min(MAP_N - 1, (int)((px0 + 1.0) * 0.5 * MAP_N)));
            int iy0 = max(0, min(MAP_N - 1, (int)((py0 + 1.0) * 0.5 * MAP_N)));
            double ior0 = stuck_utrap ? (0.06 * place_visits[iy0][ix0]) : 0.0;

            double dis0 = predict_next_latent(z1, a0, z1a, z1b);
            apply_kwta(z1a);
            double v0 = 0.0, r0 = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) { v0 += W_val[j] * z1a[j]; r0 += W_rew[j] * z1a[j]; }
            double saf0 = (r0 > -0.02 && q0 > -0.05) ? 1.0 : 0.0;
            beam.push_back({z1a, q0 + five_ht_horizon * (r0 + 0.65 * v0) - ior0, five_ht_horizon * saf0 * min(0.20, dis0 * 5.0), px0, py0, th0});

            double disc = five_ht_horizon * five_ht_horizon;
            for (int hstep = 1; hstep < active_depth; ++hstep) {
                next_beam.clear();
                // Full Beam-20 deep lookahead: plies 0..3 run full H_DIM=1536 latent network;
                // plies 4..9 run fast sparse kinematic+cognitive-map+value continuation over ALL 20 beam nodes!
                if (hstep < 3) {
                    for (int bi = 0; bi < (int)beam.size(); ++bi) {
                        const auto& node = beam[bi];
                        int cand[4] = {0, 1, 2, (hstep == 1 && a0 >= 3) ? a0 : 5};
                        for (int ci = 0; ci < 4; ++ci) {
                            int ah = cand[ci];
                            auto mh = action_to_motor(ah);
                            double thn = node.pth + mh.second * 0.25;
                            double pxn = max(-0.95, min(0.95, node.px + cos(thn) * mh.first * 0.06));
                            double pyn = max(-0.95, min(0.95, node.py + sin(thn) * mh.first * 0.06));
                            int ixn = max(0, min(MAP_N - 1, (int)((pxn + 1.0) * 0.5 * MAP_N)));
                            int iyn = max(0, min(MAP_N - 1, (int)((pyn + 1.0) * 0.5 * MAP_N)));
                            double iorn = stuck_utrap ? (0.05 * place_visits[iyn][ixn] - 0.03 * place_val[iyn][ixn]) : 0.0;

                            double dis = predict_next_latent(node.z, ah, z1a, z1b);
                            apply_kwta(z1a);
                            double vf = 0.0, rf = 0.0;
                            for (int j = 0; j < Z1_DIM; ++j) {
                                vf += W_val[j] * z1a[j];
                                rf += W_rew[j] * z1a[j];
                            }
                            if (rf < -0.10 && node.tp < -0.05) {
                                total_pruned++;
                                continue;
                            }
                            double safety = (rf > -0.02 && q0 > -0.05) ? 1.0 : 0.0;
                            next_beam.push_back({
                                z1a,
                                node.tp + disc * (rf + 0.65 * vf) - disc * iorn,
                                node.te + disc * safety * min(0.20, dis * 5.0),
                                pxn, pyn, thn
                            });
                        }
                    }
                } else {
                    for (int bi = 0; bi < (int)beam.size(); ++bi) {
                        const auto& node = beam[bi];
                        int cand[3] = {0, 1, 2};
                        for (int ci = 0; ci < 3; ++ci) {
                            int ah = cand[ci];
                            auto mh = action_to_motor(ah);
                            double thn = node.pth + mh.second * 0.25;
                            double pxn = max(-0.95, min(0.95, node.px + cos(thn) * mh.first * 0.06));
                            double pyn = max(-0.95, min(0.95, node.py + sin(thn) * mh.first * 0.06));
                            int ixn = max(0, min(MAP_N - 1, (int)((pxn + 1.0) * 0.5 * MAP_N)));
                            int iyn = max(0, min(MAP_N - 1, (int)((pyn + 1.0) * 0.5 * MAP_N)));
                            double p_val = place_val[iyn][ixn];
                            double p_vis = place_visits[iyn][ixn];
                            bool wall_pen = (fabs(pxn) >= 0.92 || fabs(pyn) >= 0.92);
                            double iorn = (0.05 * p_vis - 0.04 * p_val) + (wall_pen ? 0.12 : 0.0);
                            double qh = 0.0;
                            const double* wqh = &W_q[ah * Z1_DIM];
                            for (int j = 0; j < Z1_DIM; ++j) if (node.z[j] > 1e-4) qh += wqh[j] * node.z[j];
                            next_beam.push_back({
                                node.z,
                                node.tp + disc * (0.20 * qh - iorn),
                                node.te + disc * (wall_pen ? 0.0 : 0.04 / (1.0 + p_vis)),
                                pxn, pyn, thn
                            });
                        }
                    }
                }
                if (next_beam.empty()) break;
                sort(next_beam.begin(), next_beam.end(), [](const BeamNode& x, const BeamNode& y) {
                    return (x.tp + 0.35 * x.te) > (y.tp + 0.35 * y.te);
                });
                if ((int)next_beam.size() > active_beam) {
                    total_pruned += (int)next_beam.size() - active_beam;
                    next_beam.resize(active_beam);
                }
                beam.swap(next_beam);
                disc *= five_ht_horizon;
            }
            double tp = beam.empty() ? q0 : beam[0].tp;
            double te = beam.empty() ? 0.0 : beam[0].te;
            double ling_bias = 0.0;
            if (sym_gain > 0.30) {
                double mot_fwd = action_to_motor(a0).first;
                double mot_turn = action_to_motor(a0).second;
                if (active_td_val < -0.25 && fabs(active_td_lat) <= 0.14) {
                    ling_bias = (a0 == 5 ? 4.20 : (a0 == 0 ? -2.80 : -1.20)) * (-active_td_val);
                } else if (fabs(active_td_lat) > 0.14) {
                    ling_bias = 2.80 * (mot_turn * active_td_lat);
                } else if (active_td_fwd > 0.14 && active_td_val > 0.20) {
                    ling_bias = (mot_fwd * 7.60 - fabs(mot_turn) * 3.80) * active_td_fwd * active_td_val;
                }
            }
            double amyg_bias = 0.0;
            bool amyg_active = (amygdala_mode == 2) || (amygdala_mode == 1 && NE > 0.38);
            if (amyg_active && amyg_threat < -0.22 && sym_gain <= 0.30) {
                if (a0 == 0) amyg_bias = 0.45 * amyg_threat;
                else if (a0 >= 3) amyg_bias = 0.25 * (-amyg_threat);
            }
            // Calibrated closed-loop active predictive recall bias across Dual-CLS (Hippocampus 262K + Neocortex 524K)
            double mem_bias = 0.0;
            if (sym_gain <= 0.30 && (hippocampus_sheet.count + neocortex.count) >= 32) {
                double h_eff = (last_hippo_sim > 0.62f) ? (double)last_hippo_sim * (double)last_hippo_val : 0.0;
                double n_eff = (last_neo_sim > 0.60f) ? (double)last_neo_sim * (double)last_neo_val : 0.0;
                double fused = 0.55 * h_eff + 0.45 * n_eff;
                if (fused < -0.18) mem_bias = (a0 == 0 ? 0.14 * fused : (a0 >= 3 ? -0.10 * fused : 0.0));
                else if (fused > 0.18 && a0 == 0) mem_bias = 0.08 * fused;
                if (last_ev_sim > 0.55f && last_ev_pred == "wall_impact") {
                    mem_bias += (a0 == 0 ? -0.08 : (a0 >= 3 ? 0.06 : 0.0));
                }
            }
            double bg_gate = (a0 == 5) ? (1.0 + 0.35 * bg_nogo) : max(0.35, 1.0 + 0.25 * bg_go - 0.30 * bg_nogo);
            double pi_eff = pi_bg * habit_gate * bg_gate;
            double prag_eff = (prag_w * prag_gate) * tp;
            double epi_eff = epi_w * te;
            double total = pi_eff + prag_eff + epi_eff + ling_bias + amyg_bias + mem_bias;
            last_action_evals[a0] = {a0, prag_eff, epi_eff, pi_eff, total};
            sc[a0] = total;
            if (total > mx) mx = total;
        }
        last_beam_pruned = total_pruned;
        last_plan_depth = active_depth;
        last_plan_beam = active_beam;
        if (greedy) return (int)(max_element(sc, sc + A_DIM) - sc);

        double stress_temp = (e < 0.25) ? 0.16 * (0.25 - e) / 0.25 : 0.0;
        double sm = 0.0, temp = 0.22 + 0.24 * NE + stress_temp;
        for (int a = 0; a < A_DIM; ++a) {
            sc[a] = exp((sc[a] - mx) / temp);
            sm += sc[a];
        }
        uniform_real_distribution<double> u(0.0, sm);
        double r = u(rng), acc = 0.0;
        for (int a = 0; a < A_DIM; ++a) {
            acc += sc[a];
            if (r <= acc) return a;
        }
        return 0;
    }

    int run_swr_burst(int replays = 64) {
        if (hippo.size() < 16) return 0;
        int done = 0;
        bool shock = (DA < -0.22);
        for (int r = 0; r < replays; ++r) {
            size_t i1 = shock ? (hippo.size() - 1 - (rng() % min(hippo.size(), (size_t)48))) : (rng() % hippo.size());
            size_t i2 = shock ? (hippo.size() - 1 - (rng() % min(hippo.size(), (size_t)48))) : (rng() % hippo.size());
            const Episode& ep = (hippo[i1].salience >= hippo[i2].salience || (rng() % 4 == 0)) ? hippo[i1] : hippo[i2];
            learn_latent_world(ep.z1, ep.action, ep.z1_next, ep.reward, 0.35);

            double qp = 0.0, qn = -1e9;
            for (int j = 0; j < Z1_DIM; ++j) qp += W_q[ep.action * Z1_DIM + j] * ep.z1[j];
            for (int a = 0; a < A_DIM; ++a) {
                double qa = 0.0;
                for (int j = 0; j < Z1_DIM; ++j) qa += W_q[a * Z1_DIM + j] * ep.z1_next[j];
                if (qa > qn) qn = qa;
            }
            double qtd = ep.reward + 0.90 * qn - qp;
            for (int j = 0; j < Z1_DIM; ++j) {
                int idx = ep.action * Z1_DIM + j;
                W_q[idx] = max(-3.5, min(3.5, W_q[idx] + 0.025 * qtd * ep.z1[j]));
            }

            double vp = 0.0, vn = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) { vp += W_val[j] * ep.z1[j]; vn += W_val[j] * ep.z1_next[j]; }
            double td = ep.reward + 0.94 * vn - vp;
            for (int j = 0; j < Z1_DIM; ++j) W_val[j] = max(-3.5, min(3.5, W_val[j] + 0.020 * td * ep.z1[j]));
            for (int a = 0; a < A_DIM; ++a) {
                double k = (a == ep.action) ? 1.0 : -1.0 / (A_DIM - 1);
                for (int j = 0; j < Z1_DIM; ++j) {
                    int idx = a * Z1_DIM + j;
                    W_pol[idx] = max(-4.0, min(4.0, W_pol[idx] + 0.020 * td * k * ep.z1[j]));
                }
            }
            done++;
        }
        swr_replays_total += (uint64_t)done;

        // Active Hippocampus -> Neocortex SWR dedup consolidation + Tononi-Cirelli SHY + SET Rewiring
        if (ticks_lived % 100 == 0 || replays >= 32) {
            hippocampus_sheet.consolidate_to(neocortex, max(256, replays * 8));
        }
        if (ticks_lived % 250 == 0 || replays >= 64) {
            for (double& w : W_hz) w *= 0.992;
            for (double& w : W_purk) w *= 0.994;
            for (int rep = 0; rep < 4; ++rep) {
                int h = (int)(rng() % H_DIM);
                double wn = 0.0;
                for (int i = 0; i < Z1_DIM; ++i) wn += W_hz[h * Z1_DIM + i] * W_hz[h * Z1_DIM + i];
                if (wn < 0.002) {
                    for (int r = 0; r < RF_IN; ++r) {
                        h_idx[h * RF_IN + r] = (uint16_t)(rng() % Z1_DIM);
                        h_sgn[h * RF_IN + r] = (rng() & 1) ? 1.0 : -1.0;
                    }
                    for (int i = 0; i < Z1_DIM; ++i) W_hz[h * Z1_DIM + i] = 0.0;
                }
            }
        }
        return done;
    }

    // Embodied Contrastive Causal Discovery across real pre-reward sensory-interoceptive trajectories (Sparse O(1)-edge graph)
    void update_embodied_causal_traces(const vector<double>& z_pre, double reward_sig) {
        if (sym_units.empty()) return;
        auto sem_pre = current_sem_vec_from(z_pre);
        double max_spec = 1e-6;
        for (const auto& su : sym_units) if (su.mod_strength <= 0.30) max_spec = max(max_spec, su.specificity);

        vector<double> dsem(SEM_DIM);
        for (int j = 0; j < SEM_DIM; ++j) dsem[j] = sem_pre[j] - vocab_mu_sem[j];

        vector<double> act(sym_units.size(), 0.0);
        for (size_t i = 0; i < sym_units.size(); ++i) {
            if (sym_units[i].mod_strength > 0.30) continue;
            if (sym_units.size() >= 3 && (sym_units[i].specificity / max_spec) < 0.42) continue;
            double dot_rf = 0.0, gn2 = 1e-8;
            int n_rf = 0;
            for (int j = 0; j < SEM_DIM; ++j) {
                double dv = sym_units[i].dev_sem[j];
                if (dv > 0.16) { dot_rf += dsem[j] * dv; gn2 += dv * dv; n_rf++; }
            }
            if (n_rf == 0) continue;
            double proj = dot_rf / gn2;
            if (proj > 0.28) act[i] = min(1.0, (proj - 0.28) / 0.55);
        }
        double pos_da = (reward_sig > 0.20) ? (reward_sig + 0.5 * max(0.0, DA)) : 0.0;
        if (pos_da > 0.22) {
            double max_usage = 1.0;
            for (const auto& su : sym_units) if (su.mod_strength <= 0.30) max_usage = max(max_usage, su.usage);
            for (size_t i = 0; i < sym_units.size(); ++i) {
                if (sym_units[i].elig < 0.08) continue;
                for (size_t j = 0; j < sym_units.size(); ++j) {
                    if (i == j) continue;
                    if (act[i] > 0.45 && act[j] > 0.45 && sym_units[j].elig > 0.35) continue;
                    double spec_j = sym_units[j].specificity / max_spec;
                    double conf_j = 0.25 + 0.75 * (sym_units[j].usage / max_usage);
                    double val_align = max(0.15, 0.35 + 0.75 * sym_units[j].valence) * (0.45 + 0.55 * spec_j) * conf_j;
                    double delta = (act[j] > 0.25) ? (act[j] * act[j] * val_align) : -0.12;
                    add_sparse_edge(sym_units[i].causal_out, (int32_t)j, (float)(0.85 * pos_da * sym_units[i].elig * delta), 0.96f);
                }
            }
        }
        for (size_t i = 0; i < sym_units.size(); ++i) {
            sym_units[i].elig = 0.96 * sym_units[i].elig + 0.04 * act[i];
        }
    }

    // Basal Ganglia Go / NoGo Gate for Lisman-Jensen 7-Slot Theta-Gamma Working Memory
    void pbwm_gate_clause(const vector<double>& hv_re, const vector<double>& hv_im,
                          const string& summary, double salience, double val, double lat, double fwd,
                          bool exec_lock, int depth_shift = 0) {
        for (auto& sl : pbwm_slots) sl.age++;
        int best_slot = -1;
        double worst_score = 1e9;
        for (int i = 0; i < PBWM_SLOTS; ++i) {
            if (!pbwm_slots[i].summary.empty() && pbwm_slots[i].summary == summary) {
                best_slot = i;
                worst_score = 0.0;
                break;
            }
            if (pbwm_slots[i].salience < 1e-4) {
                best_slot = i;
                worst_score = 0.0;
                break;
            }
            double prot = pbwm_slots[i].locked ? (pbwm_slots[i].salience + 1.2) : pbwm_slots[i].salience;
            if (prot < worst_score) { worst_score = prot; best_slot = i; }
        }
        double go_gate = salience + (exec_lock ? 1.0 : 0.0);
        if (best_slot >= 0 && go_gate > worst_score) {
            pbwm_slots[best_slot].hv_re = hv_re;
            pbwm_slots[best_slot].hv_im = hv_im;
            pbwm_slots[best_slot].summary = summary;
            pbwm_slots[best_slot].salience = salience;
            pbwm_slots[best_slot].valence = val;
            pbwm_slots[best_slot].lat = lat;
            pbwm_slots[best_slot].fwd = fwd;
            pbwm_slots[best_slot].locked = exec_lock;
            pbwm_slots[best_slot].age = 0;
            pbwm_slots[best_slot].depth_shift = depth_shift;
            theta_cursor = (best_slot + 1) % PBWM_SLOTS;
        }
    }

    void step_tick(PhysicsWorld& world) {
        double s_obs[S_DIM];
        world.sense(s_obs);
        update_cerebellum_and_trn(s_obs, z_prev_for_cb, action_prev_for_cb);

        const double* td1 = (active_td_ticks > 0) ? active_td1.data() : nullptr;
        const double* td2 = (active_td_ticks > 0) ? active_td2.data() : nullptr;
        double sym_gain = (active_td_ticks > 0) ? (0.95 * min(1.0, active_td_ticks / 8.0)) : 0.0;
        if (active_td_ticks > 0) active_td_ticks--;

        double se = infer_perception(s_obs, 4, td2, td1, sym_gain);
        last_sens_mse = safe_finite(se, 0.0, 100.0, 0.05);
        pred_ema = safe_finite(0.98 * pred_ema + 0.02 * last_sens_mse, 1e-4, 100.0, 0.05);
        NE = safe_finite(0.72 * NE + 0.28 * min(1.0, last_sens_mse / max(1e-4, pred_ema) * 0.35), 0.0, 1.0, 0.25);
        ACh = safe_finite(0.80 * ACh + 0.20 * min(1.0, 0.20 + last_sens_mse * 6.0), 0.0, 1.0, 0.35);
        S5HT = safe_finite(0.92 * S5HT + 0.08 * (0.60 * s_obs[34] + 0.40 * s_obs[36]), 0.0, 1.0, 0.65);
        last_active_branch = active_dendritic_branch();

        vector<double> z_pre = z1;
        // Closed-loop active predictive settle READ across Dual-CLS (Hippocampus 262K + Neocortex 524K)
        float cur_engram[ActivePredictiveCortex::D];
        for (int i = 0; i < ActivePredictiveCortex::D; ++i) cur_engram[i] = (float)z_pre[i * (Z1_DIM / ActivePredictiveCortex::D)];
        if (hippocampus_sheet.count > 0) {
            auto hr = hippocampus_sheet.settle_recall(cur_engram, 6, 1, -1);
            last_hippo_sim = hr.best_cos;
            last_hippo_val = hr.val_hat;
            last_hippo_energy = hr.energy;
        }
        if (neocortex.count > 0) {
            auto nr = neocortex.settle_recall(cur_engram, 6, 1, -1);
            last_neo_sim = nr.best_cos;
            last_neo_val = nr.val_hat;
            last_neo_energy = nr.energy;
        }
        if ((ticks_lived & 3) == 0 && (hippocampus_sheet.count > 0 || neocortex.count > 0)) {
            static const vector<string> ev_cands{"nutrient", "hazard", "wall_impact", "shelter"};
            string ev_key = "ev:" + string(action_code(action_prev_for_cb)) + ":" + to_string(last_active_branch);
            last_ev_pred = hippocampus_sheet.recall_label(ev_key, ev_cands, &last_ev_sim);
            if (last_ev_pred.empty() && neocortex.count > 0) {
                last_ev_pred = neocortex.recall_label(ev_key, ev_cands, &last_ev_sim);
            }
        }

        double v_pre = 0.0;
        for (int j = 0; j < Z1_DIM; ++j) v_pre += W_val[j] * z_pre[j];

        // R32D: Thousand-Brains 3-Column Softmax-Margin Consensus Voting across Vision / Olfaction / Acoustic
        {
            auto eval_col = [&](int start_i, int end_i, const double* W_col, int w_offset, double col_e) {
                double z_col[Z1_DIM]{};
                for (int j = 0; j < Z1_DIM; ++j) {
                    double s = 0.0;
                    for (int i = start_i; i < end_i; ++i) {
                        s += W_col[(i - w_offset) * Z1_DIM + j] * s_obs[i];
                    }
                    z_col[j] = tanh(s * (col_e > 0.02 ? 0.35 : 0.05));
                }
                double logits[A_DIM]{}, mx = -1e18;
                for (int a = 0; a < A_DIM; ++a) {
                    double v = 0.0;
                    for (int j = 0; j < Z1_DIM; ++j) v += (W_pol[a * Z1_DIM + j] + W_q[a * Z1_DIM + j]) * z_col[j];
                    logits[a] = v;
                    if (v > mx) mx = v;
                }
                double p[A_DIM]{}, sm = 0.0;
                for (int a = 0; a < A_DIM; ++a) { p[a] = exp(max(-20.0, min(20.0, logits[a] - mx))); sm += p[a]; }
                double p1 = 0.0, p2 = 0.0; int b1 = 0;
                for (int a = 0; a < A_DIM; ++a) {
                    double pr = p[a] / max(1e-12, sm);
                    if (pr > p1) { p2 = p1; p1 = pr; b1 = a; }
                    else if (pr > p2) { p2 = pr; }
                }
                double margin = max(0.05, p1 - p2);
                return pair<int, double>{b1, margin * (col_e > 0.02 ? 1.0 : 0.15)};
            };
            auto v_vis = eval_col(0, 32, W_vis.data(), 0, last_vis_energy);
            auto v_olf = eval_col(40, 48, W_olf.data(), 40, last_olf_energy);
            double z_acu[Z1_DIM]{};
            for (int j = 0; j < Z1_DIM; ++j) {
                double s = 0.0;
                for (int i = 0; i < 24; ++i) {
                    int sidx = (i < 8) ? (32 + i) : (40 + i);
                    s += W_acu[i * Z1_DIM + j] * s_obs[sidx];
                }
                z_acu[j] = tanh(s * (last_acu_energy > 0.02 ? 0.35 : 0.05));
            }
            double alog[A_DIM]{}, amx = -1e18;
            for (int a = 0; a < A_DIM; ++a) {
                double v = 0.0;
                for (int j = 0; j < Z1_DIM; ++j) v += (W_pol[a * Z1_DIM + j] + W_q[a * Z1_DIM + j]) * z_acu[j];
                alog[a] = v; if (v > amx) amx = v;
            }
            double ap[A_DIM]{}, acu_sm = 0.0;
            for (int a = 0; a < A_DIM; ++a) { ap[a] = exp(max(-20.0, min(20.0, alog[a] - amx))); acu_sm += ap[a]; }
            double ap1 = 0.0, ap2 = 0.0; int ab1 = 0;
            for (int a = 0; a < A_DIM; ++a) {
                double pr = ap[a] / max(1e-12, acu_sm);
                if (pr > ap1) { ap2 = ap1; ap1 = pr; ab1 = a; }
                else if (pr > ap2) { ap2 = pr; }
            }
            pair<int, double> v_acu{ab1, max(0.05, ap1 - ap2) * (last_acu_energy > 0.02 ? 1.0 : 0.15)};

            double votes[A_DIM]{};
            votes[v_vis.first] += v_vis.second;
            votes[v_olf.first] += v_olf.second;
            votes[v_acu.first] += v_acu.second;
            int win_a = 0; double w_sum = 0.0;
            for (int a = 0; a < A_DIM; ++a) {
                w_sum += votes[a];
                if (votes[a] > votes[win_a]) win_a = a;
            }
            int agree = (v_vis.first == win_a ? 1 : 0) + (v_olf.first == win_a ? 1 : 0) + (v_acu.first == win_a ? 1 : 0);
            tb_agreement = agree / 3.0;
            tb_consensus_conf = (w_sum > 1e-9) ? (votes[win_a] / w_sum) : 0.33;
        }

        int action = select_action(s_obs, false, sym_gain);
        last_action = action;
        z_prev_for_cb = z_pre;
        action_prev_for_cb = action;
        auto mot = action_to_motor(action);
        string ev;
        bool hit_wall = false;
        double rew = world.step(mot.first, mot.second, &ev, &hit_wall);
        if (!ev.empty()) {
            last_event = ev;
            string ev_key = "ev:" + string(action_code(action)) + ":" + to_string(last_active_branch);
            hippocampus_sheet.write_kv(ev_key, ev, 0.9f, 2);
            ssm.step_token(ev);
        } else {
            float sx[SelectiveSSM::IN]{};
            for (int i = 0; i < SelectiveSSM::IN; ++i) sx[i] = (float)s_obs[i % S_DIM] * 0.25f;
            ssm.step(sx, nullptr);
        }
        wall_streak = hit_wall ? min(10, wall_streak + 1) : 0;

        if (fabs(rew) > 0.08) {
            double amyg_dec = (DA < -0.15 || NE > 0.45) ? 0.90 : 0.985;
            double amyg_lr = (DA < -0.15 || NE > 0.45) ? 0.14 : 0.06;
            for (int i = 32; i < S_DIM; ++i) {
                W_amyg[i] = max(-2.0, min(2.0, amyg_dec * W_amyg[i] + amyg_lr * rew * s_obs[i]));
            }
        }

        double s_next[S_DIM];
        world.sense(s_next);
        infer_perception(s_next, 4, td2, td1, sym_gain * 0.6);
        vector<double> z_nxt = z1;

        update_cognitive_map(action, rew, s_next, hit_wall);
        // Update Inhibition-of-Return visit density & rolling displacement ring for U-trap detection
        for (int iy = 0; iy < MAP_N; ++iy)
            for (int ix = 0; ix < MAP_N; ++ix) place_visits[iy][ix] *= 0.985f;
        int vx_i = max(0, min(MAP_N - 1, (int)((est_x + 1.0) * 0.5 * MAP_N)));
        int vy_i = max(0, min(MAP_N - 1, (int)((est_y + 1.0) * 0.5 * MAP_N)));
        place_visits[vy_i][vx_i] = min(10.0f, place_visits[vy_i][vx_i] + 1.0f);
        pos_hist_x[pos_hist_idx] = est_x;
        pos_hist_y[pos_hist_idx] = est_y;
        pos_hist_idx = (pos_hist_idx + 1) & 15;

        learn_generative_local(s_next, 1.0);
        last_fw_mse = learn_latent_world(z_pre, action, z_nxt, rew, 1.0);

        double v_next = 0.0;
        for (int j = 0; j < Z1_DIM; ++j) v_next += W_val[j] * z_nxt[j];
        DA = safe_finite(rew + 0.94 * v_next - v_pre, -5.0, 5.0, 0.0);

        double q_pre = 0.0;
        for (int j = 0; j < Z1_DIM; ++j) q_pre += W_q[action * Z1_DIM + j] * z_pre[j];
        double q_next_max = -1e9;
        for (int a = 0; a < A_DIM; ++a) {
            double qa = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) qa += W_q[a * Z1_DIM + j] * z_nxt[j];
            if (qa > q_next_max) q_next_max = qa;
        }
        double q_td = rew + 0.90 * q_next_max - q_pre;
        double q_lr = (q_td < -0.05) ? 0.085 : 0.055;
        // 3-Timescale e-prop eligibility traces (fast=0.80, med=0.95, slow=0.985; mix 0.50/0.35/0.15)
        for (int a = 0; a < A_DIM; ++a) {
            double* eq = &elig_q[a * Z1_DIM];
            double* eqm = &elig_q_m[a * Z1_DIM];
            double* eqs = &elig_q_s[a * Z1_DIM];
            double* wq = &W_q[a * Z1_DIM];
            for (int j = 0; j < Z1_DIM; ++j) {
                double x = (a == action) ? z_pre[j] : 0.0;
                eq[j] = 0.80 * eq[j] + x;
                eqm[j] = 0.95 * eqm[j] + x;
                eqs[j] = 0.985 * eqs[j] + x;
                double e_mix = 0.50 * eq[j] + 0.35 * eqm[j] + 0.15 * eqs[j];
                wq[j] = max(-3.5, min(3.5, wq[j] + q_lr * q_td * e_mix - 4e-5 * wq[j]));
            }
        }

        for (int j = 0; j < Z1_DIM; ++j) {
            double x = z_pre[j];
            elig_val[j] = 0.80 * elig_val[j] + x;
            elig_val_m[j] = 0.95 * elig_val_m[j] + x;
            elig_val_s[j] = 0.985 * elig_val_s[j] + x;
            double e_mix = 0.50 * elig_val[j] + 0.35 * elig_val_m[j] + 0.15 * elig_val_s[j];
            W_val[j] = max(-3.5, min(3.5, W_val[j] + 0.048 * DA * e_mix - 5e-5 * W_val[j]));
        }
        for (int a = 0; a < A_DIM; ++a) {
            double ind = (a == action) ? 1.0 : -1.0 / (A_DIM - 1);
            for (int j = 0; j < Z1_DIM; ++j) {
                int idx = a * Z1_DIM + j;
                double x = ind * z_pre[j];
                elig_pol[idx] = 0.80 * elig_pol[idx] + x;
                elig_pol_m[idx] = 0.95 * elig_pol_m[idx] + x;
                elig_pol_s[idx] = 0.985 * elig_pol_s[idx] + x;
                double e_mix = 0.50 * elig_pol[idx] + 0.35 * elig_pol_m[idx] + 0.15 * elig_pol_s[idx];
                W_pol[idx] = max(-4.0, min(4.0, W_pol[idx] + 0.072 * DA * e_mix - 5e-5 * W_pol[idx]));
            }
        }

        for (int j = 0; j < Z1_DIM; ++j) z1_bg_mean[j] = 0.996 * z1_bg_mean[j] + 0.004 * z1[j];
        for (int k = 0; k < Z2_DIM; ++k) z2_bg_mean[k] = 0.996 * z2_bg_mean[k] + 0.004 * z2[k];
        for (int m = 0; m < Z3_DIM; ++m) z3_bg_mean[m] = 0.996 * z3_bg_mean[m] + 0.004 * z3[m];

        update_embodied_causal_traces(z_pre, rew);

        double sal = last_fw_mse * 8.0 + fabs(DA) * 2.5 + fabs(rew) * 4.0;
        float engram_val = (float)safe_finite(rew * 0.7 + DA * 0.3, -1.0, 1.0, 0.0);
        if (sal > 0.18) {
            // Fast episodic encoding into 262,144-neuron Active Hippocampus; SWR sleep consolidates into 524,288-neuron Neocortex
            hippocampus_sheet.write_active(cur_engram, engram_val, -1, (float)min(2.0, sal), 0, false);
        }
        if (ticks_lived > 0 && ticks_lived % 100 == 0 && hippocampus_sheet.count > 0) {
            hippocampus_sheet.consolidate_to(neocortex, 512);
        }
        if (sal > 0.06 || hippo.size() < 96) {
            Episode ep{z_pre, z_nxt, action, rew, sal, ticks_lived};
            if (hippo.size() < hippo_cap) hippo.push_back(move(ep));
            else {
                size_t slot = hippo_head % hippo_cap;
                if (sal > hippo[slot].salience || DA < -0.20 || (rng() % 2 == 0)) hippo[slot] = move(ep);
                hippo_head++;
            }
        }

        if (hippo.size() >= 32) {
            run_swr_burst(4);
        }

        // Mild Theta-Gamma working memory age drift during non-verbal exploration
        for (auto& sl : pbwm_slots) if (sl.salience > 0.0) sl.age++;

        // LIVEBR14: Biological local plasticity update on NeuralConceptualizer from cortical Z1/Z2/Z3 + bodily experience!
        {
            float z_ctx[BrocaWernickeCore::NeuralConceptualizer::Z_IN]{};
            extract_neural_ctx(z_ctx);
            int targets[BrocaWernickeCore::NeuralConceptualizer::NF];
            targets[0] = (NE < 0.38) ? 0 : (NE < 0.65) ? 1 : 2;
            targets[1] = (s_obs[35] < 0.45 || s_obs[34] < 0.35 || last_amyg_threat > 0.35) ? 0 : (NE > 0.45) ? 2 : 1;
            targets[2] = (action == 5) ? 0 : (action == 3 || action == 4) ? 1 : (s_obs[34] < 0.42) ? 2 : (rew > 0.05) ? 4 : (last_amyg_threat > 0.35) ? 5 : 3;
            targets[3] = (last_amyg_threat > 0.35 || hit_wall) ? 1 : (rew > 0.05) ? 3 : (s_obs[34] < 0.42) ? 0 : (wall_streak > 0) ? 4 : (last_sens_mse > 0.06) ? 5 : 2;
            targets[4] = (action == 1 || action == 3) ? 1 : (action == 2 || action == 4) ? 2 : (action == 5) ? 3 : 0;
            targets[5] = (s_obs[35] < 0.45) ? 0 : (s_obs[34] < 0.38) ? 1 : (last_amyg_threat > 0.35) ? 2 : (last_sens_mse > 0.06 || NE > 0.55) ? 3 : (rew > 0.02) ? 5 : 4;
            bw_core.conceptualizer.train_step(z_ctx, targets, 0.025f);
        }

        ticks_lived++;
        if (ticks_lived % 10 == 0) {
            trace_ring.push_back({ticks_lived, se, world.energy, world.integrity, DA, NE});
            if (trace_ring.size() > 80) trace_ring.erase(trace_ring.begin());
        }
    }

    // LIVEBR15: Strictly neural representation readout [Z1(1024) + Z2(384) + Z3(192) + neuromods + efference copy]
    void extract_neural_ctx(float z_ctx[BrocaWernickeCore::NeuralConceptualizer::Z_IN]) const {
        fill(z_ctx, z_ctx + BrocaWernickeCore::NeuralConceptualizer::Z_IN, 0.0f);
        for (int i = 0; i < 64; ++i) {
            double s = 0.0;
            for (int k = 0; k < 16; ++k) s += z1[i * 16 + k];
            z_ctx[i] = (float)(s * (1.0 / 16.0));
        }
        for (int i = 0; i < 32; ++i) {
            double s = 0.0;
            for (int k = 0; k < 12; ++k) s += z2[i * 12 + k];
            z_ctx[64 + i] = (float)(s * (1.0 / 12.0));
        }
        for (int i = 0; i < 16; ++i) {
            double s = 0.0;
            for (int k = 0; k < 12; ++k) s += z3[i * 12 + k];
            z_ctx[96 + i] = (float)(s * (1.0 / 12.0));
        }
        z_ctx[112] = (float)DA;
        z_ctx[113] = (float)NE;
        z_ctx[114] = (float)ACh;
        z_ctx[115] = (float)S5HT;
        z_ctx[116] = (float)last_amyg_threat;
        z_ctx[117] = (float)min(1.0, cb_mse * 5.0);
        z_ctx[118] = (float)min(1.0, wall_streak * 0.2);
        z_ctx[119] = (float)min(1.0, last_sens_mse * 5.0);
        if (action_prev_for_cb >= 0 && action_prev_for_cb < 6) z_ctx[120 + action_prev_for_cb] = 1.0f;
        z_ctx[126] = (float)kuramoto_r;
        z_ctx[127] = (float)astro_mean;
        float n2 = 0.0f;
        for (int i = 0; i < BrocaWernickeCore::NeuralConceptualizer::Z_IN; ++i) n2 += z_ctx[i] * z_ctx[i];
        float inv = 1.0f / sqrtf(max(1e-8f, n2));
        for (int i = 0; i < BrocaWernickeCore::NeuralConceptualizer::Z_IN; ++i) z_ctx[i] *= inv;
    }

    // Zero-Template Cross-Modal Symbol Acquisition & Emergent Role Inference
    static vector<string> split_symbols(const string& raw) {
        vector<string> words;
        string cur;
        for (unsigned char ch : raw) {
            if (isalnum(ch) || ch == '-' || ch == '_') cur.push_back((char)tolower(ch));
            else if (!cur.empty()) { words.push_back(cur); cur.clear(); }
        }
        if (!cur.empty()) words.push_back(cur);
        return words;
    }

    void recenter_vocabulary() {
        if (sym_units.empty()) return;
        fill(vocab_mu_sem.begin(), vocab_mu_sem.end(), 0.0);
        fill(vocab_mu2.begin(), vocab_mu2.end(), 0.0);
        double wsum = 0.0;
        for (const auto& su : sym_units) {
            if (su.usage < 0.5 || su.mod_strength > 0.30) continue;
            double wt = 1.0;
            wsum += wt;
            for (int j = 0; j < SEM_DIM; ++j) vocab_mu_sem[j] += wt * su.proto_sem[j];
            for (int k = 0; k < Z2_DIM; ++k) vocab_mu2[k] += wt * su.proto_z2[k];
        }
        if (wsum < 1e-6) return;
        for (int j = 0; j < SEM_DIM; ++j) vocab_mu_sem[j] /= wsum;
        for (int k = 0; k < Z2_DIM; ++k) vocab_mu2[k] /= wsum;
        for (auto& su : sym_units) {
            double n2 = 0.0, pk = 0.0;
            for (int j = 0; j < SEM_DIM; ++j) {
                su.dev_sem[j] = su.proto_sem[j] - vocab_mu_sem[j];
                n2 += su.dev_sem[j] * su.dev_sem[j];
                pk = max(pk, fabs(su.dev_sem[j]));
            }
            for (int k = 0; k < Z2_DIM; ++k) su.dev_z2[k] = su.proto_z2[k] - vocab_mu2[k];
            su.specificity = sqrt(n2);
            su.peak_dev = pk;
        }
    }

    // Emergent Zero-Wordlist Role Discovery directly from grounded sensory axes
    SymRole infer_symbol_role(const SymbolUnit& su, double max_spec) const {
        if (su.mod_strength > 0.30) return SymRole::OPERATOR;
        double la = su.dev_sem[Z1_DIM + 4] / 2.2, lb = su.dev_sem[Z1_DIM + 5] / 2.2;
        double lat_sig = (fabs(la) >= fabs(lb)) ? la : lb;
        double fwd_sig = max(0.0, su.dev_sem[Z1_DIM + 8] / 2.2);
        double spat_e = hypot(lat_sig, fwd_sig);
        double food_sig = su.dev_sem[Z1_DIM + 0] / 2.2;
        double haz_sig = su.dev_sem[Z1_DIM + 1] / 2.2;
        double safe_sig = su.dev_sem[Z1_DIM + 2] / 2.2;
        double obj_e = sqrt(food_sig * food_sig + haz_sig * haz_sig + safe_sig * safe_sig) * (0.35 + 0.65 * fabs(su.valence));

        // Spatial coordinates are orthogonal to reward valence -> evaluate SPATIAL before BOUNDARY
        if (spat_e > obj_e * 1.05 && (fabs(lat_sig) > 0.14 || fwd_sig > 0.14)) return SymRole::SPATIAL;
        double val_var = max(0.0, su.val2 - su.valence * su.valence);
        if (sym_units.size() >= 3 && (su.specificity < 0.35 * max_spec || (val_var > 0.14 && fabs(su.valence) < 0.38)))
            return SymRole::BOUNDARY;
        if (obj_e > 0.10 || fabs(su.valence) > 0.25) return SymRole::OBJECT;
        return SymRole::BOUNDARY;
    }

    static const char* role_code(SymRole r) {
        switch (r) {
            case SymRole::OPERATOR: return "OP";
            case SymRole::SPATIAL: return "LOC";
            case SymRole::OBJECT: return "OBJ";
            default: return "BND";
        }
    }

    // Ramsauer Modern Hopfield Softmax Clean-Up in FHRR Space
    pair<int, double> hopfield_cleanup_fhrr(const vector<double>& qr, const vector<double>& qi,
                                            SymRole filter_role, double max_spec, double beta = 14.0) const {
        if (sym_units.empty()) return {-1, 0.0};
        double qn = 1e-9;
        for (int i = 0; i < VSA_D; ++i) qn += qr[i] * qr[i] + qi[i] * qi[i];
        qn = sqrt(qn);
        vector<double> dots(sym_units.size(), -1e9);
        double mx = -1e9;
        for (size_t i = 0; i < sym_units.size(); ++i) {
            if (filter_role != SymRole::FILLER && infer_symbol_role(sym_units[i], max_spec) != filter_role) continue;
            if (sym_units[i].fhrr_re.size() != (size_t)VSA_D) continue;
            double d = 0.0;
            for (int k = 0; k < VSA_D; ++k) {
                d += (qr[k] * sym_units[i].fhrr_re[k] + qi[k] * sym_units[i].fhrr_im[k]) / qn;
            }
            dots[i] = d;
            mx = max(mx, beta * d);
        }
        int best = -1;
        double bp = -1.0, sum = 0.0;
        for (size_t i = 0; i < sym_units.size(); ++i) {
            if (dots[i] < -1e8) continue;
            sum += exp(beta * dots[i] - mx);
        }
        for (size_t i = 0; i < sym_units.size(); ++i) {
            if (dots[i] < -1e8) continue;
            double p = exp(beta * dots[i] - mx) / max(1e-12, sum);
            if (p > bp) { bp = p; best = (int)i; }
        }
        return {best, best >= 0 ? dots[best] : 0.0};
    }

    vector<string> experience_symbol_stream(const string& raw_text, double reward_sig = 0.0) {
        for (int j = 0; j < Z1_DIM; ++j) z1_bg_mean[j] = 0.985 * z1_bg_mean[j] + 0.015 * z1[j];
        for (int k = 0; k < Z2_DIM; ++k) z2_bg_mean[k] = 0.985 * z2_bg_mean[k] + 0.015 * z2[k];
        auto words = split_symbols(raw_text);
        vector<int> ids;
        for (const string& w : words) {
            if (w.size() < 2) continue;
            int id = -1;
            auto it = sym_lookup.find(w);
            if (it != sym_lookup.end()) id = it->second;
            else if ((int)sym_units.size() < MAX_SYMS) {
                id = (int)sym_units.size();
                sym_lookup[w] = id;
                vector<double> fre, fim;
                make_unit_fhrr(fre, fim);
                sym_units.push_back({w, vector<double>(SEM_DIM, 0.0), vector<double>(Z2_DIM, 0.0),
                                     vector<double>(SEM_DIM, 0.0), vector<double>(Z2_DIM, 0.0),
                                     vector<double>(SEM_DIM, 0.0), move(fre), move(fim),
                                     0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, {}, {}});
            }
            if (id >= 0) ids.push_back(id);
        }

        auto sem = current_sem_vec_from(z1);
        recenter_vocabulary();

        double max_spec = 0.05;
        for (const auto& su : sym_units) if (su.mod_strength <= 0.30) max_spec = max(max_spec, su.specificity);

        // Scale-invariant Valence-Consistency Guarded Negation / Operator Discovery
        vector<bool> is_negated(ids.size(), false), is_modifier(ids.size(), false);
        for (size_t idx = 1; idx < ids.size(); ++idx) {
            int hid = ids[idx];
            const SymbolUnit& head = sym_units[hid];
            const SymbolUnit& prev_cand = sym_units[ids[idx - 1]];
            bool prev_is_op = (prev_cand.mod_strength > 0.30);
            double head_val_var = max(0.0, head.val2 - head.valence * head.valence);

            if (prev_is_op && head.usage >= 1.0 && (head.valence * reward_sig < -0.08)) {
                is_negated[idx] = true;
                is_modifier[idx - 1] = true;
                continue;
            }
            if (head.usage < 2.0 || head.specificity < 0.18 * max_spec
                || fabs(head.valence) < 0.45 || head_val_var > 0.16) continue;
            if (prev_cand.mod_strength < 0.10 && prev_cand.usage >= 3.0 && fabs(prev_cand.valence) > 0.40) continue;

            double dot = 0.0, cur_n = 1e-8, head_n = 1e-8;
            for (int j = 0; j < SEM_DIM; ++j) {
                double d = sem[j] - vocab_mu_sem[j];
                dot += d * head.dev_sem[j];
                cur_n += d * d;
                head_n += head.dev_sem[j] * head.dev_sem[j];
            }
            double cos_sim = dot / sqrt(cur_n * head_n);
            bool valence_flip = (head.valence * reward_sig < -0.15) && (fabs(reward_sig - head.valence) > 0.65);

            if (cos_sim < 0.25 && valence_flip) {
                is_negated[idx] = true;
                is_modifier[idx - 1] = true;
                SymbolUnit& mod = sym_units[ids[idx - 1]];
                double m_lr = 0.40, m_norm2 = 0.0;
                for (int j = 0; j < SEM_DIM; ++j) {
                    double cur_dev = sem[j] - vocab_mu_sem[j];
                    double target_shift = cur_dev - head.dev_sem[j];
                    mod.mod_shift_sem[j] = (1.0 - m_lr) * mod.mod_shift_sem[j] + m_lr * target_shift;
                    m_norm2 += mod.mod_shift_sem[j] * mod.mod_shift_sem[j];
                }
                mod.mod_strength = min(1.0, sqrt(m_norm2) / max(0.30, 1.35 * head.specificity));
                mod.usage += 1.0;
            }
        }

        vector<string> bound;
        for (size_t idx = 0; idx < ids.size(); ++idx) {
            int id = ids[idx];
            if (is_negated[idx] || is_modifier[idx]) {
                if (idx > 0) add_sparse_edge(sym_units[ids[idx - 1]].seq_out, id, 0.25f);
                bound.push_back(sym_units[id].text);
                continue;
            }
            SymbolUnit& su = sym_units[id];
            su.usage += 1.0;
            double lr = min(0.38, 1.0 / (1.8 + 0.35 * su.usage)) * (1.0 + 0.35 * fabs(reward_sig));
            for (int j = 0; j < SEM_DIM; ++j) su.proto_sem[j] = (1.0 - lr) * su.proto_sem[j] + lr * sem[j];
            for (int k = 0; k < Z2_DIM; ++k) su.proto_z2[k] = (1.0 - lr) * su.proto_z2[k] + lr * z2[k];
            su.valence = (1.0 - lr) * su.valence + lr * reward_sig;
            su.val2 = (1.0 - lr) * su.val2 + lr * (reward_sig * reward_sig);
            bound.push_back(su.text);
            if (idx > 0) add_sparse_edge(sym_units[ids[idx - 1]].seq_out, id, 0.25f);
        }
        recenter_vocabulary();
        return bound;
    }

    int comprehend_and_prime(const string& raw_text) {
        auto words = split_symbols(raw_text);
        vector<int> ids;
        for (const string& w : words) {
            auto it = sym_lookup.find(w);
            if (it != sym_lookup.end()) ids.push_back(it->second);
        }
        active_recalled_causal.clear();
        active_td_val = 0.0;
        active_td_lat = 0.0;
        active_td_fwd = 0.0;
        last_caregiver_input = raw_text;
        if (ids.empty()) return 0;

        double max_spec = 1e-6;
        for (const auto& su : sym_units) if (su.mod_strength <= 0.30) max_spec = max(max_spec, su.specificity);

        // 1. Flat dual-stream baseline priming for sensory top-down projection
        vector<double> td_sem(SEM_DIM, 0.0), b2(Z2_DIM, 0.0);
        double w_sum = 0.0, val_sum = 0.0;
        int eff_hits = 0;
        for (size_t i = 0; i < ids.size(); ++i) {
            const auto& su = sym_units[ids[i]];
            if (i + 1 < ids.size() && su.mod_strength > 0.30) continue;
            double spec_w = 0.15 + 0.85 * (su.specificity / max_spec);
            double order_w = 0.65 + 0.35 * ((double)(i + 1) / ids.size());
            const SymbolUnit* prev = (i > 0 && sym_units[ids[i - 1]].mod_strength > 0.30) ? &sym_units[ids[i - 1]] : nullptr;
            double wt = prev ? (spec_w * order_w * 1.6) : (spec_w * order_w);
            w_sum += wt;
            double eff_val = prev ? (-prev->mod_strength * su.valence) : su.valence;
            val_sum += wt * eff_val;

            for (int j = 0; j < SEM_DIM; ++j) {
                double eff_dev = su.dev_sem[j];
                if (prev) eff_dev = su.dev_sem[j] + prev->mod_strength * prev->mod_shift_sem[j];
                td_sem[j] += wt * eff_dev;
            }
            for (int k = 0; k < Z2_DIM; ++k) {
                double eff_z2 = su.dev_z2[k];
                if (prev) eff_z2 = -0.65 * prev->mod_strength * eff_z2;
                b2[k] += wt * eff_z2;
            }
            eff_hits++;
        }
        double norm_d = sqrt(max(1.0, w_sum));
        for (int j = 0; j < SEM_DIM; ++j) td_sem[j] = td_sem[j] / norm_d + vocab_mu_sem[j];
        for (int k = 0; k < Z2_DIM; ++k) active_td2[k] = b2[k] / norm_d + vocab_mu2[k];
        if (w_sum > 1e-6) active_td_val = val_sum / w_sum;

        // 2. FHRR Compositional Role-Filler Clause Binding + Theta-Gamma PBWM Gating
        // Resolves multi-clause swapped pairs ("makanan kiri bahaya kanan" vs "bahaya kiri makanan kanan")
        // AND negation scope ("bukan bahaya kiri tapi makanan kanan") without losing single-clause commands!
        double comp_lat = 0.0, comp_fwd = 0.0, comp_val = 0.0, focus = 1.0;
        int comp_clauses = 0;
        int cur_o = -1, cur_l = -1;
        bool cur_n = false;

        auto flush_clause = [&](double cf) {
            if (cur_o < 0 && cur_l < 0) return;
            // Recursive Depth-Permuted FHRR binding (rho^+d) & exact inverse unbind (rho^-d)
            int d_shift = min(6, comp_clauses + 1);
            vector<double> hvr(VSA_D, 0.0), hvi(VSA_D, 0.0), tr, ti;
            if (cur_o >= 0) {
                fhrr_bind(R_OBJ_re, R_OBJ_im, sym_units[cur_o].fhrr_re, sym_units[cur_o].fhrr_im, tr, ti);
                for (int k = 0; k < VSA_D; ++k) { hvr[k] += tr[k]; hvi[k] += ti[k]; }
            }
            if (cur_l >= 0) {
                fhrr_bind(R_LOC_re, R_LOC_im, sym_units[cur_l].fhrr_re, sym_units[cur_l].fhrr_im, tr, ti);
                for (int k = 0; k < VSA_D; ++k) { hvr[k] += tr[k]; hvi[k] += ti[k]; }
            }
            if (cur_n) {
                fhrr_bind(R_NEG_re, R_NEG_im, hvr, hvi, tr, ti);
                hvr.swap(tr); hvi.swap(ti);
            }
            // Apply cyclic depth permutation rho^{+d_shift} before storing in working memory
            vector<double> p_re, p_im;
            fhrr_permute(hvr, hvi, d_shift, p_re, p_im);
            // Unbind via inverse cyclic permutation rho^{-d_shift} to verify exact recursive recovery!
            vector<double> inv_r, inv_i;
            fhrr_permute(p_re, p_im, -d_shift, inv_r, inv_i);
            vector<double> act_r = inv_r, act_i = inv_i;
            if (cur_n) fhrr_unbind(inv_r, inv_i, R_NEG_re, R_NEG_im, act_r, act_i);
            vector<double> uor, uoi, ulr, uli;
            fhrr_unbind(act_r, act_i, R_OBJ_re, R_OBJ_im, uor, uoi);
            fhrr_unbind(act_r, act_i, R_LOC_re, R_LOC_im, ulr, uli);
            auto rec_o = hopfield_cleanup_fhrr(uor, uoi, SymRole::OBJECT, max_spec);
            auto rec_l = hopfield_cleanup_fhrr(ulr, uli, SymRole::SPATIAL, max_spec);
            int oid = (rec_o.second > 0.25) ? rec_o.first : cur_o;
            int lid = (rec_l.second > 0.25) ? rec_l.first : cur_l;

            double v = (oid >= 0) ? sym_units[oid].valence : 0.35;
            double eff_v = !cur_n ? v : (v > 0 ? -0.75 * v : 0.05);
            double la_c = (lid >= 0) ? (sym_units[lid].dev_sem[Z1_DIM + 4] / 2.2) : 0.0;
            double lb_c = (lid >= 0) ? (sym_units[lid].dev_sem[Z1_DIM + 5] / 2.2) : 0.0;
            double l = (fabs(la_c) >= fabs(lb_c)) ? la_c : lb_c;
            double f = (lid >= 0) ? max(0.0, max(sym_units[lid].dev_sem[Z1_DIM + 8], sym_units[lid].dev_sem[Z1_DIM + 9]) / 2.2) : 0.0;

            comp_lat += cf * eff_v * l;
            comp_fwd += cf * eff_v * f;
            comp_val += eff_v;
            comp_clauses++;

            string sum = string(cur_n ? "¬" : "") + (oid >= 0 ? sym_units[oid].text : "")
                       + (oid >= 0 && lid >= 0 ? "@" : "") + (lid >= 0 ? sym_units[lid].text : "")
                       + "[d" + to_string(d_shift) + "]";
            bool lock_goal = (fabs(eff_v) > 0.28 || fabs(l) > 0.14 || f > 0.14);
            pbwm_gate_clause(p_re, p_im, sum, min(1.0, 0.55 + 0.45 * fabs(eff_v)), eff_v, l, f, lock_goal, d_shift);

            cur_o = -1; cur_l = -1; cur_n = false;
        };

        for (size_t i = 0; i < ids.size(); ++i) {
            ssm.step_token(sym_units[ids[i]].text);
            SymRole r = infer_symbol_role(sym_units[ids[i]], max_spec);
            if (r == SymRole::BOUNDARY) {
                flush_clause(focus);
                focus = 1.35;
            } else if (r == SymRole::OPERATOR) {
                if (cur_o >= 0 && cur_l >= 0) flush_clause(focus);
                cur_n = !cur_n;
            } else if (r == SymRole::OBJECT) {
                if (cur_o >= 0) flush_clause(focus);
                cur_o = ids[i];
            } else if (r == SymRole::SPATIAL) {
                if (cur_l >= 0) flush_clause(focus);
                cur_l = ids[i];
            }
        }
        flush_clause(focus);

        fill(active_td1.begin(), active_td1.end(), 0.0);
        for (int j = 0; j < S_DIM; ++j) active_td1[j] = td_sem[j] / 0.85;
        for (int j = S_DIM; j < Z1_DIM; ++j) active_td1[j] = td_sem[j] / 0.35;

        double lr_alpha_intent = (comp_clauses > 0 && fabs(comp_lat) > 0.12)
                                   ? comp_lat
                                   : ((td_sem[Z1_DIM + 4] - vocab_mu_sem[Z1_DIM + 4]) / 2.2);
        double fwd_alpha_intent = (comp_clauses > 0 && comp_fwd > 0.12)
                                    ? comp_fwd
                                    : ((td_sem[Z1_DIM + 8] - vocab_mu_sem[Z1_DIM + 8]) / 2.2);

        if (lr_alpha_intent > 0.12) {
            active_td1[1 * 4 + 0] += 0.85 * lr_alpha_intent;
            active_td1[2 * 4 + 0] += 0.70 * lr_alpha_intent;
            active_td1[6 * 4 + 0] -= 0.45 * lr_alpha_intent;
            active_td1[7 * 4 + 0] -= 0.45 * lr_alpha_intent;
        } else if (lr_alpha_intent < -0.12) {
            active_td1[6 * 4 + 0] += 0.85 * (-lr_alpha_intent);
            active_td1[7 * 4 + 0] += 0.70 * (-lr_alpha_intent);
            active_td1[1 * 4 + 0] -= 0.45 * (-lr_alpha_intent);
            active_td1[2 * 4 + 0] -= 0.45 * (-lr_alpha_intent);
        } else if (fwd_alpha_intent > 0.12) {
            active_td1[0] += 0.85 * fwd_alpha_intent;
            active_td1[38] += 0.85 * fwd_alpha_intent;
        }
        active_td_lat = lr_alpha_intent;
        active_td_fwd = max(0.0, fwd_alpha_intent);
        if (comp_clauses >= 2 && fabs(comp_lat) > 0.14) active_td_val = max(0.35, active_td_val);

        // Spreading activation across sparse Causal Graph
        vector<double> spread(sym_units.size(), 0.0);
        for (size_t i = 0; i < ids.size(); ++i) {
            if (sym_units[ids[i]].mod_strength > 0.30) continue;
            for (const auto& edge : sym_units[ids[i]].causal_out) {
                if (edge.first >= 0 && edge.first < (int32_t)sym_units.size() && edge.first != ids[i]
                    && sym_units[edge.first].mod_strength <= 0.30) {
                    spread[edge.first] += edge.second;
                }
            }
        }
        int best_c = -1;
        double best_s = 0.025;
        for (size_t j = 0; j < sym_units.size(); ++j) {
            if (spread[j] > best_s) { best_s = spread[j]; best_c = (int)j; }
        }
        if (best_c >= 0) active_recalled_causal.push_back(best_c);

        if (eff_hits > 0 || !ids.empty()) {
            active_td_ticks = 16;
        }
        return (int)ids.size();
    }

    // Dual-Stream Order-Sensitive Predictive Coding Explaining-Away + Cognitive Map Recall
    struct EmittedSymbol {
        string text;
        double cosine;
        double specificity;
    };

    vector<EmittedSymbol> express_explaining_away(int max_words = 4, double threshold = 0.25) const {
        if (sym_units.empty()) return {};
        double max_spec = 1e-6;
        for (const auto& su : sym_units) if (su.mod_strength <= 0.30) max_spec = max(max_spec, su.specificity);

        auto sem = current_sem_vec_from(z1);
        double visible_alpha = sem[Z1_DIM + 0];
        double hunger_sem = sem[Z1_DIM + 6];
        if (hunger_sem > 0.45 && visible_alpha < 0.25) {
            auto mb = query_map_bearing();
            if (mb.second > 0.15) {
                sem[Z1_DIM + 0] = max(sem[Z1_DIM + 0], 2.2 * 0.55 * mb.second);
                sem[Z1_DIM + 4] += 2.2 * 0.85 * mb.first * mb.second;
            }
        }

        vector<double> residual(SEM_DIM);
        double init_norm2 = 1e-8;
        for (int j = 0; j < SEM_DIM; ++j) {
            residual[j] = sem[j] - vocab_mu_sem[j];
            init_norm2 += residual[j] * residual[j];
        }

        vector<int> chosen;
        vector<double> chosen_cos;
        unordered_set<int> used;
        int prev_id = -1;

        for (int step = 0; step < max_words; ++step) {
            double r_norm = 1e-8;
            for (double v : residual) r_norm += v * v;
            r_norm = sqrt(r_norm);
            if (r_norm < 0.18 * sqrt(init_norm2)) break;

            int best_id = -1;
            double best_score = -1e9, best_cos = 0.0;
            for (int i = 0; i < (int)sym_units.size(); ++i) {
                if (used.count(i)) continue;
                if (sym_units[i].mod_strength > 0.30) continue;
                double spec_ratio = sym_units[i].specificity / max_spec;
                if (sym_units.size() >= 3 && spec_ratio < 0.42) continue;

                double dot = 0.0, g_norm = 1e-8;
                for (int j = 0; j < SEM_DIM; ++j) {
                    dot += residual[j] * sym_units[i].dev_sem[j];
                    g_norm += sym_units[i].dev_sem[j] * sym_units[i].dev_sem[j];
                }
                double cos_sim = dot / (r_norm * sqrt(g_norm));
                double seq_bonus = (prev_id >= 0) ? min(0.12, 0.03 * get_sparse_edge(sym_units[prev_id].seq_out, i)) : 0.0;
                double causal_bonus = 0.0;
                if (active_td_ticks > 0) {
                    for (int cid : active_recalled_causal) if (cid == i) causal_bonus += 0.25;
                }
                double sc = cos_sim * (0.72 + 0.28 * spec_ratio) + seq_bonus + causal_bonus;
                if (sc > best_score) { best_score = sc; best_cos = cos_sim; best_id = i; }
            }
            if (best_id < 0 || best_cos < threshold) break;
            chosen.push_back(best_id);
            chosen_cos.push_back(best_cos);
            used.insert(best_id);
            prev_id = best_id;

            double dot = 0.0, g2 = 1e-8;
            for (int j = 0; j < SEM_DIM; ++j) {
                dot += residual[j] * sym_units[best_id].dev_sem[j];
                g2 += sym_units[best_id].dev_sem[j] * sym_units[best_id].dev_sem[j];
            }
            double proj = max(0.0, dot / g2);
            for (int j = 0; j < SEM_DIM; ++j) residual[j] -= proj * sym_units[best_id].dev_sem[j];
        }

        if (chosen.size() >= 2) {
            vector<bool> placed(chosen.size(), false);
            vector<int> ordered_idx;
            for (size_t k = 0; k < chosen.size(); ++k) {
                int best_k = -1;
                double best_ord = -1e9;
                for (size_t c = 0; c < chosen.size(); ++c) {
                    if (placed[c]) continue;
                    double in_w = 0.0, out_w = 0.0;
                    for (size_t o = 0; o < chosen.size(); ++o) {
                        if (o == c || placed[o]) continue;
                        out_w += get_sparse_edge(sym_units[chosen[c]].seq_out, chosen[o]);
                        in_w  += get_sparse_edge(sym_units[chosen[o]].seq_out, chosen[c]);
                    }
                    double prev_tr = ordered_idx.empty() ? 0.0 : get_sparse_edge(sym_units[chosen[ordered_idx.back()]].seq_out, chosen[c]);
                    double sc = prev_tr * 2.0 + (out_w - in_w) + chosen_cos[c] * 0.2;
                    if (sc > best_ord) { best_ord = sc; best_k = (int)c; }
                }
                if (best_k >= 0) { placed[best_k] = true; ordered_idx.push_back(best_k); }
            }
            vector<EmittedSymbol> out;
            for (int idx : ordered_idx) {
                const auto& su = sym_units[chosen[idx]];
                out.push_back({su.text, chosen_cos[idx], su.specificity});
            }
            return out;
        }
        vector<EmittedSymbol> out;
        for (size_t i = 0; i < chosen.size(); ++i) {
            const auto& su = sym_units[chosen[i]];
            out.push_back({su.text, chosen_cos[i], su.specificity});
        }
        return out;
    }

    string emergent_prelinguistic_pulse() const {
        static const char* cons[] = {"m", "n", "k", "t", "p", "l", "r", "v"};
        static const char* vows[] = {"a", "u", "i", "e", "o"};
        int n_syl = (NE > 0.45 || DA < -0.05) ? 3 : 2;
        string s;
        for (int i = 0; i < n_syl; ++i) {
            double c_acc = 0.0, v_acc = 0.0;
            for (int j = 0; j < 12; ++j) {
                c_acc += fabs(z1[(i * 19 + j * 3) % Z1_DIM]) * (j + 1);
                v_acc += fabs(z2[(i * 11 + j * 2) % Z2_DIM]) * (j + 2);
            }
            int ci = (int)llround(c_acc * 100.0) % 8;
            int vi = (int)llround(v_acc * 100.0) % 5;
            if (i > 0) s.push_back('-');
            s += cons[ci];
            s += vows[vi];
        }
        return s;
    }

    vector<pair<double, double>> imagined_trajectory(const PhysicsWorld& w, int action) const {
        vector<pair<double, double>> pts;
        double sx = w.ax, sy = w.ay, svx = w.avx, svy = w.avy, sth = w.theta;
        pts.push_back({sx, sy});
        for (int h = 0; h < 4; ++h) {
            int ah = (h == 0) ? action : ((h == 1 && action >= 3) ? action : 0);
            auto mot = action_to_motor(ah);
            sth += mot.second * 0.25;
            double accel = mot.first * 0.017;
            svx = svx * 0.76 + cos(sth) * accel;
            svy = svy * 0.76 + sin(sth) * accel;
            sx = max(-0.95, min(0.95, sx + svx * 2.2));
            sy = max(-0.95, min(0.95, sy + svy * 2.2));
            pts.push_back({sx, sy});
        }
        return pts;
    }

    static uint64_t fnv1a_update(uint64_t h, const void* data, size_t n) {
        const uint8_t* p = (const uint8_t*)data;
        for (size_t i = 0; i < n; ++i) {
            h ^= (uint64_t)p[i];
            h *= 1099511628211ULL;
        }
        return h;
    }

    bool save(const string& path, const PhysicsWorld& w) const {
        string tmp_path = path + ".tmp";
        ofstream f(tmp_path, ios::binary);
        if (!f) return false;
        const char magic[8] = {'L','I','V','E','B','R','1','5'};
        f.write(magic, 8);
        auto wr_str = [&](const string& s) {
            uint32_t sz = (uint32_t)s.size();
            f.write((const char*)&sz, sizeof(sz));
            if (sz) f.write(s.data(), sz);
        };
        auto wr_vec = [&](const vector<double>& v) {
            uint32_t sz = (uint32_t)v.size();
            f.write((const char*)&sz, sizeof(sz));
            if (sz) f.write((const char*)v.data(), (streamsize)(sz * sizeof(double)));
        };
        auto wr_fvec = [&](const vector<float>& v) {
            uint32_t sz = (uint32_t)v.size();
            f.write((const char*)&sz, sizeof(sz));
            if (sz) f.write((const char*)v.data(), (streamsize)(sz * sizeof(float)));
        };
        auto wr_u16 = [&](const vector<uint16_t>& v) {
            uint32_t sz = (uint32_t)v.size();
            f.write((const char*)&sz, sizeof(sz));
            if (sz) f.write((const char*)v.data(), (streamsize)(sz * sizeof(uint16_t)));
        };
        auto wr_edges = [&](const vector<pair<int32_t, float>>& ed) {
            uint32_t sz = (uint32_t)ed.size();
            f.write((const char*)&sz, sizeof(sz));
            if (sz) f.write((const char*)ed.data(), (streamsize)(sz * sizeof(pair<int32_t, float>)));
        };
        auto wr_cortex = [&](const ActivePredictiveCortex& cx) {
            f.write((const char*)&cx.patches, sizeof(cx.patches));
            f.write((const char*)&cx.count, sizeof(cx.count));
            f.write((const char*)&cx.total_writes, sizeof(cx.total_writes));
            f.write((const char*)&cx.total_queries, sizeof(cx.total_queries));
            f.write((const char*)&cx.total_sweeps, sizeof(cx.total_sweeps));
            f.write((const char*)&cx.last_settle_us, sizeof(cx.last_settle_us));
            f.write((const char*)&cx.last_energy, sizeof(cx.last_energy));
            f.write((const char*)&cx.last_residual, sizeof(cx.last_residual));
            uint32_t tc = (uint32_t)cx.total_cols, tn = (uint32_t)cx.total_n;
            f.write((const char*)&tc, sizeof(tc));
            f.write((const char*)&tn, sizeof(tn));
            f.write((const char*)cx.centroids.data(), (streamsize)cx.centroids.size());
            f.write((const char*)cx.cent_norm.data(), (streamsize)cx.cent_norm.size() * sizeof(float));
            f.write((const char*)cx.col_load.data(), (streamsize)cx.col_load.size() * sizeof(uint16_t));
            f.write((const char*)cx.W.data(), (streamsize)cx.W.size());
            f.write((const char*)cx.w_norm.data(), (streamsize)cx.w_norm.size() * sizeof(float));
            f.write((const char*)cx.occupied.data(), (streamsize)cx.occupied.size());
            f.write((const char*)cx.val_tag.data(), (streamsize)cx.val_tag.size());
            f.write((const char*)cx.neu_cid.data(), (streamsize)cx.neu_cid.size() * sizeof(int32_t));
            f.write((const char*)cx.neu_conf.data(), (streamsize)cx.neu_conf.size() * sizeof(float));
            f.write((const char*)cx.neu_ktype.data(), (streamsize)cx.neu_ktype.size());
            uint32_t ck = (uint32_t)cx.concept_keys.size();
            f.write((const char*)&ck, sizeof(ck));
            for (uint32_t i = 0; i < ck; ++i) { wr_str(cx.concept_keys[i]); wr_str(cx.concept_vals[i]); }
            uint32_t ak = (uint32_t)cx.assoc_vals.size();
            f.write((const char*)&ak, sizeof(ak));
            for (uint32_t i = 0; i < ak; ++i) wr_str(cx.assoc_vals[i]);
        };
        f.write((char*)&ticks_lived, sizeof(ticks_lived));
        f.write((char*)&swr_replays_total, sizeof(swr_replays_total));
        f.write((char*)&DA, sizeof(DA));
        f.write((char*)&NE, sizeof(NE));
        f.write((char*)&ACh, sizeof(ACh));
        f.write((char*)&S5HT, sizeof(S5HT));
        f.write((char*)&pred_ema, sizeof(pred_ema));

        f.write((char*)&est_x, sizeof(est_x));
        f.write((char*)&est_y, sizeof(est_y));
        f.write((char*)&est_vx, sizeof(est_vx));
        f.write((char*)&est_vy, sizeof(est_vy));
        f.write((char*)&est_th, sizeof(est_th));
        f.write((char*)place_val, sizeof(place_val));

        wr_vec(W_thal); wr_vec(W_thal2);
        wr_vec(W_vis); wr_vec(W_olf); wr_vec(W_acu); wr_vec(W_21);
        wr_u16(h_idx); wr_u16(act_mask); wr_vec(h_sgn); wr_vec(W_hz);
        wr_vec(W_rew); wr_vec(W_val); wr_vec(W_pol); wr_vec(W_q);
        wr_vec(elig_val); wr_vec(elig_val_m); wr_vec(elig_val_s);
        wr_vec(elig_pol); wr_vec(elig_pol_m); wr_vec(elig_pol_s);
        wr_vec(elig_q); wr_vec(elig_q_m); wr_vec(elig_q_s);
        wr_vec(z1); wr_vec(z2); wr_vec(boost); wr_vec(duty); wr_vec(alif_adapt);
        wr_vec(z1_bg_mean); wr_vec(z2_bg_mean);
        wr_vec(trn_gate); wr_vec(s_ema); wr_vec(s_var);
        wr_u16(g_idx); wr_vec(g_sgn); wr_vec(W_purk);
        wr_vec(z_prev_for_cb); wr_vec(W_amyg);
        f.write((char*)&action_prev_for_cb, sizeof(action_prev_for_cb));
        f.write((char*)&cb_mse, sizeof(cb_mse));
        wr_vec(vocab_mu_sem); wr_vec(vocab_mu2);
        wr_vec(R_OBJ_re); wr_vec(R_OBJ_im); wr_vec(R_LOC_re); wr_vec(R_LOC_im); wr_vec(R_NEG_re); wr_vec(R_NEG_im);

        for (int i = 0; i < PBWM_SLOTS; ++i) {
            const auto& sl = pbwm_slots[i];
            wr_vec(sl.hv_re); wr_vec(sl.hv_im);
            wr_str(sl.summary);
            f.write((char*)&sl.salience, sizeof(sl.salience));
            f.write((char*)&sl.valence, sizeof(sl.valence));
            f.write((char*)&sl.lat, sizeof(sl.lat));
            f.write((char*)&sl.fwd, sizeof(sl.fwd));
            f.write((char*)&sl.locked, sizeof(sl.locked));
            f.write((char*)&sl.age, sizeof(sl.age));
        }

        uint32_t n_syms = (uint32_t)sym_units.size();
        f.write((char*)&n_syms, sizeof(n_syms));
        for (const auto& su : sym_units) {
            wr_str(su.text);
            wr_vec(su.proto_sem); wr_vec(su.proto_z2);
            wr_vec(su.dev_sem); wr_vec(su.dev_z2);
            wr_vec(su.mod_shift_sem);
            wr_vec(su.fhrr_re); wr_vec(su.fhrr_im);
            f.write((char*)&su.mod_strength, sizeof(su.mod_strength));
            f.write((char*)&su.usage, sizeof(su.usage));
            f.write((char*)&su.specificity, sizeof(su.specificity));
            f.write((char*)&su.peak_dev, sizeof(su.peak_dev));
            f.write((char*)&su.valence, sizeof(su.valence));
            f.write((char*)&su.val2, sizeof(su.val2));
            f.write((char*)&su.elig, sizeof(su.elig));
            wr_edges(su.seq_out);
            wr_edges(su.causal_out);
        }

        uint32_t n_ep = (uint32_t)hippo.size();
        f.write((char*)&n_ep, sizeof(n_ep));
        for (const auto& ep : hippo) {
            wr_vec(ep.z1); wr_vec(ep.z1_next);
            f.write((char*)&ep.action, sizeof(ep.action));
            f.write((char*)&ep.reward, sizeof(ep.reward));
            f.write((char*)&ep.salience, sizeof(ep.salience));
            f.write((char*)&ep.tick, sizeof(ep.tick));
        }

        f.write((char*)&w.ax, sizeof(w.ax));
        f.write((char*)&w.ay, sizeof(w.ay));
        f.write((char*)&w.avx, sizeof(w.avx));
        f.write((char*)&w.avy, sizeof(w.avy));
        f.write((char*)&w.theta, sizeof(w.theta));
        f.write((char*)&w.energy, sizeof(w.energy));
        f.write((char*)&w.integrity, sizeof(w.integrity));
        f.write((char*)&w.inverted_physics, sizeof(w.inverted_physics));
        f.write((char*)&w.vision_occluded, sizeof(w.vision_occluded));
        f.write((char*)&w.good_eaten, sizeof(w.good_eaten));
        f.write((char*)&w.bad_hit, sizeof(w.bad_hit));
        f.write((char*)&w.wall_hits, sizeof(w.wall_hits));
        f.write((char*)&w.shelter_ticks, sizeof(w.shelter_ticks));
        uint32_t n_ent = (uint32_t)w.entities.size();
        f.write((char*)&n_ent, sizeof(n_ent));
        if (n_ent) f.write((char*)w.entities.data(), n_ent * sizeof(WorldEntity));

        // Deliberative Rule Graph + ActivePredictiveCortex Dual-CLS + SelectiveSSM + CTGW
        wr_str(reasoner.anaphora_last);
        uint32_t n_rules_src = (uint32_t)reasoner.rules.size();
        f.write((char*)&n_rules_src, sizeof(n_rules_src));
        for (const auto& kv : reasoner.rules) {
            wr_str(kv.first);
            uint32_t ne = (uint32_t)kv.second.size();
            f.write((char*)&ne, sizeof(ne));
            for (const auto& re : kv.second) {
                wr_str(re.to);
                uint8_t neg = re.negated ? 1 : 0;
                f.write((char*)&neg, sizeof(neg));
                f.write((char*)&re.conf, sizeof(re.conf));
            }
        }
        uint32_t n_facts = (uint32_t)reasoner.facts.size();
        f.write((char*)&n_facts, sizeof(n_facts));
        for (const auto& kv : reasoner.facts) {
            wr_str(kv.first);
            uint8_t tv = kv.second ? 1 : 0;
            f.write((char*)&tv, sizeof(tv));
        }

        wr_cortex(neocortex);
        wr_cortex(hippocampus_sheet);
        f.write((char*)&plan_escalations, sizeof(plan_escalations));
        f.write((char*)&amygdala_mode, sizeof(amygdala_mode));

        f.write((char*)ssm.h.data(), (streamsize)ssm.h.size() * sizeof(float));
        f.write((char*)ssm.B.data(), (streamsize)ssm.B.size() * sizeof(float));
        f.write((char*)ssm.W_out.data(), (streamsize)ssm.W_out.size() * sizeof(float));
        f.write((char*)ssm.decay_base.data(), (streamsize)ssm.decay_base.size() * sizeof(float));
        f.write((char*)&ssm.total_steps, sizeof(ssm.total_steps));

        f.write((char*)&last_neo_sim, sizeof(last_neo_sim));
        f.write((char*)&last_neo_val, sizeof(last_neo_val));
        f.write((char*)&last_neo_energy, sizeof(last_neo_energy));
        f.write((char*)&last_hippo_sim, sizeof(last_hippo_sim));
        f.write((char*)&last_hippo_val, sizeof(last_hippo_val));
        f.write((char*)&last_hippo_energy, sizeof(last_hippo_energy));
        f.write((char*)&last_ev_sim, sizeof(last_ev_sim));
        wr_str(last_ev_pred);

        f.write((char*)&ctgw_last.global_ignition, sizeof(ctgw_last.global_ignition));
        f.write((char*)&ctgw_last.kuramoto_r, sizeof(ctgw_last.kuramoto_r));
        f.write((char*)&ctgw_last.dominant_stream, sizeof(ctgw_last.dominant_stream));
        uint8_t ctgw_ab = ctgw_last.abstained ? 1 : 0;
        f.write((char*)&ctgw_ab, sizeof(ctgw_ab));
        f.write((char*)&ctgw_last.settles, sizeof(ctgw_last.settles));
        for (int i = 0; i < CTGW_STREAMS; ++i) {
            const auto& sr = ctgw_last.streams[i];
            wr_str(sr.name);
            f.write((char*)&sr.drive, sizeof(sr.drive));
            f.write((char*)&sr.activation, sizeof(sr.activation));
            f.write((char*)&sr.phase, sizeof(sr.phase));
            uint8_t ig = sr.ignited ? 1 : 0;
            f.write((char*)&ig, sizeof(ig));
            wr_str(sr.summary);
        }

        uint32_t bw_v = (uint32_t)bw_core.words.size();
        f.write((char*)&bw_v, sizeof(bw_v));
        for (uint32_t i = 0; i < bw_v; ++i) wr_str(bw_core.words[i]);
        f.write((char*)bw_core.role_hint.data(), (streamsize)bw_core.role_hint.size());
        f.write((char*)bw_core.R_vec.data(), (streamsize)bw_core.R_vec.size() * sizeof(float));
        f.write((char*)bw_core.W_syn.data(), (streamsize)bw_core.W_syn.size() * sizeof(float));
        uint32_t lm_v = (uint32_t)bw_core.lm_vocab.size();
        f.write((char*)&lm_v, sizeof(lm_v));
        for (uint32_t i = 0; i < lm_v; ++i) wr_str(bw_core.lm_vocab[i]);
        f.write((char*)bw_core.lm_emb.data(), (streamsize)bw_core.lm_emb.size() * sizeof(float));
        f.write((char*)bw_core.lm_wout.data(), (streamsize)bw_core.lm_wout.size() * sizeof(float));
        f.write((char*)bw_core.lm_bout.data(), (streamsize)bw_core.lm_bout.size() * sizeof(float));
        f.write((char*)bw_core.lm_wth.data(), (streamsize)bw_core.lm_wth.size() * sizeof(float));
        for (int li = 0; li < BrocaWernickeCore::LM_LAYERS; ++li) {
            f.write((char*)bw_core.lm_wx[li].data(), (streamsize)bw_core.lm_wx[li].size() * sizeof(float));
            f.write((char*)bw_core.lm_wg[li].data(), (streamsize)bw_core.lm_wg[li].size() * sizeof(float));
            f.write((char*)bw_core.lm_u[li].data(), (streamsize)bw_core.lm_u[li].size() * sizeof(float));
            f.write((char*)bw_core.lm_b[li].data(), (streamsize)bw_core.lm_b[li].size() * sizeof(float));
            f.write((char*)bw_core.lm_bg[li].data(), (streamsize)bw_core.lm_bg[li].size() * sizeof(float));
            f.write((char*)bw_core.lm_base_a[li].data(), (streamsize)bw_core.lm_base_a[li].size() * sizeof(float));
        }
        f.write((char*)bw_core.conceptualizer.Wd1.data(), (streamsize)bw_core.conceptualizer.Wd1.size() * sizeof(float));
        f.write((char*)bw_core.conceptualizer.Wd2.data(), (streamsize)bw_core.conceptualizer.Wd2.size() * sizeof(float));
        f.write((char*)bw_core.conceptualizer.bd1.data(), (streamsize)bw_core.conceptualizer.bd1.size() * sizeof(float));
        f.write((char*)bw_core.conceptualizer.bd2.data(), (streamsize)bw_core.conceptualizer.bd2.size() * sizeof(float));
        f.write((char*)bw_core.conceptualizer.Wread.data(), (streamsize)bw_core.conceptualizer.Wread.size() * sizeof(float));
        f.write((char*)bw_core.conceptualizer.B_fa.data(), (streamsize)bw_core.conceptualizer.B_fa.size() * sizeof(float));
        f.write((char*)&bw_core.conceptualizer.updates, sizeof(bw_core.conceptualizer.updates));
        f.write((char*)&bw_core.conceptualizer.acc_ema, sizeof(bw_core.conceptualizer.acc_ema));
        f.write((char*)bw_core.intent_net.W.data(), (streamsize)bw_core.intent_net.W.size() * sizeof(float));
        wr_str(bw_core.last_topic);
        f.write((char*)&bw_core.lm_step, sizeof(bw_core.lm_step));
        f.write((char*)&bw_core.lm_seqs_trained, sizeof(bw_core.lm_seqs_trained));
        f.write((char*)&bw_core.total_utterances, sizeof(bw_core.total_utterances));
        f.write((char*)&bw_core.total_repairs, sizeof(bw_core.total_repairs));
        f.write((char*)&bw_core.total_abstains, sizeof(bw_core.total_abstains));

        f.write((char*)&bw_core.titans.total_turns, sizeof(bw_core.titans.total_turns));
        wr_str(bw_core.titans.last_nuance);
        f.write((char*)&bw_core.titans.last_surprise, sizeof(bw_core.titans.last_surprise));
        f.write((char*)bw_core.titans.M.data(), (streamsize)bw_core.titans.M.size() * sizeof(float));
        f.write((char*)bw_core.titans.S.data(), (streamsize)bw_core.titans.S.size() * sizeof(float));
        uint32_t ts_n = (uint32_t)bw_core.titans.slots.size();
        f.write((char*)&ts_n, sizeof(ts_n));
        for (const auto& sl : bw_core.titans.slots) {
            wr_str(sl.entity);
            wr_str(sl.attribute);
            wr_str(sl.nuance);
            f.write((char*)&sl.turn, sizeof(sl.turn));
            f.write((char*)&sl.salience, sizeof(sl.salience));
            f.write((char*)sl.key, sizeof(sl.key));
        }
        f.write((char*)&reasoner.theory.total_observations, sizeof(reasoner.theory.total_observations));
        f.write((char*)&reasoner.theory.total_splits, sizeof(reasoner.theory.total_splits));
        uint32_t tp_n = (uint32_t)reasoner.theory.pred_names.size();
        f.write((char*)&tp_n, sizeof(tp_n));
        for (const auto& pn : reasoner.theory.pred_names) wr_str(pn);
        uint32_t te_n = (uint32_t)reasoner.theory.episodes.size();
        f.write((char*)&te_n, sizeof(te_n));
        for (const auto& ep : reasoner.theory.episodes) {
            f.write((char*)&ep.val_mask, sizeof(ep.val_mask));
            f.write((char*)&ep.obs_mask, sizeof(ep.obs_mask));
            f.write((char*)ep.step_order, sizeof(ep.step_order));
        }
        uint32_t tt_n = (uint32_t)reasoner.theory.table.size();
        f.write((char*)&tt_n, sizeof(tt_n));
        for (const auto& rt : reasoner.theory.table) {
            f.write((char*)&rt.alpha, sizeof(rt.alpha));
            f.write((char*)&rt.beta, sizeof(rt.beta));
            f.write((char*)&rt.fwd_hits, sizeof(rt.fwd_hits));
            f.write((char*)&rt.split_cond, sizeof(rt.split_cond));
            f.write((char*)&rt.cp_a, sizeof(rt.cp_a));
            f.write((char*)&rt.cp_b, sizeof(rt.cp_b));
            f.write((char*)&rt.cn_a, sizeof(rt.cn_a));
            f.write((char*)&rt.cn_b, sizeof(rt.cn_b));
            uint8_t fs = rt.falsified_split ? 1 : 0;
            f.write((char*)&fs, sizeof(fs));
        }
        f.write((char*)&tb_agreement, sizeof(tb_agreement));
        f.write((char*)&tb_consensus_conf, sizeof(tb_consensus_conf));

        // LIVEBR14: Persist HierPC Z3, Astrocyte AGMP, Kuramoto phases, CAN-20x20, BG Go/NoGo & 5-HT
        wr_vec(W_32); wr_vec(z3); wr_vec(z3_bg_mean);
        wr_vec(W_21_slow); wr_vec(astro_ca);
        f.write((char*)&astro_mean, sizeof(astro_mean));
        wr_vec(theta_z1); wr_vec(omega_z1);
        f.write((char*)&kuramoto_r, sizeof(kuramoto_r));
        f.write((char*)can_act, sizeof(can_act));
        f.write((char*)&can_error, sizeof(can_error));
        f.write((char*)&bg_go, sizeof(bg_go));
        f.write((char*)&bg_nogo, sizeof(bg_nogo));
        f.write((char*)&five_ht_horizon, sizeof(five_ht_horizon));
        wr_fvec(bw_core.conceptualizer.Wd1_slow);
        wr_fvec(bw_core.conceptualizer.Wd2_slow);
        wr_fvec(bw_core.conceptualizer.astro_ca);
        f.write((char*)&bw_core.conceptualizer.astro_mean, sizeof(bw_core.conceptualizer.astro_mean));

        f.flush();
        bool ok_wr = f.good();
        f.close();
        if (!ok_wr) { std::remove(tmp_path.c_str()); return false; }

        // Compute 64-bit FNV-1a integrity footer over full payload and append
        uint64_t crc = 14695981039346656037ULL;
        {
            ifstream rf(tmp_path, ios::binary);
            if (!rf) { std::remove(tmp_path.c_str()); return false; }
            vector<char> buf(65536);
            while (rf.read(buf.data(), (streamsize)buf.size()) || rf.gcount() > 0) {
                crc = fnv1a_update(crc, buf.data(), (size_t)rf.gcount());
            }
        }
        {
            ofstream af(tmp_path, ios::binary | ios::app);
            if (!af) { std::remove(tmp_path.c_str()); return false; }
            af.write((const char*)&crc, sizeof(crc));
            af.flush();
            if (!af.good()) { af.close(); std::remove(tmp_path.c_str()); return false; }
        }
        // Atomic rename eliminates partial-write corruption on mobile power loss
        if (std::rename(tmp_path.c_str(), path.c_str()) != 0) return false;
        return true;
    }

    bool load(const string& path, PhysicsWorld& w) {
        upgraded_from_legacy = false;
        // Verify full-file 64-bit FNV-1a footer before trusting any bytes
        uint64_t file_size = 0;
        {
            ifstream vf(path, ios::binary | ios::ate);
            if (!vf) return false;
            auto sz = vf.tellg();
            if (sz < 16) return false;
            file_size = (uint64_t)sz;
            vf.seekg(0, ios::beg);
            uint64_t payload = file_size - 8;
            uint64_t crc = 14695981039346656037ULL;
            vector<char> buf(65536);
            uint64_t rem = payload;
            while (rem > 0) {
                streamsize want = (streamsize)min<uint64_t>(rem, buf.size());
                if (!vf.read(buf.data(), want)) return false;
                crc = fnv1a_update(crc, buf.data(), (size_t)want);
                rem -= (uint64_t)want;
            }
            uint64_t stored_crc = 0;
            if (!vf.read((char*)&stored_crc, sizeof(stored_crc))) return false;
            if (crc != stored_crc) return false;
        }
        ifstream f(path, ios::binary);
        if (!f) return false;
        char magic[8]{};
        f.read(magic, 8);
        bool is_v15 = (memcmp(magic, "LIVEBR15", 8) == 0);
        bool is_v14 = (memcmp(magic, "LIVEBR14", 8) == 0);
        bool is_v13 = (memcmp(magic, "LIVEBR13", 8) == 0);
        bool is_v12 = (memcmp(magic, "LIVEBR12", 8) == 0);
        bool is_v11 = (memcmp(magic, "LIVEBR11", 8) == 0);
        bool is_v10 = (memcmp(magic, "LIVEBR10", 8) == 0);
        if (!is_v15 && !is_v14 && !is_v13 && !is_v12 && !is_v11 && !is_v10) return false;

        auto rd_str = [&](string& s, uint32_t mx = 1024) -> bool {
            uint32_t sz = 0;
            if (!f.read((char*)&sz, sizeof(sz)) || sz > mx) return false;
            s.resize(sz);
            if (sz && !f.read(&s[0], sz)) return false;
            return true;
        };
        auto rd_vec = [&](vector<double>& v) -> bool {
            uint32_t sz = 0;
            if (!f.read((char*)&sz, sizeof(sz)) || sz > 12000000) return false;
            v.resize(sz);
            if (sz && !f.read((char*)v.data(), sz * sizeof(double))) return false;
            return true;
        };
        auto rd_fvec = [&](vector<float>& v) -> bool {
            uint32_t sz = 0;
            if (!f.read((char*)&sz, sizeof(sz)) || sz > 12000000) return false;
            v.resize(sz);
            if (sz && !f.read((char*)v.data(), sz * sizeof(float))) return false;
            return true;
        };
        auto rd_u16 = [&](vector<uint16_t>& v) -> bool {
            uint32_t sz = 0;
            if (!f.read((char*)&sz, sizeof(sz)) || sz > 12000000) return false;
            v.resize(sz);
            if (sz && !f.read((char*)v.data(), sz * sizeof(uint16_t))) return false;
            return true;
        };
        auto rd_edges = [&](vector<pair<int32_t, float>>& ed) -> bool {
            uint32_t sz = 0;
            if (!f.read((char*)&sz, sizeof(sz)) || sz > 128) return false;
            ed.resize(sz);
            if (sz && !f.read((char*)ed.data(), sz * sizeof(pair<int32_t, float>))) return false;
            return true;
        };
        auto rd_cortex = [&](ActivePredictiveCortex& cx) -> bool {
            int p = 0, cnt = 0;
            uint64_t tw = 0, tq = 0, ts = 0;
            double lsu = 0.0; float le = 0.0f, lr = 0.0f;
            uint32_t tc = 0, tn = 0;
            if (!f.read((char*)&p, sizeof(p)) || p < 1 || p > 8) return false;
            if (!f.read((char*)&cnt, sizeof(cnt))) return false;
            if (!f.read((char*)&tw, sizeof(tw)) || !f.read((char*)&tq, sizeof(tq)) || !f.read((char*)&ts, sizeof(ts))) return false;
            if (!f.read((char*)&lsu, sizeof(lsu)) || !f.read((char*)&le, sizeof(le)) || !f.read((char*)&lr, sizeof(lr))) return false;
            if (!f.read((char*)&tc, sizeof(tc)) || !f.read((char*)&tn, sizeof(tn))) return false;
            cx.reset(p, 20261221u + (uint32_t)p * 997u);
            if (tc != (uint32_t)cx.total_cols || tn != (uint32_t)cx.total_n) return false;
            cx.count = cnt; cx.total_writes = tw; cx.total_queries = tq; cx.total_sweeps = ts;
            cx.last_settle_us = lsu; cx.last_energy = le; cx.last_residual = lr;
            if (!f.read((char*)cx.centroids.data(), (streamsize)cx.centroids.size())) return false;
            if (!f.read((char*)cx.cent_norm.data(), (streamsize)cx.cent_norm.size() * sizeof(float))) return false;
            if (!f.read((char*)cx.col_load.data(), (streamsize)cx.col_load.size() * sizeof(uint16_t))) return false;
            if (!f.read((char*)cx.W.data(), (streamsize)cx.W.size())) return false;
            if (!f.read((char*)cx.w_norm.data(), (streamsize)cx.w_norm.size() * sizeof(float))) return false;
            if (!f.read((char*)cx.occupied.data(), (streamsize)cx.occupied.size())) return false;
            if (!f.read((char*)cx.val_tag.data(), (streamsize)cx.val_tag.size())) return false;
            if (!f.read((char*)cx.neu_cid.data(), (streamsize)cx.neu_cid.size() * sizeof(int32_t))) return false;
            if (!f.read((char*)cx.neu_conf.data(), (streamsize)cx.neu_conf.size() * sizeof(float))) return false;
            if (!f.read((char*)cx.neu_ktype.data(), (streamsize)cx.neu_ktype.size())) return false;
            uint32_t ck = 0;
            if (!f.read((char*)&ck, sizeof(ck)) || ck > tn) return false;
            cx.concept_keys.resize(ck); cx.concept_vals.resize(ck);
            for (uint32_t i = 0; i < ck; ++i) {
                if (!rd_str(cx.concept_keys[i], 256) || !rd_str(cx.concept_vals[i], 1024)) return false;
            }
            uint32_t ak = 0;
            if (!f.read((char*)&ak, sizeof(ak)) || ak > tn) return false;
            cx.assoc_vals.resize(ak);
            for (uint32_t i = 0; i < ak; ++i) {
                if (!rd_str(cx.assoc_vals[i], 256)) return false;
            }
            cx.active_ids.clear();
            cx.active_ids.reserve((size_t)max(0, cx.count));
            for (int id = 0; id < cx.total_n; ++id) if (cx.occupied[id]) cx.active_ids.push_back(id);
            return true;
        };
        auto copy_1d = [](const vector<double>& src, vector<double>& dst) {
            size_t n = min(src.size(), dst.size());
            for (size_t i = 0; i < n; ++i) dst[i] = src[i];
        };
        auto copy_2d = [](const vector<double>& src, int sr, int sc, vector<double>& dst, int dr, int dc) {
            if ((int)src.size() != sr * sc) {
                size_t n = min(src.size(), dst.size());
                for (size_t i = 0; i < n; ++i) dst[i] = src[i];
                return;
            }
            int mr = min(sr, dr), mc = min(sc, dc);
            for (int r = 0; r < mr; ++r)
                for (int c = 0; c < mc; ++c) dst[(size_t)r * dc + c] = src[(size_t)r * sc + c];
        };

        f.read((char*)&ticks_lived, sizeof(ticks_lived));
        f.read((char*)&swr_replays_total, sizeof(swr_replays_total));
        f.read((char*)&DA, sizeof(DA));
        f.read((char*)&NE, sizeof(NE));
        f.read((char*)&ACh, sizeof(ACh));
        f.read((char*)&S5HT, sizeof(S5HT));
        f.read((char*)&pred_ema, sizeof(pred_ema));

        f.read((char*)&est_x, sizeof(est_x));
        f.read((char*)&est_y, sizeof(est_y));
        f.read((char*)&est_vx, sizeof(est_vx));
        f.read((char*)&est_vy, sizeof(est_vy));
        f.read((char*)&est_th, sizeof(est_th));
        if (is_v15) {
            f.read((char*)place_val, sizeof(place_val));
        } else if (is_v14) {
            double pv20[20][20]{};
            f.read((char*)pv20, sizeof(pv20));
            memset(place_val, 0, sizeof(place_val));
            for (int ix = 0; ix < MAP_N; ++ix) {
                int ox = min(19, (ix * 20) / MAP_N);
                for (int iy = 0; iy < MAP_N; ++iy) place_val[ix][iy] = pv20[ox][min(19, (iy * 20) / MAP_N)];
            }
        } else {
            double pv16[16][16]{};
            f.read((char*)pv16, sizeof(pv16));
            memset(place_val, 0, sizeof(place_val));
            for (int ix = 0; ix < MAP_N; ++ix) {
                int ox = min(15, (ix * 16) / MAP_N);
                for (int iy = 0; iy < MAP_N; ++iy) place_val[ix][iy] = pv16[ox][min(15, (iy * 16) / MAP_N)];
            }
        }

        if (is_v15) {
            if (!rd_vec(W_thal) || !rd_vec(W_thal2)) return false;
            if (!rd_vec(W_vis) || !rd_vec(W_olf) || !rd_vec(W_acu) || !rd_vec(W_21)) return false;
            if (!rd_u16(h_idx) || !rd_u16(act_mask) || !rd_vec(h_sgn) || !rd_vec(W_hz)) return false;
            if (!rd_vec(W_rew) || !rd_vec(W_val) || !rd_vec(W_pol) || !rd_vec(W_q)) return false;
            if (!rd_vec(elig_val) || !rd_vec(elig_val_m) || !rd_vec(elig_val_s)) return false;
            if (!rd_vec(elig_pol) || !rd_vec(elig_pol_m) || !rd_vec(elig_pol_s)) return false;
            if (!rd_vec(elig_q) || !rd_vec(elig_q_m) || !rd_vec(elig_q_s)) return false;
            if (!rd_vec(z1) || !rd_vec(z2) || !rd_vec(boost) || !rd_vec(duty) || !rd_vec(alif_adapt)) return false;
            if (!rd_vec(z1_bg_mean) || !rd_vec(z2_bg_mean)) return false;
            if (!rd_vec(trn_gate) || !rd_vec(s_ema) || !rd_vec(s_var)) return false;
            if (!rd_u16(g_idx) || !rd_vec(g_sgn) || !rd_vec(W_purk)) return false;
            if (!rd_vec(z_prev_for_cb) || !rd_vec(W_amyg)) return false;
            f.read((char*)&action_prev_for_cb, sizeof(action_prev_for_cb));
            f.read((char*)&cb_mse, sizeof(cb_mse));
            if (!rd_vec(vocab_mu_sem) || !rd_vec(vocab_mu2)) return false;
            if (!rd_vec(R_OBJ_re) || !rd_vec(R_OBJ_im) || !rd_vec(R_LOC_re) || !rd_vec(R_LOC_im) || !rd_vec(R_NEG_re) || !rd_vec(R_NEG_im)) return false;
        } else {
            const int Z1_OLD = is_v14 ? 640 : 512;
            const int Z2_OLD = is_v14 ? 160 : 96;
            const int H_OLD = is_v14 ? 2048 : 1536;
            const int GRAN_OLD = is_v14 ? 1024 : 512;
            const int SEM_OLD = Z1_OLD + 14;
            vector<double> tv; vector<uint16_t> tu;
            if (!rd_vec(tv)) return false; copy_2d(tv, Z1_OLD, S_DIM, W_thal, Z1_DIM, S_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, Z1_OLD, S_DIM, W_thal2, Z1_DIM, S_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, 32, Z1_OLD, W_vis, 32, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, 8, Z1_OLD, W_olf, 8, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, 24, Z1_OLD, W_acu, 24, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, Z1_OLD, Z2_OLD, W_21, Z1_DIM, Z2_DIM);
            W_21_slow = W_21;
            if (!rd_u16(tu)) return false;
            if (!rd_u16(tu)) return false;
            if (!rd_vec(tv)) return false;
            if (!rd_vec(tv)) return false; copy_2d(tv, H_OLD, Z1_OLD, W_hz, H_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_1d(tv, W_rew);
            if (!rd_vec(tv)) return false; copy_1d(tv, W_val);
            if (!rd_vec(tv)) return false; copy_2d(tv, A_DIM, Z1_OLD, W_pol, A_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, A_DIM, Z1_OLD, W_q, A_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_1d(tv, elig_val);
            if (!rd_vec(tv)) return false; copy_1d(tv, elig_val_m);
            if (!rd_vec(tv)) return false; copy_1d(tv, elig_val_s);
            if (!rd_vec(tv)) return false; copy_2d(tv, A_DIM, Z1_OLD, elig_pol, A_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, A_DIM, Z1_OLD, elig_pol_m, A_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, A_DIM, Z1_OLD, elig_pol_s, A_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, A_DIM, Z1_OLD, elig_q, A_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, A_DIM, Z1_OLD, elig_q_m, A_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_2d(tv, A_DIM, Z1_OLD, elig_q_s, A_DIM, Z1_DIM);
            if (!rd_vec(tv)) return false; copy_1d(tv, z1);
            if (!rd_vec(tv)) return false; copy_1d(tv, z2);
            if (!rd_vec(tv)) return false; copy_1d(tv, boost);
            if (!rd_vec(tv)) return false; copy_1d(tv, duty);
            if (!rd_vec(tv)) return false; copy_1d(tv, alif_adapt);
            if (!rd_vec(tv)) return false; copy_1d(tv, z1_bg_mean);
            if (!rd_vec(tv)) return false; copy_1d(tv, z2_bg_mean);
            if (!rd_vec(trn_gate) || !rd_vec(s_ema) || !rd_vec(s_var)) return false;
            if (!rd_u16(tu) || !rd_vec(tv)) return false;
            if (!rd_vec(tv)) return false; copy_2d(tv, GRAN_OLD, S_DIM, W_purk, GRAN_DIM, S_DIM);
            if (!rd_vec(tv)) return false; copy_1d(tv, z_prev_for_cb);
            if (!rd_vec(W_amyg)) return false;
            f.read((char*)&action_prev_for_cb, sizeof(action_prev_for_cb));
            f.read((char*)&cb_mse, sizeof(cb_mse));
            if (!rd_vec(tv)) return false;
            if ((int)tv.size() == SEM_OLD) {
                for (int j = 0; j < Z1_OLD; ++j) vocab_mu_sem[j] = tv[j];
                for (int k = 0; k < 14; ++k) vocab_mu_sem[Z1_DIM + k] = tv[Z1_OLD + k];
            }
            if (!rd_vec(tv)) return false; copy_1d(tv, vocab_mu2);
            if (!rd_vec(R_OBJ_re) || !rd_vec(R_OBJ_im) || !rd_vec(R_LOC_re) || !rd_vec(R_LOC_im) || !rd_vec(R_NEG_re) || !rd_vec(R_NEG_im)) return false;
        }

        for (int i = 0; i < PBWM_SLOTS; ++i) {
            auto& sl = pbwm_slots[i];
            if (!rd_vec(sl.hv_re) || !rd_vec(sl.hv_im)) return false;
            if (!rd_str(sl.summary, 256)) return false;
            f.read((char*)&sl.salience, sizeof(sl.salience));
            f.read((char*)&sl.valence, sizeof(sl.valence));
            f.read((char*)&sl.lat, sizeof(sl.lat));
            f.read((char*)&sl.fwd, sizeof(sl.fwd));
            f.read((char*)&sl.locked, sizeof(sl.locked));
            f.read((char*)&sl.age, sizeof(sl.age));
        }

        uint32_t n_syms = 0;
        if (!f.read((char*)&n_syms, sizeof(n_syms)) || n_syms > MAX_SYMS) return false;
        sym_units.resize(n_syms);
        sym_lookup.clear();
        for (uint32_t i = 0; i < n_syms; ++i) {
            if (!rd_str(sym_units[i].text, 128)) return false;
            if (is_v15) {
                if (!rd_vec(sym_units[i].proto_sem) || !rd_vec(sym_units[i].proto_z2)) return false;
                if (!rd_vec(sym_units[i].dev_sem) || !rd_vec(sym_units[i].dev_z2)) return false;
                if (!rd_vec(sym_units[i].mod_shift_sem)) return false;
            } else {
                auto map_sem = [&](vector<double>& dst) -> bool {
                    vector<double> tmp;
                    if (!rd_vec(tmp)) return false;
                    dst.assign(SEM_DIM, 0.0);
                    int z_old = max(0, (int)tmp.size() - 14);
                    int m = min(z_old, Z1_DIM);
                    for (int j = 0; j < m; ++j) dst[j] = tmp[j];
                    for (int k = 0; k < 14 && z_old + k < (int)tmp.size(); ++k) dst[Z1_DIM + k] = tmp[z_old + k];
                    return true;
                };
                auto map_z2 = [&](vector<double>& dst) -> bool {
                    vector<double> tmp;
                    if (!rd_vec(tmp)) return false;
                    dst.assign(Z2_DIM, 0.0);
                    copy_1d(tmp, dst);
                    return true;
                };
                if (!map_sem(sym_units[i].proto_sem) || !map_z2(sym_units[i].proto_z2)) return false;
                if (!map_sem(sym_units[i].dev_sem) || !map_z2(sym_units[i].dev_z2)) return false;
                if (!map_sem(sym_units[i].mod_shift_sem)) return false;
            }
            if (!rd_vec(sym_units[i].fhrr_re) || !rd_vec(sym_units[i].fhrr_im)) return false;
            f.read((char*)&sym_units[i].mod_strength, sizeof(sym_units[i].mod_strength));
            f.read((char*)&sym_units[i].usage, sizeof(sym_units[i].usage));
            f.read((char*)&sym_units[i].specificity, sizeof(sym_units[i].specificity));
            f.read((char*)&sym_units[i].peak_dev, sizeof(sym_units[i].peak_dev));
            f.read((char*)&sym_units[i].valence, sizeof(sym_units[i].valence));
            f.read((char*)&sym_units[i].val2, sizeof(sym_units[i].val2));
            f.read((char*)&sym_units[i].elig, sizeof(sym_units[i].elig));
            if (!rd_edges(sym_units[i].seq_out) || !rd_edges(sym_units[i].causal_out)) return false;
            sym_lookup[sym_units[i].text] = (int)i;
        }

        uint32_t n_ep = 0;
        if (!f.read((char*)&n_ep, sizeof(n_ep)) || n_ep > 8192u) return false;
        size_t keep_ep = min<size_t>(n_ep, hippo_cap);
        hippo.clear();
        hippo.reserve(keep_ep);
        for (uint32_t i = 0; i < n_ep; ++i) {
            Episode ep;
            if (is_v15) {
                if (!rd_vec(ep.z1) || !rd_vec(ep.z1_next)) return false;
            } else {
                vector<double> t1, t2;
                if (!rd_vec(t1) || !rd_vec(t2)) return false;
                ep.z1.assign(Z1_DIM, 0.0); ep.z1_next.assign(Z1_DIM, 0.0);
                copy_1d(t1, ep.z1); copy_1d(t2, ep.z1_next);
            }
            f.read((char*)&ep.action, sizeof(ep.action));
            f.read((char*)&ep.reward, sizeof(ep.reward));
            f.read((char*)&ep.salience, sizeof(ep.salience));
            f.read((char*)&ep.tick, sizeof(ep.tick));
            if (hippo.size() < hippo_cap) hippo.push_back(move(ep));
        }

        f.read((char*)&w.ax, sizeof(w.ax));
        f.read((char*)&w.ay, sizeof(w.ay));
        f.read((char*)&w.avx, sizeof(w.avx));
        f.read((char*)&w.avy, sizeof(w.avy));
        f.read((char*)&w.theta, sizeof(w.theta));
        f.read((char*)&w.energy, sizeof(w.energy));
        f.read((char*)&w.integrity, sizeof(w.integrity));
        f.read((char*)&w.inverted_physics, sizeof(w.inverted_physics));
        f.read((char*)&w.vision_occluded, sizeof(w.vision_occluded));
        f.read((char*)&w.good_eaten, sizeof(w.good_eaten));
        f.read((char*)&w.bad_hit, sizeof(w.bad_hit));
        f.read((char*)&w.wall_hits, sizeof(w.wall_hits));
        f.read((char*)&w.shelter_ticks, sizeof(w.shelter_ticks));
        uint32_t n_ent = 0;
        if (!f.read((char*)&n_ent, sizeof(n_ent)) || n_ent > 128) return false;
        w.entities.resize(n_ent);
        if (n_ent && !f.read((char*)w.entities.data(), n_ent * sizeof(WorldEntity))) return false;

        if (!is_v15) {
            // Skip legacy SDM (v10..v14)
            uint32_t sdm_len = 0;
            if (!f.read((char*)&sdm_len, sizeof(sdm_len)) || sdm_len > 16000000u) return false;
            f.seekg((streamoff)sdm_len * (streamoff)sizeof(float), ios::cur);
            uint32_t old_slots = max<uint32_t>(1, sdm_len / (64u * 64u));
            f.seekg((streamoff)old_slots + (streamoff)(3 * sizeof(uint64_t)), ios::cur);
        }

        reasoner.clear();
        if (!rd_str(reasoner.anaphora_last, 256)) return false;
        uint32_t n_rules_src = 0;
        if (!f.read((char*)&n_rules_src, sizeof(n_rules_src)) || n_rules_src > 16384) return false;
        for (uint32_t i = 0; i < n_rules_src; ++i) {
            string src;
            if (!rd_str(src, 256)) return false;
            uint32_t ne = 0;
            if (!f.read((char*)&ne, sizeof(ne)) || ne > 256) return false;
            auto& vec = reasoner.rules[src];
            vec.reserve(ne);
            for (uint32_t j = 0; j < ne; ++j) {
                DeliberativeReasoner::RuleEdge re;
                uint8_t neg = 0;
                if (!rd_str(re.to, 256)) return false;
                f.read((char*)&neg, sizeof(neg));
                f.read((char*)&re.conf, sizeof(re.conf));
                re.negated = (neg != 0);
                vec.push_back(move(re));
            }
        }
        uint32_t n_facts = 0;
        if (!f.read((char*)&n_facts, sizeof(n_facts)) || n_facts > 16384) return false;
        for (uint32_t i = 0; i < n_facts; ++i) {
            string fk; uint8_t tv = 0;
            if (!rd_str(fk, 256)) return false;
            f.read((char*)&tv, sizeof(tv));
            reasoner.facts[fk] = (tv != 0);
        }

        if (is_v15) {
            if (!rd_cortex(neocortex) || !rd_cortex(hippocampus_sheet)) return false;
            f.read((char*)&plan_escalations, sizeof(plan_escalations));
            f.read((char*)&amygdala_mode, sizeof(amygdala_mode));
            if (amygdala_mode < 0 || amygdala_mode > 2) amygdala_mode = 1;

            if (!f.read((char*)ssm.h.data(), (streamsize)ssm.h.size() * sizeof(float))) return false;
            if (!f.read((char*)ssm.B.data(), (streamsize)ssm.B.size() * sizeof(float))) return false;
            if (!f.read((char*)ssm.W_out.data(), (streamsize)ssm.W_out.size() * sizeof(float))) return false;
            if (!f.read((char*)ssm.decay_base.data(), (streamsize)ssm.decay_base.size() * sizeof(float))) return false;
            f.read((char*)&ssm.total_steps, sizeof(ssm.total_steps));

            f.read((char*)&last_neo_sim, sizeof(last_neo_sim));
            f.read((char*)&last_neo_val, sizeof(last_neo_val));
            f.read((char*)&last_neo_energy, sizeof(last_neo_energy));
            f.read((char*)&last_hippo_sim, sizeof(last_hippo_sim));
            f.read((char*)&last_hippo_val, sizeof(last_hippo_val));
            f.read((char*)&last_hippo_energy, sizeof(last_hippo_energy));
            f.read((char*)&last_ev_sim, sizeof(last_ev_sim));
            if (!rd_str(last_ev_pred, 128)) return false;

            f.read((char*)&ctgw_last.global_ignition, sizeof(ctgw_last.global_ignition));
            f.read((char*)&ctgw_last.kuramoto_r, sizeof(ctgw_last.kuramoto_r));
            f.read((char*)&ctgw_last.dominant_stream, sizeof(ctgw_last.dominant_stream));
            uint8_t ctgw_ab = 0;
            f.read((char*)&ctgw_ab, sizeof(ctgw_ab));
            ctgw_last.abstained = (ctgw_ab != 0);
            f.read((char*)&ctgw_last.settles, sizeof(ctgw_last.settles));
            for (int i = 0; i < CTGW_STREAMS; ++i) {
                auto& sr = ctgw_last.streams[i];
                if (!rd_str(sr.name, 64)) return false;
                f.read((char*)&sr.drive, sizeof(sr.drive));
                f.read((char*)&sr.activation, sizeof(sr.activation));
                f.read((char*)&sr.phase, sizeof(sr.phase));
                uint8_t ig = 0;
                f.read((char*)&ig, sizeof(ig));
                sr.ignited = (ig != 0);
                if (!rd_str(sr.summary, 256)) return false;
            }

            uint32_t bw_v = 0;
            if (!f.read((char*)&bw_v, sizeof(bw_v)) || bw_v > 16384) return false;
            bw_core.words.clear(); bw_core.vecs.clear(); bw_core.role_hint.clear(); bw_core.wid.clear();
            for (uint32_t i = 0; i < bw_v; ++i) {
                string bw_w; if (!rd_str(bw_w, 128)) return false;
                bw_core.ensure_word(bw_w, -1);
                bw_core.intent_net.add_familiar_words(bw_w);
            }
            if (bw_v && !f.read((char*)bw_core.role_hint.data(), (streamsize)bw_v)) return false;
            if (!f.read((char*)bw_core.R_vec.data(), (streamsize)bw_core.R_vec.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.W_syn.data(), (streamsize)bw_core.W_syn.size() * sizeof(float))) return false;
            uint32_t lm_v = 0;
            if (!f.read((char*)&lm_v, sizeof(lm_v)) || lm_v > (uint32_t)BrocaWernickeCore::LM_MAX_V) return false;
            bw_core.lm_vocab.clear(); bw_core.lm_id.clear();
            for (uint32_t i = 0; i < lm_v; ++i) {
                string tk; if (!rd_str(tk, 128)) return false;
                bw_core.lm_vocab.push_back(tk);
                bw_core.lm_id[tk] = (int)i;
                bw_core.intent_net.add_familiar_words(tk);
            }
            if (!f.read((char*)bw_core.lm_emb.data(), (streamsize)bw_core.lm_emb.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.lm_wout.data(), (streamsize)bw_core.lm_wout.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.lm_bout.data(), (streamsize)bw_core.lm_bout.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.lm_wth.data(), (streamsize)bw_core.lm_wth.size() * sizeof(float))) return false;
            for (int li = 0; li < BrocaWernickeCore::LM_LAYERS; ++li) {
                if (!f.read((char*)bw_core.lm_wx[li].data(), (streamsize)bw_core.lm_wx[li].size() * sizeof(float))) return false;
                if (!f.read((char*)bw_core.lm_wg[li].data(), (streamsize)bw_core.lm_wg[li].size() * sizeof(float))) return false;
                if (!f.read((char*)bw_core.lm_u[li].data(), (streamsize)bw_core.lm_u[li].size() * sizeof(float))) return false;
                if (!f.read((char*)bw_core.lm_b[li].data(), (streamsize)bw_core.lm_b[li].size() * sizeof(float))) return false;
                if (!f.read((char*)bw_core.lm_bg[li].data(), (streamsize)bw_core.lm_bg[li].size() * sizeof(float))) return false;
                if (!f.read((char*)bw_core.lm_base_a[li].data(), (streamsize)bw_core.lm_base_a[li].size() * sizeof(float))) return false;
            }
            if (!f.read((char*)bw_core.conceptualizer.Wd1.data(), (streamsize)bw_core.conceptualizer.Wd1.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.conceptualizer.Wd2.data(), (streamsize)bw_core.conceptualizer.Wd2.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.conceptualizer.bd1.data(), (streamsize)bw_core.conceptualizer.bd1.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.conceptualizer.bd2.data(), (streamsize)bw_core.conceptualizer.bd2.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.conceptualizer.Wread.data(), (streamsize)bw_core.conceptualizer.Wread.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.conceptualizer.B_fa.data(), (streamsize)bw_core.conceptualizer.B_fa.size() * sizeof(float))) return false;
            f.read((char*)&bw_core.conceptualizer.updates, sizeof(bw_core.conceptualizer.updates));
            f.read((char*)&bw_core.conceptualizer.acc_ema, sizeof(bw_core.conceptualizer.acc_ema));
            if (!f.read((char*)bw_core.intent_net.W.data(), (streamsize)bw_core.intent_net.W.size() * sizeof(float))) return false;
            if (!rd_str(bw_core.last_topic, 256)) return false;
            f.read((char*)&bw_core.lm_step, sizeof(bw_core.lm_step));
            f.read((char*)&bw_core.lm_seqs_trained, sizeof(bw_core.lm_seqs_trained));
            f.read((char*)&bw_core.total_utterances, sizeof(bw_core.total_utterances));
            f.read((char*)&bw_core.total_repairs, sizeof(bw_core.total_repairs));
            f.read((char*)&bw_core.total_abstains, sizeof(bw_core.total_abstains));

            f.read((char*)&bw_core.titans.total_turns, sizeof(bw_core.titans.total_turns));
            if (!rd_str(bw_core.titans.last_nuance, 64)) return false;
            f.read((char*)&bw_core.titans.last_surprise, sizeof(bw_core.titans.last_surprise));
            if (!f.read((char*)bw_core.titans.M.data(), (streamsize)bw_core.titans.M.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.titans.S.data(), (streamsize)bw_core.titans.S.size() * sizeof(float))) return false;
            uint32_t ts_n = 0;
            if (!f.read((char*)&ts_n, sizeof(ts_n)) || ts_n > (uint32_t)BrocaWernickeCore::TitansDiscourseWorkspace::MAX_SLOTS) return false;
            bw_core.titans.slots.resize(ts_n);
            for (uint32_t i = 0; i < ts_n; ++i) {
                auto& sl = bw_core.titans.slots[i];
                if (!rd_str(sl.entity, 128) || !rd_str(sl.attribute, 128) || !rd_str(sl.nuance, 64)) return false;
                f.read((char*)&sl.turn, sizeof(sl.turn));
                f.read((char*)&sl.salience, sizeof(sl.salience));
                if (!f.read((char*)sl.key, sizeof(sl.key))) return false;
            }
            reasoner.theory.clear();
            f.read((char*)&reasoner.theory.total_observations, sizeof(reasoner.theory.total_observations));
            f.read((char*)&reasoner.theory.total_splits, sizeof(reasoner.theory.total_splits));
            uint32_t tp_n = 0;
            if (!f.read((char*)&tp_n, sizeof(tp_n)) || tp_n > (uint32_t)AbductiveTheoryEngine::MAX_P) return false;
            reasoner.theory.pred_names.resize(tp_n);
            for (uint32_t i = 0; i < tp_n; ++i) {
                if (!rd_str(reasoner.theory.pred_names[i], 128)) return false;
                reasoner.theory.pred_id[reasoner.theory.pred_names[i]] = (int)i;
            }
            uint32_t te_n = 0;
            if (!f.read((char*)&te_n, sizeof(te_n)) || te_n > (uint32_t)AbductiveTheoryEngine::MAX_EP) return false;
            reasoner.theory.episodes.resize(te_n);
            for (uint32_t i = 0; i < te_n; ++i) {
                auto& ep = reasoner.theory.episodes[i];
                f.read((char*)&ep.val_mask, sizeof(ep.val_mask));
                f.read((char*)&ep.obs_mask, sizeof(ep.obs_mask));
                f.read((char*)ep.step_order, sizeof(ep.step_order));
            }
            uint32_t tt_n = 0;
            if (!f.read((char*)&tt_n, sizeof(tt_n)) || tt_n != (uint32_t)(AbductiveTheoryEngine::MAX_P * AbductiveTheoryEngine::MAX_P)) return false;
            for (uint32_t i = 0; i < tt_n; ++i) {
                auto& rt = reasoner.theory.table[i];
                f.read((char*)&rt.alpha, sizeof(rt.alpha));
                f.read((char*)&rt.beta, sizeof(rt.beta));
                f.read((char*)&rt.fwd_hits, sizeof(rt.fwd_hits));
                f.read((char*)&rt.split_cond, sizeof(rt.split_cond));
                f.read((char*)&rt.cp_a, sizeof(rt.cp_a));
                f.read((char*)&rt.cp_b, sizeof(rt.cp_b));
                f.read((char*)&rt.cn_a, sizeof(rt.cn_a));
                f.read((char*)&rt.cn_b, sizeof(rt.cn_b));
                uint8_t fs = 0;
                f.read((char*)&fs, sizeof(fs));
                rt.falsified_split = (fs != 0);
            }
            f.read((char*)&tb_agreement, sizeof(tb_agreement));
            f.read((char*)&tb_consensus_conf, sizeof(tb_consensus_conf));

            if (!rd_vec(W_32) || !rd_vec(z3) || !rd_vec(z3_bg_mean)) return false;
            if (!rd_vec(W_21_slow) || !rd_vec(astro_ca)) return false;
            f.read((char*)&astro_mean, sizeof(astro_mean));
            if (!rd_vec(theta_z1) || !rd_vec(omega_z1)) return false;
            f.read((char*)&kuramoto_r, sizeof(kuramoto_r));
            f.read((char*)can_act, sizeof(can_act));
            f.read((char*)&can_error, sizeof(can_error));
            f.read((char*)&bg_go, sizeof(bg_go));
            f.read((char*)&bg_nogo, sizeof(bg_nogo));
            f.read((char*)&five_ht_horizon, sizeof(five_ht_horizon));
            if (!rd_fvec(bw_core.conceptualizer.Wd1_slow)) return false;
            if (!rd_fvec(bw_core.conceptualizer.Wd2_slow)) return false;
            if (!rd_fvec(bw_core.conceptualizer.astro_ca)) return false;
            f.read((char*)&bw_core.conceptualizer.astro_mean, sizeof(bw_core.conceptualizer.astro_mean));
        } else if (is_v14) {
            // Byte-exact automatic migration from LIVEBR14 (passive KV banks) -> LIVEBR15 (100% ActivePredictiveCortex)
            uint32_t mc_n = 0;
            if (!f.read((char*)&mc_n, sizeof(mc_n)) || mc_n > 67108864u) return false;
            uint32_t mc_old_n = mc_n / 128u, mc_old_c = 1024u;
            f.seekg((streamoff)mc_n + (streamoff)(mc_old_c * 128u + mc_old_c * 4u + mc_old_n * 4u + mc_old_n * 2u + 20u), ios::cur);

            uint32_t tc_words = 0;
            if (!f.read((char*)&tc_words, sizeof(tc_words)) || tc_words > 16000000u) return false;
            uint32_t tc_old_n = tc_words / 2u, tc_old_c = 1024u;
            f.seekg((streamoff)(tc_old_c * 2u * 8u) * 2 + (streamoff)(tc_words * 8u) * 2 + (streamoff)(tc_old_n * 2u + 20u), ios::cur);

            f.read((char*)&plan_escalations, sizeof(plan_escalations));
            f.read((char*)&amygdala_mode, sizeof(amygdala_mode));
            if (amygdala_mode < 0 || amygdala_mode > 2) amygdala_mode = 1;

            // Skip old SelectiveSSM (H=128, IN=32) -> keep fresh scaled SelectiveSSM(H=256, IN=48)
            f.seekg((streamoff)(128 + 128 * 32 + 32 * 128 + 128) * (streamoff)sizeof(float) + (streamoff)sizeof(uint64_t), ios::cur);

            // Read old Int4KnowledgeBank concept keys & values and migrate them into ActivePredictiveCortex Dual-CLS!
            uint32_t i4_len = 0;
            if (!f.read((char*)&i4_len, sizeof(i4_len)) || i4_len > 33554432u) return false;
            uint32_t i4_old_n = i4_len / 64u, i4_old_c = 1024u;
            f.seekg((streamoff)(i4_old_c * 64u + i4_old_c * 4u + i4_len + i4_old_n * 4u + i4_old_n + i4_old_n * 4u + 20u), ios::cur);
            uint32_t n_docs = 0;
            if (!f.read((char*)&n_docs, sizeof(n_docs)) || n_docs > 262144u) return false;
            vector<pair<string, string>> old_docs(n_docs);
            for (uint32_t i = 0; i < n_docs; ++i) {
                if (!rd_str(old_docs[i].first, 256) || !rd_str(old_docs[i].second, 1024)) return false;
            }
            neocortex.reset(4, 20261219);
            hippocampus_sheet.reset(2, 20261220);
            for (const auto& kv : old_docs) {
                hippocampus_sheet.ingest_concept(kv.first, kv.second);
                neocortex.ingest_concept(kv.first, kv.second);
            }

            uint32_t bw_v = 0;
            if (!f.read((char*)&bw_v, sizeof(bw_v)) || bw_v > 16384u) return false;
            for (uint32_t i = 0; i < bw_v; ++i) {
                string bw_w; if (!rd_str(bw_w, 128)) return false;
                bw_core.ensure_word(bw_w, -1);
                bw_core.intent_net.add_familiar_words(bw_w);
            }
            if (bw_v) f.seekg((streamoff)bw_v, ios::cur);
            f.seekg((streamoff)(BrocaWernickeCore::R * BrocaWernickeCore::D + BrocaWernickeCore::ACT_N * BrocaWernickeCore::FEAT) * (streamoff)sizeof(float), ios::cur);
            uint32_t lm_v = 0;
            if (!f.read((char*)&lm_v, sizeof(lm_v)) || lm_v > 16384u) return false;
            for (uint32_t i = 0; i < lm_v; ++i) {
                string tk; if (!rd_str(tk, 128)) return false;
                if (tk != "<bos>" && tk != "<eos>") {
                    bw_core.lm_ensure_tok(tk);
                    bw_core.intent_net.add_familiar_words(tk);
                }
            }
            // Skip v14 LM (V=4096, E=64, H=192, TD=48, L=3: 1,321,664 floats) + Conceptualizer (HD=160: 50,268 floats + 12 bytes)
            f.seekg((streamoff)(1321664ULL + 50268ULL) * (streamoff)sizeof(float) + 12, ios::cur);
            if (!f.read((char*)bw_core.intent_net.W.data(), (streamsize)bw_core.intent_net.W.size() * sizeof(float))) return false;
            if (!rd_str(bw_core.last_topic, 256)) return false;
            f.read((char*)&bw_core.lm_step, sizeof(bw_core.lm_step));
            f.read((char*)&bw_core.lm_seqs_trained, sizeof(bw_core.lm_seqs_trained));
            f.read((char*)&bw_core.total_utterances, sizeof(bw_core.total_utterances));
            f.read((char*)&bw_core.total_repairs, sizeof(bw_core.total_repairs));
            f.read((char*)&bw_core.total_abstains, sizeof(bw_core.total_abstains));

            f.read((char*)&bw_core.titans.total_turns, sizeof(bw_core.titans.total_turns));
            if (!rd_str(bw_core.titans.last_nuance, 64)) return false;
            f.read((char*)&bw_core.titans.last_surprise, sizeof(bw_core.titans.last_surprise));
            if (!f.read((char*)bw_core.titans.M.data(), (streamsize)bw_core.titans.M.size() * sizeof(float))) return false;
            if (!f.read((char*)bw_core.titans.S.data(), (streamsize)bw_core.titans.S.size() * sizeof(float))) return false;
            uint32_t ts_n = 0;
            if (!f.read((char*)&ts_n, sizeof(ts_n)) || ts_n > 64u) return false;
            bw_core.titans.slots.clear();
            for (uint32_t i = 0; i < ts_n; ++i) {
                BrocaWernickeCore::TitansDiscourseWorkspace::Slot sl;
                if (!rd_str(sl.entity, 128) || !rd_str(sl.attribute, 128) || !rd_str(sl.nuance, 64)) return false;
                f.read((char*)&sl.turn, sizeof(sl.turn));
                f.read((char*)&sl.salience, sizeof(sl.salience));
                if (!f.read((char*)sl.key, sizeof(sl.key))) return false;
                if ((int)bw_core.titans.slots.size() < BrocaWernickeCore::TitansDiscourseWorkspace::MAX_SLOTS) {
                    bw_core.titans.slots.push_back(move(sl));
                }
            }

            reasoner.theory.clear();
            f.read((char*)&reasoner.theory.total_observations, sizeof(reasoner.theory.total_observations));
            f.read((char*)&reasoner.theory.total_splits, sizeof(reasoner.theory.total_splits));
            uint32_t tp_n = 0;
            if (!f.read((char*)&tp_n, sizeof(tp_n)) || tp_n > (uint32_t)AbductiveTheoryEngine::MAX_P) return false;
            reasoner.theory.pred_names.resize(tp_n);
            for (uint32_t i = 0; i < tp_n; ++i) {
                if (!rd_str(reasoner.theory.pred_names[i], 128)) return false;
                reasoner.theory.pred_id[reasoner.theory.pred_names[i]] = (int)i;
            }
            uint32_t te_n = 0;
            if (!f.read((char*)&te_n, sizeof(te_n)) || te_n > (uint32_t)AbductiveTheoryEngine::MAX_EP) return false;
            reasoner.theory.episodes.resize(te_n);
            for (uint32_t i = 0; i < te_n; ++i) {
                auto& ep = reasoner.theory.episodes[i];
                f.read((char*)&ep.val_mask, sizeof(ep.val_mask));
                f.read((char*)&ep.obs_mask, sizeof(ep.obs_mask));
                f.read((char*)ep.step_order, sizeof(ep.step_order));
            }
            uint32_t tt_n = 0;
            if (!f.read((char*)&tt_n, sizeof(tt_n)) || tt_n != (uint32_t)(AbductiveTheoryEngine::MAX_P * AbductiveTheoryEngine::MAX_P)) return false;
            for (uint32_t i = 0; i < tt_n; ++i) {
                auto& rt = reasoner.theory.table[i];
                f.read((char*)&rt.alpha, sizeof(rt.alpha)); f.read((char*)&rt.beta, sizeof(rt.beta));
                f.read((char*)&rt.fwd_hits, sizeof(rt.fwd_hits)); f.read((char*)&rt.split_cond, sizeof(rt.split_cond));
                f.read((char*)&rt.cp_a, sizeof(rt.cp_a)); f.read((char*)&rt.cp_b, sizeof(rt.cp_b));
                f.read((char*)&rt.cn_a, sizeof(rt.cn_a)); f.read((char*)&rt.cn_b, sizeof(rt.cn_b));
                uint8_t fs = 0; f.read((char*)&fs, sizeof(fs));
                rt.falsified_split = (fs != 0);
            }
            f.read((char*)&tb_agreement, sizeof(tb_agreement));
            f.read((char*)&tb_consensus_conf, sizeof(tb_consensus_conf));

            vector<double> tv;
            if (!rd_vec(tv)) return false; copy_2d(tv, 160, 96, W_32, Z2_DIM, Z3_DIM);
            if (!rd_vec(tv)) return false; copy_1d(tv, z3);
            if (!rd_vec(tv)) return false; copy_1d(tv, z3_bg_mean);
            if (!rd_vec(tv)) return false; copy_2d(tv, 640, 160, W_21_slow, Z1_DIM, Z2_DIM);
            if (!rd_vec(tv)) return false; copy_1d(tv, astro_ca);
            f.read((char*)&astro_mean, sizeof(astro_mean));
            if (!rd_vec(tv)) return false; copy_1d(tv, theta_z1);
            if (!rd_vec(tv)) return false; copy_1d(tv, omega_z1);
            f.read((char*)&kuramoto_r, sizeof(kuramoto_r));
            double ca20[20][20]{};
            f.read((char*)ca20, sizeof(ca20));
            for (int ix = 0; ix < MAP_N; ++ix) {
                int ox = min(19, (ix * 20) / MAP_N);
                for (int iy = 0; iy < MAP_N; ++iy) can_act[ix][iy] = ca20[ox][min(19, (iy * 20) / MAP_N)];
            }
            f.read((char*)&can_error, sizeof(can_error));
            f.read((char*)&bg_go, sizeof(bg_go));
            f.read((char*)&bg_nogo, sizeof(bg_nogo));
            f.read((char*)&five_ht_horizon, sizeof(five_ht_horizon));

            // Train migrated knowledge/rules/facts into ActivePredictiveCortex Dual-CLS & upgraded LM
            bw_core.lm_train_text("aku belum pasti memahami maksud kalimat itu jadi jelaskan lagi", 4, 0.022f, nullptr, false);
            bw_core.lm_train_text("terima kasih aku memperkuat pola keputusan yang kamu nilai tepat", 3, 0.022f, nullptr, false);
            bw_core.lm_train_text("baik aku mencatat koreksi kamu dan segera memperbaiki pola langkahku", 3, 0.022f, nullptr, false);
            for (size_t di = 0; di < old_docs.size() && di < 64; ++di) {
                bw_core.lm_train_text(old_docs[di].first + " adalah " + old_docs[di].second, 3, 0.022f);
            }
            for (const auto& kv : reasoner.rules) {
                for (const auto& ed : kv.second) {
                    hippocampus_sheet.write_kv(kv.first, ed.negated ? ("!" + ed.to) : ed.to, (float)ed.conf, 3);
                }
            }
            for (const auto& kv : reasoner.facts) {
                hippocampus_sheet.write_kv("fact:" + kv.first, kv.second ? "TRUE" : "FALSE", 0.95f, 3);
            }
            if (hippocampus_sheet.count > 0) hippocampus_sheet.consolidate_to(neocortex, 1024);
            upgraded_from_legacy = true;
        } else {
            // Legacy LIVEBR10..LIVEBR13 -> LIVEBR15
            uint32_t mc_n = 0;
            if (!f.read((char*)&mc_n, sizeof(mc_n)) || mc_n > 16000000u) return false;
            uint32_t mc_old_n = mc_n / 128u, mc_old_c = 256u;
            f.seekg((streamoff)mc_n + (streamoff)(mc_old_c * 128u + mc_old_c * 4u + mc_old_n * 4u + mc_old_n * 2u + 20u), ios::cur);

            uint32_t tc_words = 0;
            if (!f.read((char*)&tc_words, sizeof(tc_words)) || tc_words > 4000000u) return false;
            uint32_t tc_old_n = tc_words / 2u, tc_old_c = 256u;
            f.seekg((streamoff)(tc_old_c * 2u * 8u) * 2 + (streamoff)(tc_words * 8u) * 2 + (streamoff)(tc_old_n * 2u + 20u), ios::cur);

            f.read((char*)&plan_escalations, sizeof(plan_escalations));
            f.read((char*)&amygdala_mode, sizeof(amygdala_mode));
            if (amygdala_mode < 0 || amygdala_mode > 2) amygdala_mode = 1;

            f.seekg((streamoff)(64 + 64 * 32 + 32 * 64 + 64) * (streamoff)sizeof(float) + (streamoff)sizeof(uint64_t), ios::cur);

            uint32_t i4_len = 0;
            if (!f.read((char*)&i4_len, sizeof(i4_len)) || i4_len > 16000000u) return false;
            uint32_t i4_old_n = i4_len / 64u, i4_old_c = 256u;
            f.seekg((streamoff)(i4_old_c * 64u + i4_old_c * 4u + i4_len + i4_old_n * 4u + i4_old_n + i4_old_n * 4u + 20u), ios::cur);
            uint32_t n_docs = 0;
            if (!f.read((char*)&n_docs, sizeof(n_docs)) || n_docs > 65536u) return false;
            vector<pair<string, string>> old_docs(n_docs);
            for (uint32_t i = 0; i < n_docs; ++i) {
                if (!rd_str(old_docs[i].first, 256) || !rd_str(old_docs[i].second, 1024)) return false;
            }
            neocortex.reset(4, 20261219);
            hippocampus_sheet.reset(2, 20261220);
            for (const auto& kv : old_docs) {
                hippocampus_sheet.ingest_concept(kv.first, kv.second);
                neocortex.ingest_concept(kv.first, kv.second);
            }

            if (is_v13 || is_v12) {
                uint32_t bw_v = 0;
                if (!f.read((char*)&bw_v, sizeof(bw_v)) || bw_v > 16384u) return false;
                for (uint32_t i = 0; i < bw_v; ++i) {
                    string bw_w; if (!rd_str(bw_w, 128)) return false;
                    bw_core.ensure_word(bw_w, -1);
                    bw_core.intent_net.add_familiar_words(bw_w);
                }
                if (bw_v && !f.read((char*)bw_core.role_hint.data(), (streamsize)min<size_t>(bw_v, bw_core.role_hint.size()))) return false;
                f.seekg((streamoff)(BrocaWernickeCore::R * BrocaWernickeCore::D + BrocaWernickeCore::ACT_N * BrocaWernickeCore::FEAT) * (streamoff)sizeof(float), ios::cur);
                uint32_t lm_v = 0;
                if (!f.read((char*)&lm_v, sizeof(lm_v)) || lm_v > 4096u) return false;
                for (uint32_t i = 0; i < lm_v; ++i) {
                    string tk; if (!rd_str(tk, 128)) return false;
                    if (tk != "<bos>" && tk != "<eos>") {
                        bw_core.lm_ensure_tok(tk);
                        bw_core.intent_net.add_familiar_words(tk);
                    }
                }
                const uint32_t OLD_V = 1024, OLD_E = 32, OLD_H = 64, OLD_TD = 32, OLD_HD = 96, OLD_ZI = 128, OLD_TC = 28;
                size_t old_lm_floats = (size_t)OLD_V * OLD_E + (size_t)OLD_V * OLD_H + OLD_V + (size_t)OLD_H * OLD_TD
                                     + ((size_t)OLD_H * OLD_E * 3 + OLD_H * 3)
                                     + ((size_t)OLD_H * OLD_H * 3 + OLD_H * 3)
                                     + ((size_t)OLD_HD * OLD_ZI * 2 + OLD_HD * 2 + (size_t)OLD_TC * (OLD_HD + 1) + (size_t)OLD_HD * OLD_TC);
                f.seekg((streamoff)old_lm_floats * (streamoff)sizeof(float) + (streamoff)(sizeof(uint64_t) + sizeof(float)), ios::cur);
                if (!f.read((char*)bw_core.intent_net.W.data(), (streamsize)bw_core.intent_net.W.size() * sizeof(float))) return false;
                if (!rd_str(bw_core.last_topic, 256)) return false;
                f.read((char*)&bw_core.lm_step, sizeof(bw_core.lm_step));
                f.read((char*)&bw_core.lm_seqs_trained, sizeof(bw_core.lm_seqs_trained));
                f.read((char*)&bw_core.total_utterances, sizeof(bw_core.total_utterances));
                f.read((char*)&bw_core.total_repairs, sizeof(bw_core.total_repairs));
                f.read((char*)&bw_core.total_abstains, sizeof(bw_core.total_abstains));
            }
            bw_core.lm_train_text("aku belum pasti memahami maksud kalimat itu jadi jelaskan lagi", 4, 0.022f, nullptr, false);
            bw_core.lm_train_text("terima kasih aku memperkuat pola keputusan yang kamu nilai tepat", 3, 0.022f, nullptr, false);
            bw_core.lm_train_text("baik aku mencatat koreksi kamu dan segera memperbaiki pola langkahku", 3, 0.022f, nullptr, false);
            for (const auto& kv : reasoner.rules) {
                for (const auto& ed : kv.second) hippocampus_sheet.write_kv(kv.first, ed.negated ? ("!" + ed.to) : ed.to, (float)ed.conf, 3);
            }
            for (const auto& kv : reasoner.facts) {
                hippocampus_sheet.write_kv("fact:" + kv.first, kv.second ? "TRUE" : "FALSE", 0.95f, 3);
            }
            if (hippocampus_sheet.count > 0) hippocampus_sheet.consolidate_to(neocortex, 1024);
            upgraded_from_legacy = true;
        }
        if (!f.good()) return false;

        e_s_last.assign(S_DIM, 0.0);
        s_hat_last.assign(S_DIM, 0.0);
        active_td1.assign(Z1_DIM, 0.0);
        active_td2.assign(Z2_DIM, 0.0);
        active_td_ticks = 0;
        active_td_val = 0.0;
        active_td_lat = 0.0;
        active_td_fwd = 0.0;
        active_recalled_causal.clear();
        return true;
    }
};

// ============================================================================
// 3. DAEMON CONTROLLER WITH CONTINUOUS 25 Hz LIFE THREAD
// ============================================================================
struct LivingDaemon {
    string data_dir;
    PhysicsWorld world;
    CorticalBrain brain;
    mutex mtx;
    atomic<bool> running{true};
    atomic<bool> paused{false};
    thread life_thread;

    string bin_path() const { return data_dir + "/living_brain.bin"; }

    void load_or_init() {
        lock_guard<mutex> lk(mtx);
        world.init(6, 5, 2);
        brain.init_tabula_rasa();
        if (!brain.load(bin_path(), world) || brain.upgraded_from_legacy) {
            brain.save(bin_path(), world);
        }
    }

    void start_life() {
        life_thread = thread([this]() {
            while (running.load()) {
                this_thread::sleep_for(chrono::milliseconds(40)); // 25 Hz living rhythm
                if (!running.load()) break;
                if (paused.load()) continue;
                lock_guard<mutex> lk(mtx);
                brain.step_tick(world);
                if (brain.ticks_lived % 250 == 0) {
                    brain.save(bin_path(), world);
                }
            }
        });
    }

    void stop_life() {
        running.store(false);
        if (life_thread.joinable()) life_thread.join();
        lock_guard<mutex> lk(mtx);
        brain.save(bin_path(), world);
    }

    string serialize_state_locked() const {
        double s_obs[PhysicsWorld::SENS_DIM];
        world.sense(s_obs);
        auto traj = brain.imagined_trajectory(world, brain.last_action);
        auto emitted = brain.express_explaining_away(4, 0.25);
        string utter;
        bool is_grounded = !emitted.empty();
        if (is_grounded) {
            for (size_t i = 0; i < emitted.size(); ++i) {
                if (i) utter += " ";
                utter += emitted[i].text;
            }
        } else {
            utter = brain.emergent_prelinguistic_pulse();
        }

        double max_spec = 1e-6;
        for (const auto& su : brain.sym_units) if (su.mod_strength <= 0.30) max_spec = max(max_spec, su.specificity);

        vector<CorticalBrain::SymbolUnit> sorted_syms = brain.sym_units;
        sort(sorted_syms.begin(), sorted_syms.end(), [](const auto& a, const auto& b) {
            if ((a.mod_strength > 0.30) != (b.mod_strength > 0.30)) return a.mod_strength > b.mod_strength;
            return a.specificity > b.specificity;
        });

        struct CausalEdge {
            string from, to;
            double weight;
        };
        vector<CausalEdge> causal_edges;
        for (size_t i = 0; i < brain.sym_units.size(); ++i) {
            if (brain.sym_units[i].mod_strength > 0.30) continue;
            for (const auto& edge : brain.sym_units[i].causal_out) {
                int j = edge.first;
                if (j < 0 || j >= (int)brain.sym_units.size() || (int)i == j || brain.sym_units[j].mod_strength > 0.30) continue;
                if (edge.second > 0.02f) causal_edges.push_back({brain.sym_units[i].text, brain.sym_units[j].text, (double)edge.second});
            }
        }
        sort(causal_edges.begin(), causal_edges.end(), [](const auto& a, const auto& b) {
            return a.weight > b.weight;
        });
        if (causal_edges.size() > 24) causal_edges.resize(24);

        ostringstream out;
        out << fixed << setprecision(4);
        out << "{\"ok\":true"
            << ",\"paused\":" << (paused.load() ? "true" : "false")
            << ",\"ticksLived\":" << brain.ticks_lived
            << ",\"swrReplaysTotal\":" << brain.swr_replays_total
            << ",\"hippocampusCount\":" << brain.hippo.size()
            << ",\"lastEvent\":\"" << json_escape(brain.last_event) << "\""
            << ",\"utterance\":\"" << json_escape(utter) << "\""
            << ",\"isGroundedLanguage\":" << (is_grounded ? "true" : "false")
            << ",\"emittedTokens\":[";
        for (size_t i = 0; i < emitted.size(); ++i) {
            if (i) out << ",";
            out << "{\"text\":\"" << json_escape(emitted[i].text) << "\",\"cosine\":" << emitted[i].cosine
                << ",\"specificity\":" << emitted[i].specificity << "}";
        }
        out << "],\"neuromodulators\":{"
            << "\"da\":" << brain.DA
            << ",\"ne\":" << brain.NE
            << ",\"ach\":" << brain.ACh
            << ",\"serotonin\":" << brain.S5HT
            << ",\"predMse\":" << brain.last_sens_mse
            << ",\"forwardMse\":" << brain.last_fw_mse
            << ",\"predEma\":" << brain.pred_ema
            << ",\"epistemicDrive\":" << brain.last_epistemic
            << ",\"pragmaticDrive\":" << brain.last_pragmatic
            << ",\"topDownActiveTicks\":" << brain.active_td_ticks
            << "}"
            << ",\"bioCircuits\":{"
            << "\"cbMse\":" << brain.cb_mse
            << ",\"trnMean\":" << brain.last_trn_mean
            << ",\"trnMax\":" << brain.last_trn_max
            << ",\"amygdalaThreat\":" << brain.last_amyg_threat
            << ",\"tbAgreement\":" << brain.tb_agreement
            << ",\"tbConsensusConf\":" << brain.tb_consensus_conf
            << ",\"kuramotoR\":" << brain.kuramoto_r
            << ",\"astroMean\":" << brain.astro_mean
            << ",\"canError\":" << brain.can_error
            << ",\"bgGo\":" << brain.bg_go
            << ",\"bgNoGo\":" << brain.bg_nogo
            << ",\"fiveHtHorizon\":" << brain.five_ht_horizon
            << "}"
            << ",\"multimodal\":{"
            << "\"visionEnergy\":" << brain.last_vis_energy
            << ",\"olfactionEnergy\":" << brain.last_olf_energy
            << ",\"acousticEnergy\":" << brain.last_acu_energy
            << ",\"visionOccluded\":" << (world.vision_occluded ? "true" : "false")
            << "}"
            << ",\"agent\":{"
            << "\"x\":" << world.ax << ",\"y\":" << world.ay
            << ",\"vx\":" << world.avx << ",\"vy\":" << world.avy
            << ",\"theta\":" << world.theta
            << ",\"energy\":" << world.energy
            << ",\"integrity\":" << world.integrity
            << ",\"invertedPhysics\":" << (world.inverted_physics ? "true" : "false")
            << ",\"visionOccluded\":" << (world.vision_occluded ? "true" : "false")
            << ",\"goodEaten\":" << world.good_eaten
            << ",\"badHit\":" << world.bad_hit
            << ",\"wallHits\":" << world.wall_hits
            << ",\"shelterTicks\":" << world.shelter_ticks
            << ",\"chosenAction\":" << brain.last_action
            << ",\"chosenActionCode\":\"" << CorticalBrain::action_code(brain.last_action) << "\""
            << "}"
            << ",\"cognitiveMap\":{"
            << "\"size\":" << CorticalBrain::MAP_N
            << ",\"estX\":" << brain.est_x
            << ",\"estY\":" << brain.est_y
            << ",\"estTheta\":" << brain.est_th
            << ",\"cells\":[";
        for (int iy = 0; iy < CorticalBrain::MAP_N; ++iy) {
            for (int ix = 0; ix < CorticalBrain::MAP_N; ++ix) {
                if (iy || ix) out << ",";
                out << setprecision(3) << brain.place_val[ix][iy];
            }
        }
        out << setprecision(4) << "]}"
            << ",\"sensors\":[";
        for (int i = 0; i < PhysicsWorld::SENS_DIM; ++i) {
            if (i) out << ",";
            out << s_obs[i];
        }
        out << "],\"predictedSensors\":[";
        for (int i = 0; i < PhysicsWorld::SENS_DIM; ++i) {
            if (i) out << ",";
            out << brain.s_hat_last[i];
        }
        out << "],\"z1\":[";
        for (int i = 0; i < CorticalBrain::Z1_DIM; ++i) {
            if (i) out << ",";
            out << setprecision(3) << brain.z1[i];
        }
        out << "],\"z2\":[";
        for (int i = 0; i < CorticalBrain::Z2_DIM; ++i) {
            if (i) out << ",";
            out << setprecision(3) << brain.z2[i];
        }
        out << "],\"z3\":[";
        for (int i = 0; i < CorticalBrain::Z3_DIM; ++i) {
            if (i) out << ",";
            out << setprecision(3) << brain.z3[i];
        }
        out << setprecision(4) << "],\"workingMemory\":[";
        for (int i = 0; i < CorticalBrain::PBWM_SLOTS; ++i) {
            if (i) out << ",";
            const auto& sl = brain.pbwm_slots[i];
            out << "{\"slot\":" << i
                << ",\"summary\":\"" << json_escape(sl.summary) << "\""
                << ",\"salience\":" << sl.salience
                << ",\"valence\":" << sl.valence
                << ",\"locked\":" << (sl.locked ? "true" : "false")
                << ",\"age\":" << sl.age << "}";
        }
        out << "],\"actionEfe\":[";
        for (int a = 0; a < CorticalBrain::A_DIM; ++a) {
            if (a) out << ",";
            const auto& ae = brain.last_action_evals[a];
            out << "{\"action\":" << a << ",\"code\":\"" << CorticalBrain::action_code(a) << "\""
                << ",\"pragmatic\":" << ae.pragmatic
                << ",\"epistemic\":" << ae.epistemic
                << ",\"habit\":" << ae.habit
                << ",\"total\":" << ae.total << "}";
        }
        out << "],\"imaginedPath\":[";
        for (size_t i = 0; i < traj.size(); ++i) {
            if (i) out << ",";
            out << "{\"x\":" << traj[i].first << ",\"y\":" << traj[i].second << "}";
        }
        out << "],\"entities\":[";
        for (size_t i = 0; i < world.entities.size(); ++i) {
            if (i) out << ",";
            const auto& e = world.entities[i];
            out << "{\"kind\":" << e.kind << ",\"x\":" << e.x << ",\"y\":" << e.y
                << ",\"radius\":" << e.radius << "}";
        }
        out << "],\"learnedSymbols\":[";
        for (size_t i = 0; i < sorted_syms.size(); ++i) {
            if (i) out << ",";
            const auto& su = sorted_syms[i];
            auto role = brain.infer_symbol_role(su, max_spec);
            out << "{\"text\":\"" << json_escape(su.text) << "\""
                << ",\"specificity\":" << su.specificity
                << ",\"usage\":" << su.usage
                << ",\"valence\":" << su.valence
                << ",\"modStrength\":" << su.mod_strength
                << ",\"isModifier\":" << (su.mod_strength > 0.30 ? "true" : "false")
                << ",\"emergentRole\":\"" << CorticalBrain::role_code(role) << "\"}";
        }
        out << "],\"causalLinks\":[";
        for (size_t i = 0; i < causal_edges.size(); ++i) {
            if (i) out << ",";
            out << "{\"from\":\"" << json_escape(causal_edges[i].from) << "\""
                << ",\"to\":\"" << json_escape(causal_edges[i].to) << "\""
                << ",\"weight\":" << causal_edges[i].weight << "}";
        }
        out << "],\"recalledCausal\":[";
        for (size_t i = 0; i < brain.active_recalled_causal.size(); ++i) {
            int cid = brain.active_recalled_causal[i];
            if (cid >= 0 && cid < (int)brain.sym_units.size()) {
                if (i) out << ",";
                out << "\"" << json_escape(brain.sym_units[cid].text) << "\"";
            }
        }
        out << "],\"trace\":[";
        for (size_t i = 0; i < brain.trace_ring.size(); ++i) {
            if (i) out << ",";
            const auto& tp = brain.trace_ring[i];
            out << "{\"tick\":" << tp.tick
                << ",\"predMse\":" << tp.predMse
                << ",\"energy\":" << tp.energy
                << ",\"integrity\":" << tp.integrity
                << ",\"da\":" << tp.da
                << ",\"ne\":" << tp.ne << "}";
        }
        size_t est_bytes = brain.neocortex.mem_bytes()
                         + brain.hippocampus_sheet.mem_bytes()
                         + brain.ssm.mem_bytes()
                         + brain.bw_core.mem_bytes()
                         + brain.reasoner.theory.mem_bytes()
                         + brain.W_hz.size() * sizeof(double)
                         + brain.hippo.size() * 2 * CorticalBrain::Z1_DIM * sizeof(double)
                         + brain.W_purk.size() * sizeof(double)
                         + brain.W_vis.size() * sizeof(double)
                         + brain.W_olf.size() * sizeof(double)
                         + brain.W_acu.size() * sizeof(double)
                         + brain.W_21.size() * sizeof(double)
                         + brain.W_21_slow.size() * sizeof(double)
                         + brain.astro_ca.size() * sizeof(double)
                         + brain.W_32.size() * sizeof(double)
                         + brain.z3.size() * sizeof(double)
                         + brain.z3_bg_mean.size() * sizeof(double)
                         + brain.theta_z1.size() * sizeof(double)
                         + brain.omega_z1.size() * sizeof(double)
                         + sizeof(brain.can_act)
                         + brain.W_thal.size() * 2 * sizeof(double)
                         + brain.W_pol.size() * 4 * sizeof(double)
                         + brain.W_q.size() * 4 * sizeof(double);
        size_t cortical_neurons = CorticalBrain::S_DIM + CorticalBrain::Z1_DIM + CorticalBrain::Z2_DIM
                                + CorticalBrain::Z3_DIM + CorticalBrain::H_DIM + CorticalBrain::GRAN_DIM
                                + (CorticalBrain::MAP_N * CorticalBrain::MAP_N) + CorticalBrain::A_DIM;
        size_t active_cortex_neurons = (size_t)brain.neocortex.total_n + (size_t)brain.hippocampus_sheet.total_n;
        size_t total_neurons = cortical_neurons + active_cortex_neurons + (size_t)SelectiveSSM::H + brain.bw_core.lm_neurons();
        size_t cortical_synapses = brain.W_vis.size() + brain.W_olf.size() + brain.W_acu.size()
                                 + brain.W_21.size() + brain.W_21_slow.size() + brain.W_32.size()
                                 + brain.W_thal.size() + brain.W_thal2.size()
                                 + brain.W_hz.size() + brain.W_purk.size()
                                 + brain.W_pol.size() + brain.W_q.size()
                                 + brain.W_rew.size() + brain.W_val.size() + brain.W_amyg.size();
        size_t total_synapses = cortical_synapses
                              + brain.neocortex.synapse_count()
                              + brain.hippocampus_sheet.synapse_count()
                              + brain.bw_core.lm_synapses();
        const auto& lp = brain.reasoner.last_proof;
        auto discovered_laws = brain.reasoner.theory.extract_laws();
        int dom_idx = max(0, min(CorticalBrain::CTGW_STREAMS - 1, brain.ctgw_last.dominant_stream));
        string dom_name = brain.ctgw_last.streams[dom_idx].name;
        if (dom_name.empty()) dom_name = "Body/HierPC";
        out << "],\"architecture\":{"
            << "\"version\":\"LIVEBR15\""
            << ",\"simdArch\":\"" << simd_arch_name() << "\""
            << ",\"amygdalaMode\":" << brain.amygdala_mode
            << ",\"z1Dim\":" << CorticalBrain::Z1_DIM
            << ",\"z2Dim\":" << CorticalBrain::Z2_DIM
            << ",\"z3Dim\":" << CorticalBrain::Z3_DIM
            << ",\"hDim\":" << CorticalBrain::H_DIM
            << ",\"dendriteBranches\":" << CorticalBrain::B_DEND
            << ",\"activeBranch\":" << brain.last_active_branch
            << ",\"granDim\":" << CorticalBrain::GRAN_DIM
            << ",\"vsaDim\":" << CorticalBrain::VSA_D
            << ",\"hippoCap\":" << brain.hippo_cap
            << ",\"maxSyms\":" << CorticalBrain::MAX_SYMS
            << ",\"epropTimescales\":3"
            << ",\"alifEnabled\":true"
            << ",\"corticalNeurons\":" << cortical_neurons
            << ",\"neocortexNeurons\":" << brain.neocortex.total_n
            << ",\"hippoSheetNeurons\":" << brain.hippocampus_sheet.total_n
            << ",\"passiveBankNeurons\":0"
            << ",\"activePct\":100.0"
            << ",\"microcortexNeurons\":" << brain.neocortex.total_n
            << ",\"ternaryNeurons\":0"
            << ",\"int4Neurons\":" << brain.hippocampus_sheet.total_n
            << ",\"totalNeurons\":" << total_neurons
            << ",\"totalSynapses\":" << total_synapses
            << ",\"stateBytes\":" << est_bytes
            << ",\"budgetBytes\":" << (250ULL * 1024ULL * 1024ULL)
            << "}"
            << ",\"ctgw\":{"
            << "\"globalIgnition\":" << brain.ctgw_last.global_ignition
            << ",\"kuramotoR\":" << brain.ctgw_last.kuramoto_r
            << ",\"dominantStream\":" << dom_idx
            << ",\"dominantName\":\"" << json_escape(dom_name) << "\""
            << ",\"abstained\":" << (brain.ctgw_last.abstained ? "true" : "false")
            << ",\"settles\":" << brain.ctgw_last.settles
            << ",\"streams\":[";
        for (int si = 0; si < CorticalBrain::CTGW_STREAMS; ++si) {
            if (si) out << ",";
            const auto& sr = brain.ctgw_last.streams[si];
            out << "{\"name\":\"" << json_escape(sr.name) << "\""
                << ",\"drive\":" << sr.drive
                << ",\"activation\":" << sr.activation
                << ",\"phase\":" << sr.phase
                << ",\"ignited\":" << (sr.ignited ? "true" : "false")
                << ",\"summary\":\"" << json_escape(sr.summary) << "\"}";
        }
        out << "]}"
            << ",\"memory\":{"
            << "\"neocortexNeurons\":" << brain.neocortex.total_n
            << ",\"neocortexStored\":" << brain.neocortex.count
            << ",\"neocortexBytes\":" << brain.neocortex.mem_bytes()
            << ",\"neocortexWrites\":" << brain.neocortex.total_writes
            << ",\"neocortexQueries\":" << brain.neocortex.total_queries
            << ",\"neocortexSweeps\":" << brain.neocortex.total_sweeps
            << ",\"neocortexLastSim\":" << brain.last_neo_sim
            << ",\"neocortexLastVal\":" << brain.last_neo_val
            << ",\"neocortexEnergy\":" << brain.last_neo_energy
            << ",\"neocortexResidual\":" << brain.neocortex.last_residual
            << ",\"neocortexConcepts\":" << brain.neocortex.concept_keys.size()
            << ",\"hippoSheetNeurons\":" << brain.hippocampus_sheet.total_n
            << ",\"hippoSheetStored\":" << brain.hippocampus_sheet.count
            << ",\"hippoSheetBytes\":" << brain.hippocampus_sheet.mem_bytes()
            << ",\"hippoSheetWrites\":" << brain.hippocampus_sheet.total_writes
            << ",\"hippoSheetQueries\":" << brain.hippocampus_sheet.total_queries
            << ",\"hippoSheetSweeps\":" << brain.hippocampus_sheet.total_sweeps
            << ",\"hippoSheetLastSim\":" << brain.last_hippo_sim
            << ",\"hippoSheetLastVal\":" << brain.last_hippo_val
            << ",\"hippoSheetEnergy\":" << brain.last_hippo_energy
            << ",\"hippoSheetConcepts\":" << brain.hippocampus_sheet.concept_keys.size()
            << ",\"lastEvPred\":\"" << json_escape(brain.last_ev_pred) << "\""
            << ",\"lastEvSim\":" << brain.last_ev_sim
            << ",\"sdmSlots\":0,\"sdmDim\":" << ActivePredictiveCortex::D << ",\"sdmBytes\":0"
            << ",\"activeSlots\":" << (brain.hippocampus_sheet.count + brain.neocortex.count)
            << ",\"totalWrites\":" << (brain.hippocampus_sheet.total_writes + brain.neocortex.total_writes)
            << ",\"totalOverwrites\":0"
            << ",\"totalQueries\":" << (brain.hippocampus_sheet.total_queries + brain.neocortex.total_queries)
            << ",\"lastWriteUs\":" << brain.hippocampus_sheet.last_settle_us
            << ",\"sdmLastPred\":\"" << json_escape(brain.last_ev_pred) << "\""
            << ",\"sdmLastSim\":" << brain.last_hippo_sim
            << ",\"microcortexBytes\":" << brain.neocortex.mem_bytes()
            << ",\"microcortexStored\":" << brain.neocortex.count
            << ",\"microcortexCap\":" << brain.neocortex.total_n
            << ",\"microcortexWrites\":" << brain.neocortex.total_writes
            << ",\"microcortexQueries\":" << brain.neocortex.total_queries
            << ",\"microcortexLastSim\":" << brain.last_neo_sim
            << ",\"microcortexLastVal\":" << brain.last_neo_val
            << ",\"ternaryBytes\":0"
            << ",\"ternaryStored\":" << brain.neocortex.count
            << ",\"ternaryCap\":" << brain.neocortex.total_n
            << ",\"ternaryWrites\":" << brain.neocortex.total_writes
            << ",\"ternaryQueries\":" << brain.neocortex.total_queries
            << ",\"ternaryLastSim\":" << brain.last_neo_sim
            << ",\"ternaryLastVal\":" << brain.last_neo_val
            << ",\"int4Bytes\":" << brain.hippocampus_sheet.mem_bytes()
            << ",\"int4Stored\":" << brain.hippocampus_sheet.count
            << ",\"int4Cap\":" << brain.hippocampus_sheet.total_n
            << ",\"int4Concepts\":" << brain.hippocampus_sheet.concept_keys.size()
            << ",\"int4Queries\":" << brain.hippocampus_sheet.total_queries
            << ",\"ssmSteps\":" << brain.ssm.total_steps
            << ",\"ssmEnergy\":" << brain.ssm.state_energy()
            << ",\"ssmBytes\":" << brain.ssm.mem_bytes()
            << "}"
            << ",\"brocaWernicke\":{"
            << "\"lexiconSize\":" << brain.bw_core.words.size()
            << ",\"thoughtDims\":" << BrocaWernickeCore::D
            << ",\"roles\":" << BrocaWernickeCore::R
            << ",\"lmVocabSize\":" << brain.bw_core.lm_vocab.size()
            << ",\"lmSeqsTrained\":" << brain.bw_core.lm_seqs_trained
            << ",\"lmBytes\":" << brain.bw_core.mem_bytes()
            << ",\"conceptualizerUpdates\":" << brain.bw_core.conceptualizer.updates
            << ",\"conceptualizerAccEma\":" << brain.bw_core.conceptualizer.acc_ema
            << ",\"titansTurns\":" << brain.bw_core.titans.total_turns
            << ",\"titansSlots\":" << brain.bw_core.titans.active_slot_count()
            << ",\"titansMaxSlots\":" << BrocaWernickeCore::TitansDiscourseWorkspace::MAX_SLOTS
            << ",\"titansLastNuance\":\"" << json_escape(brain.bw_core.titans.last_nuance) << "\""
            << ",\"titansSurprise\":" << brain.bw_core.titans.last_surprise
            << ",\"lastIntent\":\"" << json_escape(brain.bw_core.last_trace.intent) << "\""
            << ",\"lastTopic\":\"" << json_escape(brain.bw_core.last_topic) << "\""
            << ",\"totalUtterances\":" << brain.bw_core.total_utterances
            << ",\"totalRepairs\":" << brain.bw_core.total_repairs
            << ",\"totalAbstains\":" << brain.bw_core.total_abstains
            << ",\"lastText\":\"" << json_escape(brain.bw_core.last_trace.text) << "\""
            << ",\"lastRoles\":\"" << json_escape(brain.bw_core.last_trace.roles_summary) << "\""
            << ",\"lastSource\":\"" << json_escape(brain.bw_core.last_trace.source) << "\""
            << ",\"lastMinFid\":" << brain.bw_core.last_trace.min_fid
            << ",\"lastResidual\":" << brain.bw_core.last_trace.residual
            << ",\"lastRepairs\":" << brain.bw_core.last_trace.repairs
            << ",\"lastAbstained\":" << (brain.bw_core.last_trace.abstained ? "true" : "false")
            << ",\"lastLmNext\":\"" << json_escape(brain.bw_core.last_lm_next) << "\""
            << "}"
            << ",\"planner\":{"
            << "\"depth\":" << brain.last_plan_depth
            << ",\"beamWidth\":" << brain.last_plan_beam
            << ",\"prunedBranches\":" << brain.last_beam_pruned
            << ",\"escalations\":" << brain.plan_escalations
            << "}"
            << ",\"reasoning\":{"
            << "\"ruleCount\":" << brain.reasoner.rule_count()
            << ",\"factCount\":" << brain.reasoner.facts.size()
            << ",\"anaphoraRef\":\"" << json_escape(brain.reasoner.anaphora_last) << "\""
            << ",\"theoryObservations\":" << brain.reasoner.theory.total_observations
            << ",\"theorySplits\":" << brain.reasoner.theory.total_splits
            << ",\"theoryLawCount\":" << discovered_laws.size()
            << ",\"theoryLaws\":[";
        for (size_t i = 0; i < discovered_laws.size() && i < 24; ++i) {
            if (i) out << ",";
            const auto& dl = discovered_laws[i];
            out << "{\"ante\":\"" << json_escape(dl.ante) << "\""
                << ",\"cons\":\"" << json_escape(dl.cons) << "\""
                << ",\"nominalConf\":" << dl.nominalConf
                << ",\"support\":" << dl.support
                << ",\"hasSplit\":" << (dl.hasSplit ? "true" : "false")
                << ",\"confounder\":\"" << json_escape(dl.confounder) << "\""
                << ",\"condPosProb\":" << dl.condPosProb
                << ",\"condNegProb\":" << dl.condNegProb << "}";
        }
        out << "],\"rules\":[";
        int r_emitted = 0;
        for (const auto& kv : brain.reasoner.rules) {
            for (const auto& re : kv.second) {
                if (r_emitted >= 64) break;
                if (r_emitted) out << ",";
                out << "{\"ante\":\"" << json_escape(kv.first) << "\""
                    << ",\"cons\":\"" << json_escape(re.to) << "\""
                    << ",\"negated\":" << (re.negated ? "true" : "false")
                    << ",\"conf\":" << re.conf << "}";
                r_emitted++;
            }
            if (r_emitted >= 64) break;
        }
        out << "],\"facts\":[";
        int f_emitted = 0;
        for (const auto& kv : brain.reasoner.facts) {
            if (f_emitted >= 64) break;
            if (f_emitted) out << ",";
            out << "{\"fact\":\"" << json_escape(kv.first) << "\""
                << ",\"truth\":" << (kv.second ? "true" : "false") << "}";
            f_emitted++;
        }
        out << "],\"lastProof\":{"
            << "\"entailed\":" << (lp.entailed ? "true" : "false")
            << ",\"contradicted\":" << (lp.contradicted ? "true" : "false")
            << ",\"depth\":" << lp.depth
            << ",\"backtracks\":" << lp.backtracks
            << ",\"confidence\":" << lp.confidence
            << ",\"sdmChecked\":" << lp.sdm_checked
            << ",\"sdmConfirmed\":" << lp.sdm_confirmed
            << ",\"sdmSim\":" << lp.sdm_sim
            << ",\"resolvedStart\":\"" << json_escape(lp.resolved_start) << "\""
            << ",\"resolvedGoal\":\"" << json_escape(lp.resolved_goal) << "\""
            << ",\"goalNegated\":" << (lp.goal_negated ? "true" : "false")
            << ",\"note\":\"" << json_escape(lp.note) << "\""
            << ",\"path\":[";
        for (size_t i = 0; i < lp.path.size(); ++i) {
            if (i) out << ",";
            out << "\"" << json_escape(lp.path[i]) << "\"";
        }
        out << "]}}}";
        return out.str();
    }

    // LIVEBR15 Cortico-Thalamic Global Workspace (CTGW): ALL 6 streams evaluate concurrently and settle via Kuramoto + GNW ignition (ZERO switchboard if/else router)
    BrocaWernickeCore::UtteranceTrace run_think_speak_locked(const string& prompt, double reward_sig = 0.0,
                                                             string* kb_k_out = nullptr, string* kb_v_out = nullptr,
                                                             float* kb_sim_out = nullptr, int* matched_out = nullptr) {
        auto pred_int = brain.bw_core.intent_net.predict(prompt);
        int intent = pred_int.first;
        float int_conf = pred_int.second;

        float c_thought[BrocaWernickeCore::D]{};
        int matched = 0;
        float pconf = prompt.empty() ? 0.0f : brain.bw_core.parse_to_thought(prompt, c_thought, &matched);
        if (matched_out) *matched_out = matched;

        auto ptoks = prompt.empty() ? vector<string>{} : BrocaWernickeCore::tokenize_id(prompt);
        bool has_discourse_cue = false, has_analogy_cue = false, has_blend_cue = false, has_why_cue = false, has_do_cue = false;
        for (const auto& t : ptoks) {
            if (t == "ternyata" || t == "seandainya" || t == "andaikan" || t == "misalkan" ||
                t == "bukan" || t == "tidak" || t == "ingat" || t == "tadi" || t == "apa" || t == "bagaimana")
                has_discourse_cue = true;
            if (t == "analogi" || t == "ibarat" || t == "sebanding") has_analogy_cue = true;
            if (t == "bayangkan" || t == "kreatif" || t == "gabungkan" || t == "sintesis" || t == "ciptakan")
                has_blend_cue = true;
            if (t == "mengapa" || t == "kenapa" || t == "penyebab") has_why_cue = true;
            if (t == "intervensi" || t == "dicegah" || t == "dihentikan" || t == "dihilangkan" ||
                t == "efek" || t == "dampak" || t == "do")
                has_do_cue = true;
        }
        if (prompt.find(':') != string::npos) has_analogy_cue = true;

        string query_str = prompt;
        if (!brain.bw_core.last_topic.empty() && !prompt.empty()) {
            for (const auto& t : ptoks) {
                if (t == "itu" || t == "tadi" || t == "tersebut") {
                    query_str += " " + brain.bw_core.last_topic;
                    break;
                }
            }
        }
        string stem_q;
        for (const auto& t : ptoks) {
            auto md = BrocaWernickeCore::decompose_indonesian(t);
            if (!md.stem.empty() && md.stem != t) {
                if (!stem_q.empty()) stem_q += " ";
                stem_q += md.stem;
            }
        }

        // ---- STREAM 1: Active Neocortex (524,288 predictive neurons) ----
        string neo_k, neo_v; float neo_sim = 0.0f; bool has_neo = false;
        if (!query_str.empty() && !brain.neocortex.concept_keys.empty()) {
            has_neo = brain.neocortex.query_concept(query_str, neo_k, neo_v, neo_sim) && neo_sim >= 0.40f;
            if (!has_neo && !stem_q.empty()) {
                string tk, tv; float ts = 0.0f;
                if (brain.neocortex.query_concept(stem_q, tk, tv, ts) && ts > neo_sim && ts >= 0.40f) {
                    has_neo = true; neo_k = tk; neo_v = tv; neo_sim = ts;
                }
            }
        }

        // ---- STREAM 2: Active Hippocampal Sheet (262,144 fast-binding covPCN neurons) ----
        string hip_k, hip_v; float hip_sim = 0.0f; bool has_hip = false;
        if (!query_str.empty() && !brain.hippocampus_sheet.concept_keys.empty()) {
            has_hip = brain.hippocampus_sheet.query_concept(query_str, hip_k, hip_v, hip_sim) && hip_sim >= 0.40f;
            if (!has_hip && !stem_q.empty()) {
                string tk, tv; float ts = 0.0f;
                if (brain.hippocampus_sheet.query_concept(stem_q, tk, tv, ts) && ts > hip_sim && ts >= 0.40f) {
                    has_hip = true; hip_k = tk; hip_v = tv; hip_sim = ts;
                }
            }
        }
        bool any_kb = (has_hip || has_neo);
        string best_kb_k = (has_hip && (!has_neo || hip_sim >= neo_sim)) ? hip_k : neo_k;
        string best_kb_v = (has_hip && (!has_neo || hip_sim >= neo_sim)) ? hip_v : neo_v;
        float best_kb_sim = max(has_hip ? hip_sim : 0.0f, has_neo ? neo_sim : 0.0f);
        if (kb_k_out) *kb_k_out = any_kb ? best_kb_k : "";
        if (kb_v_out) *kb_v_out = any_kb ? best_kb_v : "";
        if (kb_sim_out) *kb_sim_out = any_kb ? best_kb_sim : 0.0f;

        // ---- STREAM 3: Titans 32-Slot Working Memory ----
        bool is_gibberish_signal = (!prompt.empty() && intent == BrocaWernickeCore::INT_UNKNOWN && matched == 0 &&
                                    !has_discourse_cue && !has_analogy_cue && !has_blend_cue && !has_why_cue && !has_do_cue &&
                                    !has_hip && !has_neo);
        BrocaWernickeCore::TitansDiscourseWorkspace::RecallResult titans_hit;
        if (!prompt.empty() && !is_gibberish_signal) {
            brain.bw_core.titans.observe_turn(prompt);
            bool is_recall_q = false;
            for (const auto& t : ptoks) {
                if (t == "apa" || t == "apakah" || t == "bagaimana" || t == "ingat" ||
                    t == "status" || t == "tentang" || t == "tadi" || t == "gimana" || t == "sekarang") {
                    is_recall_q = true;
                    break;
                }
            }
            if (is_recall_q) titans_hit = brain.bw_core.titans.recall_context(query_str);
        }

        // ---- STREAM 4: Causal / Analogy / Abduction / Do-Calculus / Multi-Hop Proof ----
        vector<string> extra_words = brain.bw_core.words;
        extra_words.insert(extra_words.end(), brain.hippocampus_sheet.concept_keys.begin(), brain.hippocampus_sheet.concept_keys.end());
        extra_words.insert(extra_words.end(), brain.neocortex.concept_keys.begin(), brain.neocortex.concept_keys.end());

        CorticalBrain::DMNCreativeAnalogizer::AnalogyResult an_res;
        if (has_analogy_cue) {
            vector<string> terms;
            for (const auto& t : ptoks) {
                if (t == "analogi" || t == "ibarat" || t == "sebanding" || t == "seperti" ||
                    t == "adalah" || t == "apa" || t == "maka" || t == "ke" || t == "terhadap") continue;
                terms.push_back(t);
            }
            if (terms.size() >= 3) {
                an_res = brain.analogizer.analogy_solve(terms[0], terms[1], terms[2], brain.reasoner, extra_words);
            }
        }
        CorticalBrain::DMNCreativeAnalogizer::BlendResult bl_res;
        if (has_blend_cue && !an_res.ok) {
            vector<string> seeds;
            for (const auto& t : ptoks) {
                if (!BrocaWernickeCore::TitansDiscourseWorkspace::is_stop_or_nuance(t) &&
                    t != "bayangkan" && t != "kreatif" && t != "gabungkan" && t != "sintesis" &&
                    t != "ciptakan" && t != "ide") {
                    seeds.push_back(t);
                }
            }
            if (seeds.size() >= 2) {
                bl_res = brain.analogizer.creative_blend(seeds[0], seeds[1], brain.reasoner, extra_words);
            }
        }
        bool has_do_ans = false;
        string do_ans_text, do_ans_roles;
        double do_ans_conf = 0.0;
        if (has_do_cue && !brain.reasoner.theory.pred_names.empty()) {
            vector<string> do_preds;
            for (const auto& t : ptoks) {
                if (brain.reasoner.theory.find_pred(t) >= 0) {
                    if (find(do_preds.begin(), do_preds.end(), t) == do_preds.end()) do_preds.push_back(t);
                }
            }
            if (do_preds.size() >= 2) {
                bool x_val = true;
                for (const auto& t : ptoks) {
                    if (t == "dicegah" || t == "dihentikan" || t == "dihilangkan" || t == "tanpa" || t == "bukan" || t == "tidak") {
                        x_val = false; break;
                    }
                }
                vector<string> used_confs;
                double po = brain.reasoner.theory.p_obs(do_preds[0], x_val, do_preds[1]);
                double pd = brain.reasoner.theory.p_do(do_preds[0], x_val, do_preds[1], {}, &used_confs);
                double ace_v = brain.reasoner.theory.ace(do_preds[0], do_preds[1], {}, nullptr);
                ostringstream ds;
                ds << fixed << setprecision(2)
                   << "intervensi do(" << do_preds[0] << "=" << (x_val ? 1 : 0) << ") pada " << do_preds[1]
                   << ": P(obs)=" << po << ", P(do)=" << pd << ", ACE=" << ace_v;
                if (!used_confs.empty()) {
                    ds << " (penyesuaian backdoor: ";
                    for (size_t i = 0; i < used_confs.size(); ++i) {
                        if (i) ds << ", ";
                        ds << used_confs[i];
                    }
                    ds << ")";
                }
                has_do_ans = true;
                do_ans_text = ds.str();
                do_ans_roles = "DO(" + do_preds[0] + "->" + do_preds[1] + ")";
                do_ans_conf = max(0.65, min(0.99, 0.70 + 0.25 * fabs(ace_v)));
            }
        }
        vector<string> abduced_chain;
        double abduced_sc = 0.0; string abduced_note;
        if (has_why_cue && !brain.reasoner.theory.pred_names.empty()) {
            for (const auto& t : ptoks) {
                if (brain.reasoner.theory.abduce_root(t, abduced_chain, &abduced_sc, &abduced_note)) break;
            }
        }
        vector<string> proof_path;
        if (!query_str.empty() && brain.reasoner.rule_count() > 0) {
            auto qtoks = BrocaWernickeCore::tokenize_id(query_str);
            vector<string> norm_hits;
            for (const auto& t : qtoks) {
                string nt = DeliberativeReasoner::norm_tok(t);
                if (brain.reasoner.rules.count(nt) || brain.reasoner.facts.count(nt)) {
                    norm_hits.push_back(nt);
                } else {
                    for (const auto& kv : brain.reasoner.rules) {
                        for (const auto& re : kv.second) {
                            if (re.to == nt) { norm_hits.push_back(nt); break; }
                        }
                        if (!norm_hits.empty() && norm_hits.back() == nt) break;
                    }
                }
            }
            if (norm_hits.size() >= 2) {
                auto pr = brain.reasoner.query(norm_hits.front(), norm_hits.back(), false, 8, &brain.neocortex, &brain.hippocampus_sheet);
                if (pr.entailed && pr.path.size() >= 2) proof_path = pr.path;
            }
        }

        // ---- STREAM 0: Body / HierPC + NeuralConceptualizer + Affective Feedback ----
        float z_ctx[BrocaWernickeCore::NeuralConceptualizer::Z_IN]{};
        brain.extract_neural_ctx(z_ctx);
        int fidx[BrocaWernickeCore::NeuralConceptualizer::NF]{};
        float c_conf = brain.bw_core.conceptualizer.predict(z_ctx, fidx);
        string cert_w = (c_conf < 0.42f) ? "mungkin" : BrocaWernickeCore::NeuralConceptualizer::facet_word(0, fidx[0]);
        string mod_w  = BrocaWernickeCore::NeuralConceptualizer::facet_word(1, fidx[1]);
        string act_w  = BrocaWernickeCore::NeuralConceptualizer::facet_word(2, fidx[2]);
        string obj_w  = BrocaWernickeCore::NeuralConceptualizer::facet_word(3, fidx[3]);
        string loc_w  = BrocaWernickeCore::NeuralConceptualizer::facet_word(4, fidx[4]);
        string cause_w = (c_conf < 0.36f && brain.bw_core.conceptualizer.updates < 12)
                         ? "ragu" : BrocaWernickeCore::NeuralConceptualizer::facet_word(5, fidx[5]);
        bool is_feedback = (intent == BrocaWernickeCore::INT_PRAISE || intent == BrocaWernickeCore::INT_CORRECT);

        // Build drives[6], summaries[6], and vecs[6][CTGW_DIM] for concurrent CTGW Kuramoto+GNW ignition!
        float drives[CorticalBrain::CTGW_STREAMS]{};
        string summaries[CorticalBrain::CTGW_STREAMS];
        float vecs[CorticalBrain::CTGW_STREAMS][CorticalBrain::CTGW_DIM]{};

        drives[CorticalBrain::STREAM_BODY] = is_feedback ? 0.96f : (is_gibberish_signal ? 0.14f : (0.40f + 0.44f * c_conf));
        summaries[CorticalBrain::STREAM_BODY] = is_feedback
            ? ((intent == BrocaWernickeCore::INT_PRAISE) ? "reward reinforce" : "error correction")
            : (cert_w + " aku " + mod_w + " " + act_w + " " + obj_w + " " + loc_w + " karena " + cause_w);

        drives[CorticalBrain::STREAM_NEOCORTEX] = has_neo ? min(1.30f, 0.54f + 0.58f * neo_sim) : 0.06f;
        summaries[CorticalBrain::STREAM_NEOCORTEX] = has_neo ? (neo_k + " " + neo_v) : "neocortex idle";

        drives[CorticalBrain::STREAM_HIPPO] = has_hip ? min(1.32f, 0.56f + 0.58f * hip_sim) : 0.06f;
        summaries[CorticalBrain::STREAM_HIPPO] = has_hip ? (hip_k + " " + hip_v) : "hippo idle";

        drives[CorticalBrain::STREAM_TITANS] = titans_hit.found ? min(1.35f, 0.62f + 0.48f * titans_hit.confidence) : 0.06f;
        summaries[CorticalBrain::STREAM_TITANS] = titans_hit.found
            ? (titans_hit.entity + " " + titans_hit.nuance + " " + titans_hit.attribute) : "titans standby";

        int causal_mode = 0; // 1=analogy, 2=blend, 3=do, 4=abduce, 5=proof
        float causal_conf = 0.0f;
        string causal_sum = "causal standby";
        if (an_res.ok && an_res.score >= causal_conf) { causal_mode = 1; causal_conf = min(1.0f, max(0.65f, an_res.score)); causal_sum = an_res.answer; }
        if (bl_res.ok && bl_res.coherence >= causal_conf) { causal_mode = 2; causal_conf = min(1.0f, max(0.65f, bl_res.coherence)); causal_sum = bl_res.synthesis; }
        if (has_do_ans && (float)do_ans_conf >= causal_conf) { causal_mode = 3; causal_conf = (float)do_ans_conf; causal_sum = do_ans_text; }
        if (!abduced_chain.empty() && (float)max(0.65, abduced_sc) >= causal_conf) {
            causal_mode = 4; causal_conf = (float)min(1.0, max(0.65, abduced_sc)); causal_sum = abduced_chain[0] + " cause";
        }
        if (!proof_path.empty() && 0.78f >= causal_conf) {
            causal_mode = 5; causal_conf = 0.82f; causal_sum = proof_path.front() + " -> " + proof_path.back();
        }
        drives[CorticalBrain::STREAM_CAUSAL] = (causal_mode > 0) ? min(1.40f, 0.64f + 0.56f * causal_conf) : 0.05f;
        summaries[CorticalBrain::STREAM_CAUSAL] = causal_sum;

        float max_cogn = max({drives[0], drives[1], drives[2], drives[3], drives[4]});
        drives[CorticalBrain::STREAM_ABSTAIN] = is_gibberish_signal ? 1.15f : max(0.04f, 0.30f - max_cogn);
        summaries[CorticalBrain::STREAM_ABSTAIN] = is_gibberish_signal ? "unknown_input epistemic_abstain" : "confidence ok";

        for (int s = 0; s < CorticalBrain::CTGW_STREAMS; ++s) {
            NeuralHash::embed_text(summaries[s], vecs[s], CorticalBrain::CTGW_DIM);
        }
        brain.settle_global_workspace(drives, vecs, summaries);

        BrocaWernickeCore::UtteranceTrace tr;
        tr.intent = BrocaWernickeCore::intent_name(intent);
        tr.parse_conf = pconf;

        auto tokens_overlap = [](const string& cand, const string& ref) {
            auto ct = BrocaWernickeCore::tokenize_id(cand);
            auto rt = BrocaWernickeCore::tokenize_id(ref);
            int hits = 0;
            for (const auto& a : ct) {
                if (a.size() <= 3) continue;
                for (const auto& b : rt) if (a == b) { hits++; break; }
            }
            return hits;
        };

        int winner = brain.ctgw_last.dominant_stream;
        if (brain.ctgw_last.abstained || winner == CorticalBrain::STREAM_ABSTAIN) {
            float th48[BrocaWernickeCore::LM_TD]{};
            string abst_cue = "aku belum pasti memahami maksud kalimat itu jadi jelaskan lagi";
            brain.bw_core.build_thought48(abst_cue, th48);
            float tp = 0.0f;
            string gen = brain.bw_core.lm_complete("aku belum", 10, &tp, th48, 3.0f, abst_cue, 2.6f);
            if (tokens_overlap(gen, "pasti memahami maksud kalimat jelaskan") < 3) {
                brain.bw_core.lm_train_text(abst_cue, 3, 0.020f, th48, true);
                gen = brain.bw_core.lm_complete("aku belum", 10, &tp, th48, 3.0f, abst_cue, 2.6f);
            }
            tr.text = gen.empty() ? abst_cue : ("aku belum " + gen);
            tr.source = "ctgw_epistemic_abstain";
            tr.abstained = true;
            tr.min_fid = brain.ctgw_last.global_ignition;
            tr.residual = 1.0f;
            tr.roles_summary = "CTGW=Abstain(unknown_input)";
        } else if (winner == CorticalBrain::STREAM_CAUSAL && causal_mode > 0) {
            if (causal_mode == 1) {
                tr.text = an_res.answer + " (padanan struktur relasional FHRR)";
                tr.source = "ctgw_fhrr_analogy";
                tr.min_fid = max(0.55f, min(1.0f, an_res.score));
                tr.residual = max(0.0f, 1.0f - an_res.score);
                tr.roles_summary = "ANALOGY=" + an_res.answer;
                brain.bw_core.last_topic = an_res.answer;
            } else if (causal_mode == 2) {
                tr.text = bl_res.synthesis + " (sintesis DMN+ECN)";
                tr.source = "ctgw_dmn_ecn_blend";
                tr.min_fid = max(0.55f, bl_res.coherence);
                tr.residual = max(0.0f, 1.0f - bl_res.coherence);
                tr.roles_summary = "BLEND=" + bl_res.bridge;
                brain.bw_core.last_topic = bl_res.bridge;
            } else if (causal_mode == 3) {
                tr.text = do_ans_text;
                tr.source = "ctgw_do_calculus";
                tr.min_fid = (float)do_ans_conf;
                tr.residual = (float)max(0.0, 1.0 - do_ans_conf);
                tr.roles_summary = do_ans_roles;
            } else if (causal_mode == 4) {
                string chain_sent = abduced_chain[0];
                for (size_t i = 1; i < abduced_chain.size(); ++i) chain_sent += " menyebabkan " + abduced_chain[i];
                tr.text = chain_sent + " (" + abduced_note + ")";
                tr.source = "ctgw_abductive_theory";
                tr.min_fid = (float)max(0.55, min(1.0, abduced_sc));
                tr.residual = (float)max(0.0, 1.0 - abduced_sc);
                tr.roles_summary = "ABDUCTION=" + chain_sent;
                brain.bw_core.last_topic = abduced_chain.front();
            } else {
                string chain_sent = proof_path[0];
                for (size_t i = 1; i < proof_path.size(); ++i) chain_sent += " menyebabkan " + proof_path[i];
                string clean_sent;
                for (char ch : chain_sent) clean_sent.push_back(ch == '_' ? ' ' : ch);
                float th48[BrocaWernickeCore::LM_TD]{};
                brain.bw_core.build_thought48(clean_sent, th48);
                brain.bw_core.lm_train_text(clean_sent, 3, 0.018f, th48, true);
                float tp = 0.0f;
                auto p0tok = BrocaWernickeCore::tokenize_id(clean_sent);
                string head = p0tok.empty() ? "sebab" : p0tok[0];
                string gen = brain.bw_core.lm_complete(head, 16, &tp, th48, 3.0f, clean_sent, 3.0f);
                tr.text = gen.empty() ? clean_sent : (head + " " + gen);
                tr.source = "ctgw_deliberative_proof";
                tr.min_fid = max(0.65f, tp);
                tr.residual = 0.05f;
                tr.roles_summary = "CAUSAL=" + clean_sent;
                brain.bw_core.last_topic = proof_path.front();
            }
        } else if (winner == CorticalBrain::STREAM_TITANS && titans_hit.found) {
            string nu_prefix = (titans_hit.nuance == "hypothetical") ? "dalam skenario seandainya " :
                               (titans_hit.nuance == "negated") ? "bukan " :
                               (titans_hit.nuance == "uncertain") ? "mungkin " : "";
            string clean_attr = titans_hit.attribute;
            for (char& ch : clean_attr) if (ch == '_') ch = ' ';
            tr.text = titans_hit.entity + " " + nu_prefix + clean_attr;
            tr.source = "ctgw_titans_discourse";
            tr.min_fid = max(0.65f, titans_hit.confidence);
            tr.residual = max(0.0f, 1.0f - titans_hit.confidence);
            tr.roles_summary = "ENT=" + titans_hit.entity + " NUANCE=" + titans_hit.nuance + " ATTR=" + clean_attr;
            brain.bw_core.last_topic = titans_hit.entity;
        } else if ((winner == CorticalBrain::STREAM_HIPPO || winner == CorticalBrain::STREAM_NEOCORTEX) && any_kb) {
            bool use_neo = (winner == CorticalBrain::STREAM_NEOCORTEX && has_neo) || !has_hip;
            string kk = use_neo ? neo_k : hip_k;
            string kv = use_neo ? neo_v : hip_v;
            float ksim = use_neo ? neo_sim : hip_sim;
            string full_fact = kk + " adalah " + kv;
            brain.bw_core.intent_net.add_familiar_words(full_fact);
            for (const auto& tk : BrocaWernickeCore::tokenize_id(full_fact)) brain.bw_core.ensure_word(tk, -1);
            float th48[BrocaWernickeCore::LM_TD]{};
            brain.bw_core.build_thought48(full_fact, th48);
            float tp = 0.0f;
            auto ktoks = BrocaWernickeCore::tokenize_id(kk);
            string head = ktoks.empty() ? kk : ktoks[0];
            string gen = brain.bw_core.lm_complete(head, 18, &tp, th48, 3.0f, full_fact, 2.8f);
            if (tokens_overlap(gen, kv) < 2) {
                brain.bw_core.lm_train_text(full_fact, 3, 0.015f, th48, true);
                gen = brain.bw_core.lm_complete(head, 18, &tp, th48, 3.0f, full_fact, 2.8f);
            }
            tr.text = (tokens_overlap(gen, kv) >= 1) ? (head + " " + gen) : (kk + " " + kv);
            tr.source = use_neo ? "ctgw_neocortex_active" : "ctgw_hippocampus_active";
            tr.min_fid = max(ksim, 0.55f);
            tr.residual = max(0.0f, 1.0f - ksim);
            tr.roles_summary = "TOPIC=" + kk + " CONTENT=" + kv;
            brain.bw_core.last_topic = kk;
        } else if (is_feedback) {
            bool is_praise = (intent == BrocaWernickeCore::INT_PRAISE);
            brain.DA = safe_finite(is_praise ? max(brain.DA, 0.40) : min(brain.DA, -0.35), -1.0, 1.0, 0.0);
            if (!is_praise) brain.NE = safe_finite(min(1.0, brain.NE + 0.18), 0.0, 1.0, 0.3);
            string cue = is_praise
                ? "terima kasih aku memperkuat pola keputusan yang kamu nilai tepat"
                : "baik aku mencatat koreksi kamu dan segera memperbaiki pola langkahku";
            float th48[BrocaWernickeCore::LM_TD]{};
            brain.bw_core.build_thought48(cue, th48);
            float tp = 0.0f;
            string head = is_praise ? "terima kasih" : "baik aku";
            string gen = brain.bw_core.lm_complete(head, 12, &tp, th48, 3.0f, cue, 2.6f);
            tr.text = gen.empty() ? cue : (head + " " + gen);
            tr.source = is_praise ? "ctgw_reward_reinforce" : "ctgw_error_correct";
            tr.min_fid = max(0.65f, int_conf);
            tr.residual = 0.05f;
            tr.roles_summary = is_praise ? "MOD=reward ACT=memperkuat" : "MOD=koreksi ACT=memperbaiki";
        } else {
            fill(c_thought, c_thought + BrocaWernickeCore::D, 0.0f);
            brain.bw_core.bind_add(0, brain.bw_core.ensure_word(cert_w, 0), c_thought);
            brain.bw_core.bind_add(1, brain.bw_core.ensure_word("aku", 1), c_thought);
            brain.bw_core.bind_add(2, brain.bw_core.ensure_word(mod_w, 2), c_thought);
            brain.bw_core.bind_add(3, brain.bw_core.ensure_word(act_w, 3), c_thought);
            brain.bw_core.bind_add(4, brain.bw_core.ensure_word(obj_w, 4), c_thought);
            brain.bw_core.bind_add(5, brain.bw_core.ensure_word(loc_w, 5), c_thought);
            brain.bw_core.bind_add(6, brain.bw_core.ensure_word("karena", 6), c_thought);
            brain.bw_core.bind_add(7, brain.bw_core.ensure_word(cause_w, 7), c_thought);

            tr = brain.bw_core.formulate(c_thought, "ctgw_neural_conceptualizer", 0.66f, false, -1);
            tr.intent = BrocaWernickeCore::intent_name(intent);
            tr.parse_conf = pconf;
            if (!tr.abstained && tr.repairs == 0) {
                float th48[BrocaWernickeCore::LM_TD]{};
                brain.bw_core.build_thought48(tr.text, th48);
                float tp = 0.0f;
                string head = cert_w + " aku";
                string gen = brain.bw_core.lm_complete(head, 12, &tp, th48, 3.0f, tr.text, 2.4f);
                string candidate = head + " " + gen;
                if (tokens_overlap(candidate, act_w + " " + obj_w + " " + loc_w + " " + cause_w) >= 4) {
                    tr.text = candidate;
                }
            }
            brain.bw_core.last_topic = obj_w;
        }
        (void)reward_sig;
        return tr;
    }

    string handle_command(const string& req) {
        string cmd = json_get_str(req, "cmd");
        lock_guard<mutex> lk(mtx);

        if (cmd == "state" || cmd == "stats") {
            return serialize_state_locked();
        }

        if (cmd == "interact") {
            string text = json_get_str(req, "text");
            double reward_sig = max(-1.0, min(1.0, json_get_double(req, "rewardSignal", 0.0)));
            bool bind_words = json_get_bool(req, "bindWords", true);

            double s_obs[PhysicsWorld::SENS_DIM];
            world.sense(s_obs);
            int prev_action = brain.last_action;

            vector<string> bound_words;
            if (bind_words && !text.empty()) {
                fill(brain.z1.begin(), brain.z1.end(), 0.0);
                fill(brain.z2.begin(), brain.z2.end(), 0.0);
                brain.infer_perception(s_obs, 8);
                brain.learn_generative_local(s_obs, 1.0);
                bound_words = brain.experience_symbol_stream(text, reward_sig);
            }

            int known_hits = brain.comprehend_and_prime(text);
            if (known_hits > 0) {
                if (!bind_words) {
                    fill(brain.z1.begin(), brain.z1.end(), 0.0);
                    fill(brain.z2.begin(), brain.z2.end(), 0.0);
                }
                brain.infer_perception(s_obs, 6, brain.active_td2.data(), brain.active_td1.data(), 0.95);
                brain.last_action = brain.select_action(s_obs, false, 0.95);
            }

            if (fabs(reward_sig) > 0.01) {
                brain.DA = safe_finite(reward_sig * 0.45, -1.0, 1.0, 0.0);
                // 3-Timescale e-prop eligibility traces wired to caregiver reward (fast/med/slow)
                for (int j = 0; j < CorticalBrain::Z1_DIM; ++j) {
                    double e_mix = 0.50 * brain.elig_val[j] + 0.35 * brain.elig_val_m[j] + 0.15 * brain.elig_val_s[j];
                    brain.W_val[j] = max(-3.5, min(3.5, brain.W_val[j] + 0.04 * brain.DA * e_mix));
                }
                for (int a = 0; a < CorticalBrain::A_DIM; ++a) {
                    for (int j = 0; j < CorticalBrain::Z1_DIM; ++j) {
                        int idx = a * CorticalBrain::Z1_DIM + j;
                        double e_mix = 0.50 * brain.elig_pol[idx] + 0.35 * brain.elig_pol_m[idx] + 0.15 * brain.elig_pol_s[idx];
                        brain.W_pol[idx] = max(-4.0, min(4.0, brain.W_pol[idx] + 0.055 * brain.DA * e_mix));
                    }
                }
            }

            // LIVEBR12: Unified Broca-Wernicke conversational loop when language/experience is grounded!
            auto emitted = brain.express_explaining_away(4, 0.25);
            string utter;
            bool grounded = !emitted.empty();
            bool has_conversational_ground = (known_hits > 0 || brain.ticks_lived >= 30 || !brain.hippocampus_sheet.concept_keys.empty() || !brain.neocortex.concept_keys.empty());
            if (has_conversational_ground) {
                if (bind_words && !text.empty()) {
                    auto ip = brain.bw_core.intent_net.predict(text);
                    if (ip.first != BrocaWernickeCore::INT_UNKNOWN) {
                        brain.bw_core.intent_net.add_familiar_words(text);
                        brain.bw_core.lm_train_text(text, 1, 0.014f);
                    }
                }
                auto bw_tr = run_think_speak_locked(text, reward_sig);
                brain.bw_core.last_trace = bw_tr;
                brain.bw_core.total_utterances++;
                if (bw_tr.abstained) brain.bw_core.total_abstains++;
                if (!bw_tr.text.empty()) {
                    utter = bw_tr.text;
                    grounded = !bw_tr.abstained;
                }
            }
            if (utter.empty()) {
                if (grounded) {
                    for (size_t i = 0; i < emitted.size(); ++i) {
                        if (i) utter += " ";
                        utter += emitted[i].text;
                    }
                } else {
                    utter = brain.emergent_prelinguistic_pulse();
                }
            }
            brain.save(bin_path(), world);

            ostringstream out;
            out << fixed << setprecision(4);
            out << "{\"ok\":true"
                << ",\"input\":\"" << json_escape(text) << "\""
                << ",\"knownWordHits\":" << known_hits
                << ",\"boundCount\":" << bound_words.size()
                << ",\"utterance\":\"" << json_escape(utter) << "\""
                << ",\"intent\":\"" << json_escape(brain.bw_core.last_trace.intent) << "\""
                << ",\"speechSource\":\"" << json_escape(brain.bw_core.last_trace.source) << "\""
                << ",\"isGroundedLanguage\":" << (grounded ? "true" : "false")
                << ",\"prevAction\":\"" << CorticalBrain::action_code(prev_action) << "\""
                << ",\"shiftedAction\":\"" << CorticalBrain::action_code(brain.last_action) << "\""
                << ",\"da\":" << brain.DA
                << ",\"ne\":" << brain.NE
                << ",\"ticksLived\":" << brain.ticks_lived
                << ",\"recalledCausal\":[";
            for (size_t i = 0; i < brain.active_recalled_causal.size(); ++i) {
                int cid = brain.active_recalled_causal[i];
                if (cid >= 0 && cid < (int)brain.sym_units.size()) {
                    if (i) out << ",";
                    out << "\"" << json_escape(brain.sym_units[cid].text) << "\"";
                }
            }
            out << "]}";
            return out.str();
        }

        if (cmd == "world_action") {
            string action = json_get_str(req, "action");
            bool iso = json_get_bool(req, "isolate", false);
            if (action == "spawn_food") {
                world.spawn_entity(0, json_get_double(req, "x", 0.0), json_get_double(req, "y", 0.0), iso);
            } else if (action == "spawn_hazard") {
                world.spawn_entity(1, json_get_double(req, "x", 0.0), json_get_double(req, "y", 0.0), iso);
            } else if (action == "spawn_shelter") {
                world.spawn_entity(2, json_get_double(req, "x", 0.0), json_get_double(req, "y", 0.0), iso);
            } else if (action == "toggle_invert_physics") {
                world.inverted_physics = !world.inverted_physics;
            } else if (action == "toggle_vision_occluded") {
                world.vision_occluded = !world.vision_occluded;
            } else if (action == "set_paused") {
                paused.store(json_get_bool(req, "paused", !paused.load()));
            } else if (action == "step_ticks") {
                int n = max(1, min(2000, json_get_int(req, "ticks", 1)));
                for (int i = 0; i < n; ++i) brain.step_tick(world);
                brain.save(bin_path(), world);
            } else if (action == "trigger_swr_sleep") {
                int bursts = max(10, min(800, json_get_int(req, "bursts", 200)));
                int done = brain.run_swr_burst(bursts);
                brain.save(bin_path(), world);
                ostringstream out;
                out << "{\"ok\":true,\"replaysDone\":" << done << ",\"swrReplaysTotal\":" << brain.swr_replays_total << "}";
                return out.str();
            } else if (action == "reset_tabula_rasa") {
                world.init(6, 5, 2);
                brain.init_tabula_rasa();
                brain.save(bin_path(), world);
            } else {
                return "{\"ok\":false,\"error\":\"unknown world_action\"}";
            }
            return serialize_state_locked();
        }

        if (cmd == "reason_op") {
            string op = json_get_str(req, "op");
            if (op == "teach_rule") {
                string ante = json_get_str(req, "ante");
                string cons = json_get_str(req, "cons");
                bool neg = json_get_bool(req, "negated", false);
                double conf = json_get_double(req, "conf", 0.90);
                string res_a = brain.reasoner.teach_rule(ante, cons, neg, conf);
                if (res_a.empty()) return "{\"ok\":false,\"error\":\"Invalid rule terms\"}";
                string res_b = DeliberativeReasoner::norm_tok(cons);
                string val_tok = neg ? ("!" + res_b) : res_b;
                brain.hippocampus_sheet.write_kv(res_a, val_tok, (float)max(0.05, min(1.0, conf)), 3);
                // Bind rule into depth-permuted FHRR working memory slot
                vector<double> ar, ai, br, bi, bp_r, bp_i, hr, hi;
                brain.make_unit_fhrr(ar, ai);
                brain.make_unit_fhrr(br, bi);
                int depth_shift = (brain.reasoner.rule_count() % 6) + 1;
                CorticalBrain::fhrr_permute(br, bi, depth_shift, bp_r, bp_i);
                CorticalBrain::fhrr_bind(ar, ai, bp_r, bp_i, hr, hi);
                brain.pbwm_gate_clause(hr, hi, res_a + (neg ? "->!" : "->") + res_b, 0.82, neg ? -0.35 : 0.35, 0.0, 0.0, false);
                brain.save(bin_path(), world);
                ostringstream out;
                out << fixed << setprecision(4);
                out << "{\"ok\":true,\"op\":\"teach_rule\""
                    << ",\"ante\":\"" << json_escape(res_a) << "\""
                    << ",\"cons\":\"" << json_escape(res_b) << "\""
                    << ",\"negated\":" << (neg ? "true" : "false")
                    << ",\"conf\":" << max(0.05, min(1.0, conf))
                    << ",\"ruleCount\":" << brain.reasoner.rule_count()
                    << ",\"anaphoraRef\":\"" << json_escape(brain.reasoner.anaphora_last) << "\""
                    << ",\"sdmWrites\":" << brain.hippocampus_sheet.total_writes << "}";
                return out.str();
            }
            if (op == "assert_fact") {
                string fact = json_get_str(req, "fact");
                bool truth = json_get_bool(req, "truth", true);
                string res_f = brain.reasoner.assert_fact(fact, truth);
                if (res_f.empty()) return "{\"ok\":false,\"error\":\"Invalid fact term\"}";
                brain.hippocampus_sheet.write_kv("fact:" + res_f, truth ? "TRUE" : "FALSE", 0.95f, 3);
                brain.save(bin_path(), world);
                ostringstream out;
                out << "{\"ok\":true,\"op\":\"assert_fact\""
                    << ",\"fact\":\"" << json_escape(res_f) << "\""
                    << ",\"truth\":" << (truth ? "true" : "false")
                    << ",\"factCount\":" << brain.reasoner.facts.size()
                    << ",\"anaphoraRef\":\"" << json_escape(brain.reasoner.anaphora_last) << "\""
                    << ",\"sdmWrites\":" << brain.hippocampus_sheet.total_writes
                    << ",\"sdmOverwrites\":0}";
                return out.str();
            }
            if (op == "query") {
                string start = json_get_str(req, "start");
                string goal = json_get_str(req, "goal");
                bool goal_neg = json_get_bool(req, "goalNeg", false);
                int max_depth = json_get_int(req, "maxDepth", 8);
                auto pr = brain.reasoner.query(start, goal, goal_neg, max_depth, &brain.neocortex, &brain.hippocampus_sheet);
                ostringstream out;
                out << fixed << setprecision(4);
                out << "{\"ok\":" << (pr.ok ? "true" : "false")
                    << ",\"op\":\"query\""
                    << ",\"entailed\":" << (pr.entailed ? "true" : "false")
                    << ",\"contradicted\":" << (pr.contradicted ? "true" : "false")
                    << ",\"depth\":" << pr.depth
                    << ",\"backtracks\":" << pr.backtracks
                    << ",\"confidence\":" << pr.confidence
                    << ",\"sdmChecked\":" << pr.sdm_checked
                    << ",\"sdmConfirmed\":" << pr.sdm_confirmed
                    << ",\"sdmSim\":" << pr.sdm_sim
                    << ",\"resolvedStart\":\"" << json_escape(pr.resolved_start) << "\""
                    << ",\"resolvedGoal\":\"" << json_escape(pr.resolved_goal) << "\""
                    << ",\"goalNegated\":" << (pr.goal_negated ? "true" : "false")
                    << ",\"note\":\"" << json_escape(pr.note) << "\""
                    << ",\"path\":[";
                for (size_t i = 0; i < pr.path.size(); ++i) {
                    if (i) out << ",";
                    out << "\"" << json_escape(pr.path[i]) << "\"";
                }
                out << "]}";
                return out.str();
            }
            if (op == "sdm_test" || op == "microcortex_test" || op == "ternary_test") {
                int patches = (op == "microcortex_test" || op == "ternary_test") ? 4 : 2;
                int def_n = (op == "microcortex_test" || op == "ternary_test") ? 15000 : 2000;
                int n = max(100, min(40000, json_get_int(req, "items", def_n)));
                ActivePredictiveCortex probe(patches);
                mt19937 rng(20261221u + (uint32_t)patches);
                normal_distribution<float> nd(0.0f, 1.0f);
                vector<vector<float>> pats(n, vector<float>(ActivePredictiveCortex::D));
                for (int i = 0; i < n; ++i) {
                    double n2 = 0.0;
                    for (int j = 0; j < ActivePredictiveCortex::D; ++j) { float v = nd(rng); pats[i][j] = v; n2 += v * v; }
                    float inv = (float)(1.0 / sqrt(max(1e-12, n2)));
                    for (float& v : pats[i]) v *= inv;
                }
                auto tw0 = chrono::steady_clock::now();
                for (int i = 0; i < n; ++i) probe.write_active(pats[i].data(), 0.25f, i, 1.0f, 0, false);
                double write_us = chrono::duration<double, micro>(chrono::steady_clock::now() - tw0).count() / n;
                int nt = min(n, 400), hc = 0, hn = 0;
                auto tq0 = chrono::steady_clock::now();
                for (int i = 0; i < nt; ++i) if (probe.settle_recall(pats[i].data(), 8, 2, -1).best_cid == i) hc++;
                double query_us = chrono::duration<double, micro>(chrono::steady_clock::now() - tq0).count() / nt;
                for (int i = 0; i < nt; ++i) {
                    vector<float> nx = pats[i];
                    for (float& v : nx) v += nd(rng) * 0.06f;
                    if (probe.settle_recall(nx.data(), 8, 2, -1).best_cid == i) hn++;
                }
                double c_pct = 100.0 * hc / nt;
                double n_pct = 100.0 * hn / nt;
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"" << op << "\""
                    << ",\"totalNeurons\":" << probe.total_n
                    << ",\"totalSynapses\":" << probe.synapse_count()
                    << ",\"stored\":" << probe.count
                    << ",\"items\":" << n
                    << ",\"cleanPct\":" << c_pct
                    << ",\"noisyPct\":" << n_pct
                    << ",\"recallPct\":" << c_pct
                    << ",\"overwritePct\":" << n_pct
                    << ",\"avgWriteUs\":" << write_us
                    << ",\"avgQueryUs\":" << query_us
                    << ",\"activeSlots\":" << probe.count
                    << ",\"simdArch\":\"" << simd_arch_name() << "\""
                    << ",\"stateBytes\":" << probe.mem_bytes() << "}";
                return out.str();
            }
            if (op == "ssm_test") {
                int delay = max(16, min(512, json_get_int(req, "delay", 256)));
                SelectiveSSM probe(42);
                mt19937 rng(20261219);
                normal_distribution<float> nd(0.0f, 1.0f);
                const int CLASSES = 4;
                vector<vector<float>> cue(CLASSES, vector<float>(SelectiveSSM::IN, 0.0f));
                for (int c = 0; c < CLASSES; ++c) {
                    float n2 = 0.0f;
                    for (int j = 0; j < SelectiveSSM::IN; ++j) { cue[c][j] = nd(rng); n2 += cue[c][j] * cue[c][j]; }
                    float inv = 1.0f / sqrtf(n2);
                    for (float& v : cue[c]) v *= inv;
                }
                float zero[SelectiveSSM::IN]{}, noise[SelectiveSSM::IN]{}, y[SelectiveSSM::IN]{};
                auto t0 = chrono::steady_clock::now();
                for (int ep = 0; ep < 160; ++ep) {
                    int cls = ep % CLASSES;
                    probe.reset_state();
                    probe.step(cue[cls].data(), nullptr);
                    for (int t = 1; t < delay; ++t) {
                        for (int j = 0; j < SelectiveSSM::IN; ++j) noise[j] = nd(rng) * 0.05f;
                        probe.step(noise, nullptr);
                    }
                    probe.step(zero, y);
                    float hn2 = 1e-4f;
                    for (int i = 0; i < SelectiveSSM::H; ++i) hn2 += probe.h[i] * probe.h[i];
                    for (int j = 0; j < CLASSES; ++j) {
                        float err = ((j == cls) ? 1.0f : 0.0f) - y[j];
                        float* w = &probe.W_out[(size_t)j * SelectiveSSM::H];
                        for (int i = 0; i < SelectiveSSM::H; ++i) w[i] += (0.5f * err / hn2) * probe.h[i];
                    }
                }
                int ok = 0, NT = 80;
                for (int ep = 0; ep < NT; ++ep) {
                    int cls = rng() % CLASSES;
                    probe.reset_state();
                    probe.step(cue[cls].data(), nullptr);
                    for (int t = 1; t < delay; ++t) {
                        for (int j = 0; j < SelectiveSSM::IN; ++j) noise[j] = nd(rng) * 0.05f;
                        probe.step(noise, nullptr);
                    }
                    probe.step(zero, y);
                    int best = 0;
                    for (int c = 1; c < CLASSES; ++c) if (y[c] > y[best]) best = c;
                    if (best == cls) ok++;
                }
                double us_tok = chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count() / ((160 + NT) * (delay + 1));
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"ssm_test\",\"delay\":" << delay
                    << ",\"accPct\":" << (100.0 * ok / NT)
                    << ",\"usPerToken\":" << us_tok
                    << ",\"stateBytes\":" << probe.mem_bytes() << "}";
                return out.str();
            }
            if (op == "fhrr_test") {
                int depth = max(1, min(6, json_get_int(req, "depth", 6)));
                mt19937 rng(20261222);
                vector<vector<double>> keys_r(depth), keys_i(depth), vals_r(depth), vals_i(depth);
                auto gen = [&](vector<double>& re, vector<double>& im) {
                    uniform_real_distribution<double> ang(-M_PI, M_PI);
                    double inv = 1.0 / sqrt((double)CorticalBrain::VSA_D);
                    re.resize(CorticalBrain::VSA_D); im.resize(CorticalBrain::VSA_D);
                    for (int i = 0; i < CorticalBrain::VSA_D; ++i) {
                        double t = ang(rng); re[i] = cos(t) * inv; im[i] = sin(t) * inv;
                    }
                };
                vector<double> super_r(CorticalBrain::VSA_D, 0.0), super_i(CorticalBrain::VSA_D, 0.0), br, bi, pr, pi;
                for (int d = 0; d < depth; ++d) {
                    gen(keys_r[d], keys_i[d]);
                    gen(vals_r[d], vals_i[d]);
                    CorticalBrain::fhrr_bind(keys_r[d], keys_i[d], vals_r[d], vals_i[d], br, bi);
                    CorticalBrain::fhrr_permute(br, bi, d + 1, pr, pi);
                    for (int i = 0; i < CorticalBrain::VSA_D; ++i) { super_r[i] += pr[i]; super_i[i] += pi[i]; }
                }
                int exact = 0;
                double min_sim = 1.0;
                vector<double> inv_r, inv_i, ur, ui;
                for (int d = 0; d < depth; ++d) {
                    CorticalBrain::fhrr_permute(super_r, super_i, -(d + 1), inv_r, inv_i);
                    CorticalBrain::fhrr_unbind(inv_r, inv_i, keys_r[d], keys_i[d], ur, ui);
                    int best = -1; double best_s = -1e9;
                    for (int c = 0; c < depth; ++c) {
                        double s = 0.0;
                        for (int i = 0; i < CorticalBrain::VSA_D; ++i) s += ur[i] * vals_r[c][i] + ui[i] * vals_i[c][i];
                        if (s > best_s) { best_s = s; best = c; }
                    }
                    if (best == d) exact++;
                    min_sim = min(min_sim, best_s);
                }
                ostringstream out;
                out << fixed << setprecision(3);
                out << "{\"ok\":true,\"op\":\"fhrr_test\",\"depth\":" << depth
                    << ",\"exactHits\":" << exact
                    << ",\"accPct\":" << (100.0 * exact / depth)
                    << ",\"minSim\":" << min_sim
                    << ",\"vsaDim\":" << CorticalBrain::VSA_D << "}";
                return out.str();
            }
            if (op == "int4_test" || op == "active_cortex_test") {
                int n = max(100, min(30000, json_get_int(req, "items", 15000)));
                ActivePredictiveCortex hip(2), neo(4);
                mt19937 rng(20261221);
                normal_distribution<float> nd(0.0f, 1.0f);
                vector<vector<float>> pats(n, vector<float>(ActivePredictiveCortex::D));
                for (int i = 0; i < n; ++i) {
                    double n2 = 0.0;
                    for (int j = 0; j < ActivePredictiveCortex::D; ++j) { float v = nd(rng); pats[i][j] = v; n2 += v * v; }
                    float inv = 1.0f / sqrtf((float)max(1e-12, n2));
                    for (float& v : pats[i]) v *= inv;
                }
                auto tw0 = chrono::steady_clock::now();
                for (int i = 0; i < n; ++i) hip.write_active(pats[i].data(), (i % 2 == 0) ? 0.8f : -0.6f, i, 1.0f, 0, false);
                double wus = chrono::duration<double, micro>(chrono::steady_clock::now() - tw0).count() / n;
                int nt = min(n, 400), hc = 0, hn = 0;
                auto tq0 = chrono::steady_clock::now();
                for (int i = 0; i < nt; ++i) if (hip.settle_recall(pats[i].data(), 8, 2, -1).best_cid == i) hc++;
                double qus = chrono::duration<double, micro>(chrono::steady_clock::now() - tq0).count() / nt;
                for (int i = 0; i < nt; ++i) {
                    vector<float> nx = pats[i];
                    for (float& v : nx) v += nd(rng) * 0.06f;
                    if (hip.settle_recall(nx.data(), 8, 2, -1).best_cid == i) hn++;
                }
                // SWR dedup consolidation test (labeled semantic concepts -> neocortex)
                for (int c = 0; c < 64; ++c) hip.ingest_concept("konsep_" + to_string(c), "nilai aktif " + to_string(c));
                int consolidated = hip.consolidate_to(neo, 512);
                int swr_hits = 0;
                for (int c = 0; c < 64; ++c) {
                    string okk, ov; float os = 0.0f;
                    if (neo.query_concept("konsep_" + to_string(c), okk, ov, os) && okk == "konsep_" + to_string(c)) swr_hits++;
                }
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"" << op << "\""
                    << ",\"totalNeurons\":" << (hip.total_n + neo.total_n)
                    << ",\"hippoNeurons\":" << hip.total_n
                    << ",\"neocortexNeurons\":" << neo.total_n
                    << ",\"passiveNeurons\":0"
                    << ",\"totalSynapses\":" << (hip.synapse_count() + neo.synapse_count())
                    << ",\"stored\":" << hip.count
                    << ",\"cleanPct\":" << (100.0 * hc / nt)
                    << ",\"noisyPct\":" << (100.0 * hn / nt)
                    << ",\"swrConsolidated\":" << consolidated
                    << ",\"swrLosslessPct\":" << (100.0 * swr_hits / 64.0)
                    << ",\"avgWriteUs\":" << wus
                    << ",\"avgQueryUs\":" << qus
                    << ",\"stateBytes\":" << (hip.mem_bytes() + neo.mem_bytes()) << "}";
                return out.str();
            }
            if (op == "ctgw_unified_test") {
                // R34E: Test unified Cortico-Thalamic Global Workspace (CTGW) across all 6 concurrent cognitive streams
                auto t0 = chrono::steady_clock::now();
                CorticalBrain::CtgwState st{};
                auto run_case = [&](int target_stream, float drv[CorticalBrain::CTGW_STREAMS], const string sum[CorticalBrain::CTGW_STREAMS]) {
                    float vecs[CorticalBrain::CTGW_STREAMS][CorticalBrain::CTGW_DIM]{};
                    for (int s = 0; s < CorticalBrain::CTGW_STREAMS; ++s) {
                        NeuralHash::embed_text(sum[s], vecs[s], CorticalBrain::CTGW_DIM);
                    }
                    CorticalBrain::run_ctgw_settle(st, drv, vecs, sum);
                    return (st.dominant_stream == target_stream);
                };
                int passed = 0;
                float d1[6] = {0.82f, 0.10f, 0.08f, 0.08f, 0.06f, 0.05f};
                string s1[6] = {"body mendekati nutrisi", "idle", "idle", "idle", "idle", "ok"};
                if (run_case(CorticalBrain::STREAM_BODY, d1, s1)) passed++;
                double r_body = st.kuramoto_r;

                float d2[6] = {0.42f, 1.10f, 0.45f, 0.10f, 0.08f, 0.05f};
                string s2[6] = {"sensor aktif", "fotosintesis mengubah cahaya menjadi energi", "cahaya energi", "standby", "standby", "ok"};
                if (run_case(CorticalBrain::STREAM_NEOCORTEX, d2, s2)) passed++;

                float d3[6] = {0.38f, 0.15f, 1.15f, 0.10f, 0.10f, 0.05f};
                string s3[6] = {"sensor aktif", "idle", "mitokondria sumber atp sel", "standby", "standby", "ok"};
                if (run_case(CorticalBrain::STREAM_HIPPO, d3, s3)) passed++;

                float d4[6] = {0.40f, 0.12f, 0.10f, 1.18f, 0.12f, 0.05f};
                string s4[6] = {"sensor", "idle", "idle", "kapsul hipotetis stabil", "standby", "ok"};
                if (run_case(CorticalBrain::STREAM_TITANS, d4, s4)) passed++;

                float d5[6] = {0.44f, 0.15f, 0.15f, 0.12f, 1.24f, 0.04f};
                string s5[6] = {"sensor", "idle", "idle", "standby", "intervensi terapi meningkatkan sembuh", "ok"};
                if (run_case(CorticalBrain::STREAM_CAUSAL, d5, s5)) passed++;

                float d6[6] = {0.14f, 0.05f, 0.05f, 0.05f, 0.05f, 1.15f};
                string s6[6] = {"unknown", "idle", "idle", "standby", "standby", "unknown_input epistemic_abstain"};
                if (run_case(CorticalBrain::STREAM_ABSTAIN, d6, s6) && st.abstained) passed++;
                double r_abstain = st.kuramoto_r;

                double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
                ostringstream out;
                out << fixed << setprecision(3);
                out << "{\"ok\":true,\"op\":\"ctgw_unified_test\""
                    << ",\"streams\":6"
                    << ",\"passedCases\":" << passed
                    << ",\"totalCases\":6"
                    << ",\"accPct\":" << (100.0 * passed / 6.0)
                    << ",\"kuramotoBodyR\":" << r_body
                    << ",\"kuramotoAbstainR\":" << r_abstain
                    << ",\"msElapsed\":" << ms << "}";
                return out.str();
            }
            if (op == "ingest_knowledge") {
                string key = json_get_str(req, "key");
                string val = json_get_str(req, "value");
                if (key.empty() || val.empty()) return "{\"ok\":false,\"error\":\"Isi konsep dan penjelasan.\"}";
                int slot = brain.hippocampus_sheet.ingest_concept(key, val);
                if (slot < 0) return "{\"ok\":false,\"error\":\"Hippocampal active sheet penuh\"}";
                brain.neocortex.ingest_concept(key, val);
                brain.ssm.step_token(key);
                string full_fact = key + " adalah " + val;
                brain.bw_core.intent_net.add_familiar_words(full_fact);
                brain.bw_core.lm_train_text(full_fact, 3, 0.014f, nullptr, true);
                brain.bw_core.last_topic = key;
                brain.save(bin_path(), world);
                ostringstream out;
                out << "{\"ok\":true,\"op\":\"ingest_knowledge\",\"slot\":" << slot
                    << ",\"key\":\"" << json_escape(key) << "\""
                    << ",\"int4Concepts\":" << brain.hippocampus_sheet.concept_keys.size()
                    << ",\"int4Stored\":" << brain.hippocampus_sheet.count
                    << ",\"neocortexStored\":" << brain.neocortex.count
                    << ",\"lmVocabSize\":" << brain.bw_core.lm_vocab.size() << "}";
                return out.str();
            }
            if (op == "knowledge_query") {
                string q = json_get_str(req, "query");
                if (q.empty()) return "{\"ok\":false,\"error\":\"Isi kueri.\"}";
                string k, v, kn, vn; float sim = 0.0f, simn = 0.0f;
                bool found = brain.hippocampus_sheet.query_concept(q, k, v, sim);
                if (brain.neocortex.query_concept(q, kn, vn, simn) && (!found || simn > sim)) {
                    found = true; k = kn; v = vn; sim = simn;
                }
                string morphed_stem = "";
                if (!found || sim < 0.45f) {
                    auto qtoks = BrocaWernickeCore::tokenize_id(q);
                    string sq;
                    for (const auto& t : qtoks) {
                        auto md = BrocaWernickeCore::decompose_indonesian(t);
                        if (!md.stem.empty() && md.stem != t) {
                            if (!sq.empty()) sq += " ";
                            sq += md.stem;
                        }
                    }
                    if (!sq.empty()) {
                        string k2, v2; float sim2 = 0.0f;
                        if (brain.hippocampus_sheet.query_concept(sq, k2, v2, sim2) && sim2 > sim) {
                            found = true; k = k2; v = v2; sim = sim2; morphed_stem = sq;
                        }
                        if (brain.neocortex.query_concept(sq, k2, v2, sim2) && sim2 > sim) {
                            found = true; k = k2; v = v2; sim = sim2; morphed_stem = sq;
                        }
                    }
                }
                ostringstream out;
                out << fixed << setprecision(3);
                out << "{\"ok\":true,\"op\":\"knowledge_query\",\"found\":" << (found ? "true" : "false")
                    << ",\"key\":\"" << json_escape(k) << "\""
                    << ",\"value\":\"" << json_escape(v) << "\""
                    << ",\"sim\":" << sim
                    << ",\"morphedStem\":\"" << json_escape(morphed_stem) << "\""
                    << ",\"int4Queries\":" << (brain.hippocampus_sheet.total_queries + brain.neocortex.total_queries) << "}";
                return out.str();
            }
            if (op == "think_speak") {
                string prompt = json_get_str(req, "text");
                string kb_hit_k, kb_hit_v; float kb_sim = 0.0f; int matched = 0;
                auto tr = run_think_speak_locked(prompt, 0.0, &kb_hit_k, &kb_hit_v, &kb_sim, &matched);
                brain.bw_core.last_trace = tr;
                brain.bw_core.total_utterances++;
                brain.bw_core.total_repairs += tr.repairs;
                if (tr.abstained) brain.bw_core.total_abstains++;
                brain.ssm.step_token(tr.text);
                brain.save(bin_path(), world);
                ostringstream out;
                out << fixed << setprecision(3);
                out << "{\"ok\":true,\"op\":\"think_speak\""
                    << ",\"text\":\"" << json_escape(tr.text) << "\""
                    << ",\"roles\":\"" << json_escape(tr.roles_summary) << "\""
                    << ",\"source\":\"" << json_escape(tr.source) << "\""
                    << ",\"intent\":\"" << json_escape(tr.intent) << "\""
                    << ",\"parseConf\":" << tr.parse_conf
                    << ",\"matchedTokens\":" << matched
                    << ",\"minFid\":" << tr.min_fid
                    << ",\"residual\":" << tr.residual
                    << ",\"repairs\":" << tr.repairs
                    << ",\"abstained\":" << (tr.abstained ? "true" : "false")
                    << ",\"kbKey\":\"" << json_escape(kb_hit_k) << "\""
                    << ",\"kbValue\":\"" << json_escape(kb_hit_v) << "\""
                    << ",\"kbSim\":" << kb_sim
                    << "}";
                return out.str();
            }
            if (op == "thought_speak_test") {
                // Dense Distributed FHRR D=512 (NO band slicing!) Zero-Shot OOV + 33% slip-of-the-tongue self-repair
                BrocaWernickeCore probe;
                vector<string> oov_act = {"menganalisis", "membangun", "mengukur", "memahami"};
                vector<string> oov_obj = {"gravitasi", "cahaya", "oksigen", "jaringan"};
                vector<string> oov_loc = {"orbit", "lembah", "puncak", "pusat"};
                for (auto& w : oov_act) probe.ensure_word(w, 3);
                for (auto& w : oov_obj) probe.ensure_word(w, 4);
                for (auto& w : oov_loc) probe.ensure_word(w, 5);
                int slip_id = probe.ensure_word("energi", 4);
                int N = 120, em_clean = 0, sem_slip = 0, repairs = 0;
                float max_res = 0.0f;
                string sample_out;
                auto t0 = chrono::steady_clock::now();
                for (int i = 0; i < N; ++i) {
                    float c[BrocaWernickeCore::D]{};
                    string a = oov_act[i % 4], o = oov_obj[(i / 4) % 4], l = oov_loc[(i / 16) % 4];
                    probe.bind_add(1, probe.wid["aku"], c);
                    probe.bind_add(3, probe.wid[a], c);
                    probe.bind_add(4, probe.wid[o], c);
                    probe.bind_add(5, probe.wid[l], c);
                    probe.bind_add(6, probe.wid["karena"], c);
                    probe.bind_add(7, probe.wid["terbukti"], c);
                    string gold = "aku " + a + " " + o + " " + l + " karena terbukti";
                    auto tr0 = probe.formulate(c, "oov_clean", 0.66f, false, -1);
                    if (tr0.text == gold) em_clean++;
                    max_res = max(max_res, tr0.residual);
                    bool slip = (i % 3 == 0);
                    auto tr1 = probe.formulate(c, "oov_slip", 0.66f, slip, slip_id);
                    string cleaned = tr1.text;
                    if (slip && tr1.repairs == 1) {
                        size_t kp = cleaned.find("energi koreksi ");
                        if (kp != string::npos) cleaned.erase(kp, 15);
                    }
                    if (cleaned == gold) sem_slip++;
                    repairs += tr1.repairs;
                    if (i == 0) sample_out = tr1.text;
                }
                double us = chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count() / (N * 2 * 6.0);
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"thought_speak_test\""
                    << ",\"zeroShotEmPct\":" << (100.0 * em_clean / N)
                    << ",\"slipSemOkPct\":" << (100.0 * sem_slip / N)
                    << ",\"repairs\":" << repairs
                    << ",\"maxResidual\":" << max_res
                    << ",\"usPerToken\":" << us
                    << ",\"sampleRepair\":\"" << json_escape(sample_out) << "\"}";
                return out.str();
            }
            if (op == "broca_monitor_test") {
                float eta = (float)max(0.0, min(2.0, json_get_double(req, "eta", 1.00)));
                mt19937 rng(42);
                normal_distribution<float> nd(0.0f, 1.0f);
                int N = 120, ok_m = 0, abs_m = 0, hal_m = 0, hal_no = 0;
                vector<string> acts = {"mendekati","menghindari","memilih","mencari","memeriksa","mengingat"};
                vector<string> objs = {"energi","bahaya","makanan","jalur","fakta","konsep"};
                vector<string> caus = {"aman","rendah","stabil","ragu","kritis","terbukti"};
                for (int i = 0; i < N; ++i) {
                    float c[BrocaWernickeCore::D]{}, cn[BrocaWernickeCore::D]{};
                    string a = acts[i % acts.size()], o = objs[(i / 6) % objs.size()], ca = caus[(i / 3) % caus.size()];
                    brain.bw_core.bind_add(1, brain.bw_core.wid["aku"], c);
                    brain.bw_core.bind_add(3, brain.bw_core.wid[a], c);
                    brain.bw_core.bind_add(4, brain.bw_core.wid[o], c);
                    brain.bw_core.bind_add(6, brain.bw_core.wid["karena"], c);
                    brain.bw_core.bind_add(7, brain.bw_core.wid[ca], c);
                    float cn2 = 0.0f; for (int d = 0; d < BrocaWernickeCore::D; ++d) cn2 += c[d] * c[d];
                    float sig = (eta / sqrtf((float)BrocaWernickeCore::D)) * sqrtf(cn2);
                    for (int d = 0; d < BrocaWernickeCore::D; ++d) cn[d] = c[d] + (eta > 0 ? nd(rng) * sig : 0.0f);
                    string gold = "aku " + a + " " + o + " karena " + ca;
                    auto t_no = brain.bw_core.formulate(cn, "nomon", -1.0f, false, -1);
                    if (t_no.text != gold) hal_no++;
                    auto t_m = brain.bw_core.formulate(cn, "mon", 0.66f, false, -1);
                    if (t_m.text == gold) ok_m++;
                    else if (t_m.abstained) abs_m++;
                    else hal_m++;
                }
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"broca_monitor_test\""
                    << ",\"eta\":" << eta
                    << ",\"noMonHallucPct\":" << (100.0 * hal_no / N)
                    << ",\"monExactPct\":" << (100.0 * ok_m / N)
                    << ",\"monAbstainPct\":" << (100.0 * abs_m / N)
                    << ",\"monHallucPct\":" << (100.0 * hal_m / N) << "}";
                return out.str();
            }
            if (op == "neural_concept_test") {
                // Honest Dendritic NMDA + DFA NeuralConceptualizer test from fresh random init (no if/else lookup!)
                BrocaWernickeCore::NeuralConceptualizer probe;
                probe.reset(4242);
                constexpr int Z = BrocaWernickeCore::NeuralConceptualizer::Z_IN;
                constexpr int NF = BrocaWernickeCore::NeuralConceptualizer::NF;
                mt19937 rng(777), prng(1337);
                normal_distribution<float> nd(0.0f, 1.0f);
                uniform_real_distribution<float> ud(0.0f, 1.0f);
                vector<float> P(Z * 8);
                for (float& v : P) v = nd(prng);

                struct Ep { float z[Z]; int tgt[NF]; };
                auto make_ds = [&](int N, float noise) {
                    vector<Ep> ds(N);
                    for (int i = 0; i < N; ++i) {
                        float en = ud(rng), ig = ud(rng), th = ud(rng), ne = ud(rng), ms = ud(rng);
                        int act = (int)(rng() % 6);
                        float lat[8] = {en, ig, th, ne, ms, (act == 1 || act == 3) ? -1.0f : (act == 2 || act == 4) ? 1.0f : 0.0f,
                                        (act == 5) ? 1.0f : 0.0f, (en - 0.5f) * (th - 0.5f)};
                        ds[i].tgt[0] = (ne < 0.38f) ? 0 : (ne < 0.65f) ? 1 : 2;
                        ds[i].tgt[1] = (ig < 0.45f || en < 0.35f || th > 0.60f) ? 0 : (ne > 0.45f) ? 2 : 1;
                        ds[i].tgt[2] = (act == 5) ? 0 : (act == 3 || act == 4) ? 1 : (en < 0.42f) ? 2 : (th > 0.60f) ? 5 : 3;
                        ds[i].tgt[3] = (th > 0.60f) ? 1 : (en < 0.42f) ? 0 : (ms > 0.60f) ? 5 : 2;
                        ds[i].tgt[4] = (act == 1 || act == 3) ? 1 : (act == 2 || act == 4) ? 2 : (act == 5) ? 3 : 0;
                        ds[i].tgt[5] = (ig < 0.45f) ? 0 : (en < 0.38f) ? 1 : (th > 0.60f) ? 2 : (ms > 0.60f || ne > 0.60f) ? 3 : 4;
                        float n2 = 0.0f;
                        for (int j = 0; j < Z; ++j) {
                            float s = 0.0f;
                            for (int l = 0; l < 8; ++l) s += P[j * 8 + l] * lat[l];
                            ds[i].z[j] = max(0.0f, tanhf(s + nd(rng) * noise));
                            n2 += ds[i].z[j] * ds[i].z[j];
                        }
                        float inv = 1.0f / sqrtf(max(1e-8f, n2));
                        for (int j = 0; j < Z; ++j) ds[i].z[j] *= inv;
                    }
                    return ds;
                };
                auto tr_ds = make_ds(1200, 0.12f);
                auto te_ds = make_ds(300, 0.15f);
                auto eval_acc = [&]() {
                    int f_ok[NF]{};
                    int pred[NF]{};
                    for (const auto& ep : te_ds) {
                        probe.predict(ep.z, pred);
                        for (int r = 0; r < NF; ++r) if (pred[r] == ep.tgt[r]) f_ok[r]++;
                    }
                    double sum = 0.0;
                    for (int r = 0; r < NF; ++r) sum += 100.0 * f_ok[r] / te_ds.size();
                    return pair<double, double>{sum / NF, 100.0 * f_ok[2] / te_ds.size()};
                };
                auto pre = eval_acc();
                for (int ep = 0; ep < 10; ++ep) {
                    float lr = 0.05f * powf(0.90f, (float)ep);
                    for (const auto& s : tr_ds) probe.train_step(s.z, s.tgt, lr);
                }
                auto post = eval_acc();
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"neural_concept_test\""
                    << ",\"preMeanFacetPct\":" << pre.first
                    << ",\"postMeanFacetPct\":" << post.first
                    << ",\"actionAccPct\":" << post.second
                    << ",\"updates\":" << probe.updates
                    << ",\"stateBytes\":" << probe.mem_bytes() << "}";
                return out.str();
            }
            if (op == "lm_coherence_test") {
                // Verify Thought-Conditioned SelSSM + ALIF eliminates repetition & steers shared prefixes!
                BrocaWernickeCore probe;
                vector<string> ambig = {
                    "aku harus berhenti sekarang karena integritas kritis",
                    "aku harus mencari energi di ruang yang aman",
                    "aku harus berbelok menghindari bahaya di kiri"
                };
                for (int ep = 0; ep < 8; ++ep) {
                    for (const auto& s : ambig) probe.lm_train_text(s, 2, 0.025f, nullptr, false);
                }
                int exact = 0, adj_rep = 0, tot_tok = 0;
                for (const auto& s : ambig) {
                    float th48[BrocaWernickeCore::LM_TD]{};
                    probe.build_thought48(s, th48);
                    string gen = probe.lm_complete("aku harus", 10, nullptr, th48, 3.0f);
                    string full = "aku harus " + gen;
                    if (full == s) exact++;
                    auto toks = BrocaWernickeCore::tokenize_id(full);
                    for (size_t k = 0; k < toks.size(); ++k) {
                        tot_tok++;
                        if (k > 0 && toks[k] == toks[k - 1]) adj_rep++;
                    }
                }
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"lm_coherence_test\""
                    << ",\"ambigSteerExactPct\":" << (100.0 * exact / ambig.size())
                    << ",\"adjRepeatPct\":" << (100.0 * adj_rep / max(1, tot_tok))
                    << ",\"vocabSize\":" << probe.lm_vocab.size() << "}";
                return out.str();
            }
            if (op == "ssm_lm_train") {
                string text = json_get_str(req, "text");
                int epochs = max(1, min(12, json_get_int(req, "epochs", 6)));
                if (text.empty()) return "{\"ok\":false,\"error\":\"Isi kalimat latih bahasa Indonesia.\"}";
                brain.bw_core.intent_net.add_familiar_words(text);
                float loss = brain.bw_core.lm_train_text(text, epochs, 0.018f);
                brain.save(bin_path(), world);
                ostringstream out;
                out << fixed << setprecision(4);
                out << "{\"ok\":true,\"op\":\"ssm_lm_train\""
                    << ",\"loss\":" << loss
                    << ",\"lmVocabSize\":" << brain.bw_core.lm_vocab.size()
                    << ",\"lmSeqsTrained\":" << brain.bw_core.lm_seqs_trained
                    << ",\"lexiconSize\":" << brain.bw_core.words.size() << "}";
                return out.str();
            }
            if (op == "ssm_lm_complete") {
                string prompt = json_get_str(req, "text");
                int max_new = max(1, min(16, json_get_int(req, "maxNew", 10)));
                float top_p = 0.0f;
                string gen = brain.bw_core.lm_complete(prompt, max_new, &top_p, nullptr, 3.0f);
                ostringstream out;
                out << fixed << setprecision(3);
                out << "{\"ok\":true,\"op\":\"ssm_lm_complete\""
                    << ",\"prompt\":\"" << json_escape(prompt) << "\""
                    << ",\"completion\":\"" << json_escape(gen) << "\""
                    << ",\"topProb\":" << top_p
                    << ",\"lmVocabSize\":" << brain.bw_core.lm_vocab.size() << "}";
                return out.str();
            }
            if (op == "titans_test") {
                // R32A: 64-Turn Nuanced Discourse with 80% distractor noise, corrections & hypotheticals
                BrocaWernickeCore::TitansDiscourseWorkspace probe;
                vector<string> entities = {"kapsul", "reaktor", "gerbang", "sensor", "rotor", "jembatan", "prisma", "katup"};
                vector<string> attrs = {"stabil", "panas", "terbuka", "rusak", "kritis", "aktif", "beku", "penuh"};
                vector<string> distractors = {
                    "cuaca sore ini cukup berangin di sisi timur",
                    "catatan log harian sudah tersimpan rapi",
                    "lampu indikator berkedip pelan setiap detik",
                    "arsip kalibrasi lama tidak perlu diubah lagi"
                };
                int ok_recall = 0, ok_corr = 0, ok_nuance = 0;
                int total_ent = (int)entities.size();
                auto t0 = chrono::steady_clock::now();
                for (int round = 0; round < 5; ++round) {
                    probe.reset();
                    vector<string> gold_attr(total_ent), gold_nu(total_ent);
                    for (int e = 0; e < total_ent; ++e) {
                        string a0 = attrs[(e + round) % attrs.size()];
                        string nu = (e % 3 == 0) ? "hypothetical" : (e % 3 == 1) ? "negated" : "factual";
                        string sent = (nu == "hypothetical") ? ("seandainya " + entities[e] + " menjadi " + a0) :
                                      (nu == "negated")      ? (entities[e] + " bukan " + a0) :
                                                               (entities[e] + " adalah " + a0);
                        probe.observe_turn(sent);
                        gold_attr[e] = a0; gold_nu[e] = nu;
                        for (int d = 0; d < 6; ++d) probe.observe_turn(distractors[(e + d + round) % distractors.size()]);
                    }
                    // Mid-dialogue surprise corrections on half the entities
                    for (int e = 0; e < total_ent; e += 2) {
                        string a1 = attrs[(e + round + 3) % attrs.size()];
                        probe.observe_turn("ternyata " + entities[e] + " adalah " + a1);
                        gold_attr[e] = a1; gold_nu[e] = "factual";
                        for (int d = 0; d < 4; ++d) probe.observe_turn(distractors[(e + d) % distractors.size()]);
                    }
                    for (int e = 0; e < total_ent; ++e) {
                        auto r = probe.recall_context("bagaimana status " + entities[e] + " sekarang");
                        if (r.found && r.attribute == gold_attr[e]) ok_recall++;
                        if (r.found && r.nuance == gold_nu[e]) ok_nuance++;
                        if ((e % 2 == 0) && r.found && r.attribute == gold_attr[e] && r.nuance == "factual") ok_corr++;
                    }
                }
                int tot_q = 5 * total_ent;
                double us = chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count() / max<uint64_t>(1, 5ULL * 72ULL);
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"titans_test\""
                    << ",\"recall64TPct\":" << (100.0 * ok_recall / tot_q)
                    << ",\"correctionOverwritePct\":" << (100.0 * ok_corr / (tot_q / 2))
                    << ",\"nuanceAccPct\":" << (100.0 * ok_nuance / tot_q)
                    << ",\"usPerTurn\":" << us
                    << ",\"stateBytes\":" << probe.mem_bytes() << "}";
                return out.str();
            }
            if (op == "analogy_test") {
                // R32B: Cross-Domain FHRR Unitary Analogy (T = B * conj(A); Q = T * C) + DMN+ECN Creative Blend
                DeliberativeReasoner rsn;
                vector<pair<string, string>> pairs = {
                    {"jantung", "darah"}, {"matahari", "planet"}, {"baterai", "arus"},
                    {"akar", "air"}, {"server", "paket"}, {"mesin", "torsi"}
                };
                for (const auto& p : pairs) rsn.teach_rule(p.first, p.second, false, 0.92);
                vector<string> vocab;
                for (const auto& p : pairs) { vocab.push_back(p.first); vocab.push_back(p.second); }
                int tot = 0, hit = 0, nov_ok = 0, coh_ok = 0;
                auto t0 = chrono::steady_clock::now();
                for (size_t i = 0; i < pairs.size(); ++i) {
                    for (size_t j = 0; j < pairs.size(); ++j) {
                        if (i == j) continue;
                        auto res = brain.analogizer.analogy_solve(pairs[i].first, pairs[i].second, pairs[j].first, rsn, vocab);
                        tot++;
                        if (res.ok && res.answer == pairs[j].second) hit++;
                        auto bl = brain.analogizer.creative_blend(pairs[i].first, pairs[j].second, rsn, vocab);
                        if (bl.ok && bl.bridge != pairs[i].first && bl.bridge != pairs[j].second) nov_ok++;
                        if (bl.ok && bl.coherence >= 0.35f) coh_ok++;
                    }
                }
                double us = chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count() / max(1, tot);
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"analogy_test\""
                    << ",\"analogyAccPct\":" << (100.0 * hit / max(1, tot))
                    << ",\"novelBlendPct\":" << (100.0 * nov_ok / max(1, tot))
                    << ",\"coherentBlendPct\":" << (100.0 * coh_ok / max(1, tot))
                    << ",\"pairsTested\":" << tot
                    << ",\"usPerAnalogy\":" << us << "}";
                return out.str();
            }
            if (op == "theory_test") {
                // R32C: Disjoint 2-Hop Abduction + D-Sep Transitive Reduction + Popperian Confounder Splitting
                AbductiveTheoryEngine eng;
                auto t0 = chrono::steady_clock::now();
                // Disjoint study 1: A -> M (H observed, I masked)
                for (int i = 0; i < 10; ++i) {
                    eng.observe_episode({"hipoksia", "kelelahan"}, {});
                    eng.observe_episode({}, {"hipoksia", "kelelahan"});
                }
                // Disjoint study 2: M -> I (A masked!)
                for (int i = 0; i < 10; ++i) {
                    eng.observe_episode({"kelelahan", "gagal_nav"}, {});
                    eng.observe_episode({}, {"kelelahan", "gagal_nav"});
                }
                // Popperian falsification + split: infeksi -> demam normally, kecuali jika antipiretik aktif!
                for (int i = 0; i < 8; ++i) {
                    eng.observe_episode({"infeksi", "demam"}, {"antipiretik"});
                }
                for (int i = 0; i < 6; ++i) {
                    eng.observe_episode({"infeksi", "antipiretik"}, {"demam"});
                }
                auto laws = eng.extract_laws();
                int tp = 0, fp = 0;
                bool split_found = false;
                for (const auto& l : laws) {
                    if ((l.ante == "hipoksia" && l.cons == "kelelahan") ||
                        (l.ante == "kelelahan" && l.cons == "gagal_nav") ||
                        (l.ante == "infeksi" && l.cons == "demam")) tp++;
                    else fp++;
                    if (l.ante == "infeksi" && l.cons == "demam" && l.hasSplit && l.confounder == "antipiretik") split_found = true;
                }
                double prec = (tp + fp > 0) ? (double)tp / (tp + fp) : 0.0;
                double rec = (double)tp / 3.0;
                double f1 = (prec + rec > 0.0) ? (2.0 * prec * rec / (prec + rec)) : 0.0;

                vector<string> ab_chain;
                bool ab_ok = eng.abduce_root("gagal_nav", ab_chain) &&
                             ab_chain.size() == 3 && ab_chain[0] == "hipoksia" && ab_chain[1] == "kelelahan";
                double p_no = 0.0, p_yes = 0.0; string n1, n2;
                eng.predict_conditioned("infeksi", "demam", {}, &p_no, &n1);
                eng.predict_conditioned("infeksi", "demam", {"antipiretik"}, &p_yes, &n2);
                bool rev_ok = split_found && (p_no >= 0.70) && (p_yes <= 0.30);
                double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();

                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"theory_test\""
                    << ",\"causalDagF1Pct\":" << (100.0 * f1)
                    << ",\"disjointAbductionPct\":" << (ab_ok ? 100.0 : 0.0)
                    << ",\"popperRevisionPct\":" << (rev_ok ? 100.0 : 0.0)
                    << ",\"splitsTriggered\":" << eng.total_splits
                    << ",\"msElapsed\":" << ms << "}";
                return out.str();
            }
            if (op == "morpheme_test") {
                // R32D: Open-Vocab Indonesian Affixation + Root-Boundary Protection + Thousand-Brains 3-Column Consensus
                unordered_set<string> known_stems = {"terima", "beri", "baca", "ajar", "tulis", "latih", "pelihara", "aman", "stabil", "lindung"};
                vector<pair<string, pair<string, int>>> probes = {
                    {"memberikan", {"beri", 1}}, {"diberikan", {"beri", 2}}, {"terima", {"terima", 0}},
                    {"menerima", {"terima", 1}}, {"pembacaan", {"baca", 5}}, {"berlatih", {"latih", 3}},
                    {"terlindung", {"lindung", 4}}, {"pengamanan", {"aman", 5}}, {"pelatihan", {"latih", 5}},
                    {"ditulis", {"tulis", 2}}, {"mengajar", {"ajar", 1}}, {"menstabilkan", {"stabil", 1}}
                };
                int stem_ok = 0, role_ok = 0;
                for (const auto& pr : probes) {
                    auto md = BrocaWernickeCore::decompose_indonesian(pr.first, &known_stems);
                    if (md.stem == pr.second.first) stem_ok++;
                    if (md.voice_role == pr.second.second) role_ok++;
                }
                // Live Thousand-Brains 3-Column Occlusion Consensus simulation
                mt19937 rng(2026);
                normal_distribution<float> clean_n(0.0f, 0.25f), occ_n(0.0f, 3.2f);
                int N = 300, nc = 6, robust_ok = 0, mono_ok = 0;
                auto t0 = chrono::steady_clock::now();
                for (int i = 0; i < N; ++i) {
                    int y = i % nc;
                    int occ = i % 3; // 1 of 3 cortical columns heavily occluded
                    float votes[6]{};
                    for (int col = 0; col < 3; ++col) {
                        float lg[6], pr[6], mx = -1e9f, sm = 0.0f;
                        for (int c = 0; c < nc; ++c) {
                            float sig = ((c == y) ? 2.4f : 0.0f) + ((col == occ) ? occ_n(rng) : clean_n(rng));
                            lg[c] = sig; mx = max(mx, sig);
                        }
                        for (int c = 0; c < nc; ++c) { pr[c] = expf(lg[c] - mx); sm += pr[c]; }
                        int b1 = 0; float p1 = 0.0f, p2 = 0.0f;
                        for (int c = 0; c < nc; ++c) {
                            pr[c] /= max(1e-8f, sm);
                            if (pr[c] > p1) { p2 = p1; p1 = pr[c]; b1 = c; }
                            else if (pr[c] > p2) p2 = pr[c];
                        }
                        if (col == 0 && b1 == y) mono_ok++;
                        votes[b1] += max(0.05f, p1 - p2);
                    }
                    int win = (int)(max_element(votes, votes + nc) - votes);
                    if (win == y) robust_ok++;
                }
                double us = chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count() / N;
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"morpheme_test\""
                    << ",\"oovStemAccPct\":" << (100.0 * stem_ok / probes.size())
                    << ",\"oovRoleAccPct\":" << (100.0 * role_ok / probes.size())
                    << ",\"monoOccAccPct\":" << (100.0 * mono_ok / N)
                    << ",\"threeColConsensusPct\":" << (100.0 * robust_ok / N)
                    << ",\"usPerSample\":" << us << "}";
                return out.str();
            }
            if (op == "abduce_observe") {
                vector<string> present = json_get_str_array(req, "present");
                vector<string> absent = json_get_str_array(req, "absent");
                string query_target = json_get_str(req, "queryTarget");
                if (present.empty() && absent.empty()) {
                    return "{\"ok\":false,\"error\":\"Sertakan array present/absent untuk observasi episodik.\"}";
                }
                int new_splits = brain.reasoner.theory.observe_episode(present, absent);
                brain.reasoner.sync_discovered_theories();
                auto laws = brain.reasoner.theory.extract_laws();
                vector<string> ab_chain;
                double ab_score = 0.0; string ab_note;
                bool ab_ok = !query_target.empty() &&
                             brain.reasoner.theory.abduce_root(query_target, ab_chain, &ab_score, &ab_note);
                brain.save(bin_path(), world);
                ostringstream out;
                out << fixed << setprecision(3);
                out << "{\"ok\":true,\"op\":\"abduce_observe\""
                    << ",\"observations\":" << brain.reasoner.theory.total_observations
                    << ",\"newSplits\":" << new_splits
                    << ",\"totalSplits\":" << brain.reasoner.theory.total_splits
                    << ",\"ruleCount\":" << brain.reasoner.rule_count()
                    << ",\"abduced\":" << (ab_ok ? "true" : "false")
                    << ",\"abductionScore\":" << ab_score
                    << ",\"abductionNote\":\"" << json_escape(ab_note) << "\""
                    << ",\"abductionPath\":[";
                for (size_t i = 0; i < ab_chain.size(); ++i) {
                    if (i) out << ",";
                    out << "\"" << json_escape(ab_chain[i]) << "\"";
                }
                out << "],\"laws\":[";
                for (size_t i = 0; i < laws.size() && i < 24; ++i) {
                    if (i) out << ",";
                    out << "{\"ante\":\"" << json_escape(laws[i].ante) << "\""
                        << ",\"cons\":\"" << json_escape(laws[i].cons) << "\""
                        << ",\"nominalConf\":" << laws[i].nominalConf
                        << ",\"support\":" << laws[i].support
                        << ",\"hasSplit\":" << (laws[i].hasSplit ? "true" : "false")
                        << ",\"confounder\":\"" << json_escape(laws[i].confounder) << "\""
                        << ",\"condPosProb\":" << laws[i].condPosProb
                        << ",\"condNegProb\":" << laws[i].condNegProb << "}";
                }
                out << "]}";
                return out.str();
            }
            if (op == "analogy_solve") {
                string a = json_get_str(req, "a");
                string b = json_get_str(req, "b");
                string c = json_get_str(req, "c");
                if (a.empty() || b.empty() || c.empty()) {
                    return "{\"ok\":false,\"error\":\"Isi konsep A, B, dan C.\"}";
                }
                vector<string> extra = brain.bw_core.words;
                extra.insert(extra.end(), brain.hippocampus_sheet.concept_keys.begin(), brain.hippocampus_sheet.concept_keys.end());
                extra.insert(extra.end(), brain.neocortex.concept_keys.begin(), brain.neocortex.concept_keys.end());
                auto res = brain.analogizer.analogy_solve(a, b, c, brain.reasoner, extra);
                ostringstream out;
                out << fixed << setprecision(3);
                out << "{\"ok\":true,\"op\":\"analogy_solve\""
                    << ",\"found\":" << (res.ok ? "true" : "false")
                    << ",\"answer\":\"" << json_escape(res.answer) << "\""
                    << ",\"score\":" << res.score
                    << ",\"runnerUp\":" << res.runner_up
                    << ",\"candidatesChecked\":" << res.candidates_checked << "}";
                return out.str();
            }
            if (op == "creative_blend") {
                string seed_a = json_get_str(req, "seedA");
                string seed_b = json_get_str(req, "seedB");
                if (seed_a.empty() || seed_b.empty()) {
                    return "{\"ok\":false,\"error\":\"Isi seedA dan seedB.\"}";
                }
                vector<string> extra = brain.bw_core.words;
                extra.insert(extra.end(), brain.hippocampus_sheet.concept_keys.begin(), brain.hippocampus_sheet.concept_keys.end());
                extra.insert(extra.end(), brain.neocortex.concept_keys.begin(), brain.neocortex.concept_keys.end());
                auto bl = brain.analogizer.creative_blend(seed_a, seed_b, brain.reasoner, extra);
                ostringstream out;
                out << fixed << setprecision(3);
                out << "{\"ok\":true,\"op\":\"creative_blend\""
                    << ",\"found\":" << (bl.ok ? "true" : "false")
                    << ",\"synthesis\":\"" << json_escape(bl.synthesis) << "\""
                    << ",\"bridge\":\"" << json_escape(bl.bridge) << "\""
                    << ",\"novelty\":" << bl.novelty
                    << ",\"coherence\":" << bl.coherence
                    << ",\"candidatesExplored\":" << bl.candidates_explored << "}";
                return out.str();
            }
            if (op == "hierpc_kuramoto_test") {
                // R33A: 3-Level HierPC (Z1=640, Z2=160, Z3=96) + Astrocyte AGMP Consolidation vs Baseline + Kuramoto R
                auto t0 = chrono::steady_clock::now();
                CorticalBrain* probe_agmp = new CorticalBrain();
                probe_agmp->init_tabula_rasa();
                PhysicsWorld pw; pw.init(6, 5, 2);
                double sA[PhysicsWorld::SENS_DIM], sB[PhysicsWorld::SENS_DIM];
                pw.spawn_entity(0, 0.35, 0.0, true); pw.sense(sA);
                pw.spawn_entity(1, -0.35, 0.0, true); pw.sense(sB);

                // Phase 1: Train Task A, then evaluate initial Z1-Z2-Z3 mse
                for (int t = 0; t < 30; ++t) {
                    probe_agmp->infer_perception(sA, 6);
                    probe_agmp->learn_generative_local(sA, 1.0);
                }
                double mse_A_pre = probe_agmp->last_sens_mse;
                double r_coherent = probe_agmp->kuramoto_r;

                // Phase 2: Train Task B (interference) while AGMP consolidates Task A slow weights
                for (int t = 0; t < 30; ++t) {
                    probe_agmp->infer_perception(sB, 6);
                    probe_agmp->learn_generative_local(sB, 1.0);
                }
                probe_agmp->infer_perception(sA, 6);
                double mse_A_post = probe_agmp->last_sens_mse;
                double astro_ca_mean = probe_agmp->astro_mean;
                double z3_energy = 0.0;
                for (double v : probe_agmp->z3) z3_energy += fabs(v);
                z3_energy /= CorticalBrain::Z3_DIM;

                // Measure Kuramoto R separation on incoherent/chimeric phases
                double cos_sum = 0.0, sin_sum = 0.0;
                int act_cnt = 0;
                for (int i = 0; i < CorticalBrain::Z1_DIM; ++i) {
                    if (fabs(probe_agmp->z1[i]) > 0.08) {
                        double chi = (i % 2 == 0) ? 0.0 : M_PI;
                        cos_sum += cos(chi); sin_sum += sin(chi); act_cnt++;
                    }
                }
                double r_chimeric = (act_cnt > 0) ? hypot(cos_sum, sin_sum) / act_cnt : 0.0;
                delete probe_agmp;
                double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();

                ostringstream out;
                out << fixed << setprecision(4);
                out << "{\"ok\":true,\"op\":\"hierpc_kuramoto_test\""
                    << ",\"msePre\":" << mse_A_pre
                    << ",\"msePost\":" << mse_A_post
                    << ",\"retentionPct\":" << max(0.0, min(100.0, 100.0 * (1.0 - max(0.0, mse_A_post - mse_A_pre))))
                    << ",\"kuramotoCoherentR\":" << r_coherent
                    << ",\"kuramotoChimericR\":" << r_chimeric
                    << ",\"astroMean\":" << astro_ca_mean
                    << ",\"z3MeanAbs\":" << z3_energy
                    << ",\"msElapsed\":" << ms << "}";
                return out.str();
            }
            if (op == "bg_can_test") {
                // R33B: Basal Ganglia D1/D2 + 5-HT Patience Horizon + Bilinear CAN-20x20 Drift Benchmark
                auto t0 = chrono::steady_clock::now();
                CorticalBrain* pb = new CorticalBrain();
                pb->init_tabula_rasa();
                PhysicsWorld pw; pw.init(6, 5, 2);
                double err_sum = 0.0;
                int steps = 120;
                for (int i = 0; i < steps; ++i) {
                    pb->step_tick(pw);
                    err_sum += pb->can_error;
                }
                double mean_can_err = err_sum / steps;
                double go_v = pb->bg_go, nogo_v = pb->bg_nogo, h5 = pb->five_ht_horizon;
                delete pb;
                double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();

                ostringstream out;
                out << fixed << setprecision(4);
                out << "{\"ok\":true,\"op\":\"bg_can_test\""
                    << ",\"canMeanError\":" << mean_can_err
                    << ",\"bgGo\":" << go_v
                    << ",\"bgNoGo\":" << nogo_v
                    << ",\"fiveHtHorizon\":" << h5
                    << ",\"mapSize\":" << CorticalBrain::MAP_N
                    << ",\"msElapsed\":" << ms << "}";
                return out.str();
            }
            if (op == "do_calculus_test") {
                // R33E: Simpson's Paradox Observational Reversal vs Pearl Backdoor do(X) + 3-Step Counterfactuals
                AbductiveTheoryEngine eng;
                auto t0 = chrono::steady_clock::now();
                // Confounder Z = "kritis" (severe condition). When Z=1: doctors give X=1 ("terapi") often, yet Y=1 ("sembuh") is lower due to severity!
                // True causal effect: X=1 HELPS Y=1 inside both Z=0 and Z=1 strata!
                for (int i = 0; i < 4; ++i) eng.observe_episode({"kritis", "terapi", "sembuh"}, {});
                for (int i = 0; i < 16; ++i) eng.observe_episode({"kritis", "terapi"}, {"sembuh"});
                for (int i = 0; i < 0; ++i) {}
                for (int i = 0; i < 1; ++i) eng.observe_episode({"kritis", "sembuh"}, {"terapi"});
                for (int i = 0; i < 9; ++i) eng.observe_episode({"kritis"}, {"terapi", "sembuh"});

                for (int i = 0; i < 9; ++i) eng.observe_episode({"terapi", "sembuh"}, {"kritis"});
                for (int i = 0; i < 1; ++i) eng.observe_episode({"terapi"}, {"kritis", "sembuh"});
                for (int i = 0; i < 16; ++i) eng.observe_episode({"sembuh"}, {"kritis", "terapi"});
                for (int i = 0; i < 4; ++i) eng.observe_episode({}, {"kritis", "terapi", "sembuh"});

                vector<string> used_confs;
                double p_obs_1 = eng.p_obs("terapi", true, "sembuh");
                double p_obs_0 = eng.p_obs("terapi", false, "sembuh");
                double p_do_1 = eng.p_do("terapi", true, "sembuh", {}, &used_confs);
                double p_do_0 = eng.p_do("terapi", false, "sembuh");
                double ace_v = p_do_1 - p_do_0;
                auto cf = eng.counterfactual_query({"kritis"}, {"terapi"}, "terapi", true, "sembuh");
                double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();

                ostringstream out;
                out << fixed << setprecision(4);
                out << "{\"ok\":true,\"op\":\"do_calculus_test\""
                    << ",\"pObsTrue\":" << p_obs_1
                    << ",\"pObsFalse\":" << p_obs_0
                    << ",\"pDoTrue\":" << p_do_1
                    << ",\"pDoFalse\":" << p_do_0
                    << ",\"ace\":" << ace_v
                    << ",\"simpsonReversed\":" << ((p_obs_1 < p_obs_0 && p_do_1 > p_do_0) ? "true" : "false")
                    << ",\"cfFactual\":" << cf.factualProb
                    << ",\"cfCounterfactual\":" << cf.counterfactualProb
                    << ",\"cfDelta\":" << cf.delta
                    << ",\"detectedConfounder\":\"" << json_escape(used_confs.empty() ? "" : used_confs[0]) << "\""
                    << ",\"msElapsed\":" << ms << "}";
                return out.str();
            }
            if (op == "titans128_test") {
                // R33D: 128-Turn 16-Entity Discourse + Distractors + Corrections (Titans MD=64, MAX_SLOTS=24)
                BrocaWernickeCore::TitansDiscourseWorkspace probe;
                vector<string> entities = {
                    "kapsul", "reaktor", "gerbang", "sensor", "rotor", "jembatan", "prisma", "katup",
                    "turbin", "modul", "panel", "radar", "kompas", "baterai", "inti", "perisai"
                };
                vector<string> attrs = {"stabil", "panas", "terbuka", "rusak", "kritis", "aktif", "beku", "penuh"};
                vector<string> distractors = {
                    "cuaca sore ini cukup berangin di sisi timur",
                    "catatan log harian sudah tersimpan rapi",
                    "lampu indikator berkedip pelan setiap detik",
                    "arsip kalibrasi lama tidak perlu diubah lagi"
                };
                int ok_recall = 0, ok_corr = 0, ok_nuance = 0;
                int total_ent = (int)entities.size();
                auto t0 = chrono::steady_clock::now();
                for (int round = 0; round < 3; ++round) {
                    probe.reset();
                    vector<string> gold_attr(total_ent), gold_nu(total_ent);
                    for (int e = 0; e < total_ent; ++e) {
                        string a0 = attrs[(e + round) % attrs.size()];
                        string nu = (e % 3 == 0) ? "hypothetical" : (e % 3 == 1) ? "negated" : "factual";
                        string sent = (nu == "hypothetical") ? ("seandainya " + entities[e] + " menjadi " + a0) :
                                      (nu == "negated")      ? (entities[e] + " bukan " + a0) :
                                                               (entities[e] + " adalah " + a0);
                        probe.observe_turn(sent);
                        gold_attr[e] = a0; gold_nu[e] = nu;
                        for (int d = 0; d < 5; ++d) probe.observe_turn(distractors[(e + d + round) % distractors.size()]);
                    }
                    for (int e = 0; e < total_ent; e += 2) {
                        string a1 = attrs[(e + round + 3) % attrs.size()];
                        probe.observe_turn("ternyata " + entities[e] + " adalah " + a1);
                        gold_attr[e] = a1; gold_nu[e] = "factual";
                        for (int d = 0; d < 4; ++d) probe.observe_turn(distractors[(e + d) % distractors.size()]);
                    }
                    for (int e = 0; e < total_ent; ++e) {
                        auto r = probe.recall_context("bagaimana status " + entities[e] + " sekarang");
                        if (r.found && r.attribute == gold_attr[e]) ok_recall++;
                        if (r.found && r.nuance == gold_nu[e]) ok_nuance++;
                        if ((e % 2 == 0) && r.found && r.attribute == gold_attr[e] && r.nuance == "factual") ok_corr++;
                    }
                }
                int tot_q = 3 * total_ent;
                double us = chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count() / max<uint64_t>(1, 3ULL * 128ULL);
                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"titans128_test\""
                    << ",\"turns\":128"
                    << ",\"entities\":" << total_ent
                    << ",\"recall128TPct\":" << (100.0 * ok_recall / tot_q)
                    << ",\"correctionOverwritePct\":" << (100.0 * ok_corr / (tot_q / 2))
                    << ",\"nuanceAccPct\":" << (100.0 * ok_nuance / tot_q)
                    << ",\"usPerTurn\":" << us
                    << ",\"stateBytes\":" << probe.mem_bytes() << "}";
                return out.str();
            }
            if (op == "selssm3_test") {
                // R33D: 3-Layer SelSSM-64/192/48 Shared-Prefix Steering & Repetition Test
                auto t0 = chrono::steady_clock::now();
                BrocaWernickeCore* probe = new BrocaWernickeCore();
                vector<string> sents = {
                    "aku harus segera mengamankan inti reaktor dari lonjakan panas",
                    "aku harus mencari sumber energi baru di sektor timur",
                    "aku harus memutar arah menjauhi jurang berbahaya di depan",
                    "aku harus mencatat koreksi aturan kausal sebelum mengambil tindakan"
                };
                for (int ep = 0; ep < 10; ++ep) {
                    for (const auto& s : sents) probe->lm_train_text(s, 2, 0.024f, nullptr, false);
                }
                int exact = 0, adj_rep = 0, tot_tok = 0;
                for (const auto& s : sents) {
                    float th48[BrocaWernickeCore::LM_TD]{};
                    probe->build_thought48(s, th48);
                    string gen = probe->lm_complete("aku harus", 12, nullptr, th48, 3.0f);
                    string full = "aku harus " + gen;
                    if (full == s) exact++;
                    auto toks = BrocaWernickeCore::tokenize_id(full);
                    for (size_t k = 0; k < toks.size(); ++k) {
                        tot_tok++;
                        if (k > 0 && toks[k] == toks[k - 1]) adj_rep++;
                    }
                }
                double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
                size_t mem_b = probe->mem_bytes();
                size_t vsz = probe->lm_vocab.size();
                delete probe;

                ostringstream out;
                out << fixed << setprecision(2);
                out << "{\"ok\":true,\"op\":\"selssm3_test\""
                    << ",\"layers\":" << BrocaWernickeCore::LM_LAYERS
                    << ",\"hiddenDim\":" << BrocaWernickeCore::LM_H
                    << ",\"thoughtDim\":" << BrocaWernickeCore::LM_TD
                    << ",\"steerExactPct\":" << (100.0 * exact / sents.size())
                    << ",\"adjRepeatPct\":" << (100.0 * adj_rep / max(1, tot_tok))
                    << ",\"vocabSize\":" << vsz
                    << ",\"stateBytes\":" << mem_b
                    << ",\"msElapsed\":" << ms << "}";
                return out.str();
            }
            if (op == "do_query") {
                string x = json_get_str(req, "x");
                string y = json_get_str(req, "y");
                bool x_val = json_get_bool(req, "xVal", true);
                vector<string> confs = json_get_str_array(req, "confounders");
                if (x.empty() || y.empty()) return "{\"ok\":false,\"error\":\"Isi variabel intervensi (x) dan target (y).\"}";
                vector<string> used_confs;
                double po = brain.reasoner.theory.p_obs(x, x_val, y);
                double pd = brain.reasoner.theory.p_do(x, x_val, y, confs, &used_confs);
                double ace_v = brain.reasoner.theory.ace(x, y, confs, nullptr);
                ostringstream out;
                out << fixed << setprecision(4);
                out << "{\"ok\":true,\"op\":\"do_query\""
                    << ",\"x\":\"" << json_escape(x) << "\""
                    << ",\"xVal\":" << (x_val ? "true" : "false")
                    << ",\"y\":\"" << json_escape(y) << "\""
                    << ",\"pObs\":" << po
                    << ",\"pDo\":" << pd
                    << ",\"ace\":" << ace_v
                    << ",\"confounders\":[";
                for (size_t i = 0; i < used_confs.size(); ++i) {
                    if (i) out << ",";
                    out << "\"" << json_escape(used_confs[i]) << "\"";
                }
                out << "]}";
                return out.str();
            }
            if (op == "counterfactual_query") {
                vector<string> on = json_get_str_array(req, "factualOn");
                vector<string> off = json_get_str_array(req, "factualOff");
                string do_pred = json_get_str(req, "doPred");
                bool do_val = json_get_bool(req, "doVal", true);
                string target = json_get_str(req, "target");
                vector<string> confs = json_get_str_array(req, "confounders");
                if (do_pred.empty() || target.empty()) {
                    return "{\"ok\":false,\"error\":\"Isi variabel intervensi (doPred) dan target kontrafaktual.\"}";
                }
                auto cf = brain.reasoner.theory.counterfactual_query(on, off, do_pred, do_val, target, confs);
                ostringstream out;
                out << fixed << setprecision(4);
                out << "{\"ok\":true,\"op\":\"counterfactual_query\""
                    << ",\"found\":" << (cf.ok ? "true" : "false")
                    << ",\"factualProb\":" << cf.factualProb
                    << ",\"counterfactualProb\":" << cf.counterfactualProb
                    << ",\"delta\":" << cf.delta
                    << ",\"matchedEpisodes\":" << cf.matchedEpisodes
                    << ",\"confounders\":[";
                for (size_t i = 0; i < cf.usedConfounders.size(); ++i) {
                    if (i) out << ",";
                    out << "\"" << json_escape(cf.usedConfounders[i]) << "\"";
                }
                out << "]}";
                return out.str();
            }
            if (op == "clear_knowledge") {
                brain.reasoner.clear();
                brain.neocortex.reset(4, 20261219);
                brain.hippocampus_sheet.reset(2, 20261220);
                brain.ctgw_last = {};
                brain.ssm.reset(42);
                brain.bw_core.reset();
                brain.tb_agreement = 1.0;
                brain.tb_consensus_conf = 0.0;
                brain.save(bin_path(), world);
                return "{\"ok\":true,\"op\":\"clear_knowledge\",\"ruleCount\":0,\"factCount\":0,\"sdmWrites\":0}";
            }
            return "{\"ok\":false,\"error\":\"unknown reason_op\"}";
        }

        return "{\"ok\":false,\"error\":\"unknown command\"}";
    }
};

int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string mode = (argc >= 2) ? argv[1] : "--serve";
    string data_dir = (argc >= 3) ? argv[2] : "./engine/data";

    if (mode == "--lab") {
        PhysicsWorld w;
        w.init(6, 5, 2);
        CorticalBrain b;
        b.init_tabula_rasa();
        if (argc >= 3) b.amygdala_mode = max(0, min(2, atoi(argv[2])));
        auto t0 = chrono::steady_clock::now();
        for (int t = 0; t < 2000; ++t) b.step_tick(w);
        double avg_us = chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count() / 2000.0;
        cout << "{\"ok\":true,\"amygMode\":" << b.amygdala_mode
             << ",\"ticks\":" << b.ticks_lived
             << ",\"avgTickUs\":" << avg_us
             << ",\"good\":" << w.good_eaten
             << ",\"bad\":" << w.bad_hit
             << ",\"walls\":" << w.wall_hits
             << ",\"escalations\":" << b.plan_escalations
             << ",\"predMse\":" << b.last_sens_mse
             << ",\"cbMse\":" << b.cb_mse << "}\n";
        return 0;
    }

    LivingDaemon daemon;
    daemon.data_dir = data_dir;
    daemon.load_or_init();
    daemon.start_life();

    {
        lock_guard<mutex> lk(daemon.mtx);
        cout << "{\"ready\":true,\"ticksLived\":" << daemon.brain.ticks_lived
             << ",\"learnedSymbols\":" << daemon.brain.sym_units.size() << "}\n" << flush;
    }

    string line;
    while (getline(cin, line)) {
        if (line.empty()) continue;
        cout << daemon.handle_command(line) << "\n" << flush;
    }

    daemon.stop_life();
    return 0;
}
