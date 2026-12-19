#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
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

using namespace std;

// ============================================================================
// LIVING CORTICAL EMBODIED BRAIN ENGINE (ZERO TEMPLATES, ZERO CORPUS)
// ============================================================================
// Scientific Architecture (LIVEBR03):
// 1. Embodied Continuous 2D Physics World (Umwelt) with Basal Metabolism,
//    Moving Hazards, Healing Shelters, and Multi-Modal Ray + Interoceptive Sense
// 2. Crisp 3-Level Predictive Coding Hierarchy (Thalamic-Dendritic L4 ->
//    k-WTA Sparse Cortical Columns Z1 -> Executive Working Memory Z2)
// 3. Action-Conditioned Corollary Discharge Forward Ensemble (W_dyn1[a], W_dyn2[a])
//    predicting egocentric sensory-motor transformations & epistemic disagreement
// 4. Multi-Step Imagined Latent Active Inference Expected Free Energy G(pi)
// 5. Three-Factor NeoHebbian TD(lambda) Eligibility Traces + DA / NE / ACh / 5-HT
// 6. Complementary Learning Systems: Hippocampal Episodic Ring + SWR Replay
//    AND 8x8 Entorhinal Allocentric Cognitive Map (place_val, path integration)
// 7. Dual-Stream Semantic Subspace (SEM_DIM=106):
//    - Vocabulary Common-Mode Subspace Centering (Zero Stopword List)
//    - Valence-Consistency Guarded Negation / Operator Learning (mod_shift_sem)
//    - PFC->STN Habit Gating on Top-Down Verbal Priming
//    - Contrastive Matched-Filter Embodied Causal Discovery (W_causal)
//    - Order-Sensitive Predictive Coding Explaining-Away + Blind Map Recall
// ============================================================================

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

// ============================================================================
// 1. CONTINUOUS 2D PHYSICS UMWELT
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

    int good_eaten = 0, bad_hit = 0, wall_hits = 0, shelter_ticks = 0;
    vector<WorldEntity> entities;
    mt19937 rng{20261218};

    static constexpr int N_RAYS = 8;
    static constexpr int SENS_DIM = 40;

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
        good_eaten = bad_hit = wall_hits = shelter_ticks = 0;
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
        for (int r = 0; r < N_RAYS; ++r) {
            double ang = theta + (2.0 * M_PI * r) / N_RAYS;
            double dx = cos(ang), dy = sin(ang);
            double cone_cos = cos(M_PI / N_RAYS);

            double ba = 0.0, bb = 0.0, bg = 0.0;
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
            double t_wall = 10.0;
            if (fabs(dx) > 1e-5) { double tx = ((dx > 0 ? 1.0 : -1.0) - ax) / dx; if (tx > 0) t_wall = min(t_wall, tx); }
            if (fabs(dy) > 1e-5) { double ty = ((dy > 0 ? 1.0 : -1.0) - ay) / dy; if (ty > 0) t_wall = min(t_wall, ty); }
            double wp = max(0.0, min(1.0, 1.0 - t_wall / 0.85));

            out[r * 4 + 0] = ba;
            out[r * 4 + 1] = bb;
            out[r * 4 + 2] = bg;
            out[r * 4 + 3] = wp;
        }
        double fwd_v = avx * cos(theta) + avy * sin(theta);
        double lat_v = -avx * sin(theta) + avy * cos(theta);
        out[32] = tanh(fwd_v * 18.0);
        out[33] = tanh(lat_v * 18.0);
        out[34] = energy;
        out[35] = 1.0 - energy;     // hunger
        out[36] = integrity;
        out[37] = 1.0 - integrity;  // pain / structural stress
        out[38] = out[0] + 0.5 * (out[4] + out[28]); // front alpha saliency
        out[39] = out[1] + 0.5 * (out[5] + out[29]); // front beta saliency
    }

    double step(double thrust, double turn, string* event_out = nullptr, bool* hit_wall_out = nullptr) {
        for (auto& e : entities) e.active = true;
        double prev_well = 0.62 * energy + 0.38 * integrity;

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
        if (energy <= 0.0) { energy = 0.06; crisis -= 0.25; }
        if (integrity <= 0.0) { integrity = 0.16; crisis -= 0.25; }
        energy = min(1.0, max(0.0, energy));
        integrity = min(1.0, max(0.0, integrity));

        if (event_out) {
            if (!ev_tag.empty()) *event_out = ev_tag;
            else if (hit_wall) *event_out = "wall";
            else *event_out = "";
        }

        double new_well = 0.62 * energy + 0.38 * integrity;
        return (new_well - prev_well) + event_sig + crisis - (hit_wall ? 0.05 : 0.0);
    }
};

// ============================================================================
// 2. CORTICAL LIVING BRAIN CORE
// ============================================================================
struct CorticalBrain {
    static constexpr int S_DIM = PhysicsWorld::SENS_DIM; // 40
    static constexpr int Z1_DIM = 96;   // 40 topographic + 56 k-WTA conjunctive columns
    static constexpr int Z1_K = 18;
    static constexpr int SEM_DIM = Z1_DIM + 10; // 106: Crisp Z1 + Ventral/Dorsal + Interoceptive semantic subspace
    static constexpr int Z2_DIM = 40;   // Prefrontal working memory
    static constexpr int A_DIM = 6;
    static constexpr int MAX_SYMS = 256;
    static constexpr int MAP_N = 8;     // 8x8 Entorhinal Allocentric Cognitive Map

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

    // Synaptic weights
    vector<double> W_thal, W_thal2;
    vector<double> W_1s, W_21;
    vector<double> W_dyn1, W_dyn2, W_rew;
    vector<double> W_val, W_pol, W_q, elig_val, elig_pol, elig_q;

    // Live cortical firing state
    vector<double> z1, z2, e_s_last, s_hat_last;
    vector<double> boost, duty;
    vector<double> z1_bg_mean, z2_bg_mean;

    // Entorhinal Allocentric Cognitive Map (Path Integration + Place Valence Memory)
    double est_x = 0.0, est_y = 0.0, est_vx = 0.0, est_vy = 0.0, est_th = 0.0;
    double place_val[MAP_N][MAP_N]{};

    // Neuromodulators
    double DA = 0.0, NE = 0.25, ACh = 0.35, S5HT = 0.65;
    double pred_ema = 0.05;
    double last_sens_mse = 0.0;
    double last_fw_mse = 0.0;
    double last_epistemic = 0.0;
    double last_pragmatic = 0.0;
    int last_action = 0;
    uint64_t ticks_lived = 0;
    uint64_t swr_replays_total = 0;
    string last_event = "";

    // Action EFE telemetry from latest tick
    struct ActionEval {
        int action = 0;
        double pragmatic = 0.0;
        double epistemic = 0.0;
        double habit = 0.0;
        double total = 0.0;
    };
    array<ActionEval, A_DIM> last_action_evals{};

    // Telemetry ring buffer (last 80 snapshots sampled every 10 ticks)
    struct TracePoint {
        uint64_t tick;
        double predMse;
        double energy;
        double integrity;
        double da;
        double ne;
    };
    vector<TracePoint> trace_ring;

    // Hippocampal Episodic Buffer
    struct Episode {
        vector<double> z1, z1_next;
        int action = 0;
        double reward = 0.0, salience = 0.0;
        uint64_t tick = 0;
    };
    vector<Episode> hippo;
    size_t hippo_cap = 1536, hippo_head = 0;

    // Dual-Stream Zero-Template Symbolic Cortex + Operator Modifiers + Causal Graph
    struct SymbolUnit {
        string text;
        vector<double> proto_sem;
        vector<double> proto_z2;
        vector<double> dev_sem;
        vector<double> dev_z2;
        vector<double> mod_shift_sem;
        double mod_strength = 0.0;
        double usage = 0.0;
        double specificity = 0.0;
        double peak_dev = 0.0;
        double valence = 0.0;
        double val2 = 0.0;
        double elig = 0.0;
    };
    vector<SymbolUnit> sym_units;
    unordered_map<string, int> sym_lookup;
    vector<double> W_sym_seq;
    vector<double> W_causal;
    vector<double> vocab_mu_sem, vocab_mu2;

    // Top-down linguistic priming decay window (ticks)
    vector<double> active_td1, active_td2;
    int active_td_ticks = 0;
    double active_td_val = 0.0;
    double active_td_lat = 0.0;
    double active_td_fwd = 0.0;
    vector<int> active_recalled_causal;
    string last_caregiver_input = "";

    mt19937 rng{20261218};

    void init_tabula_rasa() {
        rng.seed(20261218);
        normal_distribution<double> nd(0.0, 0.06);
        uniform_real_distribution<double> ud(-1.0, 1.0);

        W_1s.resize(S_DIM * Z1_DIM);
        W_21.resize(Z1_DIM * Z2_DIM);
        W_dyn1.assign((size_t)A_DIM * Z1_DIM * Z1_DIM, 0.0);
        W_dyn2.assign((size_t)A_DIM * Z1_DIM * Z1_DIM, 0.0);
        for (int a = 0; a < A_DIM; ++a) {
            for (int r = 0; r < Z1_DIM; ++r) {
                for (int c = 0; c < Z1_DIM; ++c) {
                    double base = (r == c ? 0.55 : nd(rng) * 0.3);
                    W_dyn1[(size_t)(a * Z1_DIM + r) * Z1_DIM + c] = base;
                    W_dyn2[(size_t)(a * Z1_DIM + r) * Z1_DIM + c] = base + nd(rng) * 0.2;
                }
            }
        }
        W_rew.assign(Z1_DIM, 0.0);
        W_val.assign(Z1_DIM, 0.0);
        W_pol.assign(A_DIM * Z1_DIM, 0.0);
        W_q.assign(A_DIM * Z1_DIM, 0.0);
        elig_val.assign(Z1_DIM, 0.0);
        elig_pol.assign(A_DIM * Z1_DIM, 0.0);
        elig_q.assign(A_DIM * Z1_DIM, 0.0);

        for (double& x : W_1s) x = nd(rng);
        for (double& x : W_21) x = nd(rng);

        W_thal.assign(Z1_DIM * S_DIM, 0.0);
        W_thal2.assign(Z1_DIM * S_DIM, 0.0);
        for (int r = 0; r < Z1_DIM; ++r) {
            if (r < S_DIM) W_thal[r * S_DIM + r] = 1.5;
            else {
                for (int k = 0; k < 3; ++k) W_thal[r * S_DIM + (rng() % S_DIM)] += ud(rng) * 0.8;
                int ca = rng() % S_DIM, cb = rng() % S_DIM;
                W_thal2[r * S_DIM + ca] = 1.0;
                W_thal2[r * S_DIM + cb] = (rng() & 1) ? 1.0 : -1.0;
            }
        }

        z1.assign(Z1_DIM, 0.0);
        z2.assign(Z2_DIM, 0.0);
        e_s_last.assign(S_DIM, 0.0);
        s_hat_last.assign(S_DIM, 0.0);
        boost.assign(Z1_DIM, 0.0);
        duty.assign(Z1_DIM, (double)Z1_K / (Z1_DIM - S_DIM));
        z1_bg_mean.assign(Z1_DIM, 0.0);
        z2_bg_mean.assign(Z2_DIM, 0.0);

        est_x = 0.0; est_y = 0.0; est_vx = 0.0; est_vy = 0.0; est_th = 0.0;
        memset(place_val, 0, sizeof(place_val));

        DA = 0.0; NE = 0.25; ACh = 0.35; S5HT = 0.65;
        pred_ema = 0.05;
        last_sens_mse = 0.0;
        last_fw_mse = 0.0;
        ticks_lived = 0;
        swr_replays_total = 0;
        last_event.clear();
        trace_ring.clear();
        hippo.clear();
        hippo_head = 0;

        sym_units.clear();
        sym_lookup.clear();
        W_sym_seq.assign(MAX_SYMS * MAX_SYMS, 0.0);
        W_causal.assign(MAX_SYMS * MAX_SYMS, 0.0);
        vocab_mu_sem.assign(SEM_DIM, 0.0);
        vocab_mu2.assign(Z2_DIM, 0.0);
        active_td1.assign(Z1_DIM, 0.0);
        active_td2.assign(Z2_DIM, 0.0);
        active_td_ticks = 0;
        active_td_val = 0.0;
        active_td_lat = 0.0;
        active_td_fwd = 0.0;
        active_recalled_causal.clear();
        last_caregiver_input.clear();
    }

    // Dual-Stream Semantic Projection: crisp Z1 stays fast & sparse;
    // semantic cortex extracts invariant what/where + interoception for language & causal graphs.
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
        return s;
    }

    void compute_thalamic(const double* s_obs, double* out_u) const {
        for (int r = 0; r < Z1_DIM; ++r) {
            double lin = 0.0;
            const double* w = &W_thal[r * S_DIM];
            for (int c = 0; c < S_DIM; ++c) lin += w[c] * s_obs[c];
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
        vector<pair<double, int>> assoc;
        assoc.reserve(Z1_DIM - S_DIM);
        for (int i = S_DIM; i < Z1_DIM; ++i) assoc.push_back({fabs(act[i] + boost[i]), i});
        nth_element(assoc.begin(), assoc.begin() + (assoc.size() - Z1_K), assoc.end());
        double thr = assoc[assoc.size() - Z1_K].first;
        for (int i = S_DIM; i < Z1_DIM; ++i) {
            if (fabs(act[i] + boost[i]) < thr) act[i] *= 0.12;
        }
    }

    double infer_perception(const double* s_obs, int settle = 4,
                            const double* td2 = nullptr, const double* td1 = nullptr, double sym_gain = 0.0) {
        double u_thal[Z1_DIM];
        compute_thalamic(s_obs, u_thal);
        double prec_s = 0.9 + 1.1 * min(1.0, NE + ACh);

        for (int it = 0; it < settle; ++it) {
            for (int i = 0; i < S_DIM; ++i) {
                double sh = 0.0;
                const double* w = &W_1s[i * Z1_DIM];
                for (int j = 0; j < Z1_DIM; ++j) sh += w[j] * z1[j];
                s_hat_last[i] = sh;
                e_s_last[i] = prec_s * (s_obs[i] - sh);
            }
            for (int j = 0; j < Z1_DIM; ++j) {
                double bu = 0.0;
                for (int i = 0; i < S_DIM; ++i) bu += W_1s[i * Z1_DIM + j] * e_s_last[i];
                double td = 0.0;
                const double* w2 = &W_21[j * Z2_DIM];
                for (int k = 0; k < Z2_DIM; ++k) td += w2[k] * z2[k];
                double st1 = (td1 && sym_gain > 0.0) ? (sym_gain * td1[j]) : 0.0;
                double ws = (sym_gain > 0.45) ? 0.18 : 0.58;
                double bu_w = (sym_gain > 0.45) ? 0.02 : 0.18;
                z1[j] = 0.50 * z1[j] + 0.50 * tanh(ws * u_thal[j] + 0.25 * tanh(td) + bu_w * tanh(bu) + st1);
            }
            apply_kwta(z1);
            for (int k = 0; k < Z2_DIM; ++k) {
                double bu1 = 0.0;
                for (int j = 0; j < Z1_DIM; ++j) bu1 += W_21[j * Z2_DIM + k] * z1[j];
                double ext = (td2 && sym_gain > 0.0) ? (0.75 * td2[k]) : 0.0;
                z2[k] = 0.72 * z2[k] + 0.28 * tanh(bu1 * 0.35 + ext);
            }
        }
        double target_duty = (double)Z1_K / (Z1_DIM - S_DIM);
        for (int j = S_DIM; j < Z1_DIM; ++j) {
            duty[j] = 0.992 * duty[j] + 0.008 * (fabs(z1[j]) > 0.18 ? 1.0 : 0.0);
            boost[j] = max(-0.25, min(0.25, boost[j] + 0.006 * (target_duty - duty[j])));
        }
        double mse = 0.0;
        for (int i = 0; i < S_DIM; ++i) {
            double sh = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) sh += W_1s[i * Z1_DIM + j] * z1[j];
            s_hat_last[i] = sh;
            double d = s_obs[i] - sh;
            mse += d * d;
        }
        return mse / S_DIM;
    }

    void learn_generative_local(const double* s_obs, double lr_scale = 1.0) {
        double lr1 = (0.022 + 0.024 * ACh) * lr_scale;
        double lr2 = (0.016 + 0.018 * ACh) * lr_scale;
        for (int i = 0; i < S_DIM; ++i) {
            double acc = 0.0;
            double* w = &W_1s[i * Z1_DIM];
            for (int j = 0; j < Z1_DIM; ++j) acc += w[j] * z1[j];
            double err = s_obs[i] - acc;
            for (int j = 0; j < Z1_DIM; ++j) w[j] += lr1 * err * z1[j] - 5e-5 * w[j];
        }
        for (int j = 0; j < Z1_DIM; ++j) {
            double acc = 0.0;
            double* w = &W_21[j * Z2_DIM];
            for (int k = 0; k < Z2_DIM; ++k) acc += w[k] * z2[k];
            double err = z1[j] - tanh(acc);
            for (int k = 0; k < Z2_DIM; ++k) w[k] += lr2 * err * z2[k] - 5e-5 * w[k];
        }
    }

    double predict_next_latent(const vector<double>& z_in, int a, vector<double>& zo1, vector<double>& zo2) const {
        zo1.resize(Z1_DIM);
        zo2.resize(Z1_DIM);
        double dis = 0.0;
        const double* M1 = &W_dyn1[(size_t)a * Z1_DIM * Z1_DIM];
        const double* M2 = &W_dyn2[(size_t)a * Z1_DIM * Z1_DIM];
        for (int i = 0; i < Z1_DIM; ++i) {
            const double* w1 = &M1[i * Z1_DIM];
            const double* w2 = &M2[i * Z1_DIM];
            double a1 = 0.0, a2 = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) {
                a1 += w1[j] * z_in[j];
                a2 += w2[j] * z_in[j];
            }
            zo1[i] = tanh(a1);
            zo2[i] = tanh(a2);
            double d = zo1[i] - zo2[i];
            dis += d * d;
        }
        return dis / Z1_DIM;
    }

    double learn_latent_world(const vector<double>& z_cur, int a, const vector<double>& z_nxt, double rew, double lr_scale = 1.0) {
        vector<double> p1, p2;
        predict_next_latent(z_cur, a, p1, p2);
        double err_sum = 0.0;
        double lr = (0.032 + 0.024 * ACh) * lr_scale;
        double* M1 = &W_dyn1[(size_t)a * Z1_DIM * Z1_DIM];
        double* M2 = &W_dyn2[(size_t)a * Z1_DIM * Z1_DIM];
        for (int i = 0; i < Z1_DIM; ++i) {
            double e1 = (z_nxt[i] - p1[i]) * (1.0 - p1[i] * p1[i]);
            double e2 = (z_nxt[i] - p2[i]) * (1.0 - p2[i] * p2[i]);
            err_sum += 0.5 * (e1 * e1 + e2 * e2);
            double* w1 = &M1[i * Z1_DIM];
            double* w2 = &M2[i * Z1_DIM];
            for (int j = 0; j < Z1_DIM; ++j) {
                if ((i + j) % 5 != 0) w1[j] += lr * e1 * z_cur[j] - 4e-5 * w1[j];
                if ((i + j + 2) % 5 != 0) w2[j] += lr * e2 * z_cur[j] - 4e-5 * w2[j];
            }
        }
        double rh = 0.0;
        for (int j = 0; j < Z1_DIM; ++j) rh += W_rew[j] * z_nxt[j];
        double re = rew - rh;
        for (int j = 0; j < Z1_DIM; ++j) W_rew[j] += 0.035 * lr_scale * re * z_nxt[j] - 4e-5 * W_rew[j];
        return err_sum / Z1_DIM;
    }

    // Entorhinal 8x8 Cognitive Map (purely allocentric episodic memory & verbal spatial recall)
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

        double sc[A_DIM]{}, mx = -1e9;
        vector<double> z_sim, z1a, z1b;
        for (int a0 = 0; a0 < A_DIM; ++a0) {
            double pi_bg = 0.0, q0 = 0.0;
            const double* wp = &W_pol[a0 * Z1_DIM];
            const double* wq = &W_q[a0 * Z1_DIM];
            for (int j = 0; j < Z1_DIM; ++j) {
                pi_bg += wp[j] * z1[j];
                q0 += wq[j] * z1[j];
            }
            z_sim = z1;
            double tp = q0, te = 0.0, disc = 0.85;
            for (int hstep = 0; hstep < 4; ++hstep) {
                int ah = (hstep == 0) ? a0 : ((hstep == 1 && a0 >= 3) ? a0 : 0);
                double dis = predict_next_latent(z_sim, ah, z1a, z1b);
                for (int j = 0; j < Z1_DIM; ++j) z_sim[j] = 0.5 * (z1a[j] + z1b[j]);
                apply_kwta(z_sim);
                double vf = 0.0, rf = 0.0;
                for (int j = 0; j < Z1_DIM; ++j) {
                    vf += W_val[j] * z_sim[j];
                    rf += W_rew[j] * z_sim[j];
                }
                tp += disc * (rf + 0.65 * vf);
                double safety = (rf > -0.02 && q0 > -0.05) ? 1.0 : 0.0;
                te += disc * safety * min(0.20, dis * 5.0);
                disc *= 0.85;
            }
            double ling_bias = 0.0;
            if (sym_gain > 0.30) {
                double mot_fwd = action_to_motor(a0).first;
                double mot_turn = action_to_motor(a0).second;
                if (active_td_val < -0.25) {
                    ling_bias = (a0 == 5 ? 4.20 : (a0 == 0 ? -2.80 : -1.20)) * (-active_td_val);
                } else if (active_td_val > 0.20) {
                    if (fabs(active_td_lat) > 0.14) {
                        ling_bias = 2.60 * (mot_turn * active_td_lat);
                    } else if (active_td_fwd > 0.14) {
                        ling_bias = (mot_fwd * 7.60 - fabs(mot_turn) * 3.80) * active_td_fwd * active_td_val;
                    }
                }
            }
            double pi_eff = pi_bg * habit_gate;
            double prag_eff = (prag_w * prag_gate) * tp;
            double epi_eff = epi_w * te;
            double total = pi_eff + prag_eff + epi_eff + ling_bias;
            last_action_evals[a0] = {a0, prag_eff, epi_eff, pi_eff, total};
            sc[a0] = total;
            if (total > mx) mx = total;
        }
        if (greedy) {
            return (int)(max_element(sc, sc + A_DIM) - sc);
        }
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
        for (int r = 0; r < replays; ++r) {
            size_t i1 = rng() % hippo.size(), i2 = rng() % hippo.size();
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
                W_q[idx] = max(-3.5, min(3.5, W_q[idx] + 0.02 * qtd * ep.z1[j]));
            }

            double vp = 0.0, vn = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) { vp += W_val[j] * ep.z1[j]; vn += W_val[j] * ep.z1_next[j]; }
            double td = ep.reward + 0.94 * vn - vp;
            for (int j = 0; j < Z1_DIM; ++j) W_val[j] = max(-3.5, min(3.5, W_val[j] + 0.018 * td * ep.z1[j]));
            for (int a = 0; a < A_DIM; ++a) {
                double k = (a == ep.action) ? 1.0 : -1.0 / (A_DIM - 1);
                for (int j = 0; j < Z1_DIM; ++j) {
                    int idx = a * Z1_DIM + j;
                    W_pol[idx] = max(-4.0, min(4.0, W_pol[idx] + 0.018 * td * k * ep.z1[j]));
                }
            }
            done++;
        }
        swr_replays_total += (uint64_t)done;
        return done;
    }

    // Embodied Contrastive Causal Discovery across real pre-reward sensory-interoceptive trajectories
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
                if (dv > 0.16) {
                    dot_rf += dsem[j] * dv;
                    gn2 += dv * dv;
                    n_rf++;
                }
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
                    double& wc = W_causal[i * MAX_SYMS + j];
                    wc = max(0.0, min(2.0, wc * 0.96 + 0.85 * pos_da * sym_units[i].elig * delta));
                }
            }
        }
        for (size_t i = 0; i < sym_units.size(); ++i) {
            sym_units[i].elig = 0.96 * sym_units[i].elig + 0.04 * act[i];
        }
    }

    void step_tick(PhysicsWorld& world) {
        double s_obs[S_DIM];
        world.sense(s_obs);

        const double* td1 = (active_td_ticks > 0) ? active_td1.data() : nullptr;
        const double* td2 = (active_td_ticks > 0) ? active_td2.data() : nullptr;
        double sym_gain = (active_td_ticks > 0) ? (0.95 * min(1.0, active_td_ticks / 8.0)) : 0.0;
        if (active_td_ticks > 0) active_td_ticks--;

        double se = infer_perception(s_obs, 4, td2, td1, sym_gain);
        last_sens_mse = se;
        pred_ema = 0.98 * pred_ema + 0.02 * se;
        NE = 0.72 * NE + 0.28 * min(1.0, se / max(1e-4, pred_ema) * 0.35);
        ACh = 0.80 * ACh + 0.20 * min(1.0, 0.20 + se * 6.0);
        S5HT = 0.92 * S5HT + 0.08 * (0.60 * s_obs[34] + 0.40 * s_obs[36]);

        vector<double> z_pre = z1;
        double v_pre = 0.0;
        for (int j = 0; j < Z1_DIM; ++j) v_pre += W_val[j] * z_pre[j];

        int action = select_action(s_obs, false, sym_gain);
        last_action = action;
        auto mot = action_to_motor(action);
        string ev;
        bool hit_wall = false;
        double rew = world.step(mot.first, mot.second, &ev, &hit_wall);
        if (!ev.empty()) last_event = ev;

        double s_next[S_DIM];
        world.sense(s_next);
        infer_perception(s_next, 4, td2, td1, sym_gain * 0.6);
        vector<double> z_nxt = z1;

        update_cognitive_map(action, rew, s_next, hit_wall);
        learn_generative_local(s_next, 1.0);
        last_fw_mse = learn_latent_world(z_pre, action, z_nxt, rew, 1.0);

        double v_next = 0.0;
        for (int j = 0; j < Z1_DIM; ++j) v_next += W_val[j] * z_nxt[j];
        DA = rew + 0.94 * v_next - v_pre;

        double q_pre = 0.0;
        for (int j = 0; j < Z1_DIM; ++j) q_pre += W_q[action * Z1_DIM + j] * z_pre[j];
        double q_next_max = -1e9;
        for (int a = 0; a < A_DIM; ++a) {
            double qa = 0.0;
            for (int j = 0; j < Z1_DIM; ++j) qa += W_q[a * Z1_DIM + j] * z_nxt[j];
            if (qa > q_next_max) q_next_max = qa;
        }
        double q_td = rew + 0.90 * q_next_max - q_pre;
        double q_lr = (q_td < -0.05) ? 0.08 : 0.055;
        for (int a = 0; a < A_DIM; ++a) {
            double* eq = &elig_q[a * Z1_DIM];
            double* wq = &W_q[a * Z1_DIM];
            for (int j = 0; j < Z1_DIM; ++j) {
                eq[j] = 0.72 * eq[j] + ((a == action) ? z_pre[j] : 0.0);
                wq[j] = max(-3.5, min(3.5, wq[j] + q_lr * q_td * eq[j] - 4e-5 * wq[j]));
            }
        }

        for (int j = 0; j < Z1_DIM; ++j) {
            elig_val[j] = 0.88 * elig_val[j] + z_pre[j];
            W_val[j] = max(-3.5, min(3.5, W_val[j] + 0.045 * DA * elig_val[j] - 5e-5 * W_val[j]));
        }
        for (int a = 0; a < A_DIM; ++a) {
            double ind = (a == action) ? 1.0 : -1.0 / (A_DIM - 1);
            for (int j = 0; j < Z1_DIM; ++j) {
                int idx = a * Z1_DIM + j;
                elig_pol[idx] = 0.87 * elig_pol[idx] + ind * z_pre[j];
                W_pol[idx] = max(-4.0, min(4.0, W_pol[idx] + 0.070 * DA * elig_pol[idx] - 5e-5 * W_pol[idx]));
            }
        }

        for (int j = 0; j < Z1_DIM; ++j) z1_bg_mean[j] = 0.996 * z1_bg_mean[j] + 0.004 * z1[j];
        for (int k = 0; k < Z2_DIM; ++k) z2_bg_mean[k] = 0.996 * z2_bg_mean[k] + 0.004 * z2[k];

        update_embodied_causal_traces(z_pre, rew);

        double sal = last_fw_mse * 8.0 + fabs(DA) * 2.5 + fabs(rew) * 4.0;
        if (sal > 0.06 || hippo.size() < 96) {
            Episode ep{z_pre, z_nxt, action, rew, sal, ticks_lived};
            if (hippo.size() < hippo_cap) hippo.push_back(move(ep));
            else {
                size_t slot = hippo_head % hippo_cap;
                if (sal > hippo[slot].salience || (rng() % 3 == 0)) hippo[slot] = move(ep);
                hippo_head++;
            }
        }

        if (hippo.size() >= 32) {
            run_swr_burst(4);
        }

        ticks_lived++;
        if (ticks_lived % 10 == 0) {
            trace_ring.push_back({ticks_lived, se, world.energy, world.integrity, DA, NE});
            if (trace_ring.size() > 80) trace_ring.erase(trace_ring.begin());
        }
    }

    // Zero-Template Cross-Modal Symbol Acquisition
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
            // Balanced per-concept centering so frequent referents don't dominate vocab_mu and erase themselves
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
                sym_units.push_back({w, vector<double>(SEM_DIM, 0.0), vector<double>(Z2_DIM, 0.0),
                                     vector<double>(SEM_DIM, 0.0), vector<double>(Z2_DIM, 0.0),
                                     vector<double>(SEM_DIM, 0.0), 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0});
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
            double head_val_var = max(0.0, head.val2 - head.valence * head.valence);
            if (head.usage < 2.0 || head.specificity < 0.18 * max_spec
                || fabs(head.valence) < 0.45 || head_val_var > 0.16) continue;

            const SymbolUnit& prev_cand = sym_units[ids[idx - 1]];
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
                if (idx > 0) W_sym_seq[ids[idx - 1] * MAX_SYMS + id] += 0.25;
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
            if (idx > 0) W_sym_seq[ids[idx - 1] * MAX_SYMS + id] += 0.25;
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

        fill(active_td1.begin(), active_td1.end(), 0.0);
        for (int j = 0; j < S_DIM; ++j) active_td1[j] = td_sem[j] / 0.85;
        for (int j = S_DIM; j < Z1_DIM; ++j) active_td1[j] = td_sem[j] / 0.35;

        double lr_alpha_intent = (td_sem[Z1_DIM + 4] - vocab_mu_sem[Z1_DIM + 4]) / 2.2;
        double fwd_alpha_intent = (td_sem[Z1_DIM + 8] - vocab_mu_sem[Z1_DIM + 8]) / 2.2;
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

        // Spreading activation across learned Causal Graph W_causal
        vector<double> spread(sym_units.size(), 0.0);
        for (size_t i = 0; i < ids.size(); ++i) {
            if (sym_units[ids[i]].mod_strength > 0.30) continue;
            for (size_t j = 0; j < sym_units.size(); ++j) {
                if ((int)j == ids[i] || sym_units[j].mod_strength > 0.30) continue;
                spread[j] += W_causal[ids[i] * MAX_SYMS + j];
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
        // When hungry and physically blind (little visible Alpha), recall allocentric CogMap peak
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
                double seq_bonus = (prev_id >= 0) ? min(0.12, 0.03 * W_sym_seq[prev_id * MAX_SYMS + i]) : 0.0;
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
                        out_w += W_sym_seq[chosen[c] * MAX_SYMS + chosen[o]];
                        in_w  += W_sym_seq[chosen[o] * MAX_SYMS + chosen[c]];
                    }
                    double prev_tr = ordered_idx.empty() ? 0.0 : W_sym_seq[chosen[ordered_idx.back()] * MAX_SYMS + chosen[c]];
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

    // Continuous-state pre-linguistic articulatory babble when no human symbols match yet (ZERO fixed words!)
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

    // Imagined 4-step spatial trajectory for the chosen action (visualizes Active Inference planning!)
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

    bool save(const string& path, const PhysicsWorld& w) const {
        ofstream f(path, ios::binary);
        if (!f) return false;
        const char magic[8] = {'L','I','V','E','B','R','0','3'};
        f.write(magic, 8);
        auto wr_vec = [&](const vector<double>& v) {
            uint32_t sz = (uint32_t)v.size();
            f.write((char*)&sz, sizeof(sz));
            if (sz) f.write((char*)v.data(), sz * sizeof(double));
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

        wr_vec(W_thal); wr_vec(W_thal2); wr_vec(W_1s); wr_vec(W_21);
        wr_vec(W_dyn1); wr_vec(W_dyn2); wr_vec(W_rew);
        wr_vec(W_val); wr_vec(W_pol); wr_vec(W_q); wr_vec(elig_val); wr_vec(elig_pol); wr_vec(elig_q);
        wr_vec(z1); wr_vec(z2); wr_vec(boost); wr_vec(duty);
        wr_vec(z1_bg_mean); wr_vec(z2_bg_mean);
        wr_vec(vocab_mu_sem); wr_vec(vocab_mu2);

        uint32_t n_syms = (uint32_t)sym_units.size();
        f.write((char*)&n_syms, sizeof(n_syms));
        for (const auto& su : sym_units) {
            uint32_t len = (uint32_t)su.text.size();
            f.write((char*)&len, sizeof(len));
            f.write(su.text.data(), len);
            wr_vec(su.proto_sem); wr_vec(su.proto_z2);
            wr_vec(su.dev_sem); wr_vec(su.dev_z2);
            wr_vec(su.mod_shift_sem);
            f.write((char*)&su.mod_strength, sizeof(su.mod_strength));
            f.write((char*)&su.usage, sizeof(su.usage));
            f.write((char*)&su.specificity, sizeof(su.specificity));
            f.write((char*)&su.peak_dev, sizeof(su.peak_dev));
            f.write((char*)&su.valence, sizeof(su.valence));
            f.write((char*)&su.val2, sizeof(su.val2));
            f.write((char*)&su.elig, sizeof(su.elig));
        }
        wr_vec(W_sym_seq);
        wr_vec(W_causal);

        uint32_t n_ep = (uint32_t)hippo.size();
        f.write((char*)&n_ep, sizeof(n_ep));
        for (const auto& ep : hippo) {
            wr_vec(ep.z1); wr_vec(ep.z1_next);
            f.write((char*)&ep.action, sizeof(ep.action));
            f.write((char*)&ep.reward, sizeof(ep.reward));
            f.write((char*)&ep.salience, sizeof(ep.salience));
            f.write((char*)&ep.tick, sizeof(ep.tick));
        }

        // Save world state
        f.write((char*)&w.ax, sizeof(w.ax));
        f.write((char*)&w.ay, sizeof(w.ay));
        f.write((char*)&w.avx, sizeof(w.avx));
        f.write((char*)&w.avy, sizeof(w.avy));
        f.write((char*)&w.theta, sizeof(w.theta));
        f.write((char*)&w.energy, sizeof(w.energy));
        f.write((char*)&w.integrity, sizeof(w.integrity));
        f.write((char*)&w.inverted_physics, sizeof(w.inverted_physics));
        f.write((char*)&w.good_eaten, sizeof(w.good_eaten));
        f.write((char*)&w.bad_hit, sizeof(w.bad_hit));
        f.write((char*)&w.wall_hits, sizeof(w.wall_hits));
        f.write((char*)&w.shelter_ticks, sizeof(w.shelter_ticks));
        uint32_t n_ent = (uint32_t)w.entities.size();
        f.write((char*)&n_ent, sizeof(n_ent));
        if (n_ent) f.write((char*)w.entities.data(), n_ent * sizeof(WorldEntity));
        return true;
    }

    bool load(const string& path, PhysicsWorld& w) {
        ifstream f(path, ios::binary);
        if (!f) return false;
        char magic[8]{};
        f.read(magic, 8);
        if (memcmp(magic, "LIVEBR03", 8) != 0) return false;
        auto rd_vec = [&](vector<double>& v) -> bool {
            uint32_t sz = 0;
            if (!f.read((char*)&sz, sizeof(sz)) || sz > 2000000) return false;
            v.resize(sz);
            if (sz && !f.read((char*)v.data(), sz * sizeof(double))) return false;
            return true;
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
        f.read((char*)place_val, sizeof(place_val));

        if (!rd_vec(W_thal) || !rd_vec(W_thal2) || !rd_vec(W_1s) || !rd_vec(W_21)) return false;
        if (!rd_vec(W_dyn1) || !rd_vec(W_dyn2) || !rd_vec(W_rew)) return false;
        if (!rd_vec(W_val) || !rd_vec(W_pol) || !rd_vec(W_q) || !rd_vec(elig_val) || !rd_vec(elig_pol) || !rd_vec(elig_q)) return false;
        if (!rd_vec(z1) || !rd_vec(z2) || !rd_vec(boost) || !rd_vec(duty)) return false;
        if (!rd_vec(z1_bg_mean) || !rd_vec(z2_bg_mean)) return false;
        if (!rd_vec(vocab_mu_sem) || !rd_vec(vocab_mu2)) return false;

        uint32_t n_syms = 0;
        if (!f.read((char*)&n_syms, sizeof(n_syms)) || n_syms > MAX_SYMS) return false;
        sym_units.resize(n_syms);
        sym_lookup.clear();
        for (uint32_t i = 0; i < n_syms; ++i) {
            uint32_t len = 0;
            if (!f.read((char*)&len, sizeof(len)) || len > 128) return false;
            sym_units[i].text.resize(len);
            if (len && !f.read(&sym_units[i].text[0], len)) return false;
            if (!rd_vec(sym_units[i].proto_sem) || !rd_vec(sym_units[i].proto_z2)) return false;
            if (!rd_vec(sym_units[i].dev_sem) || !rd_vec(sym_units[i].dev_z2)) return false;
            if (!rd_vec(sym_units[i].mod_shift_sem)) return false;
            f.read((char*)&sym_units[i].mod_strength, sizeof(sym_units[i].mod_strength));
            f.read((char*)&sym_units[i].usage, sizeof(sym_units[i].usage));
            f.read((char*)&sym_units[i].specificity, sizeof(sym_units[i].specificity));
            f.read((char*)&sym_units[i].peak_dev, sizeof(sym_units[i].peak_dev));
            f.read((char*)&sym_units[i].valence, sizeof(sym_units[i].valence));
            f.read((char*)&sym_units[i].val2, sizeof(sym_units[i].val2));
            f.read((char*)&sym_units[i].elig, sizeof(sym_units[i].elig));
            sym_lookup[sym_units[i].text] = (int)i;
        }
        if (!rd_vec(W_sym_seq) || !rd_vec(W_causal)) return false;

        uint32_t n_ep = 0;
        if (!f.read((char*)&n_ep, sizeof(n_ep)) || n_ep > hippo_cap) return false;
        hippo.resize(n_ep);
        for (uint32_t i = 0; i < n_ep; ++i) {
            if (!rd_vec(hippo[i].z1) || !rd_vec(hippo[i].z1_next)) return false;
            f.read((char*)&hippo[i].action, sizeof(hippo[i].action));
            f.read((char*)&hippo[i].reward, sizeof(hippo[i].reward));
            f.read((char*)&hippo[i].salience, sizeof(hippo[i].salience));
            f.read((char*)&hippo[i].tick, sizeof(hippo[i].tick));
        }

        f.read((char*)&w.ax, sizeof(w.ax));
        f.read((char*)&w.ay, sizeof(w.ay));
        f.read((char*)&w.avx, sizeof(w.avx));
        f.read((char*)&w.avy, sizeof(w.avy));
        f.read((char*)&w.theta, sizeof(w.theta));
        f.read((char*)&w.energy, sizeof(w.energy));
        f.read((char*)&w.integrity, sizeof(w.integrity));
        f.read((char*)&w.inverted_physics, sizeof(w.inverted_physics));
        f.read((char*)&w.good_eaten, sizeof(w.good_eaten));
        f.read((char*)&w.bad_hit, sizeof(w.bad_hit));
        f.read((char*)&w.wall_hits, sizeof(w.wall_hits));
        f.read((char*)&w.shelter_ticks, sizeof(w.shelter_ticks));
        uint32_t n_ent = 0;
        if (!f.read((char*)&n_ent, sizeof(n_ent)) || n_ent > 128) return false;
        w.entities.resize(n_ent);
        if (n_ent && !f.read((char*)w.entities.data(), n_ent * sizeof(WorldEntity))) return false;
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
        if (!brain.load(bin_path(), world)) {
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

        // Sort learned symbols by specificity (keeping modifiers visible at top/tagged)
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
            for (size_t j = 0; j < brain.sym_units.size(); ++j) {
                if (i == j || brain.sym_units[j].mod_strength > 0.30) continue;
                double w = brain.W_causal[i * CorticalBrain::MAX_SYMS + j];
                if (w > 0.02) {
                    causal_edges.push_back({brain.sym_units[i].text, brain.sym_units[j].text, w});
                }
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
            << ",\"agent\":{"
            << "\"x\":" << world.ax << ",\"y\":" << world.ay
            << ",\"vx\":" << world.avx << ",\"vy\":" << world.avy
            << ",\"theta\":" << world.theta
            << ",\"energy\":" << world.energy
            << ",\"integrity\":" << world.integrity
            << ",\"invertedPhysics\":" << (world.inverted_physics ? "true" : "false")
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
        out << setprecision(4) << "],\"actionEfe\":[";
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
            out << "{\"text\":\"" << json_escape(su.text) << "\""
                << ",\"specificity\":" << su.specificity
                << ",\"usage\":" << su.usage
                << ",\"valence\":" << su.valence
                << ",\"modStrength\":" << su.mod_strength
                << ",\"isModifier\":" << (su.mod_strength > 0.30 ? "true" : "false") << "}";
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
        out << "]}";
        return out.str();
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

            // When teaching (bindWords=true), settle cortical state onto ACTUAL physical stimulus first
            // so cross-modal binding & negation conflict detection reflect reality instead of self-primed ghosts.
            vector<string> bound_words;
            if (bind_words && !text.empty()) {
                fill(brain.z1.begin(), brain.z1.end(), 0.0);
                fill(brain.z2.begin(), brain.z2.end(), 0.0);
                brain.infer_perception(s_obs, 8);
                brain.learn_generative_local(s_obs, 1.0);
                bound_words = brain.experience_symbol_stream(text, reward_sig);
            }

            // Top-down comprehension & executive priming of action policy
            int known_hits = brain.comprehend_and_prime(text);
            if (known_hits > 0) {
                if (!bind_words) {
                    fill(brain.z1.begin(), brain.z1.end(), 0.0);
                    fill(brain.z2.begin(), brain.z2.end(), 0.0);
                }
                brain.infer_perception(s_obs, 6, brain.active_td2.data(), brain.active_td1.data(), 0.95);
                brain.last_action = brain.select_action(s_obs, false, 0.95);
            }

            // Caregiver neuromodulatory signal shifts Dopamine & Basal Ganglia traces
            if (fabs(reward_sig) > 0.01) {
                brain.DA = reward_sig * 0.45;
                for (int j = 0; j < CorticalBrain::Z1_DIM; ++j) {
                    brain.W_val[j] = max(-3.5, min(3.5, brain.W_val[j] + 0.04 * brain.DA * brain.elig_val[j]));
                }
                for (int a = 0; a < CorticalBrain::A_DIM; ++a) {
                    for (int j = 0; j < CorticalBrain::Z1_DIM; ++j) {
                        int idx = a * CorticalBrain::Z1_DIM + j;
                        brain.W_pol[idx] = max(-4.0, min(4.0, brain.W_pol[idx] + 0.055 * brain.DA * brain.elig_pol[idx]));
                    }
                }
            }

            auto emitted = brain.express_explaining_away(4, 0.25);
            string utter;
            bool grounded = !emitted.empty();
            if (grounded) {
                for (size_t i = 0; i < emitted.size(); ++i) {
                    if (i) utter += " ";
                    utter += emitted[i].text;
                }
            } else {
                utter = brain.emergent_prelinguistic_pulse();
            }
            brain.save(bin_path(), world);

            ostringstream out;
            out << fixed << setprecision(4);
            out << "{\"ok\":true"
                << ",\"input\":\"" << json_escape(text) << "\""
                << ",\"knownWordHits\":" << known_hits
                << ",\"boundCount\":" << bound_words.size()
                << ",\"utterance\":\"" << json_escape(utter) << "\""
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
        for (int t = 0; t < 2000; ++t) b.step_tick(w);
        cout << "{\"ok\":true,\"ticks\":" << b.ticks_lived
             << ",\"good\":" << w.good_eaten
             << ",\"bad\":" << w.bad_hit
             << ",\"walls\":" << w.wall_hits
             << ",\"predMse\":" << b.last_sens_mse << "}\n";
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
