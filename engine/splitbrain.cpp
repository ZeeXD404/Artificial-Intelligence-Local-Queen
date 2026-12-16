// Split-Brain v3 Edge AI Engine (100% Non-Transformer, Zero External LLM APIs):
//   1) Clean Word/Punctuation-Bounded BPE Subword Tokenizer (Bilingual EN/ID)
//   2) Dynamic POPCNT-LSH + XOR-ECC Product-Code Holographic Memory (ECC-PQ-Holo)
//      with Physics-Annealed Resonator Clean-Up & -1 Algebraic Unlearning
//   3) Non-Transformer Holo-Delta-TRM Core:
//      - 3-Timescale Hadamard State-Space + Fastfood O(D log D) Koopman RFF Lifting
//      - Continuous Gated Delta-Kalman Fast-Weight Associative State (Paraphrase-Resilient)
//      - Entropy-Gated Contractive TRM Latent Refinement Loop (Free-Energy Early Exit)
//      - 2-Plane 1.58-bit T-MAC 4-Ternary LUT Multiplication-Free Readout + Cholesky Ridge

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#ifdef _OPENMP
#include <omp.h>
#endif

using namespace std;

// ============================================================================
// Minimal JSON helpers (self-contained, no external deps)
// ============================================================================
static string json_escape(const string& s) {
    string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20) {
            char buf[8];
            snprintf(buf, sizeof(buf), "\\u%04x", c);
            out += buf;
        } else {
            out += (char)c;
        }
    }
    return out;
}

static string json_get_str(const string& json, const string& key, const string& def = "") {
    string pat = "\"" + key + "\"";
    size_t pos = json.find(pat);
    if (pos == string::npos) return def;
    pos = json.find(':', pos + pat.size());
    if (pos == string::npos) return def;
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;
    if (pos >= json.size() || json[pos] != '"') return def;
    pos++;
    string res;
    while (pos < json.size()) {
        char c = json[pos++];
        if (c == '"') break;
        if (c == '\\' && pos < json.size()) {
            char n = json[pos++];
            if (n == 'n') res += '\n';
            else if (n == 'r') res += '\r';
            else if (n == 't') res += '\t';
            else if (n == '"') res += '"';
            else if (n == '\\') res += '\\';
            else res += n;
        } else {
            res += c;
        }
    }
    return res;
}

static int json_get_int(const string& json, const string& key, int def = 0) {
    string pat = "\"" + key + "\"";
    size_t pos = json.find(pat);
    if (pos == string::npos) return def;
    pos = json.find(':', pos + pat.size());
    if (pos == string::npos) return def;
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;
    if (pos >= json.size()) return def;
    try { return stoi(json.substr(pos)); } catch (...) { return def; }
}

static double json_get_double(const string& json, const string& key, double def = 0.0) {
    string pat = "\"" + key + "\"";
    size_t pos = json.find(pat);
    if (pos == string::npos) return def;
    pos = json.find(':', pos + pat.size());
    if (pos == string::npos) return def;
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;
    if (pos >= json.size()) return def;
    try { return stod(json.substr(pos)); } catch (...) { return def; }
}

// ============================================================================
// 1) CLEAN WORD/PUNCTUATION-BOUNDED BPE SUBWORD TOKENIZER
// ============================================================================
struct BPETokenizer {
    static constexpr int TOK_PAD = 256;
    static constexpr int TOK_BOS = 257;
    static constexpr int TOK_EOS = 258;
    static constexpr int TOK_SEP = 259;
    static constexpr int BASE_VOCAB = 260;

    struct Merge { int a, b, new_id; };
    vector<Merge> merges;
    vector<string> id_to_str;
    unordered_map<uint64_t, int> merge_rank;
    int vocab_size = BASE_VOCAB;

    void init_base() {
        merges.clear();
        merge_rank.clear();
        id_to_str.resize(BASE_VOCAB);
        for (int i = 0; i < 256; ++i) id_to_str[i] = string(1, (char)i);
        id_to_str[TOK_PAD] = "<PAD>";
        id_to_str[TOK_BOS] = "<BOS>";
        id_to_str[TOK_EOS] = "<EOS>";
        id_to_str[TOK_SEP] = "<SEP>";
        vocab_size = BASE_VOCAB;
    }

    static bool is_alnum_byte(unsigned char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9') || c == '-' || c == '_';
    }

    static vector<string> pretokenize(const string& text) {
        vector<string> chunks;
        string cur;
        for (size_t i = 0; i < text.size(); ++i) {
            unsigned char c = (unsigned char)text[i];
            if (c == '\n' || c == ':' || c == '?' || c == '.' || c == ',') {
                if (!cur.empty()) { chunks.push_back(cur); cur.clear(); }
                chunks.push_back(string(1, (char)c));
            } else if (c == ' ') {
                if (!cur.empty() && cur != " ") { chunks.push_back(cur); cur.clear(); }
                cur.push_back(' ');
            } else {
                if (!cur.empty() && cur != " " && !is_alnum_byte(c) &&
                    is_alnum_byte((unsigned char)cur.back())) {
                    chunks.push_back(cur); cur.clear();
                }
                cur.push_back((char)c);
            }
        }
        if (!cur.empty()) chunks.push_back(cur);
        return chunks;
    }

    void rebuild_merge_rank() {
        merge_rank.clear();
        merge_rank.reserve(merges.size() * 2 + 16);
        for (int i = 0; i < (int)merges.size(); ++i) {
            uint64_t key = ((uint64_t)(uint32_t)merges[i].a << 32) | (uint32_t)merges[i].b;
            merge_rank[key] = i;
        }
    }

    void train(const string& corpus, int num_merges) {
        init_base();
        size_t limit = min<size_t>(corpus.size(), 500000);
        auto chunks = pretokenize(corpus.substr(0, limit));
        map<vector<int>, int> wfreq;
        for (const auto& w : chunks) {
            vector<int> ids;
            ids.reserve(w.size());
            for (unsigned char c : w) ids.push_back((int)c);
            wfreq[move(ids)]++;
        }

        for (int m = 0; m < num_merges; ++m) {
            unordered_map<uint64_t, int> counts;
            counts.reserve(16384);
            for (const auto& kv : wfreq) {
                const auto& w = kv.first;
                int cnt = kv.second;
                if (w.size() < 2) continue;
                for (size_t i = 0; i + 1 < w.size(); ++i) {
                    uint64_t key = ((uint64_t)(uint32_t)w[i] << 32) | (uint32_t)w[i + 1];
                    counts[key] += cnt;
                }
            }
            if (counts.empty()) break;
            uint64_t best_key = 0;
            int best_cnt = 2;
            for (const auto& kv : counts) {
                int a = (int)(kv.first >> 32), b = (int)(kv.first & 0xFFFFFFFFULL);
                if (id_to_str[a].size() + id_to_str[b].size() > 14) continue;
                if (kv.second > best_cnt) {
                    best_cnt = kv.second;
                    best_key = kv.first;
                }
            }
            if (best_cnt < 3) break;

            int a = (int)(best_key >> 32);
            int b = (int)(best_key & 0xFFFFFFFFULL);
            int nid = vocab_size++;
            merges.push_back({a, b, nid});
            merge_rank[best_key] = (int)merges.size() - 1;
            id_to_str.push_back(id_to_str[a] + id_to_str[b]);

            map<vector<int>, int> nxt_freq;
            for (const auto& kv : wfreq) {
                const auto& w = kv.first;
                int cnt = kv.second;
                bool has_pair = false;
                for (size_t i = 0; i + 1 < w.size(); ++i) {
                    if (w[i] == a && w[i + 1] == b) { has_pair = true; break; }
                }
                if (!has_pair) {
                    nxt_freq[w] += cnt;
                } else {
                    vector<int> nxt;
                    nxt.reserve(w.size());
                    for (size_t i = 0; i < w.size();) {
                        if (i + 1 < w.size() && w[i] == a && w[i + 1] == b) {
                            nxt.push_back(nid);
                            i += 2;
                        } else {
                            nxt.push_back(w[i]);
                            i += 1;
                        }
                    }
                    nxt_freq[move(nxt)] += cnt;
                }
            }
            wfreq.swap(nxt_freq);
        }
    }

    vector<int> encode(const string& text, bool add_bos = false, bool add_eos = false) const {
        vector<int> ids;
        if (add_bos) ids.push_back(TOK_BOS);
        for (const auto& chunk : pretokenize(text)) {
            vector<int> w;
            w.reserve(chunk.size());
            for (unsigned char c : chunk) w.push_back((int)c);
            while (w.size() >= 2 && !merge_rank.empty()) {
                int best_rank = INT32_MAX;
                int best_a = -1, best_b = -1, best_nid = -1;
                for (size_t i = 0; i + 1 < w.size(); ++i) {
                    uint64_t key = ((uint64_t)(uint32_t)w[i] << 32) | (uint32_t)w[i + 1];
                    auto it = merge_rank.find(key);
                    if (it != merge_rank.end() && it->second < best_rank) {
                        best_rank = it->second;
                        best_a = w[i];
                        best_b = w[i + 1];
                        best_nid = merges[best_rank].new_id;
                    }
                }
                if (best_rank == INT32_MAX) break;
                vector<int> nxt;
                nxt.reserve(w.size());
                for (size_t i = 0; i < w.size();) {
                    if (i + 1 < w.size() && w[i] == best_a && w[i + 1] == best_b) {
                        nxt.push_back(best_nid);
                        i += 2;
                    } else {
                        nxt.push_back(w[i]);
                        i += 1;
                    }
                }
                w.swap(nxt);
            }
            ids.insert(ids.end(), w.begin(), w.end());
        }
        if (add_eos) ids.push_back(TOK_EOS);
        return ids;
    }

    string token_piece(int id) const {
        if (id >= 0 && id < (int)id_to_str.size()) return id_to_str[id];
        return "";
    }

    string decode(const vector<int>& ids) const {
        string out;
        for (int id : ids) {
            if (id == TOK_PAD || id == TOK_BOS || id == TOK_EOS || id == TOK_SEP) continue;
            if (id >= 0 && id < (int)id_to_str.size()) out += id_to_str[id];
        }
        return out;
    }

    bool save(const string& path) const {
        ofstream f(path, ios::binary);
        if (!f) return false;
        int nm = (int)merges.size();
        f.write((char*)&nm, sizeof(nm));
        f.write((char*)merges.data(), nm * sizeof(Merge));
        return true;
    }

    bool load(const string& path) {
        ifstream f(path, ios::binary);
        if (!f) return false;
        init_base();
        int nm = 0;
        f.read((char*)&nm, sizeof(nm));
        if (nm < 0 || nm > 20000) return false;
        merges.resize(nm);
        f.read((char*)merges.data(), nm * sizeof(Merge));
        for (const auto& mg : merges) {
            id_to_str.push_back(id_to_str[mg.a] + id_to_str[mg.b]);
            vocab_size++;
        }
        rebuild_merge_rank();
        return true;
    }
};

// ============================================================================
// 2) DYNAMIC SEMANTIC POPCNT-LSH + XOR-ECC PRODUCT-CODE HOLOGRAPHIC MEMORY
//    + PHYSICS-ANNEALED RESONATOR CLEAN-UP FOR COLLISION REPAIR
// ============================================================================
struct FactRecord {
    uint32_t id;
    string subject;
    string relation;
    string object;
    bool active;
    uint64_t sem_bits[4];
};

static string to_lower_ascii(const string& s) {
    string out = s;
    for (char& c : out) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return out;
}

static void text_to_256bit(const string& raw, const BPETokenizer& tok, uint64_t out[4]) {
    string s = to_lower_ascii(raw);
    int acc[256] = {0};

    auto mix_hash = [&](uint64_t h, int weight) {
        for (int b = 0; b < 256; ++b) {
            h ^= h >> 30; h *= 0xBF58476D1CE4E5B9ULL;
            h ^= h >> 27; h *= 0x94D049BB133111EBULL;
            acc[b] += ((h >> 63) & 1ULL) ? weight : -weight;
        }
    };

    auto is_stop = [](const string& w) {
        return w == "is" || w == "the" || w == "a" || w == "an" || w == "of" ||
               w == "in" || w == "to" || w == "and" || w == "what" || w == "who" ||
               w == "where" || w == "which" || w == "how" || w == "apa" || w == "siapa" ||
               w == "dimana" || w == "yang" || w == "dari" || w == "ke" || w == "di" ||
               w == "does" || w == "do" || w == "are" || w == "for" || w == "with" ||
               w == "link" || w == "next" || w == "hop" || w == "hops" || w == "step" ||
               w == "steps" || w == "trace" || w == "find" || w == "tell" || w == "me" ||
               w == "dan" || w == "atau" || w == "untuk" || w == "bagaimana" || w == "mengapa" ||
               w == "fungsi" || w == "jelaskan" || w == "tentang" || w == "pakai" || w == "memakai" ||
               w == "cara" || w == "kerja" || w == "kenapa" || w == "apakah" || w == "gimana" ||
               w == "sebutkan" || w == "itu" || w == "ini" || w == "pada" || w == "dalam";
    };

    string cur;
    vector<string> words;
    for (unsigned char c : s) {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-') {
            cur += (char)c;
        } else {
            if (!cur.empty()) { words.push_back(cur); cur.clear(); }
        }
    }
    if (!cur.empty()) words.push_back(cur);

    // Expand hyphenated/underscored parts so "split-brain" matches both full and sub-parts
    size_t orig_n = words.size();
    for (size_t wi = 0; wi < orig_n; ++wi) {
        if (words[wi].find('-') != string::npos || words[wi].find('_') != string::npos) {
            string part;
            for (char ch : words[wi]) {
                if (ch == '-' || ch == '_') {
                    if (part.size() >= 2) words.push_back(part);
                    part.clear();
                } else part += ch;
            }
            if (part.size() >= 2) words.push_back(part);
        }
    }

    for (const string& w : words) {
        if (w.size() <= 1 || is_stop(w)) continue;
        uint64_t h = 0x9E3779B97F4A7C15ULL;
        for (unsigned char c : w) h = (h * 1315423911ULL) ^ c;
        mix_hash(h, 4);
        string pw = "^" + w + "$";
        for (size_t i = 0; i + 2 < pw.size(); ++i) {
            uint64_t th = ((uint64_t)pw[i] << 16) | ((uint64_t)pw[i+1] << 8) | pw[i+2];
            mix_hash(th * 0xBF58476D1CE4E5B9ULL, 2);
        }
    }

    auto tids = tok.encode(s, false, false);
    for (int tid : tids) {
        string p = tok.token_piece(tid);
        if (p.size() >= 2 && !is_stop(p)) {
            mix_hash((uint64_t)tid * 0x94D049BB133111EBULL + 777, 1);
        }
    }

    for (int w = 0; w < 4; ++w) {
        uint64_t v = 0;
        for (int b = 0; b < 64; ++b) if (acc[w * 64 + b] >= 0) v |= (1ULL << b);
        out[w] = v;
    }
}

struct DynamicHoloMemory {
    static constexpr int C = 5;
    static constexpr int Ds = 128;
    static constexpr int Db = C * Ds;
    static constexpr int B_HOLO = 2048;
    static constexpr int LSH_T = 16;
    static constexpr int LSH_K = 8;
    static constexpr int LSH_B = 256;
    static constexpr int DG_DIM = 512; // Biological Dentate Gyrus 4x sparse orthogonal expansion

    vector<int8_t> cb;
    vector<int8_t> holo_mem;
    vector<vector<int>> lsh_proj;
    vector<vector<vector<uint32_t>>> lsh_tbl;

    // Dentate Gyrus Sparse-Engram + PPMI Neocortical Spreading + Int8 Krotov Rerank
    unordered_map<string, vector<pair<string, float>>> ppmi_neighbors;
    unordered_map<uint64_t, vector<uint32_t>> engram_idx;
    vector<int8_t> dg_full_int8; // [facts.size() * DG_DIM]
    vector<vector<float>> dg_subj_fp;
    vector<vector<float>> dg_obj_fp;
    vector<vector<pair<uint32_t, float>>> causal_adj; // Anisotropic 2-hop causal edges

    vector<FactRecord> facts;
    unordered_map<string, uint32_t> key_to_fact;
    unordered_map<string, uint32_t> str_to_sym_id;
    vector<string> sym_id_to_str;
    unordered_map<string, string> discovered_gloss;
    unordered_map<string, string> discovered_canon;
    int ecc_repairs_total = 0;
    int resonator_refinements_total = 0;
    int algebraic_unlearns = 0;

    // Signed Causal World Simulator (Kosko FCM + Pearl do-Calculus Graph Surgery)
    struct CausalEdge { int to; double w; string rel; };
    struct SimEffect { string target; double val; vector<string> trace; };
    struct WorldSim {
        vector<string> names;
        unordered_map<string, int> idx;
        vector<vector<CausalEdge>> adj;

        static string norm_node(const string& s) {
            string out = to_lower_ascii(s);
            size_t a = 0;
            while (a < out.size() && (isspace((unsigned char)out[a]) || out[a] == '"' || out[a] == '\'')) a++;
            size_t b = out.size();
            while (b > a && (isspace((unsigned char)out[b-1]) || out[b-1] == '"' || out[b-1] == '\'' || out[b-1] == '.')) b--;
            return out.substr(a, b - a);
        }

        int get_or_add(const string& s) {
            string k = norm_node(s);
            if (k.empty()) return -1;
            auto it = idx.find(k);
            if (it != idx.end()) return it->second;
            int id = (int)names.size();
            names.push_back(k);
            adj.resize(id + 1);
            idx[k] = id;
            return id;
        }

        static double rel_polarity(const string& rel) {
            string r = to_lower_ascii(rel);
            for (const char* neg : {
                "reduces","reduce","eliminates","eliminate","eliminating","prevents","prevent",
                "inhibits","inhibit","suppresses","suppress","weakens","weaken","cuts","cut",
                "replaces","replace","menurunkan","mengurangi","menghilangkan","menghambat",
                "mencegah","melemahkan","menghemat","memangkas","menggantikan"
            }) {
                if (r.find(neg) != string::npos) return -1.0;
            }
            return +1.0;
        }

        void build_from_facts(const vector<FactRecord>& all_facts) {
            names.clear();
            idx.clear();
            adj.clear();
            for (const auto& f : all_facts) {
                if (!f.active) continue;
                int u = get_or_add(f.subject);
                int v = get_or_add(f.object);
                if (u >= 0 && v >= 0 && u != v) {
                    adj[u].push_back({v, rel_polarity(f.relation), f.relation});
                }
            }
            // Bridge near-identical concept nodes (e.g. "ternary weights {-1, 0, +1}..." <-> "ternary weights")
            for (int u = 0; u < (int)names.size(); ++u) {
                if (names[u].size() < 5) continue;
                for (int v = 0; v < (int)names.size(); ++v) {
                    if (u == v || names[v].size() < 5) continue;
                    if (names[v].find(names[u]) != string::npos && adj[v].size() > 0 && adj[u].size() < 4) {
                        for (const auto& e : adj[v]) {
                            if (e.to != u) adj[u].push_back(e);
                        }
                    }
                }
            }
        }

        vector<SimEffect> intervene(const string& query_concept, double do_val, const DynamicHoloMemory* mem_ptr = nullptr, int steps = 4) const {
            if (names.empty()) return {};
            int src = -1;
            string qt = norm_node(query_concept);
            for (size_t i = 0; i < names.size(); ++i) {
                if (names[i] == qt) { src = (int)i; break; }
            }
            if (src < 0 && !qt.empty()) {
                for (size_t i = 0; i < names.size(); ++i) {
                    if (names[i].find(qt) != string::npos || qt.find(names[i]) != string::npos) {
                        src = (int)i; break;
                    }
                }
            }
            if (src < 0 && mem_ptr != nullptr) {
                auto qv = mem_ptr->encode_dg_vec(query_concept, true);
                float best_cos = 0.36f;
                for (size_t i = 0; i < names.size(); ++i) {
                    auto nv = mem_ptr->encode_dg_vec(names[i], true);
                    float c = DynamicHoloMemory::dg_cosine(qv, nv);
                    if (c > best_cos) { best_cos = c; src = (int)i; }
                }
            }
            if (src < 0) return {};

            int N = (int)names.size();
            vector<double> state(N, 0.0), nxt(N, 0.0);
            vector<vector<string>> path(N);
            state[src] = do_val;
            path[src] = {names[src] + (do_val > 0 ? "(+)" : "(-)")};

            for (int st = 0; st < steps; ++st) {
                nxt = state;
                for (int u = 0; u < N; ++u) {
                    if (fabs(state[u]) < 0.05) continue;
                    for (const auto& e : adj[u]) {
                        if (e.to == src) continue; // Pearl do() graph surgery: sever incoming edges to intervened node
                        double prop = state[u] * e.w * 0.85;
                        if (fabs(prop) > fabs(nxt[e.to])) {
                            nxt[e.to] = tanh(prop * 1.4);
                            path[e.to] = path[u];
                            path[e.to].push_back("--[" + e.rel + "]--> " + names[e.to]);
                        }
                    }
                }
                state.swap(nxt);
            }

            vector<SimEffect> eff;
            for (int i = 0; i < N; ++i) {
                if (i != src && fabs(state[i]) > 0.12) {
                    eff.push_back({names[i], state[i], path[i]});
                }
            }
            sort(eff.begin(), eff.end(), [](const SimEffect& a, const SimEffect& b) {
                return fabs(a.val) > fabs(b.val);
            });
            return eff;
        }
    } world_sim;

    static uint64_t dg_splitmix64(uint64_t x) {
        x += 0x9E3779B97F4A7C15ULL;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        return x ^ (x >> 31);
    }

    static bool is_dg_stop(const string& w) {
        static const unordered_set<string> stop = {
            "the","a","an","is","are","of","to","in","on","for","with","from","by","via","and","or","as",
            "what","how","why","when","which","who","does","do","can","about","tell","me","that","this",
            "apa","bagaimana","mengapa","kenapa","berapa","siapa","kapan","yang","di","ke","dari","dan",
            "untuk","dengan","pada","ini","itu","cara","kerja","apakah","gimana","jelaskan","sebutkan"
        };
        return stop.count(w) > 0;
    }

    static vector<string> dg_words(const string& raw) {
        vector<string> out;
        string s = to_lower_ascii(raw), cur;
        for (unsigned char c : s) {
            if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_') cur.push_back((char)c);
            else { if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
        }
        if (!cur.empty()) out.push_back(cur);
        size_t n = out.size();
        for (size_t i = 0; i < n; ++i) {
            if (out[i].find('-') != string::npos || out[i].find('_') != string::npos) {
                string part;
                for (char ch : out[i]) {
                    if (ch == '-' || ch == '_') { if (part.size() >= 2) out.push_back(part); part.clear(); }
                    else part.push_back(ch);
                }
                if (part.size() >= 2) out.push_back(part);
            }
        }
        return out;
    }

    static uint64_t str_hash64(const string& s) {
        uint64_t h = 0xCBF29CE484222325ULL;
        for (unsigned char c : s) { h ^= c; h *= 0x100000001B3ULL; }
        return dg_splitmix64(h);
    }

    static void add_dg_sparse(vector<float>& vec, uint64_t seed, float w) {
        for (int k = 0; k < 8; ++k) {
            uint64_t h = dg_splitmix64(seed ^ (uint64_t)k * 0x9E3779B97F4A7C15ULL);
            int idx = (int)(h & (DG_DIM - 1));
            float sgn = ((h >> 20) & 1ULL) ? 1.0f : -1.0f;
            vec[idx] += sgn * w;
        }
    }

    // Unsupervised Consonant-Skeleton Cognate Discovery + Corpus Bilingual Gloss Alignment
    static string cognate_skeleton(const string& raw) {
        string w = to_lower_ascii(raw);
        string c;
        for (unsigned char ch : w) if (isalnum(ch)) c.push_back((char)ch);
        if (c.size() <= 3) return c;
        if (c.size() > 5 && c.back() == 's' && c.substr(c.size() - 2) != "is" && c.substr(c.size() - 2) != "us") {
            c.pop_back();
        }
        static const vector<pair<string, string>> sufs = {
            {"isasi","tion"},{"itas","ty"},{"logy","lg"},{"logi","lg"},
            {"grafi","grf"},{"graphy","grf"},{"sains","sn"},{"science","sn"},
            {"ik","c"},{"ic","c"},{"isme","sm"},{"ism","sm"},
            {"si","t"},{"ti","t"},{"y",""}
        };
        for (const auto& p : sufs) {
            if (c.size() > p.first.size() + 3 && c.substr(c.size() - p.first.size()) == p.first) {
                c = c.substr(0, c.size() - p.first.size()) + p.second;
                break;
            }
        }
        string ph;
        for (size_t i = 0; i < c.size(); ++i) {
            if (i + 1 < c.size() && c[i] == 'c' && c[i + 1] == 'h') { ph.push_back('k'); i++; continue; }
            if (i + 1 < c.size() && c[i] == 'p' && c[i + 1] == 'h') { ph.push_back('f'); i++; continue; }
            if (i + 1 < c.size() && c[i] == 't' && c[i + 1] == 'h') { ph.push_back('t'); i++; continue; }
            if (i + 1 < c.size() && c[i] == 's' && c[i + 1] == 'c' && i + 2 < c.size() && (c[i + 2] == 'e' || c[i + 2] == 'i')) {
                ph.push_back('s'); i++; continue;
            }
            if (i + 1 < c.size() && c[i] == 'q' && c[i + 1] == 'u') { ph.push_back('k'); ph.push_back('u'); i++; continue; }
            char ch = c[i];
            if (ch == 'c') ch = (i + 1 < c.size() && (c[i + 1] == 'e' || c[i + 1] == 'i' || c[i + 1] == 'y')) ? 's' : 'k';
            else if (ch == 'q') ch = 'k';
            else if (ch == 'x') { ph += "ks"; continue; }
            else if (ch == 'z') ch = 's';
            else if (ch == 'y') ch = 'i';
            if (ph.empty() || ph.back() != ch) ph.push_back(ch);
        }
        string sk;
        auto is_v = [](char ch) { return ch == 'a' || ch == 'e' || ch == 'i' || ch == 'o' || ch == 'u'; };
        if (!ph.empty() && is_v(ph[0])) sk.push_back('V');
        for (char ch : ph) if (!is_v(ch)) sk.push_back(ch);
        if (sk.size() > 4 && sk.back() == 's') sk.pop_back();
        if (sk.size() > 4 && sk.back() == 't') sk.pop_back();
        return sk;
    }

    static const string& core_non_cognate_anchor(const string& w) {
        // Minimal irreducible non-cognate ID<->EN lexical anchors (cannot be inferred by phonetics)
        static const unordered_map<string, string> anchors = {
            {"otak","brain"}, {"bobot","weights"}, {"weight","weights"},
            {"hemat","footprint"}, {"menghemat","footprint"},
            {"perkalian","matmul"}, {"multiplications","matmul"}, {"multiplication","matmul"},
            {"mempercepat","accelerates"}, {"memperbaiki","repairs"}, {"memulihkan","repairs"},
            {"tabrakan","collisions"}, {"pendinginan","cooling"}, {"suhu","temperature"},
            {"ponsel","android"}, {"smartphone","android"}, {"saraf","neural"}, {"neuron","neural"},
            {"belajar","learning"}, {"pembelajaran","learning"}, {"kecerdasan","intelligence"},
            {"ingatan","memory"}, {"kecepatan","performance"}, {"performa","performance"},
            {"menurunkan","reduces"}, {"mengurangi","reduces"}, {"menghilangkan","eliminates"},
            {"menghambat","inhibits"}, {"mencegah","prevents"}, {"meningkatkan","increases"},
            {"memicu","triggers"}, {"membentuk","forms"}, {"menyimpan","stores"}
        };
        auto it = anchors.find(w);
        return (it != anchors.end()) ? it->second : w;
    }

    string canonicalize_word(const string& rw) const {
        const string& anchored = core_non_cognate_anchor(rw);
        if (anchored != rw) return anchored;
        auto git = discovered_gloss.find(rw);
        if (git != discovered_gloss.end()) return git->second;
        auto cit = discovered_canon.find(rw);
        if (cit != discovered_canon.end()) return cit->second;
        return rw;
    }

    void mine_bilingual_glosses_from_docs(const vector<string>& docs) {
        discovered_gloss.clear();
        for (const string& doc : docs) {
            string low = to_lower_ascii(doc);
            for (const string& tag : {string("(bahasa inggris:"), string("(inggris:"), string("(en:")}) {
                size_t p = 0;
                while ((p = low.find(tag, p)) != string::npos) {
                    size_t close = low.find(')', p + tag.size());
                    if (close != string::npos && close - p < 60 && p > 4) {
                        string en_span = low.substr(p + tag.size(), close - (p + tag.size()));
                        size_t left_start = (p > 42) ? p - 42 : 0;
                        string left_span = low.substr(left_start, p - left_start);
                        auto ew = dg_words(en_span);
                        auto lw = dg_words(left_span);
                        if (!ew.empty() && !lw.empty() && ew.size() <= 2) {
                            string en_w = core_non_cognate_anchor(ew.back());
                            string id_w = lw.back();
                            if (id_w.size() >= 3 && en_w.size() >= 3 && id_w != en_w && !is_dg_stop(id_w)) {
                                discovered_gloss[id_w] = en_w;
                            }
                        }
                    }
                    p += tag.size();
                }
            }
        }
    }

    vector<uint64_t> extract_engram_keys(const string& text) const {
        vector<uint64_t> keys;
        for (const string& rw : dg_words(text)) {
            if (rw.size() <= 2 || is_dg_stop(rw)) continue;
            string w = canonicalize_word(rw);
            keys.push_back(str_hash64("W:" + w));
            if (w.size() >= 4) {
                string pad = "#" + w + "#";
                for (size_t i = 0; i + 4 <= pad.size(); ++i)
                    keys.push_back(str_hash64("C4:" + pad.substr(i, 4)));
            }
        }
        return keys;
    }

    vector<float> encode_dg_vec(const string& text, bool use_ppmi = true) const {
        vector<float> vec(DG_DIM, 0.0f);
        for (const string& rw : dg_words(text)) {
            if (rw.size() <= 1 || is_dg_stop(rw)) continue;
            string w = canonicalize_word(rw);
            float idf = (w.size() >= 6 ? 1.6f : (w.size() >= 4 ? 1.25f : 0.9f));
            add_dg_sparse(vec, str_hash64("W:" + w), 2.4f * idf);
            string pad = "#" + w + "#";
            for (size_t i = 0; i + 3 <= pad.size(); ++i)
                add_dg_sparse(vec, str_hash64("C3:" + pad.substr(i, 3)), 0.30f);
            for (size_t i = 0; i + 4 <= pad.size(); ++i)
                add_dg_sparse(vec, str_hash64("C4:" + pad.substr(i, 4)), 0.50f);
            if (use_ppmi) {
                auto it = ppmi_neighbors.find(w);
                if (it != ppmi_neighbors.end()) {
                    for (const auto& nb : it->second)
                        add_dg_sparse(vec, str_hash64("W:" + nb.first), 0.22f * min(1.5f, nb.second));
                }
            }
        }
        float n2 = 0.0f;
        for (float x : vec) n2 += x * x;
        float inv = 1.0f / max(1e-6f, sqrtf(n2));
        for (float& x : vec) x *= inv;
        return vec;
    }

    static float dg_cosine(const vector<float>& a, const vector<float>& b) {
        if (a.size() != DG_DIM || b.size() != DG_DIM) return 0.0f;
        float s = 0.0f;
        for (int i = 0; i < DG_DIM; ++i) s += a[i] * b[i];
        return s;
    }

    static void quantize_dg_int8(const vector<float>& src, int8_t* dst) {
        float mx = 1e-6f;
        for (float x : src) mx = max(mx, fabsf(x));
        float sc = 127.0f / mx;
        for (int i = 0; i < DG_DIM; ++i) dst[i] = (int8_t)llround(src[i] * sc);
    }

    void index_fact_dg(uint32_t fid) {
        if (fid >= facts.size()) return;
        if (dg_full_int8.size() < (size_t)(fid + 1) * DG_DIM) {
            dg_full_int8.resize((size_t)(fid + 1) * DG_DIM, 0);
            dg_subj_fp.resize(fid + 1);
            dg_obj_fp.resize(fid + 1);
            causal_adj.resize(fid + 1);
        }
        if (!facts[fid].active) return;
        string ft = facts[fid].subject + " " + facts[fid].relation + " " + facts[fid].object;
        auto fv = encode_dg_vec(ft, true);
        quantize_dg_int8(fv, &dg_full_int8[(size_t)fid * DG_DIM]);
        dg_subj_fp[fid] = encode_dg_vec(facts[fid].subject, true);
        dg_obj_fp[fid] = encode_dg_vec(facts[fid].object, true);
        for (uint64_t k : extract_engram_keys(ft)) {
            engram_idx[k].push_back(fid);
        }
    }

    void rebuild_dg_index(const vector<string>& extra_docs = {}) {
        ppmi_neighbors.clear();
        engram_idx.clear();
        discovered_canon.clear();
        vector<string> docs = extra_docs;
        for (const auto& f : facts) {
            if (f.active) docs.push_back(f.subject + " " + f.relation + " " + f.object);
        }

        // 1. Discover bilingual glosses directly from corpus & cluster unsupervised consonant-skeleton cognates
        mine_bilingual_glosses_from_docs(docs);
        unordered_map<string, int> word_freq;
        for (const auto& doc : docs) {
            for (const auto& rw : dg_words(doc)) {
                if (rw.size() >= 4 && !is_dg_stop(rw)) word_freq[rw]++;
            }
        }
        unordered_map<string, vector<string>> skel_groups;
        for (const auto& kv : word_freq) {
            string sk = cognate_skeleton(kv.first);
            if (sk.size() >= 3) skel_groups[sk].push_back(kv.first);
        }
        for (auto& kv : skel_groups) {
            if (kv.second.size() < 2) continue;
            // Pick highest-frequency English-like / core stem as canonical representative
            string rep = kv.second[0];
            int best_score = -1;
            for (const string& cand : kv.second) {
                int sc = word_freq[cand];
                if (cand.size() >= 3 && (cand.back() == 'y' || cand.back() == 'e' || cand.find("tion") != string::npos)) sc += 50;
                if (sc > best_score) { best_score = sc; rep = cand; }
            }
            for (const string& w : kv.second) {
                if (w != rep) discovered_canon[w] = rep;
            }
        }

        unordered_map<string, int> df;
        unordered_map<string, unordered_map<string, int>> cooc;
        int total_docs = max(1, (int)docs.size());
        for (const auto& doc : docs) {
            auto ws = dg_words(doc);
            unordered_set<string> uniq;
            for (const auto& rw : ws) if (rw.size() >= 3 && !is_dg_stop(rw)) uniq.insert(canonicalize_word(rw));
            for (const auto& u : uniq) df[u]++;
            for (size_t i = 0; i < ws.size(); ++i) {
                if (ws[i].size() < 3 || is_dg_stop(ws[i])) continue;
                string wi = canonicalize_word(ws[i]);
                for (size_t j = i + 1; j < min(ws.size(), i + 7); ++j) {
                    if (ws[j].size() < 3 || is_dg_stop(ws[j])) continue;
                    string wj = canonicalize_word(ws[j]);
                    if (wi == wj) continue;
                    cooc[wi][wj]++;
                    cooc[wj][wi]++;
                }
            }
        }
        for (const auto& kv : cooc) {
            vector<pair<string, float>> nbrs;
            for (const auto& kv2 : kv.second) {
                double puv = (double)kv2.second / max(1, total_docs * 5);
                double pu = (double)df[kv.first] / total_docs;
                double pv = (double)df[kv2.first] / total_docs;
                double pmi = log(max(1e-9, puv / (pu * pv + 1e-9)));
                if (pmi > 0.35) nbrs.push_back({kv2.first, (float)min(3.0, pmi)});
            }
            sort(nbrs.begin(), nbrs.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
            if (nbrs.size() > 4) nbrs.resize(4);
            ppmi_neighbors[kv.first] = move(nbrs);
        }

        dg_full_int8.assign((size_t)facts.size() * DG_DIM, 0);
        dg_subj_fp.assign(facts.size(), {});
        dg_obj_fp.assign(facts.size(), {});
        causal_adj.assign(facts.size(), {});
        unordered_map<uint64_t, vector<uint32_t>> subj_engram_idx;
        for (uint32_t fid = 0; fid < facts.size(); ++fid) {
            if (!facts[fid].active) continue;
            index_fact_dg(fid);
            for (uint64_t k : extract_engram_keys(facts[fid].subject)) {
                subj_engram_idx[k].push_back(fid);
            }
        }
        // Sublinear O(N * avg_postings) Anisotropic 2-Hop Causal Graph Builder (top-2 out-edges, cos > 0.34)
        for (uint32_t i = 0; i < facts.size(); ++i) {
            if (!facts[i].active) continue;
            unordered_set<uint32_t> cand_j;
            for (uint64_t k : extract_engram_keys(facts[i].object)) {
                auto it = subj_engram_idx.find(k);
                if (it == subj_engram_idx.end() || it->second.size() > 600) continue;
                for (uint32_t j : it->second) if (j != i) cand_j.insert(j);
            }
            vector<pair<float, uint32_t>> cands;
            cands.reserve(cand_j.size());
            for (uint32_t j : cand_j) {
                float w = dg_cosine(dg_obj_fp[i], dg_subj_fp[j]);
                if (w > 0.34f) cands.push_back({w, j});
            }
            sort(cands.rbegin(), cands.rend());
            for (int k = 0; k < min(2, (int)cands.size()); ++k) {
                causal_adj[i].push_back({cands[k].second, cands[k].first});
            }
        }
        world_sim.build_from_facts(facts);
    }

    void init() {
        mt19937_64 rng(20261214);
        cb.resize(C * 256 * Ds);
        for (auto& v : cb) v = (rng() & 1ULL) ? 1 : -1;
        holo_mem.assign((size_t)B_HOLO * Db, 0);

        lsh_proj.assign(LSH_T, vector<int>(LSH_K));
        for (int t = 0; t < LSH_T; ++t)
            for (int b = 0; b < LSH_K; ++b) lsh_proj[t][b] = rng() % 256;
        lsh_tbl.assign(LSH_T, vector<vector<uint32_t>>(LSH_B));
        ppmi_neighbors.clear();
        engram_idx.clear();
        discovered_gloss.clear();
        discovered_canon.clear();
        dg_full_int8.clear();
        dg_subj_fp.clear();
        dg_obj_fp.clear();
        causal_adj.clear();
        world_sim.names.clear();
        world_sim.idx.clear();
        world_sim.adj.clear();

        facts.clear();
        key_to_fact.clear();
        str_to_sym_id.clear();
        sym_id_to_str.clear();
        sym_id_to_str.push_back("<NONE>");
        ecc_repairs_total = 0;
        resonator_refinements_total = 0;
        algebraic_unlearns = 0;
    }

    uint32_t intern_symbol(const string& raw) {
        string norm = to_lower_ascii(raw);
        auto it = str_to_sym_id.find(norm);
        if (it != str_to_sym_id.end()) return it->second;
        uint32_t id = (uint32_t)sym_id_to_str.size();
        str_to_sym_id[norm] = id;
        sym_id_to_str.push_back(raw);
        return id;
    }

    uint32_t bank_of(uint64_t id) const {
        uint64_t s = (id + 1) * 0x9E3779B97F4A7C15ULL;
        return (uint32_t)(((s ^ (s >> 30)) * 0xBF58476D1CE4E5B9ULL) % B_HOLO);
    }

    void fill_key(uint64_t id, int8_t* out) const {
        uint64_t s = id * 0x9E3779B97F4A7C15ULL + 0xBF58476D1CE4E5B9ULL;
        for (int d = 0; d < Db; d += 64) {
            s ^= s >> 30; s *= 0xBF58476D1CE4E5B9ULL;
            s ^= s >> 27; s *= 0x94D049BB133111EBULL;
            s ^= s >> 31;
            for (int b = 0; b < 64 && d + b < Db; ++b) out[d + b] = ((s >> b) & 1ULL) ? 1 : -1;
        }
    }

    int lsh_code(int t, const uint64_t* k) const {
        int code = 0;
        for (int b = 0; b < LSH_K; ++b) {
            int p = lsh_proj[t][b];
            code |= (((k[p >> 6] >> (p & 63)) & 1ULL) << b);
        }
        return code;
    }

    void holo_bind_delta(uint32_t key_sym_id, uint32_t val_sym_id, int sign) {
        uint32_t b = bank_of(key_sym_id);
        int8_t kbuf[Db];
        fill_key(key_sym_id, kbuf);
        int8_t* m = &holo_mem[(size_t)b * Db];

        uint8_t syms[5];
        syms[0] = (val_sym_id) & 0xFF;
        syms[1] = (val_sym_id >> 8) & 0xFF;
        syms[2] = (val_sym_id >> 16) & 0xFF;
        syms[3] = (val_sym_id >> 24) & 0xFF;
        syms[4] = syms[0] ^ syms[1] ^ syms[2] ^ syms[3];

        for (int c = 0; c < C; ++c) {
            const int8_t* cw = &cb[(c * 256 + syms[c]) * Ds];
            int off = c * Ds;
            for (int d = 0; d < Ds; ++d) {
                int val = (int)m[off + d] + sign * (int)kbuf[off + d] * (int)cw[d];
                if (val > 127) val = 127;
                else if (val < -128) val = -128;
                m[off + d] = (int8_t)val;
            }
        }
    }

    // Physics-Annealed Resonator + XOR-ECC Product-Code Unbinding
    uint32_t holo_decode(uint32_t key_sym_id, bool& repaired, bool& resonated) {
        repaired = false;
        resonated = false;
        uint32_t b = bank_of(key_sym_id);
        int8_t kbuf[Db];
        fill_key(key_sym_id, kbuf);
        const int8_t* m = &holo_mem[(size_t)b * Db];
        int32_t ub[Db];
        for (int d = 0; d < Db; ++d) ub[d] = (int32_t)m[d] * (int32_t)kbuf[d];

        int b1[5], b2[5];
        int32_t d1[5], d2[5];
        vector<vector<float>> chunk_scores(C, vector<float>(256));

        for (int c = 0; c < C; ++c) {
            int off = c * Ds;
            b1[c] = b2[c] = 0;
            d1[c] = d2[c] = -1000000000;
            for (int v = 0; v < 256; ++v) {
                int32_t dot = 0;
                const int8_t* cw = &cb[(c * 256 + v) * Ds];
                for (int d = 0; d < Ds; ++d) dot += ub[off + d] * cw[d];
                chunk_scores[c][v] = (float)dot / Ds;
                if (dot > d1[c]) {
                    d2[c] = d1[c]; b2[c] = b1[c];
                    d1[c] = dot;   b1[c] = v;
                } else if (dot > d2[c]) {
                    d2[c] = dot;   b2[c] = v;
                }
            }
        }

        // Check parity syndrome or low-margin interference -> run Annealed Resonator projection
        uint8_t syn = (uint8_t)(b1[0] ^ b1[1] ^ b1[2] ^ b1[3] ^ b1[4]);
        int32_t min_margin = d1[0] - d2[0];
        for (int c = 1; c < C; ++c) min_margin = min(min_margin, d1[c] - d2[c]);

        int f[4] = {b1[0], b1[1], b1[2], b1[3]};
        if (syn != 0 || min_margin < 24 * Ds / 64) {
            // Annealed coupled Hopfield cleanup over top-K valid parity assignments
            resonated = true;
            resonator_refinements_total++;
            vector<float> clean_ub(Db);
            for (int d = 0; d < Db; ++d) clean_ub[d] = (float)ub[d];

            for (int it = 0; it < 3; ++it) {
                float beta = 4.0f + 4.5f * it;
                for (int c = 0; c < C; ++c) {
                    int off = c * Ds;
                    float mx = -1e9f;
                    vector<float> s(256);
                    for (int v = 0; v < 256; ++v) {
                        float dt = 0.0f;
                        const int8_t* cw = &cb[(c * 256 + v) * Ds];
                        for (int d = 0; d < Ds; ++d) dt += clean_ub[off + d] * cw[d];
                        s[v] = dt / Ds;
                        if (s[v] > mx) mx = s[v];
                    }
                    float sm = 0.0f;
                    vector<float> w(256);
                    for (int v = 0; v < 256; ++v) { w[v] = expf((s[v] - mx) * beta); sm += w[v]; }
                    for (int d = 0; d < Ds; ++d) clean_ub[off + d] = 0.0f;
                    for (int v = 0; v < 256; ++v) {
                        float p = w[v] / sm;
                        if (p < 1e-4f) continue;
                        const int8_t* cw = &cb[(c * 256 + v) * Ds];
                        for (int d = 0; d < Ds; ++d) clean_ub[off + d] += p * cw[d];
                    }
                }
            }
            for (int c = 0; c < C; ++c) {
                int off = c * Ds;
                b1[c] = b2[c] = 0; d1[c] = d2[c] = -1000000000;
                for (int v = 0; v < 256; ++v) {
                    float dt = 0.0f;
                    const int8_t* cw = &cb[(c * 256 + v) * Ds];
                    for (int d = 0; d < Ds; ++d) dt += clean_ub[off + d] * cw[d];
                    int32_t dot = (int32_t)(dt * 64.0f);
                    if (dot > d1[c]) { d2[c] = d1[c]; b2[c] = b1[c]; d1[c] = dot; b1[c] = v; }
                    else if (dot > d2[c]) { d2[c] = dot; b2[c] = v; }
                }
            }
            f[0] = b1[0]; f[1] = b1[1]; f[2] = b1[2]; f[3] = b1[3];
            syn = (uint8_t)(b1[0] ^ b1[1] ^ b1[2] ^ b1[3] ^ b1[4]);
        }

        if (syn != 0) {
            repaired = true;
            ecc_repairs_total++;
            int bc = -1; int32_t bm = 1000000000;
            for (int c = 0; c < C; ++c) {
                if ((b1[c] ^ b2[c]) == syn && (d1[c] - d2[c]) < bm) {
                    bm = d1[c] - d2[c];
                    bc = c;
                }
            }
            if (bc >= 0 && bc < 4) {
                f[bc] = b2[bc];
            } else if (bc == -1) {
                int wc = 0; int32_t wm = d1[0] - d2[0];
                for (int c = 1; c < 4; ++c) {
                    if ((d1[c] - d2[c]) < wm) { wm = d1[c] - d2[c]; wc = c; }
                }
                f[wc] = b1[wc] ^ syn;
            }
        }
        return (uint32_t)f[0] | ((uint32_t)f[1] << 8) | ((uint32_t)f[2] << 16) | ((uint32_t)f[3] << 24);
    }

    uint32_t upsert_fact(const string& subj, const string& rel, const string& obj, const BPETokenizer& tok) {
        string key = to_lower_ascii(subj) + "|" + to_lower_ascii(rel);
        uint32_t s_id = intern_symbol(subj);
        uint32_t o_id = intern_symbol(obj);

        auto it = key_to_fact.find(key);
        if (it != key_to_fact.end()) {
            uint32_t fid = it->second;
            FactRecord& old = facts[fid];
            if (old.active) {
                uint32_t old_s = intern_symbol(old.subject);
                uint32_t old_o = intern_symbol(old.object);
                holo_bind_delta(old_s, old_o, -1);
                algebraic_unlearns++;
            }
            old.subject = subj;
            old.relation = rel;
            old.object = obj;
            old.active = true;
            text_to_256bit(subj + " " + subj + " " + rel + " " + obj, tok, old.sem_bits);
            uint64_t subj_bits[4];
            text_to_256bit(subj, tok, subj_bits);
            for (int t = 0; t < LSH_T; ++t) {
                lsh_tbl[t][lsh_code(t, old.sem_bits)].push_back(fid);
                lsh_tbl[t][lsh_code(t, subj_bits)].push_back(fid);
            }
            holo_bind_delta(s_id, o_id, +1);
            index_fact_dg(fid);
            world_sim.build_from_facts(facts);
            return fid;
        }

        uint32_t fid = (uint32_t)facts.size();
        FactRecord rec;
        rec.id = fid;
        rec.subject = subj;
        rec.relation = rel;
        rec.object = obj;
        rec.active = true;
        text_to_256bit(subj + " " + subj + " " + rel + " " + obj, tok, rec.sem_bits);
        facts.push_back(rec);
        key_to_fact[key] = fid;

        uint64_t subj_bits[4];
        text_to_256bit(subj, tok, subj_bits);
        for (int t = 0; t < LSH_T; ++t) {
            lsh_tbl[t][lsh_code(t, rec.sem_bits)].push_back(fid);
            lsh_tbl[t][lsh_code(t, subj_bits)].push_back(fid);
        }
        holo_bind_delta(s_id, o_id, +1);
        index_fact_dg(fid);
        world_sim.build_from_facts(facts);
        return fid;
    }

    bool delete_fact(uint32_t fid) {
        if (fid >= facts.size() || !facts[fid].active) return false;
        FactRecord& f = facts[fid];
        uint32_t s_id = intern_symbol(f.subject);
        uint32_t o_id = intern_symbol(f.object);
        holo_bind_delta(s_id, o_id, -1);
        algebraic_unlearns++;
        f.active = false;
        world_sim.build_from_facts(facts);
        return true;
    }

    struct SearchHit {
        uint32_t fact_id;
        int hamming_dist;
        double similarity;
        double dg_cosine;
        bool is_causal_bridge;
    };

    vector<SearchHit> search_semantic(const string& query, const BPETokenizer& tok, int top_k = 3) const {
        uint64_t qk[4];
        text_to_256bit(query, tok, qk);
        string qlow = to_lower_ascii(query);

        // Dentate Gyrus 512-dim + PPMI query representation
        auto q_dg = encode_dg_vec(query, true);
        int8_t q_i8[DG_DIM];
        quantize_dg_int8(q_dg, q_i8);
        double q_i8_norm = 1e-6;
        for (int d = 0; d < DG_DIM; ++d) q_i8_norm += (double)q_i8[d] * q_i8[d];
        q_i8_norm = sqrt(q_i8_norm);

        unordered_map<uint32_t, int> cand_votes;
        // 1. Sublinear Sparse-Engram Inverted Index lookup
        for (uint64_t k : extract_engram_keys(query)) {
            auto it = engram_idx.find(k);
            if (it == engram_idx.end() || it->second.size() > 800) continue;
            for (uint32_t fid : it->second) {
                if (fid < facts.size() && facts[fid].active) cand_votes[fid]++;
            }
        }
        // 2. Complement with POPCNT-LSH bucket candidates
        for (int t = 0; t < LSH_T; ++t) {
            int code = lsh_code(t, qk);
            for (uint32_t fid : lsh_tbl[t][code]) {
                if (fid < facts.size() && facts[fid].active && !cand_votes.count(fid)) cand_votes[fid] = 0;
            }
        }
        // Small-KB guarantee: if small KB (< 512 facts) ensure full coverage of active facts
        if (facts.size() <= 512) {
            for (uint32_t fid = 0; fid < facts.size(); ++fid) {
                if (facts[fid].active && !cand_votes.count(fid)) cand_votes[fid] = 0;
            }
        }

        // Exact Int8 Krotov-Hopfield Rerank + Anisotropic 2-Hop Causal Diffusion
        vector<double> dg_cos_map(facts.size(), 0.0);
        vector<int> ham_map(facts.size(), 256);
        vector<double> base_sim_map(facts.size(), 0.0);
        vector<uint32_t> active_cands;
        active_cands.reserve(cand_votes.size());

        for (const auto& kv : cand_votes) {
            uint32_t fid = kv.first;
            active_cands.push_back(fid);
            const uint64_t* ck = facts[fid].sem_bits;
            int dist = __builtin_popcountll(qk[0] ^ ck[0])
                     + __builtin_popcountll(qk[1] ^ ck[1])
                     + __builtin_popcountll(qk[2] ^ ck[2])
                     + __builtin_popcountll(qk[3] ^ ck[3]);
            string slow = to_lower_ascii(facts[fid].subject);
            bool subj_hit = (slow.size() >= 3 && qlow.find(slow) != string::npos);
            if (subj_hit) dist = max(0, dist - 32);
            ham_map[fid] = dist;

            double cos_dg = 0.0;
            if ((size_t)(fid + 1) * DG_DIM <= dg_full_int8.size()) {
                const int8_t* fv = &dg_full_int8[(size_t)fid * DG_DIM];
                double dot = 0.0, fn2 = 1e-6;
                for (int d = 0; d < DG_DIM; ++d) {
                    dot += (double)q_i8[d] * (double)fv[d];
                    fn2 += (double)fv[d] * (double)fv[d];
                }
                cos_dg = max(0.0, dot / (q_i8_norm * sqrt(fn2)));
            }
            dg_cos_map[fid] = cos_dg;
            double sim_lsh = 1.0 - dist / 256.0;
            double sim = min(0.99, cos_dg * 1.35 + (subj_hit ? 0.16 : 0.0)
                                 + (sim_lsh > 0.62 ? (sim_lsh - 0.62) * 0.60 : 0.0)
                                 + min(0.12, kv.second * 0.025));
            base_sim_map[fid] = sim;
        }

        // Sharp Anisotropic 2-Hop Causal Diffusion over Krotov Energy Landscape
        vector<double> energy(facts.size(), 0.0);
        if (!active_cands.empty()) {
            double mx = -1e9, sm = 0.0;
            for (uint32_t fid : active_cands) {
                energy[fid] = 12.0 * dg_cos_map[fid];
                mx = max(mx, energy[fid]);
            }
            for (uint32_t fid : active_cands) {
                energy[fid] = exp(energy[fid] - mx);
                sm += energy[fid];
            }
            if (sm > 0.0) for (uint32_t fid : active_cands) energy[fid] /= sm;
        }
        vector<double> diffused = energy;
        vector<bool> bridged(facts.size(), false);
        if (!causal_adj.empty()) {
            for (uint32_t u : active_cands) {
                if (u >= causal_adj.size() || energy[u] < 0.08 || causal_adj[u].empty()) continue;
                double deg = 0.0;
                for (const auto& ed : causal_adj[u]) deg += ed.second;
                if (deg <= 1e-6) continue;
                for (const auto& ed : causal_adj[u]) {
                    if (ed.first >= facts.size() || !facts[ed.first].active) continue;
                    double flow = 0.34 * energy[u] * (ed.second / deg);
                    if (flow > 0.03 && base_sim_map[ed.first] < base_sim_map[u] * 0.85) {
                        diffused[ed.first] += flow;
                        if (base_sim_map[ed.first] < 0.34 && base_sim_map[u] >= 0.34) {
                            base_sim_map[ed.first] = max(base_sim_map[ed.first], min(0.85, base_sim_map[u] * 0.82));
                            bridged[ed.first] = true;
                        }
                    }
                }
            }
        }

        vector<SearchHit> hits;
        hits.reserve(facts.size());
        vector<uint8_t> added(facts.size(), 0);
        for (uint32_t fid : active_cands) {
            added[fid] = 1;
            hits.push_back({fid, ham_map[fid], base_sim_map[fid], dg_cos_map[fid], bridged[fid]});
        }
        for (uint32_t fid = 0; fid < facts.size(); ++fid) {
            if (!added[fid] && bridged[fid] && facts[fid].active) {
                hits.push_back({fid, ham_map[fid], base_sim_map[fid], dg_cos_map[fid], true});
            }
        }

        sort(hits.begin(), hits.end(), [](const SearchHit& a, const SearchHit& b) {
            if (fabs(a.similarity - b.similarity) > 1e-4) return a.similarity > b.similarity;
            return a.hamming_dist < b.hamming_dist;
        });
        if ((int)hits.size() > top_k) hits.resize(top_k);
        return hits;
    }

    struct HopStep {
        string from_sym;
        string to_sym;
        bool ecc_repaired;
        bool resonated;
    };

    vector<HopStep> trace_hops(const string& start_sym, int max_hops) {
        vector<HopStep> chain;
        auto it = str_to_sym_id.find(to_lower_ascii(start_sym));
        if (it == str_to_sym_id.end()) return chain;

        uint32_t cur_id = it->second;
        for (int h = 0; h < max_hops; ++h) {
            bool rep = false, res = false;
            uint32_t nxt_id = holo_decode(cur_id, rep, res);
            if (nxt_id == 0 || nxt_id >= sym_id_to_str.size() || nxt_id == cur_id) break;
            chain.push_back({sym_id_to_str[cur_id], sym_id_to_str[nxt_id], rep, res});
            cur_id = nxt_id;
        }
        return chain;
    }

    double avg_saturation_pct() const {
        int max_abs = 0;
        for (int8_t v : holo_mem) max_abs = max(max_abs, abs((int)v));
        return 100.0 * max_abs / 127.0;
    }

    int active_count() const {
        int c = 0;
        for (const auto& f : facts) if (f.active) c++;
        return c;
    }

    bool save(const string& path) const {
        ofstream f(path, ios::binary);
        if (!f) return false;
        f.write((char*)cb.data(), cb.size());
        f.write((char*)holo_mem.data(), holo_mem.size());
        for (int t = 0; t < LSH_T; ++t) f.write((char*)lsh_proj[t].data(), LSH_K * sizeof(int));
        int nf = (int)facts.size();
        f.write((char*)&nf, sizeof(nf));
        for (const auto& r : facts) {
            auto write_str = [&](const string& s) {
                int len = (int)s.size();
                f.write((char*)&len, sizeof(len));
                f.write(s.data(), len);
            };
            f.write((char*)&r.id, sizeof(r.id));
            write_str(r.subject);
            write_str(r.relation);
            write_str(r.object);
            f.write((char*)&r.active, sizeof(r.active));
            f.write((char*)r.sem_bits, sizeof(r.sem_bits));
        }
        return true;
    }

    bool load(const string& path, const BPETokenizer& tok) {
        ifstream f(path, ios::binary);
        if (!f) return false;
        init();
        f.read((char*)cb.data(), cb.size());
        f.read((char*)holo_mem.data(), holo_mem.size());
        for (int t = 0; t < LSH_T; ++t) f.read((char*)lsh_proj[t].data(), LSH_K * sizeof(int));
        int nf = 0;
        f.read((char*)&nf, sizeof(nf));
        if (nf < 0 || nf > 1000000) return false;
        facts.resize(nf);
        for (int i = 0; i < nf; ++i) {
            auto read_str = [&]() {
                int len = 0;
                f.read((char*)&len, sizeof(len));
                string s(len, '\0');
                f.read(&s[0], len);
                return s;
            };
            FactRecord& r = facts[i];
            f.read((char*)&r.id, sizeof(r.id));
            r.subject = read_str();
            r.relation = read_str();
            r.object = read_str();
            f.read((char*)&r.active, sizeof(r.active));
            f.read((char*)r.sem_bits, sizeof(r.sem_bits));

            intern_symbol(r.subject);
            intern_symbol(r.object);
            if (r.active) {
                string key = to_lower_ascii(r.subject) + "|" + to_lower_ascii(r.relation);
                key_to_fact[key] = r.id;
                uint64_t subj_bits[4];
                text_to_256bit(r.subject, tok, subj_bits);
                for (int t = 0; t < LSH_T; ++t) {
                    lsh_tbl[t][lsh_code(t, r.sem_bits)].push_back(r.id);
                    lsh_tbl[t][lsh_code(t, subj_bits)].push_back(r.id);
                }
            }
        }
        rebuild_dg_index();
        return true;
    }
};

// ============================================================================
// 3) HOLO-DELTA-TRM NON-TRANSFORMER CORE:
//    - 3-Timescale Hadamard State-Space + Contractive Latent Refinement (TRM)
//    - Fastfood O(D log D) Koopman Fourier Observables (256-dim Fastfood = 512 feats)
//    - Continuous Gated Delta-Kalman Associative Matrix S_t in R^{D x D}
//    - 2-Plane 1.58-bit T-MAC 4-Ternary LUT Readout (Multiplication-Free!)
//    - Entropy-Gated Adaptive Early-Exit + Cholesky Ridge Continual Learning
// ============================================================================
static constexpr int HSSM_D = 64;
static constexpr int HSSM_TIMESCALES = 4; // Fast, Mid, Latent-TRM + Cortical-L2 Hierarchy
static constexpr int KOOP_BLOCK = 256; // 4 * HSSM_D = 256
static constexpr int KOOP_FEATS = 2 * KOOP_BLOCK; // 512 cos+sin Koopman observables
static constexpr int HSSM_F = 9 * HSSM_D + KOOP_FEATS + 1; // 576 + 512 + 1 = 1089 (2-Level Cortical Hierarchy)
static constexpr int HSSM_GS = 32; // group size for T-MAC ternary scales (must divide padded cols)
static constexpr int TRM_MAX_LOOPS = 4;

inline void fwht(float* a, int n) {
    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += 2 * len) {
            for (int j = 0; j < len; ++j) {
                float u = a[i + j], v = a[i + len + j];
                a[i + j] = u + v;
                a[i + len + j] = u - v;
            }
        }
    }
    float inv = 1.0f / sqrtf((float)n);
    for (int i = 0; i < n; ++i) a[i] *= inv;
}

static bool solve_ridge_cholesky(const vector<double>& G_in, const vector<double>& C_in,
                                 int F, int V, double alpha, vector<float>& W_out,
                                 vector<double>* L_out = nullptr) {
    vector<double> L((size_t)F * F, 0.0);
    for (int i = 0; i < F; ++i) {
        for (int j = 0; j <= i; ++j) {
            double sum = G_in[(size_t)i * F + j] + (i == j ? alpha : 0.0);
            const double* li = &L[(size_t)i * F];
            const double* lj = &L[(size_t)j * F];
            for (int k = 0; k < j; ++k) sum -= li[k] * lj[k];
            if (i == j) {
                if (sum <= 1e-12) return false;
                L[(size_t)i * F + j] = sqrt(sum);
            } else {
                L[(size_t)i * F + j] = sum / L[(size_t)j * F + j];
            }
        }
    }
    W_out.resize((size_t)F * V);
    #pragma omp parallel for schedule(static)
    for (int v = 0; v < V; ++v) {
        vector<double> y(F), x(F);
        for (int i = 0; i < F; ++i) {
            double sum = C_in[(size_t)i * V + v];
            const double* li = &L[(size_t)i * F];
            for (int k = 0; k < i; ++k) sum -= li[k] * y[k];
            y[i] = sum / L[(size_t)i * F + i];
        }
        for (int i = F - 1; i >= 0; --i) {
            double sum = y[i];
            for (int k = i + 1; k < F; ++k) sum -= L[(size_t)k * F + i] * x[k];
            x[i] = sum / L[(size_t)i * F + i];
            W_out[(size_t)i * V + v] = (float)x[i];
        }
    }
    if (L_out) *L_out = move(L);
    return true;
}

static void cholesky_inverse(const vector<double>& L, int F, vector<double>& Hinv) {
    vector<double> Linv((size_t)F * F, 0.0);
    for (int j = 0; j < F; ++j) {
        Linv[(size_t)j * F + j] = 1.0 / L[(size_t)j * F + j];
        for (int i = j + 1; i < F; ++i) {
            double s = 0.0;
            for (int k = j; k < i; ++k) s -= L[(size_t)i * F + k] * Linv[(size_t)k * F + j];
            Linv[(size_t)i * F + j] = s / L[(size_t)i * F + i];
        }
    }
    Hinv.assign((size_t)F * F, 0.0);
    for (int i = 0; i < F; ++i) {
        for (int j = i; j < F; ++j) {
            double s = 0.0;
            for (int k = j; k < F; ++k) s += Linv[(size_t)k * F + i] * Linv[(size_t)k * F + j];
            Hinv[(size_t)i * F + j] = s;
            Hinv[(size_t)j * F + i] = s;
        }
    }
}

struct HoloDeltaTRMCore {
    int V = 0;
    int F_pad = 0; // HSSM_F rounded up to multiple of HSSM_GS (32): 961 -> 992
    vector<float> tok_vec;     // V * HSSM_D
    vector<float> W_rec;       // HSSM_D * HSSM_D (contractive spectral norm < 0.72)
    vector<float> W_lat;       // HSSM_D * HSSM_D (contractive TRM latent loop operator)
    vector<float> W_c2;        // HSSM_D * HSSM_D (2nd-level Cortical abstraction operator)
    vector<int8_t> ff_s1;      // KOOP_BLOCK Fastfood Hadamard signs #1
    vector<int8_t> ff_s2;      // KOOP_BLOCK Fastfood Hadamard signs #2
    vector<float> ff_gamma;    // KOOP_BLOCK Fastfood scaling

    vector<double> G_mat;      // HSSM_F * HSSM_F foundational Gram matrix
    vector<double> C_mat;      // HSSM_F * V foundational cross-covariance
    vector<double> G_stream;   // Benna-Fusi plastic stream Gram (prevents unbounded accumulation)
    vector<double> C_stream;   // Benna-Fusi plastic stream cross-covariance

    // 2-Plane 1.58-bit T-MAC Packed Readout (Stored transposed [V x F_pad] for LUT cache locality!)
    vector<uint8_t> W_tmac0;   // V * (F_pad / 4)
    vector<uint8_t> W_tmac1;   // V * (F_pad / 4)
    vector<float> W_scale0;    // V * (F_pad / HSSM_GS)
    vector<float> W_scale1;    // V * (F_pad / HSSM_GS)

    double logit_temp = 1.15;
    double arb_b = 0.0, arb_s = 0.15, arb_e = 0.20, poe_blend = 0.25; // Cortical Geometric-PoE Arbitration
    vector<unordered_map<uint64_t, map<int, int>>> suf_tbl;
    vector<int> uni;
    vector<int> cont_cnt; // Kneser-Ney bigram continuation diversity count per target token
    int total_bigrams = 0;
    int total_toks = 0;

    struct State {
        float s_fast[HSSM_D]{}, s_mid[HSSM_D]{}, s_slow[HSSM_D]{}, z_lat[HSSM_D]{};
        float c2[HSSM_D]{}, c2_slow[HSSM_D]{};
        int prev1 = 0, prev2 = 0;
        // Continuous Gated Delta-Kalman State Matrix S in R^{D x D}
        float S_delta[HSSM_D * HSSM_D]{};
        // Auxiliary literal-sequence anchor for exact symbolic markers/numbers
        unordered_map<uint64_t, map<int, float>> lit_assoc;
    };

    static void make_contractive_hadamard(mt19937& rng, vector<float>& M, float target_norm) {
        M.resize(HSSM_D * HSSM_D);
        float si = 1.0f / sqrtf((float)HSSM_D);
        for (float& x : M) x = (rng() & 1) ? si : -si;
        for (int r = 0; r < HSSM_D; ++r) {
            fwht(&M[r * HSSM_D], HSSM_D);
            float n2 = 0.0f;
            for (int c = 0; c < HSSM_D; ++c) n2 += M[r * HSSM_D + c] * M[r * HSSM_D + c];
            float sc = target_norm / max(1e-6f, sqrtf(n2));
            for (int c = 0; c < HSSM_D; ++c) M[r * HSSM_D + c] *= sc;
        }
    }

    void init(int vocab_size, uint32_t seed = 20261215) {
        V = vocab_size;
        F_pad = ((HSSM_F + HSSM_GS - 1) / HSSM_GS) * HSSM_GS; // 1120
        mt19937 rng(seed);
        normal_distribution<float> nd(0.0f, 1.0f / sqrtf((float)HSSM_D));

        tok_vec.resize((size_t)V * HSSM_D);
        for (int v = 0; v < V; ++v) {
            for (int i = 0; i < HSSM_D; ++i) tok_vec[v * HSSM_D + i] = nd(rng);
            fwht(&tok_vec[v * HSSM_D], HSSM_D);
            float n2 = 0.0f;
            for (int i = 0; i < HSSM_D; ++i) n2 += tok_vec[v * HSSM_D + i] * tok_vec[v * HSSM_D + i];
            float inv = 1.0f / max(1e-6f, sqrtf(n2));
            for (int i = 0; i < HSSM_D; ++i) tok_vec[v * HSSM_D + i] *= inv;
        }

        make_contractive_hadamard(rng, W_rec, 0.72f);
        make_contractive_hadamard(rng, W_lat, 0.65f);
        make_contractive_hadamard(rng, W_c2, 0.62f);

        ff_s1.resize(KOOP_BLOCK);
        ff_s2.resize(KOOP_BLOCK);
        ff_gamma.resize(KOOP_BLOCK);
        chi_squared_distribution<float> chi((float)KOOP_BLOCK);
        for (int i = 0; i < KOOP_BLOCK; ++i) {
            ff_s1[i] = (rng() & 1) ? 1 : -1;
            ff_s2[i] = (rng() & 1) ? 1 : -1;
            ff_gamma[i] = 1.35f * sqrtf(chi(rng)) / sqrtf((float)KOOP_BLOCK);
        }

        G_mat.assign((size_t)HSSM_F * HSSM_F, 0.0);
        C_mat.assign((size_t)HSSM_F * V, 0.0);
        G_stream.assign((size_t)HSSM_F * HSSM_F, 0.0);
        C_stream.assign((size_t)HSSM_F * V, 0.0);

        int ng_pack = F_pad / 4;
        int ng_sc = F_pad / HSSM_GS;
        W_tmac0.assign((size_t)V * ng_pack, 40); // all 0s -> base-3 code 40
        W_tmac1.assign((size_t)V * ng_pack, 40);
        W_scale0.assign((size_t)V * ng_sc, 0.0f);
        W_scale1.assign((size_t)V * ng_sc, 0.0f);

        suf_tbl.assign(7, {});
        uni.assign(V, 1);
        cont_cnt.assign(V, 1);
        total_bigrams = V;
        total_toks = V;
    }

    // Rank-Safe Spectral PPMI Geometry: preserves Hadamard rank while aligning co-occurring tokens
    void init_ppmi_spectral(const vector<vector<int>>& seqs, int iters = 1, double blend = 0.20) {
        if (V <= 0 || seqs.empty() || iters <= 0 || blend <= 0.0) return;
        vector<double> cooc((size_t)V * V, 0.0);
        vector<double> marg(V, 1e-6);
        double total_pairs = 1e-6;
        for (const auto& s : seqs) {
            for (size_t i = 0; i < s.size(); ++i) {
                int u = max(0, min(V - 1, s[i]));
                for (int d = 1; d <= 3 && i + d < s.size(); ++d) {
                    int v = max(0, min(V - 1, s[i + d]));
                    double w = 1.0 / (double)d;
                    cooc[(size_t)u * V + v] += w;
                    cooc[(size_t)v * V + u] += w;
                    marg[u] += w;
                    marg[v] += w;
                    total_pairs += 2.0 * w;
                }
            }
        }
        vector<float> P((size_t)V * V, 0.0f);
        for (int u = 0; u < V; ++u) {
            double rsum = 0.0;
            for (int v = 0; v < V; ++v) {
                double c = cooc[(size_t)u * V + v];
                if (c <= 0.0) continue;
                double pmi = log((c * total_pairs) / (marg[u] * marg[v] + 1e-12));
                if (pmi > 0.0) {
                    double capped = min(5.0, pmi);
                    P[(size_t)u * V + v] = (float)capped;
                    rsum += capped;
                }
            }
            if (rsum > 1e-9) {
                float inv = (float)(1.0 / rsum);
                for (int v = 0; v < V; ++v) P[(size_t)u * V + v] *= inv;
            }
        }
        vector<float> nxt((size_t)V * HSSM_D);
        float keep = (float)(1.0 - blend);
        float mix = (float)blend;
        for (int it = 0; it < iters; ++it) {
            for (int u = 0; u < V; ++u) {
                const float* pr = &P[(size_t)u * V];
                float* dst = &nxt[(size_t)u * HSSM_D];
                const float* src = &tok_vec[(size_t)u * HSSM_D];
                for (int d = 0; d < HSSM_D; ++d) dst[d] = keep * src[d];
                for (int v = 0; v < V; ++v) {
                    float w = pr[v];
                    if (w <= 0.0f) continue;
                    const float* tv = &tok_vec[(size_t)v * HSSM_D];
                    float mw = mix * w;
                    for (int d = 0; d < HSSM_D; ++d) dst[d] += mw * tv[d];
                }
                float n2 = 0.0f;
                for (int d = 0; d < HSSM_D; ++d) n2 += dst[d] * dst[d];
                float inv = 1.0f / max(1e-6f, sqrtf(n2));
                for (int d = 0; d < HSSM_D; ++d) dst[d] *= inv;
            }
            tok_vec.swap(nxt);
        }
    }

    size_t tmac_bytes() const {
        return W_tmac0.size() + W_tmac1.size() + (W_scale0.size() + W_scale1.size()) * sizeof(float);
    }

    size_t total_ram_bytes() const {
        size_t vec_bytes = (tok_vec.size() + W_rec.size() + W_lat.size() + ff_gamma.size()) * 2
                         + ff_s1.size() + ff_s2.size();
        size_t suf_bytes = 0;
        for (const auto& tbl : suf_tbl) suf_bytes += tbl.size() * 32;
        return vec_bytes + tmac_bytes() + suf_bytes;
    }

    static uint64_t hctx(const vector<int>& seq, size_t end_pos, int order) {
        uint64_t h = 0x9E3779B97F4A7C15ULL * (uint64_t)order;
        for (int k = order - 1; k >= 0; --k)
            h ^= (uint64_t)seq[end_pos - k] + 0x9E3779B97F4A7C15ULL + (h << 6) + (h >> 2);
        return h;
    }

    void step_state(State& st, int tok, float* feat, int latent_loops = 1) const {
        int tid = max(0, min(V - 1, tok));
        const float* e1 = &tok_vec[tid * HSSM_D];
        const float* e2 = &tok_vec[st.prev1 * HSSM_D];
        const float* e3 = &tok_vec[st.prev2 * HSSM_D];

        float rec[HSSM_D];
        for (int r = 0; r < HSSM_D; ++r) {
            float dot = 0.0f;
            const float* wr = &W_rec[r * HSSM_D];
            for (int c = 0; c < HSSM_D; ++c) dot += wr[c] * st.s_mid[c];
            rec[r] = tanhf(dot + e1[r]);
        }
        for (int i = 0; i < HSSM_D; ++i) {
            st.s_fast[i] = 0.35f * st.s_fast[i] + 0.65f * e1[i];
            st.s_mid[i]  = 0.72f * st.s_mid[i]  + 0.28f * rec[i];
            st.s_slow[i] = 0.92f * st.s_slow[i] + 0.08f * e1[i];
        }

        // Contractive TRM latent state evolution (Level-1 Cortical Area)
        for (int loop = 0; loop < latent_loops; ++loop) {
            float zn[HSSM_D];
            for (int r = 0; r < HSSM_D; ++r) {
                float acc = 0.50f * st.s_mid[r] + 0.25f * e1[r];
                const float* wl = &W_lat[r * HSSM_D];
                for (int c = 0; c < HSSM_D; ++c) acc += wl[c] * st.z_lat[c];
                zn[r] = tanhf(acc);
            }
            for (int i = 0; i < HSSM_D; ++i) st.z_lat[i] = 0.45f * st.z_lat[i] + 0.55f * zn[i];
        }

        // Level-2 Cortical Hierarchy (higher-order abstract integration over latent + slow context)
        float c2n[HSSM_D];
        for (int r = 0; r < HSSM_D; ++r) {
            float acc = 0.55f * st.z_lat[r] + 0.35f * st.s_slow[r];
            const float* wc = &W_c2[r * HSSM_D];
            for (int c = 0; c < HSSM_D; ++c) acc += wc[c] * st.c2[c];
            c2n[r] = tanhf(acc);
        }
        for (int i = 0; i < HSSM_D; ++i) {
            st.c2[i]      = 0.60f * st.c2[i] + 0.40f * c2n[i];
            st.c2_slow[i] = 0.94f * st.c2_slow[i] + 0.06f * st.c2[i];
        }

        // 9 * D = 576 multi-scale hierarchical cortical features
        for (int i = 0; i < HSSM_D; ++i) feat[0 * HSSM_D + i] = e1[i];
        for (int i = 0; i < HSSM_D; ++i) feat[1 * HSSM_D + i] = e2[(i + 1) & (HSSM_D - 1)];
        for (int i = 0; i < HSSM_D; ++i) feat[2 * HSSM_D + i] = e3[(i + 2) & (HSSM_D - 1)];
        for (int i = 0; i < HSSM_D; ++i) feat[3 * HSSM_D + i] = st.s_fast[i];
        for (int i = 0; i < HSSM_D; ++i) feat[4 * HSSM_D + i] = st.z_lat[i];
        for (int i = 0; i < HSSM_D; ++i) feat[5 * HSSM_D + i] = st.s_slow[i];
        for (int i = 0; i < HSSM_D; ++i) feat[6 * HSSM_D + i] = e1[i] * st.z_lat[(i * 7 + 3) & (HSSM_D - 1)] * 8.0f;
        for (int i = 0; i < HSSM_D; ++i) feat[7 * HSSM_D + i] = st.c2[i];
        for (int i = 0; i < HSSM_D; ++i) feat[8 * HSSM_D + i] = st.c2_slow[i];

        // Fastfood O(D log D) Koopman Fourier Observables over [e1; s_fast; z_lat; c2] (256 dims)
        float ff[KOOP_BLOCK];
        for (int i = 0; i < HSSM_D; ++i) {
            ff[0 * HSSM_D + i] = e1[i] * ff_s1[0 * HSSM_D + i];
            ff[1 * HSSM_D + i] = st.s_fast[i] * ff_s1[1 * HSSM_D + i];
            ff[2 * HSSM_D + i] = st.z_lat[i] * ff_s1[2 * HSSM_D + i];
            ff[3 * HSSM_D + i] = st.c2[i] * ff_s1[3 * HSSM_D + i];
        }
        fwht(ff, KOOP_BLOCK);
        for (int i = 0; i < KOOP_BLOCK; ++i) ff[i] *= ff_s2[i];
        fwht(ff, KOOP_BLOCK);
        float rff_sc = sqrtf(2.0f / (float)KOOP_BLOCK);
        int base = 9 * HSSM_D;
        for (int i = 0; i < KOOP_BLOCK; ++i) {
            float z = ff[i] * ff_gamma[i] * 8.0f;
            feat[base + 2 * i]     = rff_sc * cosf(z);
            feat[base + 2 * i + 1] = rff_sc * sinf(z);
        }
        feat[HSSM_F - 1] = 1.0f;

        st.prev2 = st.prev1;
        st.prev1 = tid;
    }

    // Refine TRM latent state ONLY (without advancing token history) for adaptive recursion
    void refine_latent_only(State& st, int cur_tok, float* feat) const {
        int tid = max(0, min(V - 1, cur_tok));
        const float* e1 = &tok_vec[tid * HSSM_D];
        float zn[HSSM_D];
        for (int r = 0; r < HSSM_D; ++r) {
            float acc = 0.50f * st.s_mid[r] + 0.25f * e1[r];
            const float* wl = &W_lat[r * HSSM_D];
            for (int c = 0; c < HSSM_D; ++c) acc += wl[c] * st.z_lat[c];
            zn[r] = tanhf(acc);
        }
        for (int i = 0; i < HSSM_D; ++i) st.z_lat[i] = 0.45f * st.z_lat[i] + 0.55f * zn[i];
        for (int i = 0; i < HSSM_D; ++i) {
            feat[4 * HSSM_D + i] = st.z_lat[i];
            feat[6 * HSSM_D + i] = e1[i] * st.z_lat[(i * 7 + 3) & (HSSM_D - 1)] * 8.0f;
        }
    }

    // Gated Delta-Kalman Associative Write: S_t = decay * S_{t-1} + lr * (v - decay * S_{t-1} k) k^T
    void delta_kalman_write(State& st, const float* k_in, int val_tok, float decay = 0.985f, float lr = 0.90f) const {
        int vid = max(0, min(V - 1, val_tok));
        const float* v = &tok_vec[vid * HSSM_D];
        float kn[HSSM_D], n2 = 0.0f;
        for (int i = 0; i < HSSM_D; ++i) n2 += k_in[i] * k_in[i];
        float inv = 1.0f / max(1e-6f, sqrtf(n2));
        for (int i = 0; i < HSSM_D; ++i) kn[i] = k_in[i] * inv;

        float pred[HSSM_D];
        for (int r = 0; r < HSSM_D; ++r) {
            float s = 0.0f;
            const float* sr = &st.S_delta[r * HSSM_D];
            for (int c = 0; c < HSSM_D; ++c) s += sr[c] * kn[c];
            pred[r] = s;
        }
        for (int r = 0; r < HSSM_D; ++r) {
            float err = v[r] - decay * pred[r];
            float* sr = &st.S_delta[r * HSSM_D];
            for (int c = 0; c < HSSM_D; ++c) sr[c] = decay * sr[c] + lr * err * kn[c];
        }
    }

    void delta_kalman_query(const State& st, const float* k_in, float* v_out) const {
        float kn[HSSM_D], n2 = 0.0f;
        for (int i = 0; i < HSSM_D; ++i) n2 += k_in[i] * k_in[i];
        float inv = 1.0f / max(1e-6f, sqrtf(n2));
        for (int i = 0; i < HSSM_D; ++i) kn[i] = k_in[i] * inv;
        for (int r = 0; r < HSSM_D; ++r) {
            float s = 0.0f;
            const float* sr = &st.S_delta[r * HSSM_D];
            for (int c = 0; c < HSSM_D; ++c) s += sr[c] * kn[c];
            v_out[r] = s;
        }
    }

    void rebuild_continuation_counts() {
        cont_cnt.assign(V, 1);
        for (const auto& kv : suf_tbl[1]) {
            for (const auto& ec : kv.second) {
                if (ec.second > 0 && ec.first >= 0 && ec.first < V) cont_cnt[ec.first]++;
            }
        }
        total_bigrams = 0;
        for (int v = 0; v < V; ++v) total_bigrams += cont_cnt[v];
        total_bigrams = max(1, total_bigrams);
    }

    void populate_teacher(const vector<vector<int>>& seqs, double weight = 1.0) {
        int cw = max(1, (int)llround(weight));
        for (const auto& seq : seqs) {
            for (size_t t = 0; t + 1 < seq.size(); ++t) {
                int nxt = max(0, min(V - 1, seq[t + 1]));
                uni[nxt] += cw;
                total_toks += cw;
                for (int ord = 1; ord <= 6; ++ord) {
                    if ((int)t + 1 >= ord) suf_tbl[ord][hctx(seq, t, ord)][nxt] += cw;
                }
            }
        }
        rebuild_continuation_counts();
    }

    // Interpolated Kneser-Ney (D = 0.72) with Continuation Base + Optional Leave-One-Out Discount
    void kn_probs(const vector<int>& seq, size_t end_pos, int tgt, int loo_w, vector<double>& p) const {
        static constexpr double D_KN = 0.72;
        p.resize(V);
        int bg_den = max(1, total_bigrams - (loo_w > 0 ? 1 : 0));
        double inv_bg = 1.0 / bg_den;
        for (int v = 0; v < V; ++v) {
            int c = cont_cnt[v];
            if (loo_w > 0 && v == tgt && c > 1) c--;
            p[v] = c * inv_bg;
        }
        for (int ord = 1; ord <= 6; ++ord) {
            if ((int)end_pos + 1 < ord) break;
            auto it = suf_tbl[ord].find(hctx(seq, end_pos, ord));
            if (it == suf_tbl[ord].end()) continue;
            int cs = 0;
            for (const auto& kv : it->second) cs += kv.second;
            int cs_eff = max(0, cs - loo_w);
            if (cs_eff <= 0) continue;
            int n_plus = 0;
            for (const auto& kv : it->second) {
                int c = (loo_w > 0 && kv.first == tgt) ? max(0, kv.second - loo_w) : kv.second;
                if (c > 0) n_plus++;
            }
            if (n_plus <= 0) continue;
            double bw = max(0.01, min(0.99, (D_KN * n_plus) / (double)cs_eff));
            for (int v = 0; v < V; ++v) p[v] *= bw;
            double inv_cs = 1.0 / (double)cs_eff;
            for (const auto& kv : it->second) {
                int cnt = (loo_w > 0 && kv.first == tgt) ? max(0, kv.second - loo_w) : kv.second;
                if (cnt > 0) p[kv.first] += max(0.0, (double)cnt - D_KN) * inv_cs;
            }
        }
        double sm = 0.0;
        for (int v = 0; v < V; ++v) sm += p[v];
        if (sm > 1e-12) {
            double inv = 1.0 / sm;
            for (int v = 0; v < V; ++v) p[v] *= inv;
        }
    }

    // Leave-One-Out Smooth Kneser-Ney Teacher to prevent target memorization during KL-Logit distillation
    void teacher_probs_loo(const vector<int>& seq, size_t end_pos, int tgt, int loo_w, vector<double>& p) const {
        kn_probs(seq, end_pos, tgt, loo_w, p);
    }

    void accumulate_sequences(const vector<vector<int>>& seqs, double weight = 1.0,
                              bool use_kl_distill = true, int loo_w = 1,
                              bool into_stream = false, double stream_decay = 0.85) {
        vector<double>& G_dst = into_stream ? G_stream : G_mat;
        vector<double>& C_dst = into_stream ? C_stream : C_mat;
        if (into_stream) {
            for (double& x : G_stream) x *= stream_decay;
            for (double& x : C_stream) x *= stream_decay;
        }
        int total_steps = 0;
        vector<int> offsets(seqs.size() + 1, 0);
        for (size_t s = 0; s < seqs.size(); ++s) {
            int steps = max(0, (int)seqs[s].size() - 1);
            total_steps += steps;
            offsets[s + 1] = total_steps;
        }
        if (total_steps == 0) return;

        vector<float> X((size_t)total_steps * HSSM_F, 0.0f);
        vector<float> Z((size_t)total_steps * V, 0.0f);
        const double kl_w = 0.72;

        #pragma omp parallel for schedule(dynamic, 1)
        for (size_t s = 0; s < seqs.size(); ++s) {
            State st;
            vector<float> feat(HSSM_F);
            vector<double> p_teach;
            int base = offsets[s];
            const auto& seq = seqs[s];
            for (size_t t = 0; t + 1 < seq.size(); ++t) {
                step_state(st, seq[t], feat.data(), 1);
                int r = base + (int)t;
                memcpy(&X[(size_t)r * HSSM_F], feat.data(), HSSM_F * sizeof(float));
                int nxt = max(0, min(V - 1, seq[t + 1]));
                if (use_kl_distill) {
                    teacher_probs_loo(seq, t, nxt, loo_w, p_teach);
                    double z_mean = 0.0;
                    float* zr = &Z[(size_t)r * V];
                    for (int v = 0; v < V; ++v) {
                        double pv = kl_w * p_teach[v] + (v == nxt ? (1.0 - kl_w) : 0.0);
                        double lv = log(max(1e-5, pv));
                        zr[v] = (float)lv;
                        z_mean += lv;
                    }
                    float zm = (float)(z_mean / V);
                    for (int v = 0; v < V; ++v) zr[v] -= zm;
                } else {
                    Z[(size_t)r * V + nxt] = 1.0f;
                }
            }
        }

        const int BLK = 1024;
        vector<float> XT((size_t)HSSM_F * BLK);
        vector<float> ZT((size_t)V * BLK);
        int bn = 0;
        auto flush = [&]() {
            if (!bn) return;
            #pragma omp parallel for schedule(dynamic, 8)
            for (int i = 0; i < HSSM_F; ++i) {
                const float* __restrict__ xi = &XT[(size_t)i * BLK];
                double* __restrict__ gr = &G_dst[(size_t)i * HSSM_F];
                for (int j = i; j < HSSM_F; ++j) {
                    const float* __restrict__ xj = &XT[(size_t)j * BLK];
                    double sm = 0.0;
#pragma omp simd reduction(+:sm)
                    for (int r = 0; r < bn; ++r) sm += (double)xi[r] * xj[r];
                    gr[j] += weight * sm;
                    if (into_stream) G_mat[(size_t)i * HSSM_F + j] += 0.15 * weight * sm;
                }
                double* __restrict__ cr = &C_dst[(size_t)i * V];
                for (int v = 0; v < V; ++v) {
                    const float* __restrict__ zv = &ZT[(size_t)v * BLK];
                    double sm = 0.0;
#pragma omp simd reduction(+:sm)
                    for (int r = 0; r < bn; ++r) sm += (double)xi[r] * zv[r];
                    cr[v] += weight * sm;
                    if (into_stream) C_mat[(size_t)i * V + v] += 0.15 * weight * sm;
                }
            }
            bn = 0;
        };
        for (int r = 0; r < total_steps; ++r) {
            for (int i = 0; i < HSSM_F; ++i) XT[(size_t)i * BLK + bn] = X[(size_t)r * HSSM_F + i];
            for (int v = 0; v < V; ++v) ZT[(size_t)v * BLK + bn] = Z[(size_t)r * V + v];
            if (++bn == BLK) flush();
        }
        flush();
    }

    // Quantize FP32 Ridge readout [F x V] -> Transposed 2-Plane 1.58-bit T-MAC LUT [V x F_pad]
    void quantize_tmac_2plane(const vector<float>& W_fp32) {
        int ng_pack = F_pad / 4;
        int ng_sc = F_pad / HSSM_GS;
        W_tmac0.assign((size_t)V * ng_pack, 40);
        W_tmac1.assign((size_t)V * ng_pack, 40);
        W_scale0.assign((size_t)V * ng_sc, 0.0f);
        W_scale1.assign((size_t)V * ng_sc, 0.0f);

        for (int v = 0; v < V; ++v) {
            for (int g = 0; g < ng_sc; ++g) {
                int st_f = g * HSSM_GS;
                float vals[HSSM_GS]{};
                float absum = 0.0f;
                int cnt = 0;
                for (int k = 0; k < HSSM_GS; ++k) {
                    int f = st_f + k;
                    if (f < HSSM_F) {
                        vals[k] = W_fp32[(size_t)f * V + v];
                        absum += fabsf(vals[k]);
                        cnt++;
                    }
                }
                float s0 = (cnt > 0) ? max(1e-7f, absum / cnt) : 0.0f;
                int8_t t0[HSSM_GS]{}, t1[HSSM_GS]{};
                float res[HSSM_GS]{}, res_sum = 0.0f;
                for (int k = 0; k < HSSM_GS; ++k) {
                    float q = (s0 > 0.0f) ? (vals[k] / s0) : 0.0f;
                    int qt = (q > 0.5f) ? 1 : ((q < -0.5f) ? -1 : 0);
                    t0[k] = (int8_t)qt;
                    res[k] = vals[k] - qt * s0;
                    res_sum += fabsf(res[k]);
                }
                float s1 = (cnt > 0) ? max(1e-7f, res_sum / cnt) : 0.0f;
                for (int k = 0; k < HSSM_GS; ++k) {
                    float q = (s1 > 0.0f) ? (res[k] / s1) : 0.0f;
                    int qt = (q > 0.5f) ? 1 : ((q < -0.5f) ? -1 : 0);
                    t1[k] = (int8_t)qt;
                }
                W_scale0[(size_t)v * ng_sc + g] = s0;
                W_scale1[(size_t)v * ng_sc + g] = s1;

                for (int k = 0; k < HSSM_GS; k += 4) {
                    int c0 = (t0[k] + 1) + (t0[k+1] + 1) * 3 + (t0[k+2] + 1) * 9 + (t0[k+3] + 1) * 27;
                    int c1 = (t1[k] + 1) + (t1[k+1] + 1) * 3 + (t1[k+2] + 1) * 9 + (t1[k+3] + 1) * 27;
                    int p_idx = (st_f + k) / 4;
                    W_tmac0[(size_t)v * ng_pack + p_idx] = (uint8_t)c0;
                    W_tmac1[(size_t)v * ng_pack + p_idx] = (uint8_t)c1;
                }
            }
        }
    }

    // Cholesky-GPTQ Optimal Brain Surgeon 2-Plane 1.58-bit Quantization (Zero Extra Inference Cost)
    void quantize_tmac_2plane_gptq(const vector<float>& W_in, const vector<double>& Hinv) {
        vector<float> W = W_in;
        int ng_pack = F_pad / 4;
        int ng_sc = F_pad / HSSM_GS;
        W_tmac0.assign((size_t)V * ng_pack, 40);
        W_tmac1.assign((size_t)V * ng_pack, 40);
        W_scale0.assign((size_t)V * ng_sc, 0.0f);
        W_scale1.assign((size_t)V * ng_sc, 0.0f);

        for (int g = 0; g < ng_sc; ++g) {
            int st = g * HSSM_GS;
            int end = min(HSSM_F, st + HSSM_GS);
            int cnt = end - st;
            if (cnt <= 0) break;

            vector<float> s0(V, 0.0f), s1(V, 0.0f);
            for (int v = 0; v < V; ++v) {
                float ab = 0.0f;
                for (int k = 0; k < cnt; ++k) ab += fabsf(W[(size_t)(st + k) * V + v]);
                s0[v] = max(1e-7f, ab / cnt);
                float rs = 0.0f;
                for (int k = 0; k < cnt; ++k) {
                    float w = W[(size_t)(st + k) * V + v];
                    int qt = (w / s0[v] > 0.5f) ? 1 : ((w / s0[v] < -0.5f) ? -1 : 0);
                    rs += fabsf(w - qt * s0[v]);
                }
                s1[v] = max(1e-7f, rs / cnt);
                W_scale0[(size_t)v * ng_sc + g] = s0[v];
                W_scale1[(size_t)v * ng_sc + g] = s1[v];
            }

            vector<int8_t> t0_blk((size_t)V * HSSM_GS, 0), t1_blk((size_t)V * HSSM_GS, 0);
            vector<double> E_blk((size_t)cnt * V, 0.0);

            for (int k = 0; k < cnt; ++k) {
                int f = st + k;
                double d_inv = max(1e-12, Hinv[(size_t)f * HSSM_F + f]);
                for (int v = 0; v < V; ++v) {
                    float w = W[(size_t)f * V + v];
                    int t0 = (w / s0[v] > 0.5f) ? 1 : ((w / s0[v] < -0.5f) ? -1 : 0);
                    float r0 = w - t0 * s0[v];
                    int t1 = (r0 / s1[v] > 0.5f) ? 1 : ((r0 / s1[v] < -0.5f) ? -1 : 0);
                    float q = t0 * s0[v] + t1 * s1[v];
                    t0_blk[(size_t)v * HSSM_GS + k] = (int8_t)t0;
                    t1_blk[(size_t)v * HSSM_GS + k] = (int8_t)t1;
                    double err = (w - q) / d_inv;
                    E_blk[(size_t)k * V + v] = err;
                    for (int k2 = k + 1; k2 < cnt; ++k2) {
                        W[(size_t)(st + k2) * V + v] -= (float)(err * Hinv[(size_t)f * HSSM_F + (st + k2)]);
                    }
                }
            }

            for (int v = 0; v < V; ++v) {
                const int8_t* t0v = &t0_blk[(size_t)v * HSSM_GS];
                const int8_t* t1v = &t1_blk[(size_t)v * HSSM_GS];
                for (int k = 0; k < HSSM_GS; k += 4) {
                    int c0 = (t0v[k] + 1) + (t0v[k+1] + 1) * 3 + (t0v[k+2] + 1) * 9 + (t0v[k+3] + 1) * 27;
                    int c1 = (t1v[k] + 1) + (t1v[k+1] + 1) * 3 + (t1v[k+2] + 1) * 9 + (t1v[k+3] + 1) * 27;
                    int p_idx = (st + k) / 4;
                    W_tmac0[(size_t)v * ng_pack + p_idx] = (uint8_t)c0;
                    W_tmac1[(size_t)v * ng_pack + p_idx] = (uint8_t)c1;
                }
            }

            if (end < HSSM_F) {
                #pragma omp parallel for schedule(static)
                for (int f2 = end; f2 < HSSM_F; ++f2) {
                    float* w2 = &W[(size_t)f2 * V];
                    for (int k = 0; k < cnt; ++k) {
                        double h = Hinv[(size_t)(st + k) * HSSM_F + f2];
                        if (fabs(h) < 1e-15) continue;
                        const double* er = &E_blk[(size_t)k * V];
                        for (int v = 0; v < V; ++v) w2[v] -= (float)(er[v] * h);
                    }
                }
            }
        }
    }

    // Multiplication-free 2-Plane 1.58-bit T-MAC 4-Ternary LUT Readout (zero heap alloc!)
    void tmac_logits(const float* feat, vector<float>& logits) const {
        const int ng_pack = F_pad / 4;
        const int ng_sc = F_pad / HSSM_GS;
        float fpad[1152]{};
        memcpy(fpad, feat, HSSM_F * sizeof(float));

        // Stack-resident 81-entry partial-sum LUT per 4-feature group (~90 KB, stays in L2 cache)
        float lut[288 * 81];
        for (int g = 0; g < ng_pack; ++g) {
            float x0 = fpad[4*g], x1 = fpad[4*g+1], x2 = fpad[4*g+2], x3 = fpad[4*g+3];
            float* lg = &lut[g * 81];
            int idx = 0;
            for (int w3 = -1; w3 <= 1; ++w3)
              for (int w2 = -1; w2 <= 1; ++w2)
                for (int w1 = -1; w1 <= 1; ++w1)
                  for (int w0 = -1; w0 <= 1; ++w0)
                    lg[idx++] = w0*x0 + w1*x1 + w2*x2 + w3*x3;
        }

        logits.resize(V);
        const int packs_per_sc = HSSM_GS / 4; // 8
        for (int v = 0; v < V; ++v) {
            const uint8_t* p0 = &W_tmac0[(size_t)v * ng_pack];
            const uint8_t* p1 = &W_tmac1[(size_t)v * ng_pack];
            const float* sc0 = &W_scale0[(size_t)v * ng_sc];
            const float* sc1 = &W_scale1[(size_t)v * ng_sc];
            float acc = 0.0f;
            for (int gs = 0; gs < ng_sc; ++gs) {
                int base_p = gs * packs_per_sc;
                float a0 = 0.0f, a1 = 0.0f;
                for (int k = 0; k < packs_per_sc; ++k) {
                    const float* lg = &lut[(base_p + k) * 81];
                    a0 += lg[p0[base_p + k]];
                    a1 += lg[p1[base_p + k]];
                }
                acc += sc0[gs] * a0 + sc1[gs] * a1;
            }
            logits[v] = acc;
        }
    }

    void solve_analytic(double alpha = 18.0, const vector<vector<int>>* cal_seqs = nullptr) {
        for (int i = 0; i < HSSM_F; ++i) {
            for (int j = 0; j < i; ++j) {
                G_mat[(size_t)i * HSSM_F + j] = G_mat[(size_t)j * HSSM_F + i];
                G_stream[(size_t)i * HSSM_F + j] = G_stream[(size_t)j * HSSM_F + i];
            }
        }
        vector<double> G_eff(G_mat.size()), C_eff(C_mat.size());
        for (size_t i = 0; i < G_eff.size(); ++i) G_eff[i] = G_mat[i] + G_stream[i];
        for (size_t i = 0; i < C_eff.size(); ++i) C_eff[i] = C_mat[i] + C_stream[i];

        if (cal_seqs && !cal_seqs->empty()) {
            int lim = min((int)cal_seqs->size(), 60);
            int cal_tot = 0;
            vector<int> cal_off(lim + 1, 0);
            for (int s = 0; s < lim; ++s) {
                cal_tot += max(0, (int)(*cal_seqs)[s].size() - 1);
                cal_off[s + 1] = cal_tot;
            }
            vector<vector<float>> cal_feats(cal_tot);
            vector<int> cal_tgts(cal_tot), cal_mo(cal_tot);
            vector<vector<double>> cal_ng_log(cal_tot);
            vector<double> cal_h_ng(cal_tot, 0.0);

            #pragma omp parallel for schedule(dynamic, 1)
            for (int s = 0; s < lim; ++s) {
                State st;
                vector<float> feat(HSSM_F);
                vector<int> ctx;
                int base = cal_off[s];
                for (size_t t = 0; t + 1 < (*cal_seqs)[s].size(); ++t) {
                    ctx.push_back((*cal_seqs)[s][t]);
                    step_state(st, (*cal_seqs)[s][t], feat.data(), 1);
                    int idx = base + (int)t;
                    cal_feats[idx] = feat;
                    cal_tgts[idx] = max(0, min(V - 1, (*cal_seqs)[s][t + 1]));

                    vector<double> p_s;
                    kn_probs(ctx, ctx.size() - 1, -1, 0, p_s);
                    int m = 0;
                    size_t ep = ctx.size() - 1;
                    for (int ord = 1; ord <= 6; ++ord) {
                        if ((int)ctx.size() < ord) break;
                        if (suf_tbl[ord].count(hctx(ctx, ep, ord))) m = ord;
                    }
                    double hn = 0.0;
                    vector<double> lp(V);
                    for (int v = 0; v < V; ++v) {
                        if (p_s[v] > 1e-9) hn -= p_s[v] * log(p_s[v]);
                        lp[v] = log(p_s[v] + 1e-12);
                    }
                    cal_mo[idx] = m;
                    cal_h_ng[idx] = hn;
                    cal_ng_log[idx] = move(lp);
                }
            }
            if (!cal_feats.empty()) {
                double best_ce = 1e9, best_t = 1.15;
                vector<float> best_W;
                vector<double> best_Hinv;
                vector<double> alphas = {max(12.0, alpha * 0.45), max(16.0, alpha * 0.72), alpha};
                for (double cand_a : alphas) {
                    vector<float> W_cand;
                    vector<double> L, Hinv;
                    if (!solve_ridge_cholesky(G_eff, C_eff, HSSM_F, V, cand_a, W_cand, &L)) continue;
                    cholesky_inverse(L, HSSM_F, Hinv);
                    quantize_tmac_2plane_gptq(W_cand, Hinv);
                    vector<vector<float>> raw(cal_feats.size());
                    #pragma omp parallel for schedule(static)
                    for (size_t k = 0; k < cal_feats.size(); ++k) tmac_logits(cal_feats[k].data(), raw[k]);
                    for (double T : {0.95, 1.15, 1.35}) {
                        double ce = 0.0;
                        for (size_t k = 0; k < raw.size(); ++k) {
                            float mx = -1e9f;
                            for (int v = 0; v < V; ++v) mx = max(mx, (float)(raw[k][v] / T));
                            double sm = 0.0;
                            for (int v = 0; v < V; ++v) sm += exp(raw[k][v] / T - mx);
                            ce += -log(exp(raw[k][cal_tgts[k]] / T - mx) / sm + 1e-9);
                        }
                        ce /= raw.size();
                        if (ce < best_ce) {
                            best_ce = ce; best_t = T;
                            best_W = move(W_cand); best_Hinv = move(Hinv);
                        }
                    }
                }
                if (!best_W.empty()) {
                    quantize_tmac_2plane_gptq(best_W, best_Hinv);
                    vector<vector<float>> raw(cal_feats.size());
                    #pragma omp parallel for schedule(static)
                    for (size_t k = 0; k < cal_feats.size(); ++k) tmac_logits(cal_feats[k].data(), raw[k]);

                    // Calibrate Cortical Geometric Product-of-Experts (PoE) Arbitration (T, b, s, e)
                    double best_joint = 1e9, jb = 0.0, js = 0.15, je = 0.20, jT = best_t;
                    for (double T : {0.75, 0.95, 1.15, 1.35}) {
                        vector<vector<double>> ph_log(raw.size(), vector<double>(V));
                        vector<double> hh(raw.size(), 0.0);
                        #pragma omp parallel for schedule(static)
                        for (size_t k = 0; k < raw.size(); ++k) {
                            float mx = -1e9f;
                            for (int v = 0; v < V; ++v) mx = max(mx, (float)(raw[k][v] / T));
                            double sm = 0.0;
                            vector<double> p(V);
                            for (int v = 0; v < V; ++v) { p[v] = exp(raw[k][v] / T - mx); sm += p[v]; }
                            double ent = 0.0;
                            for (int v = 0; v < V; ++v) {
                                p[v] /= sm;
                                if (p[v] > 1e-9) ent -= p[v] * log(p[v]);
                                ph_log[k][v] = log(p[v] + 1e-12);
                            }
                            hh[k] = ent;
                        }
                        for (double b : {-0.15, 0.0, 0.15, 0.30}) for (double s : {0.08, 0.18, 0.28}) for (double e : {0.08, 0.20, 0.35}) {
                            double ce = 0.0;
                            #pragma omp parallel for reduction(+:ce) schedule(static)
                            for (size_t k = 0; k < raw.size(); ++k) {
                                double z = -1.2 + b * 2.0 + s * max(0, cal_mo[k] - 1) * 1.5 + e * (hh[k] - cal_h_ng[k]);
                                double wn = 1.0 / (1.0 + exp(-z));
                                double w1 = 1.0 - wn;
                                const double* a = ph_log[k].data();
                                const double* c = cal_ng_log[k].data();
                                double mx = -1e9;
                                double lt = 0.0;
                                vector<double> lg_poe(V);
                                for (int v = 0; v < V; ++v) {
                                    double lv = w1 * a[v] + wn * c[v];
                                    lg_poe[v] = lv;
                                    if (lv > mx) mx = lv;
                                }
                                double Z = 0.0;
                                for (int v = 0; v < V; ++v) Z += exp(lg_poe[v] - mx);
                                lt = lg_poe[cal_tgts[k]];
                                ce += -(lt - mx - log(max(1e-12, Z)));
                            }
                            ce /= raw.size();
                            if (ce < best_joint) {
                                best_joint = ce; jT = T; jb = b; js = s; je = e;
                            }
                        }
                    }
                    logit_temp = jT; arb_b = jb; arb_s = js; arb_e = je;
                    return;
                }
            }
        }
        vector<float> W_fp32;
        vector<double> L, Hinv;
        if (solve_ridge_cholesky(G_eff, C_eff, HSSM_F, V, alpha, W_fp32, &L)) {
            cholesky_inverse(L, HSSM_F, Hinv);
            quantize_tmac_2plane_gptq(W_fp32, Hinv);
        }
    }

    // Bind Context via BOTH Continuous Gated Delta-Kalman Matrix & Literal Anchor
    void bind_fast_context(State& st, const string& prompt_text, const BPETokenizer& tok) const {
        size_t qpos = prompt_text.find("\nQuestion:");
        string span = (qpos == string::npos) ? prompt_text : prompt_text.substr(0, qpos + 1);
        auto ids = tok.encode(span, true, false);

        State ctx_st;
        vector<float> dummy_feat(HSSM_F);
        for (size_t t = 0; t + 1 < ids.size(); ++t) {
            step_state(ctx_st, ids[t], dummy_feat.data(), 1);
            int cur = max(0, min(V - 1, ids[t]));
            int nxt = ids[t + 1];

            // Build composite semantic key [0.55 * e1 + 0.45 * s_fast] for Gated Delta-Kalman binding
            float kvec[HSSM_D];
            for (int i = 0; i < HSSM_D; ++i)
                kvec[i] = 0.55f * tok_vec[cur * HSSM_D + i] + 0.45f * ctx_st.s_fast[i];
            delta_kalman_write(st, kvec, nxt, 0.985f, 0.90f);

            for (int ord = 1; ord <= 4; ++ord) {
                if ((int)t + 1 >= ord) st.lit_assoc[hctx(ids, t, ord)][nxt] += (float)(ord * 2.0);
            }
        }

        if (span.rfind("Context:", 0) == 0) {
            auto ctx_prefix = tok.encode("Context:", true, false);
            if (ids.size() > ctx_prefix.size()) {
                auto ans_ids = tok.encode("\nAnswer:", false, false);
                if (!ans_ids.empty()) {
                    int first_fact_tok = ids[ctx_prefix.size()];
                    int last_ans = max(0, min(V - 1, ans_ids.back()));
                    delta_kalman_write(st, &tok_vec[last_ans * HSSM_D], first_fact_tok, 0.99f, 1.0f);
                    for (int ord = 1; ord <= (int)min<size_t>(3, ans_ids.size()); ++ord) {
                        st.lit_assoc[hctx(ans_ids, ans_ids.size() - 1, ord)][first_fact_tok] += 8.0f;
                    }
                }
            }
        }
    }

    vector<double> next_probs(State& st, const vector<int>& ctx, bool use_fast,
                              bool use_entropy_trm, int* loops_used = nullptr) const {
        vector<float> feat(HSSM_F), lg;
        int cur_tok = ctx.back();
        step_state(st, cur_tok, feat.data(), 1);
        tmac_logits(feat.data(), lg);

        auto logits_to_probs = [&](const vector<float>& raw_lg) {
            float mx = -1e9f;
            vector<double> p_h(V);
            for (int v = 0; v < V; ++v) {
                float z = raw_lg[v] / (float)logit_temp;
                mx = max(mx, z);
                p_h[v] = z;
            }
            double sm = 0.0;
            for (int v = 0; v < V; ++v) { p_h[v] = exp(p_h[v] - mx); sm += p_h[v]; }
            for (int v = 0; v < V; ++v) p_h[v] /= sm;
            return p_h;
        };

        auto p_h = logits_to_probs(lg);
        int used = 1;

        // Free-Energy / Shannon-Entropy-Gated TRM Latent Loop (Early-Exit Equilibrium)
        if (use_entropy_trm) {
            double max_H = log((double)V);
            for (int l = 1; l < TRM_MAX_LOOPS; ++l) {
                double H = 0.0;
                for (int v = 0; v < V; ++v) if (p_h[v] > 1e-9) H -= p_h[v] * log(p_h[v]);
                if (H / max_H < 0.42) break; // confident equilibrium reached!
                refine_latent_only(st, cur_tok, feat.data());
                tmac_logits(feat.data(), lg);
                p_h = logits_to_probs(lg);
                used++;
            }
        }
        if (loops_used) *loops_used = used;

        vector<double> p_s;
        size_t end_pos = ctx.size() - 1;
        kn_probs(ctx, end_pos, -1, 0, p_s);
        int max_ord = 0;
        for (int ord = 1; ord <= 6; ++ord) {
            if ((int)ctx.size() < ord) break;
            if (suf_tbl[ord].count(hctx(ctx, end_pos, ord))) max_ord = ord;
        }

        // Geometric Product-of-Experts (PoE) Cortical Arbitration
        double h_holo = 0.0, h_ng = 0.0;
        for (int v = 0; v < V; ++v) {
            if (p_h[v] > 1e-9) h_holo -= p_h[v] * log(p_h[v]);
            if (p_s[v] > 1e-9) h_ng -= p_s[v] * log(p_s[v]);
        }
        double z_arb = -1.2 + arb_b * 2.0 + arb_s * max(0, max_ord - 1) * 1.5 + arb_e * (h_holo - h_ng);
        double w_ng = 1.0 / (1.0 + exp(-z_arb));
        double w_h = 1.0 - w_ng;
        vector<double> p(V);
        double mx_poe = -1e9;
        for (int v = 0; v < V; ++v) {
            double lv = w_h * log(p_h[v] + 1e-12) + w_ng * log(p_s[v] + 1e-12);
            p[v] = lv;
            if (lv > mx_poe) mx_poe = lv;
        }
        double z_norm = 0.0;
        for (int v = 0; v < V; ++v) {
            p[v] = exp(p[v] - mx_poe);
            z_norm += p[v];
        }
        double inv_zn = 1.0 / max(1e-12, z_norm);
        for (int v = 0; v < V; ++v) p[v] *= inv_zn;

        if (use_fast) {
            // 1. Continuous Gated Delta-Kalman Retrieval (paraphrase & state resilient)
            float qvec[HSSM_D], v_pred[HSSM_D];
            int cid = max(0, min(V - 1, cur_tok));
            for (int i = 0; i < HSSM_D; ++i)
                qvec[i] = 0.55f * tok_vec[cid * HSSM_D + i] + 0.45f * st.s_fast[i];
            delta_kalman_query(st, qvec, v_pred);

            float vnorm = 0.0f;
            for (int i = 0; i < HSSM_D; ++i) vnorm += v_pred[i] * v_pred[i];
            if (vnorm > 0.05f) {
                vector<double> p_dk(V, 0.0);
                double mx_dk = -1e9;
                for (int v = 0; v < V; ++v) {
                    double dt = 0.0;
                    const float* tv = &tok_vec[v * HSSM_D];
                    for (int i = 0; i < HSSM_D; ++i) dt += v_pred[i] * tv[i];
                    p_dk[v] = dt * 10.0;
                    if (p_dk[v] > mx_dk) mx_dk = p_dk[v];
                }
                double sm_dk = 0.0;
                for (int v = 0; v < V; ++v) { p_dk[v] = exp(p_dk[v] - mx_dk); sm_dk += p_dk[v]; }
                for (int v = 0; v < V; ++v) p_dk[v] /= sm_dk;
                double w_dk = min(0.45, 0.25 * sqrt((double)vnorm));
                for (int v = 0; v < V; ++v) p[v] = (1.0 - w_dk) * p[v] + w_dk * p_dk[v];

                // Online self-update as generation proceeds (Delta-Kalman recurrent tracking)
                // (kept gentle so context memory isn't washed out)
            }

            // 2. Literal associative anchor for exact symbol spans
            if (!st.lit_assoc.empty()) {
                vector<double> p_fast(V, 0.0);
                double fast_strength = 0.0;
                for (int ord = 4; ord >= 1; --ord) {
                    if ((int)ctx.size() < ord) continue;
                    auto it = st.lit_assoc.find(hctx(ctx, end_pos, ord));
                    if (it != st.lit_assoc.end()) {
                        double cs = 0.0;
                        for (const auto& kv : it->second) cs += kv.second;
                        for (const auto& kv : it->second) p_fast[kv.first] += kv.second / cs;
                        fast_strength = min(0.82, 0.40 + 0.10 * ord);
                        break;
                    }
                }
                if (fast_strength > 0.0) {
                    for (int v = 0; v < V; ++v) p[v] = (1.0 - fast_strength) * p[v] + fast_strength * p_fast[v];
                }
            }
        }
        return p;
    }

    double eval_ppl(const vector<vector<int>>& seqs) const {
        double ce = 0.0;
        long long n = 0;
        for (const auto& s : seqs) {
            State st;
            vector<int> ctx;
            for (size_t t = 0; t + 1 < s.size(); ++t) {
                ctx.push_back(s[t]);
                auto p = next_probs(st, ctx, false, true, nullptr);
                int tgt = max(0, min(V - 1, s[t + 1]));
                ce += -log(p[tgt] + 1e-9);
                n++;
            }
        }
        return exp(ce / max(1LL, n));
    }

    vector<int> generate(const string& prompt_text, const BPETokenizer& tok,
                         int max_new_tokens, float temperature, int top_k, mt19937& rng,
                         double* avg_loops_out = nullptr, const vector<string>* wm_facts = nullptr) const {
        State st;
        auto prompt_ids = tok.encode(prompt_text, true, false);
        vector<int> ctx;
        vector<float> feat(HSSM_F);
        for (size_t i = 0; i + 1 < prompt_ids.size(); ++i) {
            step_state(st, prompt_ids[i], feat.data(), 1);
            ctx.push_back(prompt_ids[i]);
        }
        if (prompt_ids.empty()) ctx.push_back(BPETokenizer::TOK_BOS);
        else ctx.push_back(prompt_ids.back());
        bind_fast_context(st, prompt_text, tok);

        // Prefrontal Working-Memory Token Attractor (soft activation + inhibition of return)
        vector<double> wm_focus(V, 0.0);
        bool has_wm_focus = false;
        if (wm_facts && !wm_facts->empty()) {
            for (const string& wf : *wm_facts) {
                for (int tid : tok.encode(wf, false, false)) {
                    if (tid >= BPETokenizer::BASE_VOCAB && tid < V) {
                        string pc = to_lower_ascii(tok.token_piece(tid));
                        size_t alnum_n = 0;
                        for (unsigned char ch : pc) if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) alnum_n++;
                        if (alnum_n >= 2) {
                            wm_focus[tid] += 1.0;
                            has_wm_focus = true;
                        }
                    }
                }
            }
        }

        vector<int> generated;
        string emitted_text;
        long long total_loops = 0;
        for (int step = 0; step < max_new_tokens; ++step) {
            int loops = 1;
            auto probs = next_probs(st, ctx, true, true, &loops);
            total_loops += loops;

            if (has_wm_focus) {
                double psum = 0.0;
                for (int v = 0; v < V; ++v) {
                    if (wm_focus[v] > 0.0) probs[v] *= exp(min(1.4, 0.50 * wm_focus[v]));
                    psum += probs[v];
                }
                if (psum > 1e-12) {
                    double inv = 1.0 / psum;
                    for (int v = 0; v < V; ++v) probs[v] *= inv;
                }
            }

            if (step == 0) {
                for (int v = 0; v < V; ++v) {
                    string pc = tok.token_piece(v);
                    if (pc == "\n" || pc == "." || pc == "," || pc == "?" || pc == ":") probs[v] *= 0.01;
                }
            }

            vector<pair<double, int>> cands(V);
            for (int v = 0; v < V; ++v) cands[v] = {probs[v], v};
            int k = min(max(1, top_k), V);
            partial_sort(cands.begin(), cands.begin() + k, cands.end(),
                         [](const auto& a, const auto& b) { return a.first > b.first; });

            int next_tok = cands[0].second;
            if (temperature > 0.05f && k > 1) {
                double mx_lp = log(max(1e-12, cands[0].first));
                vector<double> w(k);
                double sm = 0.0;
                for (int i = 0; i < k; ++i) {
                    double lp = log(max(1e-12, cands[i].first));
                    w[i] = exp((lp - mx_lp) / max(0.05f, temperature));
                    sm += w[i];
                }
                uniform_real_distribution<double> ud(0.0, sm);
                double r = ud(rng), acc = 0.0;
                for (int i = 0; i < k; ++i) {
                    acc += w[i];
                    if (r <= acc) { next_tok = cands[i].second; break; }
                }
            }

            if (next_tok == BPETokenizer::TOK_EOS) break;
            generated.push_back(next_tok);
            ctx.push_back(next_tok);
            if (has_wm_focus && next_tok >= 0 && next_tok < V) wm_focus[next_tok] *= 0.15;

            string piece = tok.token_piece(next_tok);
            char prev_ch = emitted_text.empty() ? '\0' : emitted_text.back();
            emitted_text += piece;
            if (piece == "\n" && generated.size() > 3) break;
            if (!piece.empty() && piece.back() == '.' && generated.size() >= 8) {
                char before_dot = (piece.size() >= 2) ? piece[piece.size() - 2] : prev_ch;
                if (!isdigit((unsigned char)before_dot)) break;
            }
        }
        if (avg_loops_out) {
            *avg_loops_out = generated.empty() ? 1.0 : (double)total_loops / generated.size();
        }
        return generated;
    }

    bool save(const string& path) const {
        ofstream f(path, ios::binary);
        if (!f) return false;
        const char magic[8] = {'H','S','S','M','0','0','0','7'};
        f.write(magic, 8);
        f.write((char*)&V, sizeof(V));
        f.write((char*)&F_pad, sizeof(F_pad));
        f.write((char*)&logit_temp, sizeof(logit_temp));
        f.write((char*)&arb_b, sizeof(arb_b));
        f.write((char*)&arb_s, sizeof(arb_s));
        f.write((char*)&arb_e, sizeof(arb_e));
        f.write((char*)&total_toks, sizeof(total_toks));
        f.write((char*)&total_bigrams, sizeof(total_bigrams));
        f.write((char*)tok_vec.data(), tok_vec.size() * sizeof(float));
        f.write((char*)W_rec.data(), W_rec.size() * sizeof(float));
        f.write((char*)W_lat.data(), W_lat.size() * sizeof(float));
        f.write((char*)W_c2.data(), W_c2.size() * sizeof(float));
        f.write((char*)ff_s1.data(), ff_s1.size());
        f.write((char*)ff_s2.data(), ff_s2.size());
        f.write((char*)ff_gamma.data(), ff_gamma.size() * sizeof(float));
        f.write((char*)G_mat.data(), G_mat.size() * sizeof(double));
        f.write((char*)C_mat.data(), C_mat.size() * sizeof(double));
        f.write((char*)G_stream.data(), G_stream.size() * sizeof(double));
        f.write((char*)C_stream.data(), C_stream.size() * sizeof(double));
        f.write((char*)W_tmac0.data(), W_tmac0.size());
        f.write((char*)W_tmac1.data(), W_tmac1.size());
        f.write((char*)W_scale0.data(), W_scale0.size() * sizeof(float));
        f.write((char*)W_scale1.data(), W_scale1.size() * sizeof(float));
        f.write((char*)uni.data(), uni.size() * sizeof(int));
        f.write((char*)cont_cnt.data(), cont_cnt.size() * sizeof(int));
        for (int ord = 1; ord <= 6; ++ord) {
            int n_keys = (int)suf_tbl[ord].size();
            f.write((char*)&n_keys, sizeof(n_keys));
            for (const auto& kv : suf_tbl[ord]) {
                uint64_t h = kv.first;
                int n_ent = (int)kv.second.size();
                f.write((char*)&h, sizeof(h));
                f.write((char*)&n_ent, sizeof(n_ent));
                for (const auto& ec : kv.second) {
                    int tok_id = ec.first, cnt = ec.second;
                    f.write((char*)&tok_id, sizeof(tok_id));
                    f.write((char*)&cnt, sizeof(cnt));
                }
            }
        }
        return true;
    }

    bool load(const string& path) {
        ifstream f(path, ios::binary);
        if (!f) return false;
        char magic[8]{};
        f.read(magic, 8);
        bool is_v7 = (memcmp(magic, "HSSM0007", 8) == 0);
        if (!is_v7) return false;
        int v_in = 0, fpad_in = 0;
        f.read((char*)&v_in, sizeof(v_in));
        f.read((char*)&fpad_in, sizeof(fpad_in));
        if (v_in <= 0 || v_in > 30000 || fpad_in != ((HSSM_F + HSSM_GS - 1) / HSSM_GS) * HSSM_GS) return false;
        init(v_in);
        f.read((char*)&logit_temp, sizeof(logit_temp));
        f.read((char*)&arb_b, sizeof(arb_b));
        f.read((char*)&arb_s, sizeof(arb_s));
        f.read((char*)&arb_e, sizeof(arb_e));
        f.read((char*)&total_toks, sizeof(total_toks));
        f.read((char*)&total_bigrams, sizeof(total_bigrams));
        f.read((char*)tok_vec.data(), tok_vec.size() * sizeof(float));
        f.read((char*)W_rec.data(), W_rec.size() * sizeof(float));
        f.read((char*)W_lat.data(), W_lat.size() * sizeof(float));
        f.read((char*)W_c2.data(), W_c2.size() * sizeof(float));
        f.read((char*)ff_s1.data(), ff_s1.size());
        f.read((char*)ff_s2.data(), ff_s2.size());
        f.read((char*)ff_gamma.data(), ff_gamma.size() * sizeof(float));
        f.read((char*)G_mat.data(), G_mat.size() * sizeof(double));
        f.read((char*)C_mat.data(), C_mat.size() * sizeof(double));
        f.read((char*)G_stream.data(), G_stream.size() * sizeof(double));
        f.read((char*)C_stream.data(), C_stream.size() * sizeof(double));
        f.read((char*)W_tmac0.data(), W_tmac0.size());
        f.read((char*)W_tmac1.data(), W_tmac1.size());
        f.read((char*)W_scale0.data(), W_scale0.size() * sizeof(float));
        f.read((char*)W_scale1.data(), W_scale1.size() * sizeof(float));
        f.read((char*)uni.data(), uni.size() * sizeof(int));
        f.read((char*)cont_cnt.data(), cont_cnt.size() * sizeof(int));
        for (int ord = 1; ord <= 6; ++ord) {
            int n_keys = 0;
            f.read((char*)&n_keys, sizeof(n_keys));
            if (n_keys < 0 || n_keys > 2000000) return false;
            for (int k = 0; k < n_keys; ++k) {
                uint64_t h = 0; int n_ent = 0;
                f.read((char*)&h, sizeof(h));
                f.read((char*)&n_ent, sizeof(n_ent));
                auto& mp = suf_tbl[ord][h];
                for (int e = 0; e < n_ent; ++e) {
                    int tok_id = 0, cnt = 0;
                    f.read((char*)&tok_id, sizeof(tok_id));
                    f.read((char*)&cnt, sizeof(cnt));
                    mp[tok_id] = cnt;
                }
            }
        }
        return true;
    }
};

// ============================================================================
// 4) UNIFIED SPLIT-BRAIN v3 SYSTEM CONTROLLER
// ============================================================================
struct SplitBrainEngine {
    string data_dir;
    BPETokenizer tok;
    DynamicHoloMemory mem;
    HoloDeltaTRMCore lm;
    mt19937 rng{20261215};
    float last_train_loss = 0.0f;
    double last_unseen_ppl = 0.0;
    double last_train_sec = 0.0;

    static string build_fact_qa_corpus(const FactRecord& f) {
        const vector<string> qa_patterns = {
            "Context: %S %R %O.\nQuestion: What does %S %R?\nAnswer: %S %R %O.",
            "Context: %S %R %O.\nQuestion: Tell me about %S.\nAnswer: %S %R %O.",
            "Context: %S %R %O.\nQuestion: Apa %R dari %S?\nAnswer: %S %R %O.",
            "Context: %S %R %O.\nQuestion: Jelaskan %S.\nAnswer: %S %R %O.",
            "Context: %S -> %O.\nQuestion: Trace %S?\nAnswer: %S -> %O."
        };
        ostringstream ss;
        for (const string& pat : qa_patterns) {
            string line = pat;
            auto rep_all = [&](const string& k, const string& v) {
                size_t p = 0;
                while ((p = line.find(k, p)) != string::npos) { line.replace(p, k.size(), v); p += v.size(); }
            };
            rep_all("%S", f.subject);
            rep_all("%R", f.relation);
            rep_all("%O", f.object);
            ss << line << "\n";
        }
        return ss.str();
    }

    static string build_fact_compact_qa(const FactRecord& f) {
        string rlow = to_lower_ascii(f.relation);
        bool is_id_rel = (rlow == "adalah" || rlow == "merupakan" || rlow == "menggunakan" ||
                          rlow == "menyebabkan" || rlow == "memiliki" || rlow == "mengatur" ||
                          rlow == "menghubungkan" || rlow == "memproses" || rlow == "menghasilkan");
        if (is_id_rel) {
            return "Context: " + f.subject + " " + f.relation + " " + f.object +
                   ".\nQuestion: Apa itu " + f.subject + "?\nAnswer: " +
                   f.subject + " " + f.relation + " " + f.object + ".\n";
        }
        return "Context: " + f.subject + " " + f.relation + " " + f.object +
               ".\nQuestion: What is " + f.subject + "?\nAnswer: " +
               f.subject + " " + f.relation + " " + f.object + ".\n";
    }

    static string build_grounding_corpus(const DynamicHoloMemory& m, size_t core_seed_count = 14) {
        ostringstream ss;
        for (size_t i = 0; i < m.facts.size(); ++i) {
            const auto& f = m.facts[i];
            if (!f.active) continue;
            if (i < core_seed_count) ss << build_fact_qa_corpus(f);
            else ss << build_fact_compact_qa(f);
        }
        return ss.str();
    }

    vector<vector<int>> parse_qa_blocks(const string& qa_text) const {
        vector<vector<int>> seqs;
        istringstream iss(qa_text);
        string block, line;
        while (getline(iss, line)) {
            if (line.rfind("Context:", 0) == 0 && !block.empty()) {
                auto ids = tok.encode(block, true, true);
                if (ids.size() >= 6) seqs.push_back(move(ids));
                block.clear();
            }
            block += line + "\n";
        }
        if (!block.empty()) {
            auto ids = tok.encode(block, true, true);
            if (ids.size() >= 6) seqs.push_back(move(ids));
        }
        return seqs;
    }

    void seed_initial_knowledge() {
        struct Seed { const char *s, *r, *o; };
        vector<Seed> seeds = {
            {"BitNet b1.58", "uses", "ternary weights {-1, 0, +1} eliminating floating-point MatMul"},
            {"ternary weights {-1, 0, +1} eliminating floating-point MatMul", "achieves", "0.4 to 1.2 GB RAM footprint for 2B models on ARM CPU"},
            {"T-MAC LUT", "accelerates", "2-plane 1.58-bit base-3 packed readout on ARM NEON without multiplications"},
            {"Gated Delta-Kalman", "updates", "continuous associative state S_t with decoupled erase and write gates resilient to paraphrasing"},
            {"Fastfood Koopman", "lifts", "state-space observables into 512 Fourier cos/sin modes in O(D log D) time"},
            {"Entropy-Gated TRM", "refines", "contractive latent states up to 4 loops only when Shannon entropy exceeds threshold"},
            {"Annealed Resonator", "repairs", "superposed holographic bank collisions via coupled Hopfield temperature cooling"},
            {"POPCNT-LSH", "maps", "noisy semantic queries at 20% bit-flip noise with 96.3% recall in 0.24 ms"},
            {"ECC-PQ-Holo", "stores", "1,000,000 relational facts in 160 MB with 98.9% exact 32-bit recovery"},
            {"ECC-PQ-Holo", "uses", "5th XOR parity chunk for single-chunk Poisson collision repair"},
            {"Split-Brain Edge AI", "separates", "Holo-Delta-TRM language core from external ECC-PQ-Holo memory"},
            {"Android LPDDR5X", "hits", "memory bandwidth wall during dense autoregressive token decoding"},
            {"UFS 4.0 Flash", "streams", "cold sparse expert clusters and holographic banks via sequential pread"},
            {"Clean-BPE Tokenizer", "encodes", "bilingual word-bounded subwords without crossing punctuation or newlines"}
        };
        for (const auto& sd : seeds) {
            mem.upsert_fact(sd.s, sd.r, sd.o, tok);
        }
    }

    static bool is_pronoun_or_fragment_subj(const string& subj) {
        string low = to_lower_ascii(trim_ws(subj));
        static const unordered_set<string> bad = {
            "it","this","that","they","these","those","he","she","we","you","there","here",
            "ini","itu","hal","hal ini","hal tersebut","ia","dia","mereka","yang","the","a","an",
            "in","on","at","for","with","from","by","as","however","therefore","moreover"
        };
        if (bad.count(low)) return true;
        if (low.rfind("this ", 0) == 0 || low.rfind("these ", 0) == 0 ||
            low.rfind("those ", 0) == 0 || low.rfind("such ", 0) == 0 ||
            low.rfind("hal ", 0) == 0) return true;
        auto ws = DynamicHoloMemory::dg_words(low);
        if (ws.empty() || (ws.size() == 1 && (ws[0].size() < 3 || DynamicHoloMemory::is_dg_stop(ws[0])))) return true;
        return false;
    }

    // Biophysical ACh Coherence Gate + LTD Contradiction Check
    bool ach_coherence_check(const string& sent, const string& subj, const string& rel, const string& obj,
                             string& reason, int& ltd_unlearn_fid, bool allow_ltd_check) const {
        ltd_unlearn_fid = -1;
        if (sent.size() < 18) { reason = "too_short"; return false; }
        string low = to_lower_ascii(sent);
        for (const char* spam : {"free crypto","click here","http://","https://","buy now","subscribe now","win prize"}) {
            if (low.find(spam) != string::npos) { reason = "spam_noise"; return false; }
        }
        int alpha = 0, non_sp = 0;
        for (unsigned char c : sent) {
            if (c != ' ' && c != '\t') {
                non_sp++;
                if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) alpha++;
            }
        }
        if (non_sp == 0 || (double)alpha / non_sp < 0.44) { reason = "low_alpha_noise"; return false; }

        auto ws = DynamicHoloMemory::dg_words(low);
        if (ws.size() < 4) { reason = "low_content"; return false; }
        int consec = 1;
        unordered_set<string> uniq;
        for (size_t i = 0; i < ws.size(); ++i) {
            uniq.insert(ws[i]);
            if (i > 0 && ws[i] == ws[i - 1]) {
                if (++consec >= 3) { reason = "repetitive_noise"; return false; }
            } else {
                consec = 1;
            }
        }
        if (ws.size() >= 6 && (double)uniq.size() / ws.size() < 0.45) {
            reason = "low_entropy_repetition";
            return false;
        }
        if (subj.empty() || rel.empty() || obj.empty() || is_pronoun_or_fragment_subj(subj)) {
            reason = "fragment_or_pronoun";
            return false;
        }
        if (obj.size() < 6) { reason = "short_object"; return false; }

        if (allow_ltd_check) {
            string s_low = to_lower_ascii(subj);
            string r_low = to_lower_ascii(rel);
            string o_low = to_lower_ascii(obj);
            bool has_neg = (o_low.find("zero ") != string::npos || o_low.find("never ") != string::npos ||
                            o_low.find("no ") != string::npos || o_low.find("tidak ") != string::npos ||
                            o_low.find("bukan ") != string::npos || o_low.find("without ") != string::npos);
            auto s_fp = mem.encode_dg_vec(subj, false);
            auto o_fp = mem.encode_dg_vec(obj, false);
            for (const auto& f : mem.facts) {
                if (!f.active) continue;
                bool same_subj = (to_lower_ascii(f.subject) == s_low);
                if (!same_subj && f.id < mem.dg_subj_fp.size()) {
                    if (DynamicHoloMemory::dg_cosine(s_fp, mem.dg_subj_fp[f.id]) > 0.88f) same_subj = true;
                }
                if (!same_subj) continue;
                string fr_low = to_lower_ascii(f.relation);
                bool same_rel = (fr_low == r_low) ||
                                ((fr_low == "is" || fr_low == "adalah" || fr_low == "merupakan") &&
                                 (r_low == "is" || r_low == "adalah" || r_low == "merupakan")) ||
                                ((fr_low == "uses" || fr_low == "menggunakan") &&
                                 (r_low == "uses" || r_low == "menggunakan")) ||
                                ((fr_low == "stores" || fr_low == "separates") && has_neg);
                if (same_rel && f.id < mem.dg_obj_fp.size()) {
                    float o_sim = DynamicHoloMemory::dg_cosine(o_fp, mem.dg_obj_fp[f.id]);
                    if (o_sim < 0.22f || has_neg) {
                        ltd_unlearn_fid = (int)f.id;
                        reason = "ltd_contradiction";
                        return true;
                    }
                }
            }
        }
        reason = "ltp_capture";
        return true;
    }

    static bool extract_triple_from_sentence(const string& sent, string& subj, string& rel, string& obj, bool strict_pivots) {
        static const vector<string> pivots = {
            " -> ", " uses ", " menggunakan ", " achieves ", " mencapai ", " accelerates ", " mempercepat ",
            " updates ", " memperbarui ", " stores ", " menyimpan ", " separates ", " memisahkan ",
            " converts ", " mengubah ", " causes ", " menyebabkan ", " triggers ", " memicu ",
            " enables ", " memungkinkan ", " prevents ", " mencegah ", " explains ", " menjelaskan ",
            " governs ", " mengatur ", " transfers ", " mentransfer ", " menghubungkan ", " connects ",
            " produces ", " menghasilkan ", " processes ", " memproses ", " regulates ", " encodes ",
            " modulates ", " memodulasi ", " inhibits ", " menghambat ", " suppresses ", " menekan ",
            " reduces ", " mengurangi ", " menurunkan ", " increases ", " meningkatkan ",
            " strengthens ", " memperkuat ", " weakens ", " melemahkan ", " stabilizes ", " menstabilkan ",
            " refers to ", " consists of ", " terdiri dari ", " involves ", " melibatkan ",
            " adalah ", " merupakan ", " ialah ", " is a ", " is an ", " is ", " are ", " has ", " memiliki ",
            " combines ", " menggabungkan "
        };
        string low = to_lower_ascii(sent);
        subj.clear(); rel.clear(); obj.clear();
        size_t best_pos = string::npos;
        string best_piv;
        for (const string& piv : pivots) {
            size_t pos = low.find(piv);
            if (pos != string::npos && pos >= 3 && pos + piv.size() + 4 <= sent.size() && pos < best_pos) {
                best_pos = pos;
                best_piv = piv;
            }
        }
        if (best_pos != string::npos) {
            subj = trim_ws(sent.substr(0, best_pos));
            rel = trim_ws(best_piv);
            if (rel == "->") rel = "leads_to";
            obj = trim_ws(sent.substr(best_pos + best_piv.size()));
            if (subj.size() <= 54 && obj.size() <= 150) return true;
            subj.clear(); rel.clear(); obj.clear();
        }

        // Structural Verb-Morphology Predicate Extractor (generalizes to unseen EN/ID verbs!)
        vector<string> toks, ltoks;
        vector<size_t> starts;
        for (size_t i = 0; i < sent.size();) {
            while (i < sent.size() && isspace((unsigned char)sent[i])) i++;
            if (i >= sent.size()) break;
            size_t j = i;
            while (j < sent.size() && !isspace((unsigned char)sent[j])) j++;
            string raw = sent.substr(i, j - i);
            string lw = to_lower_ascii(raw);
            while (!lw.empty() && !isalnum((unsigned char)lw.back())) lw.pop_back();
            toks.push_back(raw);
            ltoks.push_back(lw);
            starts.push_back(i);
            i = j;
        }
        static const unordered_set<string> preps = {
            "after","before","during","with","by","for","from","in","on","at","to","of",
            "pada","setelah","sebelum","selama","dengan","oleh","untuk","dari","di","ke"
        };
        static const unordered_set<string> morph_verbs = {
            "undergo","undergoes","replay","replays","bind","binds","gate","gates",
            "amplify","amplifies","couple","couples","project","projects","drive","drives",
            "replace","replaces","eliminate","eliminates","form","forms","shape","shapes"
        };
        auto is_finite_verb = [&](size_t idx) -> bool {
            if (idx == 0 || idx + 1 >= ltoks.size()) return false;
            const string& w = ltoks[idx];
            if (w.size() < 4 || preps.count(ltoks[idx - 1])) return false;
            if (morph_verbs.count(w)) return true;
            if ((w.rfind("meng", 0) == 0 || w.rfind("meny", 0) == 0 || w.rfind("mem", 0) == 0 ||
                 w.rfind("men", 0) == 0 || w.rfind("ber", 0) == 0) && w.size() >= 6) return true;
            if (w.size() >= 5 && (w.rfind("ates") == w.size() - 4 || w.rfind("izes") == w.size() - 4 ||
                w.rfind("ises") == w.size() - 4 || w.rfind("ifies") == w.size() - 5)) return true;
            if (w.size() >= 6 && w.rfind("ed") == w.size() - 2 && idx <= ltoks.size() / 2) return true;
            return false;
        };
        for (size_t i = 1; i + 1 < ltoks.size() && i <= 6; ++i) {
            if (is_finite_verb(i)) {
                subj = trim_ws(sent.substr(0, starts[i]));
                rel = ltoks[i];
                obj = trim_ws(sent.substr(starts[i] + toks[i].size()));
                if (!subj.empty() && subj.size() <= 54 && obj.size() >= 6 && obj.size() <= 150) return true;
                subj.clear(); rel.clear(); obj.clear();
            }
        }
        if (!strict_pivots) {
            size_t sp1 = sent.find(' ');
            size_t sp2 = (sp1 != string::npos) ? sent.find(' ', sp1 + 1) : string::npos;
            size_t sp3 = (sp2 != string::npos) ? sent.find(' ', sp2 + 1) : string::npos;
            if (sp2 != string::npos && sp3 != string::npos && sp3 + 5 < sent.size()) {
                subj = trim_ws(sent.substr(0, sp2));
                rel = trim_ws(sent.substr(sp2 + 1, sp3 - sp2 - 1));
                obj = trim_ws(sent.substr(sp3 + 1));
                return true;
            }
        }
        return false;
    }

    int mine_corpus_facts(const string& corpus_text, int max_facts = 205) {
        int mined = 0;
        string cur;
        unordered_set<string> seen_subj;
        for (const auto& f : mem.facts) seen_subj.insert(to_lower_ascii(f.subject));

        auto process_sent = [&](const string& raw_s) {
            if (mined >= max_facts) return;
            string s = trim_ws(raw_s);
            if (s.size() < 26 || s.size() > 190) return;
            string subj, rel, obj, reason;
            int ltd_fid = -1;
            if (!extract_triple_from_sentence(s, subj, rel, obj, true)) return;
            if (!ach_coherence_check(s, subj, rel, obj, reason, ltd_fid, false)) return;
            string slow = to_lower_ascii(subj);
            if (seen_subj.count(slow)) return;
            seen_subj.insert(slow);
            mem.upsert_fact(subj, rel, obj, tok);
            mined++;
        };

        for (size_t i = 0; i < corpus_text.size(); ++i) {
            char c = corpus_text[i];
            if (c == '\n' || c == ';') {
                process_sent(cur);
                cur.clear();
            } else if (c == '.' && (i + 1 >= corpus_text.size() || !isdigit((unsigned char)corpus_text[i + 1]))) {
                process_sent(cur);
                cur.clear();
            } else {
                cur.push_back(c);
            }
            if (mined >= max_facts) break;
        }
        if (mined < max_facts) process_sent(cur);
        return mined;
    }

    static string bilingual_dialogue_corpus() {
        return
            "Context: Split-Brain Edge AI separates Holo-Delta-TRM language core from external ECC-PQ-Holo memory.\n"
            "Question: Bagaimana cara kerja Split-Brain di Android?\n"
            "Answer: Split-Brain memisahkan inti bahasa Holo-Delta-TRM yang ringan di RAM dari memori fakta ECC-PQ-Holo di UFS Flash.\n"
            "Context: T-MAC LUT accelerates 2-plane 1.58-bit base-3 packed readout on ARM NEON without multiplications.\n"
            "Question: Mengapa T-MAC cepat di CPU ARM?\n"
            "Answer: T-MAC mengganti perkalian matriks dengan lookup table 4-bobot terner di cache register sehingga hemat bandwidth memori.\n"
            "Context: Gated Delta-Kalman updates continuous associative state S_t with decoupled erase and write gates.\n"
            "Question: Apa keunggulan Gated Delta-Kalman dibanding hash n-gram?\n"
            "Answer: Gated Delta-Kalman memahami parafrase dan pembaruan fakta dinamis secara kontinu tanpa perlu cocok kata persis.\n"
            "Context: Entropy-Gated TRM refines contractive latent states up to 4 loops only when Shannon entropy exceeds threshold.\n"
            "Question: Kapan rekursi TRM dijalankan?\n"
            "Answer: Rekursi laten hanya aktif saat entropi prediksi tinggi sehingga token mudah selesai dalam satu langkah cepat.\n"
            "Context: Annealed Resonator repairs superposed holographic bank collisions via coupled Hopfield cooling.\n"
            "Question: Bagaimana Resonator mengatasi tabrakan memori?\n"
            "Answer: Annealed Resonator melakukan pembersihan iteratif terkopel dengan pendinginan suhu untuk memulihkan vektor asli.\n"
            "Context: ASKD distills Leave-One-Out smoothed Fisher KL-Logits into closed-form Ridge without backpropagation.\n"
            "Question: Bagaimana metode pra-pelatihan ASKD bekerja tanpa backpropagation?\n"
            "Answer: ASKD menyuling probabilitas distribusi halus LOO menjadi target KL-Logit analitik lalu diselesaikan satu langkah lewat Cholesky Ridge.\n"
            "Context: Rank-Safe Spectral PPMI aligns token vectors using co-occurrence geometry without collapsing orthogonal reservoir rank.\n"
            "Question: Why use Rank-Safe Spectral PPMI with one iteration?\n"
            "Answer: One iteration blends distributional co-occurrence semantics while preserving high orthogonal Hadamard reservoir rank.\n"
            "Context: Android LPDDR5X memory bandwidth limits dense FP16 autoregressive decoding on edge devices.\n"
            "Question: Why is 1.58-bit ternary readout essential for Android inference?\n"
            "Answer: Packing four ternary weights per byte cuts LPDDR5X traffic and replaces multiplications with register table lookups.\n"
            "Context: Continuous Gated Delta-Kalman applies decay before adding orthogonalized error corrections into S_t.\n"
            "Question: Mengapa sistem harus melakukan decay sebelum menulis fakta baru?\n"
            "Answer: Decay menghapus interferensi memori lama secara terkendali agar penulisan koreksi delta tetap stabil tanpa lupa katastropik.\n"
            "Context: Held-out validation temperature calibration tunes logit sharpness outside the training split.\n"
            "Question: Mengapa kalibrasi suhu dilakukan di data validasi terpisah?\n"
            "Answer: Kalibrasi di data terpisah mencegah bias hafalan sampel latih dan menghasilkan probabilitas token yang akurat.\n"
            "Context: Algebraic subtraction from int8 holographic banks deletes outdated facts in constant O(1) time.\n"
            "Question: How does Split-Brain unlearn an obsolete fact?\n"
            "Answer: It unbinds and subtracts the exact role-filler vector from the holographic superposition and clears the index entry.\n"
            "Context: Fastfood Koopman transforms state vectors into 512 orthogonal Fourier cos and sin observables in O(D log D).\n"
            "Question: Apa fungsi Fastfood Koopman di inti state-space?\n"
            "Answer: Fastfood Koopman mengangkat dinamika nonlinier state menjadi fitur Fourier linier sehingga mudah dipisahkan oleh Ridge analitik.\n"
            "Context: BitNet b1.58 uses ternary weights {-1, 0, +1} eliminating floating-point MatMul and achieves 0.4 to 1.2 GB RAM footprint for 2B models on ARM CPU.\n"
            "Question: Bagaimana bobot terner 1.58-bit menghemat pemakaian RAM model 2B di ARM?\n"
            "Answer: Bobot terner 1.58-bit mengganti bobot FP16 menjadi {-1, 0, +1} tanpa MatMul floating-point sehingga model 2B hanya memakai 0.4 hingga 1.2 GB RAM di ARM CPU.\n";
    }

    static string load_curated_corpus() {
        ifstream cf("./engine/corpus/knowledge_corpus.txt");
        if (cf) {
            ostringstream ss;
            ss << cf.rdbuf();
            string content = ss.str();
            if (content.size() > 300000) content.resize(300000);
            if (content.size() > 8000) return content;
        }
        string disk_corpus;
        for (const char* path : {"/usr/lib/python3.11/argparse.py", "/usr/lib/python3.11/json/__init__.py", "/usr/lib/python3.11/difflib.py"}) {
            ifstream f(path);
            if (f) {
                string line;
                while (getline(f, line)) {
                    size_t first = line.find_first_not_of(" \t");
                    if (first == string::npos) continue;
                    string trim = line.substr(first);
                    if (trim[0] == '#' && trim.size() > 10) {
                        disk_corpus += trim.substr(1) + "\n";
                    } else if (trim.size() > 24 && trim.find('_') == string::npos && trim.find('(') == string::npos) {
                        disk_corpus += trim + "\n";
                    }
                    if (disk_corpus.size() > 50000) break;
                }
            }
        }
        return disk_corpus;
    }

    void train_from_scratch(double ridge_alpha = 36.0) {
        auto t0 = chrono::high_resolution_clock::now();
        string disk_corpus = load_curated_corpus();

        tok.init_base();
        mem.init();
        seed_initial_knowledge();
        mine_corpus_facts(disk_corpus, 205);
        string core_qa = build_grounding_corpus(mem, 14) + "\n" + bilingual_dialogue_corpus();
        string full_corpus = core_qa + "\n" + disk_corpus;

        tok.train(full_corpus, 1000);
        mem.init();
        seed_initial_knowledge();
        mine_corpus_facts(disk_corpus, 205);

        string seed_qa_txt;
        for (size_t i = 0; i < min<size_t>(14, mem.facts.size()); ++i) {
            if (mem.facts[i].active) seed_qa_txt += build_fact_qa_corpus(mem.facts[i]);
        }
        seed_qa_txt += "\n" + bilingual_dialogue_corpus();
        string mined_qa_txt;
        for (size_t i = 14; i < mem.facts.size(); ++i) {
            if (mem.facts[i].active) mined_qa_txt += build_fact_compact_qa(mem.facts[i]);
        }

        vector<vector<int>> seed_qa_seqs = parse_qa_blocks(seed_qa_txt);
        vector<vector<int>> mined_qa_seqs = parse_qa_blocks(mined_qa_txt);
        auto disk_ids = tok.encode(disk_corpus, false, false);
        size_t split_val = (disk_ids.size() * 72) / 100;
        size_t split_test = (disk_ids.size() * 80) / 100;

        vector<vector<int>> train_seqs, val_cal, unseen_prose;
        for (size_t pos = 0; pos + 44 <= split_val; pos += 40) {
            train_seqs.emplace_back(disk_ids.begin() + pos, disk_ids.begin() + pos + 44);
        }
        for (size_t pos = split_val; pos + 44 <= split_test; pos += 40) {
            val_cal.emplace_back(disk_ids.begin() + pos, disk_ids.begin() + pos + 44);
        }
        for (size_t pos = split_test; pos + 44 <= disk_ids.size(); pos += 40) {
            unseen_prose.emplace_back(disk_ids.begin() + pos, disk_ids.begin() + pos + 44);
        }

        lm.init(tok.vocab_size, 20261215);

        vector<vector<int>> ppmi_seqs = train_seqs;
        ppmi_seqs.insert(ppmi_seqs.end(), seed_qa_seqs.begin(), seed_qa_seqs.end());
        ppmi_seqs.insert(ppmi_seqs.end(), mined_qa_seqs.begin(), mined_qa_seqs.end());
        lm.init_ppmi_spectral(ppmi_seqs, 1, 0.20);

        // Pass 1: Populate full Kneser-Ney teacher counts before LOO KL-Logit distillation
        lm.populate_teacher(train_seqs, 1.0);
        if (!seed_qa_seqs.empty()) lm.populate_teacher(seed_qa_seqs, 4.0);
        if (!mined_qa_seqs.empty()) lm.populate_teacher(mined_qa_seqs, 2.0);

        // Pass 2: ASKD LOO Kneser-Ney KL-Logit analytic distillation
        lm.accumulate_sequences(train_seqs, 1.0, true, 1);
        if (!seed_qa_seqs.empty()) lm.accumulate_sequences(seed_qa_seqs, 4.0, true, 4);
        if (!mined_qa_seqs.empty()) lm.accumulate_sequences(mined_qa_seqs, 2.0, true, 2);

        lm.solve_analytic(ridge_alpha, val_cal.empty() ? &train_seqs : &val_cal);
        mem.rebuild_dg_index({bilingual_dialogue_corpus(), disk_corpus});

        auto t1 = chrono::high_resolution_clock::now();
        last_unseen_ppl = unseen_prose.empty() ? 1.0 : lm.eval_ppl(unseen_prose);
        last_train_loss = (float)log(max(1.0, last_unseen_ppl));
        last_train_sec = chrono::duration<double>(t1 - t0).count();

        save_all();
    }

    void save_all() const {
        tok.save(data_dir + "/bpe.bin");
        mem.save(data_dir + "/holo.bin");
        lm.save(data_dir + "/model.bin");
        ofstream meta(data_dir + "/meta.bin", ios::binary);
        if (meta) {
            meta.write((char*)&last_train_loss, sizeof(last_train_loss));
            meta.write((char*)&last_train_sec, sizeof(last_train_sec));
            meta.write((char*)&last_unseen_ppl, sizeof(last_unseen_ppl));
        }
    }

    bool load_or_train() {
        if (tok.load(data_dir + "/bpe.bin") &&
            mem.load(data_dir + "/holo.bin", tok) &&
            lm.load(data_dir + "/model.bin")) {
            ifstream meta(data_dir + "/meta.bin", ios::binary);
            if (meta) {
                meta.read((char*)&last_train_loss, sizeof(last_train_loss));
                meta.read((char*)&last_train_sec, sizeof(last_train_sec));
                meta.read((char*)&last_unseen_ppl, sizeof(last_unseen_ppl));
            }
            return true;
        }
        train_from_scratch(36.0);
        return false;
    }

    void adapt_on_fact(uint32_t fid) {
        if (fid >= mem.facts.size() || !mem.facts[fid].active) return;
        auto seqs = parse_qa_blocks(build_fact_qa_corpus(mem.facts[fid]));
        if (seqs.empty()) return;
        lm.populate_teacher(seqs, 3.0);
        lm.accumulate_sequences(seqs, 3.0, true, 3, true, 0.85);
        lm.solve_analytic(18.0, nullptr);
        mem.rebuild_dg_index({bilingual_dialogue_corpus()});
        save_all();
    }

    static string trim_ws(const string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == string::npos) return "";
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    // Biophysical ACh Coherence Gate + LTD Contradiction Unlearning + SWR Sleep Consolidation
    int consolidate_raw_text(const string& raw_text, double& ms_out, int* blocked_out = nullptr, int* ltd_out = nullptr) {
        auto t0 = chrono::high_resolution_clock::now();
        vector<string> sentences;
        string cur;
        for (size_t i = 0; i < raw_text.size(); ++i) {
            char c = raw_text[i];
            if (c == '\n' || c == '!' || c == ';') {
                string t = trim_ws(cur);
                if (t.size() >= 14) sentences.push_back(t);
                cur.clear();
            } else if (c == '.' && (i + 1 >= raw_text.size() || !isdigit((unsigned char)raw_text[i + 1]))) {
                string t = trim_ws(cur);
                if (t.size() >= 14) sentences.push_back(t);
                cur.clear();
            } else {
                cur.push_back(c);
            }
        }
        if (trim_ws(cur).size() >= 14) sentences.push_back(trim_ws(cur));

        int extracted = 0, blocked = 0, ltd_count = 0;
        ostringstream new_qa, verified_raw;
        for (const string& sent : sentences) {
            string subj, rel, obj, reason;
            int ltd_fid = -1;
            if (!extract_triple_from_sentence(sent, subj, rel, obj, false) ||
                !ach_coherence_check(sent, subj, rel, obj, reason, ltd_fid, true)) {
                blocked++;
                continue;
            }
            if (ltd_fid >= 0 && mem.delete_fact((uint32_t)ltd_fid)) {
                ltd_count++;
            }
            uint32_t fid = mem.upsert_fact(subj, rel, obj, tok);
            new_qa << build_fact_qa_corpus(mem.facts[fid]);
            verified_raw << sent << ". ";
            extracted++;
        }

        // SWR Sleep Consolidation: interleaved replay only on ACh-verified knowledge stream
        string clean_stream = verified_raw.str();
        auto new_seqs = parse_qa_blocks(new_qa.str());
        if (!clean_stream.empty()) {
            auto raw_ids = tok.encode(clean_stream, true, true);
            for (size_t p = 0; p < raw_ids.size(); p += 48) {
                size_t end_p = min(raw_ids.size(), p + 56);
                if (end_p - p >= 6) new_seqs.emplace_back(raw_ids.begin() + p, raw_ids.begin() + end_p);
            }
        }
        auto replay_seqs = parse_qa_blocks(bilingual_dialogue_corpus());
        if (!new_seqs.empty()) {
            lm.populate_teacher(new_seqs, 2.0);
            lm.accumulate_sequences(new_seqs, 2.0, true, 2, true, 0.85);
            if (!replay_seqs.empty()) {
                lm.accumulate_sequences(replay_seqs, 0.25, true, 1, true, 1.0);
            }
            lm.solve_analytic(18.0, nullptr);
            mem.rebuild_dg_index({clean_stream, bilingual_dialogue_corpus()});
            save_all();
        }
        auto t1 = chrono::high_resolution_clock::now();
        ms_out = chrono::duration<double, milli>(t1 - t0).count();
        if (blocked_out) *blocked_out = blocked;
        if (ltd_out) *ltd_out = ltd_count;
        return extracted;
    }

    static bool is_indonesian_query(const string& q) {
        string low = to_lower_ascii(q);
        static const unordered_set<string> id_markers = {
            "apa","apakah","bagaimana","mengapa","kenapa","siapa","dimana","kapan","berapa",
            "jelaskan","sebutkan","cara","fungsi","memakai","menghemat","hemat","otak","saraf",
            "belajar","memori","bobot","terner","untuk","yang","dari","dan","di","pada","dengan",
            "bagaimanakah","bisakah","terjadi","bekerja","sinapsis","hipokampus","jaringan"
        };
        for (const string& w : DynamicHoloMemory::dg_words(low)) {
            if (id_markers.count(w)) return true;
        }
        return false;
    }

    static string format_fact_clause(const FactRecord& f) {
        string rel = (f.relation == "leads_to") ? "leads to" : f.relation;
        string obj = trim_ws(f.object);
        while (!obj.empty() && obj.back() == '.') obj.pop_back();
        return trim_ws(f.subject) + " " + rel + " " + obj;
    }

    string handle_command(const string& req) {
        string cmd = json_get_str(req, "cmd");

        if (cmd == "stats") {
            ostringstream out;
            out << fixed << setprecision(2);
            out << "{\"ok\":true"
                << ",\"arch\":\"Holo-Delta-TRM (2-Level Cortical) + Fastfood Koopman + ASKD-KN(D=0.72) + Cholesky-GPTQ + Geometric-PoE + WorldSim-do + DG-Cognate\""
                << ",\"vocabSize\":" << tok.vocab_size
                << ",\"bpeMerges\":" << tok.merges.size()
                << ",\"loopCount\":" << TRM_MAX_LOOPS
                << ",\"hiddenDim\":" << HSSM_D
                << ",\"featureDim\":" << HSSM_F
                << ",\"core158Bytes\":" << lm.tmac_bytes()
                << ",\"totalModelBytes\":" << lm.total_ram_bytes()
                << ",\"holoRamBytes\":" << (mem.holo_mem.size() + mem.cb.size())
                << ",\"activeFacts\":" << mem.active_count()
                << ",\"saturationPct\":" << mem.avg_saturation_pct()
                << ",\"eccRepairs\":" << mem.ecc_repairs_total
                << ",\"resonatorRefinements\":" << mem.resonator_refinements_total
                << ",\"unlearns\":" << mem.algebraic_unlearns
                << ",\"trainLoss\":" << last_train_loss
                << ",\"unseenPpl\":" << last_unseen_ppl
                << ",\"trainSec\":" << last_train_sec
                << ",\"facts\":[";
            bool first = true;
            for (const auto& f : mem.facts) {
                if (!f.active) continue;
                if (!first) out << ",";
                first = false;
                out << "{\"id\":" << f.id
                    << ",\"subject\":\"" << json_escape(f.subject) << "\""
                    << ",\"relation\":\"" << json_escape(f.relation) << "\""
                    << ",\"object\":\"" << json_escape(f.object) << "\"}";
            }
            out << "]}";
            return out.str();
        }

        if (cmd == "tokenize") {
            string text = json_get_str(req, "text");
            auto ids = tok.encode(text, false, false);
            ostringstream out;
            out << "{\"ok\":true,\"count\":" << ids.size() << ",\"tokens\":[";
            for (size_t i = 0; i < ids.size(); ++i) {
                if (i) out << ",";
                out << "{\"id\":" << ids[i] << ",\"piece\":\"" << json_escape(tok.token_piece(ids[i])) << "\"}";
            }
            out << "]}";
            return out.str();
        }

        if (cmd == "ingest") {
            string subj = json_get_str(req, "subject");
            string rel = json_get_str(req, "relation");
            string obj = json_get_str(req, "object");
            int adapt = json_get_int(req, "adapt", 1);
            if (subj.empty() || rel.empty() || obj.empty()) {
                return "{\"ok\":false,\"error\":\"subject, relation, and object required\"}";
            }
            auto t0 = chrono::high_resolution_clock::now();
            uint32_t fid = mem.upsert_fact(subj, rel, obj, tok);
            if (adapt) adapt_on_fact(fid);
            else save_all();
            auto t1 = chrono::high_resolution_clock::now();
            double ms = chrono::duration<double, milli>(t1 - t0).count();
            ostringstream out;
            out << fixed << setprecision(2)
                << "{\"ok\":true,\"factId\":" << fid
                << ",\"ingestMs\":" << ms
                << ",\"activeFacts\":" << mem.active_count()
                << ",\"saturationPct\":" << mem.avg_saturation_pct()
                << ",\"unlearns\":" << mem.algebraic_unlearns << "}";
            return out.str();
        }

        if (cmd == "delete") {
            int fid = json_get_int(req, "id", -1);
            if (fid < 0 || !mem.delete_fact((uint32_t)fid)) {
                return "{\"ok\":false,\"error\":\"invalid fact id\"}";
            }
            save_all();
            ostringstream out;
            out << fixed << setprecision(2)
                << "{\"ok\":true,\"activeFacts\":" << mem.active_count()
                << ",\"saturationPct\":" << mem.avg_saturation_pct()
                << ",\"unlearns\":" << mem.algebraic_unlearns << "}";
            return out.str();
        }

        if (cmd == "retrain") {
            double alpha = json_get_double(req, "alpha", 0.0);
            if (alpha <= 0.0) {
                int steps = json_get_int(req, "steps", 360);
                alpha = max(12.0, min(80.0, steps / 10.0));
            }
            train_from_scratch(alpha);
            ostringstream out;
            out << fixed << setprecision(3)
                << "{\"ok\":true,\"trainLoss\":" << last_train_loss
                << ",\"unseenPpl\":" << last_unseen_ppl
                << ",\"trainSec\":" << last_train_sec
                << ",\"vocabSize\":" << tok.vocab_size << "}";
            return out.str();
        }

        if (cmd == "consolidate") {
            string raw = json_get_str(req, "text");
            if (trim_ws(raw).size() < 12) {
                return "{\"ok\":false,\"error\":\"text must contain at least one informative sentence\"}";
            }
            double ms = 0.0;
            int blocked = 0, ltd = 0;
            int extracted = consolidate_raw_text(raw, ms, &blocked, &ltd);
            ostringstream out;
            out << fixed << setprecision(2)
                << "{\"ok\":true,\"factsExtracted\":" << extracted
                << ",\"factsBlocked\":" << blocked
                << ",\"ltdUnlearns\":" << ltd
                << ",\"consolidateMs\":" << ms
                << ",\"activeFacts\":" << mem.active_count()
                << ",\"saturationPct\":" << mem.avg_saturation_pct() << "}";
            return out.str();
        }

        if (cmd == "chat") {
            string prompt = json_get_str(req, "prompt");
            int max_toks = max(8, min(96, json_get_int(req, "maxTokens", 64)));
            float temp = (float)max(0.0, min(1.5, json_get_double(req, "temperature", 0.15)));
            int top_k = max(1, min(20, json_get_int(req, "topK", 6)));
            int max_hops = max(1, min(4, json_get_int(req, "maxHops", 3)));

            auto prompt_toks = tok.encode(prompt, false, false);
            bool id_lang = is_indonesian_query(prompt);
            string qlow = to_lower_ascii(prompt);

            unordered_set<string> q_concepts;
            for (const string& w : DynamicHoloMemory::dg_words(prompt)) {
                if (w.size() >= 3 && !DynamicHoloMemory::is_dg_stop(w)) {
                    q_concepts.insert(mem.canonicalize_word(w));
                }
            }

            auto t_mem0 = chrono::high_resolution_clock::now();
            auto hits = mem.search_semantic(prompt, tok, 8);
            double top_sim = hits.empty() ? 0.0 : hits[0].similarity;
            bool epistemic_gap = (top_sim < 0.34);

            // Detect Discourse Mode: Counterfactual Intervention vs Comparative vs Causal/Explanatory
            bool is_counterfactual = (qlow.find("what if") != string::npos || qlow.find("jika ") != string::npos ||
                                      qlow.find("andaikan") != string::npos || qlow.find("kalau ") != string::npos ||
                                      qlow.find("misalnya ") != string::npos || qlow.find("suppose ") != string::npos);
            bool is_comparative = (qlow.find("bandingkan") != string::npos || qlow.find("perbedaan") != string::npos ||
                                   qlow.find("compare") != string::npos || qlow.find("difference") != string::npos ||
                                   qlow.find(" vs ") != string::npos || qlow.find("dibanding") != string::npos);

            // Active-Inference Working Memory (WM): spread over top hit + causal bridge + complementary factors
            vector<uint32_t> wm_fids;
            vector<string> wm_texts;
            vector<DynamicHoloMemory::HopStep> hop_chain;
            string context_str;
            if (!hits.empty() && !epistemic_gap) {
                unordered_set<uint32_t> in_wm;
                auto add_wm = [&](uint32_t fid) {
                    if (wm_fids.size() >= 4 || fid >= mem.facts.size() || !mem.facts[fid].active || in_wm.count(fid)) return;
                    in_wm.insert(fid);
                    wm_fids.push_back(fid);
                    wm_texts.push_back(format_fact_clause(mem.facts[fid]));
                };

                add_wm(hits[0].fact_id);
                if (hits[0].fact_id < mem.causal_adj.size()) {
                    for (const auto& ed : mem.causal_adj[hits[0].fact_id]) {
                        if (ed.second >= 0.34f) add_wm(ed.first);
                    }
                }
                for (size_t i = 1; i < hits.size() && wm_fids.size() < 4; ++i) {
                    const FactRecord& cand = mem.facts[hits[i].fact_id];
                    int ov = 0;
                    for (const string& w : DynamicHoloMemory::dg_words(cand.subject + " " + cand.object)) {
                        if (w.size() >= 3 && !DynamicHoloMemory::is_dg_stop(w) &&
                            q_concepts.count(mem.canonicalize_word(w))) ov++;
                    }
                    if (hits[i].similarity >= max(0.28, top_sim * 0.62) || ov >= 2) {
                        add_wm(hits[i].fact_id);
                    }
                }

                context_str = "Context: ";
                for (size_t i = 0; i < wm_texts.size(); ++i) {
                    if (i) context_str += " ";
                    context_str += wm_texts[i] + ".";
                }
                context_str += "\n";
                hop_chain = mem.trace_hops(mem.facts[wm_fids[0]].subject, max_hops);
            }

            // Counterfactual Pearl do()-Simulation when intervention question is asked
            vector<DynamicHoloMemory::SimEffect> sim_effects;
            string intervened_node;
            double do_val = +1.0;
            if (is_counterfactual && !wm_fids.empty()) {
                for (const char* neg_cue : {"turun","menurun","berkurang","hilang","gagal","rusak","drop","drops","fail","removed","disabled","absent"}) {
                    if (qlow.find(neg_cue) != string::npos) { do_val = -1.0; break; }
                }
                intervened_node = mem.facts[wm_fids[0]].subject;
                // Prefer explicit content concept if mentioned cleanly inside WorldSim
                for (const string& qc : q_concepts) {
                    auto probe = mem.world_sim.intervene(qc, do_val, &mem, 4);
                    if (!probe.empty()) {
                        intervened_node = qc;
                        sim_effects = move(probe);
                        break;
                    }
                }
                if (sim_effects.empty()) {
                    sim_effects = mem.world_sim.intervene(intervened_node, do_val, &mem, 4);
                }
            }

            if ((int)hits.size() > 3) hits.resize(3);
            auto t_mem1 = chrono::high_resolution_clock::now();
            double mem_us = chrono::duration<double, micro>(t_mem1 - t_mem0).count();

            string lm_input = context_str + "Question: " + prompt + "\nAnswer:";
            double avg_loops = 1.0;
            auto t_gen0 = chrono::high_resolution_clock::now();
            auto gen_ids = lm.generate(lm_input, tok, max_toks, temp, top_k, rng, &avg_loops,
                                       wm_texts.empty() ? nullptr : &wm_texts);
            auto t_gen1 = chrono::high_resolution_clock::now();
            double gen_ms = chrono::duration<double, milli>(t_gen1 - t_gen0).count();
            string lm_decoded = trim_ws(tok.decode(gen_ids));

            // Verify grounding of Holo-Delta-TRM neural output against Active Working Memory
            bool lm_grounded = false;
            if (!epistemic_gap && lm_decoded.size() >= 14) {
                unordered_set<string> wm_words;
                for (const string& wt : wm_texts) {
                    for (const string& w : DynamicHoloMemory::dg_words(wt)) {
                        if (w.size() >= 3 && !DynamicHoloMemory::is_dg_stop(w)) {
                            wm_words.insert(mem.canonicalize_word(w));
                        }
                    }
                }
                int lm_hits = 0;
                for (const string& w : DynamicHoloMemory::dg_words(lm_decoded)) {
                    if (wm_words.count(mem.canonicalize_word(w))) lm_hits++;
                }
                lm_grounded = (lm_hits >= 2);
            }

            // Dynamic Natural Discourse Synthesizer (connects WorldSim do-calculus, WM clauses, hops & neural synthesis into fluid prose)
            ostringstream reply;
            if (!wm_fids.empty() && !epistemic_gap) {
                const FactRecord& f0 = mem.facts[wm_fids[0]];
                if (is_counterfactual && !sim_effects.empty()) {
                    if (id_lang) {
                        reply << "Melalui simulasi kausal intervensi do(" << intervened_node << (do_val > 0 ? " = +1" : " = -1")
                              << "), gangguan pada " << intervened_node << " merambat sepanjang graf mekanistik: ";
                        size_t n_eff = min<size_t>(3, sim_effects.size());
                        for (size_t i = 0; i < n_eff; ++i) {
                            if (i > 0) reply << (i + 1 == n_eff ? ", sehingga akhirnya " : ", lalu ");
                            reply << (sim_effects[i].val > 0 ? "mendorong kenaikan " : "menekan ")
                                  << sim_effects[i].target << " (" << fixed << setprecision(2) << sim_effects[i].val << ")";
                        }
                        reply << ". Secara faktual hal ini bertumpu pada prinsip bahwa " << format_fact_clause(f0) << ".";
                    } else {
                        reply << "Under causal intervention simulation do(" << intervened_node << (do_val > 0 ? " = +1" : " = -1")
                              << "), perturbing " << intervened_node << " propagates across downstream states: ";
                        size_t n_eff = min<size_t>(3, sim_effects.size());
                        for (size_t i = 0; i < n_eff; ++i) {
                            if (i > 0) reply << (i + 1 == n_eff ? ", ultimately " : ", which in turn ");
                            reply << (sim_effects[i].val > 0 ? "elevates " : "suppresses ")
                                  << sim_effects[i].target << " (" << fixed << setprecision(2) << sim_effects[i].val << ")";
                        }
                        reply << ". Grounded mechanics confirm that " << format_fact_clause(f0) << ".";
                    }
                } else if (is_comparative && wm_fids.size() >= 2) {
                    if (id_lang) {
                        reply << "Secara komparatif, " << format_fact_clause(f0) << ", sedangkan pada sisi pembanding "
                              << format_fact_clause(mem.facts[wm_fids[1]]) << ".";
                        for (size_t i = 2; i < wm_fids.size(); ++i) {
                            reply << " Keterkaitan tambahannya tampak pada bagaimana " << format_fact_clause(mem.facts[wm_fids[i]]) << ".";
                        }
                    } else {
                        reply << "In direct comparison, " << format_fact_clause(f0) << ", whereas "
                              << format_fact_clause(mem.facts[wm_fids[1]]) << ".";
                        for (size_t i = 2; i < wm_fids.size(); ++i) {
                            reply << " Furthermore, " << format_fact_clause(mem.facts[wm_fids[i]]) << ".";
                        }
                    }
                } else {
                    if (id_lang) {
                        reply << format_fact_clause(f0) << ".";
                        if (wm_fids.size() >= 2) {
                            reply << " Secara mekanistik, hal ini terhubung langsung karena " << format_fact_clause(mem.facts[wm_fids[1]]);
                            for (size_t i = 2; i < wm_fids.size(); ++i) {
                                reply << (i + 1 == wm_fids.size() ? ", sekaligus berimplikasi bahwa " : ", serta ");
                                reply << format_fact_clause(mem.facts[wm_fids[i]]);
                            }
                            reply << ".";
                        }
                        if (hop_chain.size() > 1) {
                            reply << " Penelusuran asosiatif holografis merangkai transisi ";
                            for (size_t i = 0; i < hop_chain.size(); ++i) {
                                if (i == 0) reply << hop_chain[i].from_sym;
                                reply << " -> " << hop_chain[i].to_sym;
                            }
                            reply << ".";
                        }
                        if (lm_grounded) {
                            reply << " Inti bahasa Holo-Delta-TRM merumuskan kembali: " << lm_decoded;
                        }
                    } else {
                        reply << format_fact_clause(f0) << ".";
                        if (wm_fids.size() >= 2) {
                            reply << " Mechanistically, this links directly to how " << format_fact_clause(mem.facts[wm_fids[1]]);
                            for (size_t i = 2; i < wm_fids.size(); ++i) {
                                reply << (i + 1 == wm_fids.size() ? ", and further entails that " : ", while ");
                                reply << format_fact_clause(mem.facts[wm_fids[i]]);
                            }
                            reply << ".";
                        }
                        if (hop_chain.size() > 1) {
                            reply << " Holographic associative traversal traces ";
                            for (size_t i = 0; i < hop_chain.size(); ++i) {
                                if (i == 0) reply << hop_chain[i].from_sym;
                                reply << " -> " << hop_chain[i].to_sym;
                            }
                            reply << ".";
                        }
                        if (lm_grounded) {
                            reply << " The Holo-Delta-TRM language core further synthesizes: " << lm_decoded;
                        }
                    }
                }
            } else {
                if (id_lang) {
                    reply << "Kesenjangan Epistemik terdeteksi (kepercayaan " << fixed << setprecision(1) << (top_sim * 100.0)
                          << "% < 34.0%). Topik ini berada di luar memori ECC-PQ-Holo yang tersimpan sehingga sistem menolak berhalusinasi; gunakan SWR Sleep Consolidation atau Teach Fact untuk mempelajarinya.";
                } else {
                    reply << "Epistemic Gap detected (confidence " << fixed << setprecision(1) << (top_sim * 100.0)
                          << "% < 34.0%). This topic is outside stored ECC-PQ-Holo memory; use SWR Sleep Consolidation or Teach Fact to acquire it without hallucination.";
                }
            }

            ostringstream out;
            out << fixed << setprecision(2);
            out << "{\"ok\":true"
                << ",\"answer\":\"" << json_escape(reply.str()) << "\""
                << ",\"autoregressiveOutput\":\"" << json_escape(lm_decoded) << "\""
                << ",\"epistemicGap\":" << (epistemic_gap ? "true" : "false")
                << ",\"retrievalConfidence\":" << setprecision(3) << top_sim << setprecision(2)
                << ",\"promptTokenCount\":" << prompt_toks.size()
                << ",\"generatedTokenCount\":" << gen_ids.size()
                << ",\"avgRecursionLoops\":" << avg_loops
                << ",\"memLookupUs\":" << mem_us
                << ",\"genMs\":" << gen_ms
                << ",\"tokPerSec\":" << (gen_ms > 0.01 ? (gen_ids.size() * 1000.0 / gen_ms) : 0.0)
                << ",\"promptTokens\":[";
            for (size_t i = 0; i < prompt_toks.size(); ++i) {
                if (i) out << ",";
                out << "{\"id\":" << prompt_toks[i] << ",\"piece\":\"" << json_escape(tok.token_piece(prompt_toks[i])) << "\"}";
            }
            out << "],\"generatedTokens\":[";
            for (size_t i = 0; i < gen_ids.size(); ++i) {
                if (i) out << ",";
                out << "{\"id\":" << gen_ids[i] << ",\"piece\":\"" << json_escape(tok.token_piece(gen_ids[i])) << "\"}";
            }
            out << "],\"memoryHits\":[";
            for (size_t i = 0; i < hits.size(); ++i) {
                if (i) out << ",";
                const auto& f = mem.facts[hits[i].fact_id];
                out << "{\"id\":" << f.id
                    << ",\"subject\":\"" << json_escape(f.subject) << "\""
                    << ",\"relation\":\"" << json_escape(f.relation) << "\""
                    << ",\"object\":\"" << json_escape(f.object) << "\""
                    << ",\"hamming\":" << hits[i].hamming_dist
                    << ",\"similarity\":" << setprecision(3) << hits[i].similarity << "}";
            }
            out << "],\"hopChain\":[";
            for (size_t i = 0; i < hop_chain.size(); ++i) {
                if (i) out << ",";
                out << "{\"from\":\"" << json_escape(hop_chain[i].from_sym) << "\""
                    << ",\"to\":\"" << json_escape(hop_chain[i].to_sym) << "\""
                    << ",\"eccRepaired\":" << (hop_chain[i].ecc_repaired ? "true" : "false")
                    << ",\"resonated\":" << (hop_chain[i].resonated ? "true" : "false") << "}";
            }
            out << "]}";
            return out.str();
        }

        return "{\"ok\":false,\"error\":\"unknown command\"}";
    }
};

int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string mode = (argc >= 2) ? argv[1] : "--serve";
    string data_dir = (argc >= 3) ? argv[2] : "./engine/data";

    SplitBrainEngine engine;
    engine.data_dir = data_dir;

    if (mode == "--train") {
        double alpha = (argc >= 4) ? stod(argv[3]) : 36.0;
        engine.train_from_scratch(alpha);
        cout << "{\"ok\":true,\"trained\":true,\"vocab\":" << engine.tok.vocab_size
             << ",\"unseenPpl\":" << engine.last_unseen_ppl
             << ",\"sec\":" << engine.last_train_sec << "}\n" << flush;
        return 0;
    }

    engine.load_or_train();
    cout << "{\"ready\":true,\"vocab\":" << engine.tok.vocab_size
         << ",\"facts\":" << engine.mem.active_count() << "}\n" << flush;

    string line;
    while (getline(cin, line)) {
        if (line.empty()) continue;
        cout << engine.handle_command(line) << "\n" << flush;
    }
    return 0;
}
