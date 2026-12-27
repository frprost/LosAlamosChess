// petit SORTIE.bin SECONDES GRAINE SET [SET...] fen FEN : cherche un oracle blanc le plus petit possible dans des positions déjà prouvées.
// Mesure : positions trait aux Blancs distinctes, images en miroir comptées séparément, comme le vérificateur de Cunningham.
// 1) graphe de toutes les réponses permises ; 2) premier choix glouton ; 3) amélioration locale : changer une réponse, garder si le total ne monte pas.
// Aucune recherche ni preuve nouvelle : seules des positions prouvées servent, et le résultat est relu par check-cunningham.
#include "echecs.h"
#include <chrono>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;
using Pl = pair<u64, u64>;
struct PH { size_t operator()(const Pl& p) const { u64 h = p.first * 0x9e3779b97f4a7c15ULL ^ (p.second + 0x632be59bd9b4e019ULL) * 0xc6a4a7935bd1e995ULL; return h ^ h >> 29; } };
static Pl planes(const Board& b) {
    u64 x = 0, y = 0, z = 0; for (int p = 0; p < 6; p++) { if ((p + 1) & 1) x |= b.a[p]; if ((p + 1) & 2) y |= b.a[p]; if ((p + 1) & 4) z |= b.a[p]; }
    return {x | y << 25, z | b.c[W] << 25};
}
static Board back(const Pl& k) {
    Board b{}; u64 x = k.first & ALL, y = k.first >> 25 & ALL, z = k.second & ALL, w = k.second >> 25 & ALL, o = x | y | z;
    for (int p = 0; p < 6; p++) b.a[p] = ((p + 1) & 1 ? x : ~x) & ((p + 1) & 2 ? y : ~y) & ((p + 1) & 4 ? z : ~z) & o;
    b.c[W] = w; b.c[B] = o & ~w; return b;
}
struct Opt { int black; int move; };
static vector<Pl> wk, bk; static vector<vector<Opt>> opts; static vector<vector<int>> kids;
static unordered_map<Pl, int, PH> wid, bid; static struct Known {                                         // ensemble trié, compact ; tableau d'index sur le début de la clé
    vector<Key> v; void insert(const Key& k) { v.push_back(k); } size_t size() const { return v.size(); } void clear() { vector<Key>().swap(v); }
    void sorted() { sort(v.begin(), v.end(), less_()); v.erase(unique(v.begin(), v.end(), [](auto& a, auto& b) { return !memcmp(&a, &b, sizeof(Key)); }), v.end()); v.shrink_to_fit(); }
    struct less_ { bool operator()(const Key& a, const Key& b) const { return memcmp(&a, &b, sizeof(Key)) < 0; } };
    size_t count(const Key& k) const { return binary_search(v.begin(), v.end(), k, less_()); }
} known;
static bool bare(const Board& b) { return !(b.c[B] & ~b.a[K]); }
static int white(const Board& y) { auto [it, f] = wid.emplace(planes(y), int(wk.size())); if (f) { wk.push_back(it->first); opts.emplace_back(); } return it->second; }
static int black(const Board& z) { auto [it, f] = bid.emplace(planes(z), int(bk.size())); if (f) { bk.push_back(it->first); kids.emplace_back(); } return it->second; }
static void expand(int b) {
    Board z = back(bk[b]); if (bare(z)) return; Move m[256]; int n = z.gen(B, m); vector<int> v;
    for (int i = 0; i < n; i++) { Board y = z.play(B, m[i]); if (bare(y)) continue; if (!y.any(W)) { if (y.check(W)) throw runtime_error("mat des Blancs : " + y.fen(W)); continue; } v.push_back(white(y)); }
    sort(v.begin(), v.end()); v.erase(unique(v.begin(), v.end()), v.end()); kids[b] = v;
}
static vector<int> choice, ref_, mark_; static vector<char> live; static vector<float> est; static long total = 0;
struct Log { int kind, at, old; }; static vector<Log> lg;     // 0 ref, 1 live, 2 choix
static void sref(int w, int v) { lg.push_back({0, w, ref_[w]}); ref_[w] = v; }
static void slive(int w, char v) { lg.push_back({1, w, live[w]}); live[w] = v; total += v ? 1 : -1; }
static void schoice(int w, int v) { lg.push_back({2, w, choice[w]}); choice[w] = v; }
static void undo() { while (!lg.empty()) { auto l = lg.back(); lg.pop_back(); if (l.kind == 0) ref_[l.at] = l.old; else if (l.kind == 1) { live[l.at] = char(l.old); total += l.old ? 1 : -1; } else choice[l.at] = l.old; } }
static float price(int b) { float s = 0; for (int c : kids[b]) if (!live[c]) s += est[c]; return s; }
static int greedy(int w) { int best = 0; float v = 1e30f; for (size_t i = 0; i < opts[w].size(); i++) { float p = price(opts[w][i].black); if (p < v) { v = p; best = int(i); } } return best; }
static bool grow(int b, long cap) {                          // ajoute les enfants d'une position noire ; faux si trop gros
    vector<int> st{b}; long n0 = total;
    while (!st.empty()) { int x = st.back(); st.pop_back(); for (int c : kids[x]) { sref(c, ref_[c] + 1); if (!live[c]) { slive(c, 1); if (total - n0 > cap) return false; if (float(price(opts[c][choice[c]].black)) > 0) { int g = greedy(c); if (g != choice[c] && price(opts[c][g].black) < 0.999f * price(opts[c][choice[c]].black)) schoice(c, g); } st.push_back(opts[c][choice[c]].black); } } }
    return true;
}
static void drop(int b, size_t limit) {                       // retire un lien, puis ce qui n'est plus atteint, petits cycles compris
    vector<int> st{b}, sus;
    auto fall = [&] { while (!st.empty()) { int x = st.back(); st.pop_back(); for (int c : kids[x]) { sref(c, ref_[c] - 1); if (!live[c]) continue; if (!ref_[c]) { slive(c, 0); st.push_back(opts[c][choice[c]].black); } else sus.push_back(c); } } };
    fall(); int tried = 0;
    while (!sus.empty() && tried++ < 40) {
        int s = sus.back(); sus.pop_back(); if (!live[s]) continue;
        vector<int> reg{s}; unordered_map<int, int> in; in[s] = 0; bool big = false;
        for (size_t i = 0; i < reg.size() && !big; i++) for (int c : kids[opts[reg[i]][choice[reg[i]]].black]) { auto [it, f] = in.emplace(c, 0); it->second++; if (f) { reg.push_back(c); if (reg.size() > limit) { big = true; break; } } }
        if (big) continue;
        vector<int> keep; unordered_set<int> ok; for (int w : reg) if (ref_[w] > in[w]) { ok.insert(w); keep.push_back(w); }
        while (!keep.empty()) { int w = keep.back(); keep.pop_back(); for (int c : kids[opts[w][choice[w]].black]) if (ok.insert(c).second) keep.push_back(c); }
        for (int w : reg) if (!ok.count(w)) { slive(w, 0); for (int c : kids[opts[w][choice[w]].black]) sref(c, ref_[c] - 1); }
    }
}
static int rootB;
static void rebuild() {                                       // recompte exact depuis la racine
    fill(live.begin(), live.end(), 0); fill(ref_.begin(), ref_.end(), 0); total = 0; vector<int> st{rootB};
    while (!st.empty()) { int x = st.back(); st.pop_back(); for (int c : kids[x]) { ref_[c]++; if (!live[c]) { live[c] = 1; total++; st.push_back(opts[c][choice[c]].black); } } }
}
// Poids propre de chaque position : ce qui disparaîtrait avec elle (arbre des dominateurs). size[k] va avec ord[k - 1].
static void weigh(vector<int>& ord, vector<long>& size) {
        size_t N = wk.size(); vector<int> num(N, -1); ord.clear(); vector<vector<int>> pred(N); struct Fr { int w; size_t i; }; vector<Fr> st;
        vector<int> ent(kids[rootB]); vector<char> top(N, 0); for (int w : ent) top[w] = 1;
        auto ch = [&](int w) -> const vector<int>& { return kids[opts[w][choice[w]].black]; };
        for (int e : ent) if (num[e] < 0) { num[e] = 0; st.push_back({e, 0}); while (!st.empty()) { auto& t = st.back(); if (t.i < ch(t.w).size()) { int x = ch(t.w)[t.i++]; if (num[x] < 0) { num[x] = 0; st.push_back({x, 0}); } } else { ord.push_back(t.w); st.pop_back(); } } }
        reverse(ord.begin(), ord.end()); int M = int(ord.size()); for (int k = 0; k < M; k++) num[ord[k]] = k + 1;   // 0 : racine
        for (int w : ord) for (int x : ch(w)) pred[x].push_back(w);
        vector<int> dom(M + 1, -1); dom[0] = 0;
        for (bool go = true; go;) { go = false; for (int k = 1; k <= M; k++) { int w = ord[k - 1], d = top[w] ? 0 : -1; for (int p : pred[w]) { int a = num[p]; if (dom[a] < 0) continue; if (d < 0) { d = a; continue; } int b = d; while (a != b) { while (a > b) a = dom[a]; while (b > a) b = dom[b]; } d = a; } if (d != dom[k]) { dom[k] = d; go = true; } } }
        size.assign(M + 1, 1); for (int k = M; k > 0; k--) size[dom[k]] += size[k];
}
int main(int c, char** v) {
    if (c < 6) { cerr << "usage : petit SORTIE.bin SECONDES GRAINE SET... fen FEN" << endl; return 2; }
    init(); int side, i = 4; string l, fen; double secs = atof(v[2]); mt19937_64 rng(atoi(v[3]));
    for (; i < c && string(v[i]) != "fen"; i++) { ifstream f(v[i]); if (!f) { cerr << "illisible " << v[i] << endl; return 2; } while (getline(f, l)) if (l.size() > 9) { if (l[0] == 'F') { cerr << "feuille F refusee" << endl; return 1; } if (l[0] == 'P') known.insert(Board::parse(l.substr(2), side).key(B)); } }
    known.sorted();
    for (i++; i < c; i++) fen += string(v[i]) + " ";
    Board r = Board::parse(fen, side); if (side != B) { cerr << "trait aux Noirs attendu" << endl; return 2; }
    // IMPOSE : fichier « FEN<tab>coup » (trait aux Blancs) ; sur ces positions, seul ce coup est permis.
    unordered_map<Pl, int, PH> impose; size_t suivis = 0;
    if (const char* f = getenv("IMPOSE")) { ifstream g(f); if (!g) { cerr << "illisible " << f << endl; return 2; } while (getline(g, l)) { size_t t = l.find('\t'); if (t == string::npos) continue; int sd; Board b = Board::parse(l.substr(0, t), sd); Move m[256]; int n = b.gen(W, m); bool ok = false; for (int k = 0; k < n; k++) if (name(m[k]) == l.substr(t + 1)) { impose[planes(b)] = m[k].from << 9 | m[k].to << 3 | m[k].as; ok = true; } if (sd != W || !ok) { cerr << "coup impose illegal " << l << endl; return 1; } } }
    rootB = black(r); size_t edges = 0;
    for (size_t b = 0, w = 0; b < bk.size() || w < wk.size();) {
        if (b < bk.size()) { expand(int(b)); edges += kids[b].size(); b++; continue; }
        Board y = back(wk[w]); Move m[256]; int n = y.gen(W, m); vector<pair<Board, int>> cand; vector<Opt> o;
        for (int k = 0; k < n; k++) { Board z = y.play(W, m[k]); if (known.count(z.key(B)) || harmless(z) || !z.any(B)) cand.push_back({z, m[k].from << 9 | m[k].to << 3 | m[k].as}); }
        if (auto it = impose.find(planes(y)); it != impose.end()) {   // coup fixé d'avance : il doit être légal et mener à une position prouvée
            erase_if(cand, [&](auto& x) { return x.second != it->second; });
            if (cand.empty()) { cerr << "COUP IMPOSE NON PROUVE " << y.fen(W) << endl; return 1; } suivis++;
        }
        // MAXOPT : ne garder que les n réponses les moins ouvertes (déjà vues d'abord), pour que le graphe tienne en mémoire.
        static const size_t cap = getenv("MAXOPT") ? size_t(atoi(getenv("MAXOPT"))) : 0;
        if (cap && cand.size() > cap) {
            auto cost = [&](const Board& z) { if (bare(z) || bid.count(planes(z))) return 0; Move q[256]; int g = z.gen(B, q), t = 1; for (int a = 0; a < g; a++) { Board u = z.play(B, q[a]); if (!bare(u)) t += wid.count(planes(u)) ? 1 : 8; } return t; };
            vector<pair<int, int>> r; for (size_t k = 0; k < cand.size(); k++) r.push_back({cost(cand[k].first), int(k)});
            sort(r.begin(), r.end()); vector<pair<Board, int>> u; for (size_t k = 0; k < cap; k++) u.push_back(cand[r[k].second]); cand = u;
        }
        for (auto& [z, a] : cand) o.push_back({black(z), a});
        if (o.empty()) { cerr << "SANS REPONSE " << y.fen(W) << endl; return 1; }
        opts[w++] = o;
    }
    if (!impose.empty()) cout << "coups imposes suivis : " << suivis << " sur " << impose.size() << endl;
    size_t many = 0; for (auto& o : opts) many += o.size() > 1;
    cout << "connues " << known.size() << " graphe : blanches " << wk.size() << " (dont " << many << " avec un choix), noires " << bk.size() << ", liens " << edges << endl;
    if (getenv("MAXOPT") && atoi(getenv("MAXOPT")) == 1) {    // une seule réponse partout : la stratégie est le graphe lui-même
        known.clear(); ofstream out(v[1], ios::binary); for (size_t w = 0; w < wk.size(); w++) { u64 q[2] = {wk[w].first, wk[w].second | u64(opts[w][0].move) << 50}; out.write((char*)q, 16); }
        if (const char* f = getenv("GARDE")) { ofstream g(f); for (auto& k : bk) { Board z = back(k); if (!bare(z)) g << "P " << z.fen(B) << "\n"; } }
        cout << "FINAL decisions " << wk.size() << " (reponse unique)" << endl; return 0;
    }
    size_t N = wk.size(); choice.assign(N, 0); ref_.assign(N, 0); live.assign(N, 0); est.assign(N, 1);
    // Estimation du coût : taille d'arbre amortie, car les sous-arbres se partagent.
    for (int k = 0; k < 40; k++) { vector<float> e(N); for (size_t w = 0; w < N; w++) { float best = 1e30f; for (auto& o : opts[w]) { float s = 0; for (int x : kids[o.black]) s += est[x]; best = min(best, s); } e[w] = min(1e6f, 1 + 0.7f * best); } est.swap(e); }
    total = 0; grow(rootB, 1L << 40); lg.clear();
    if (const char* f = getenv("DEPART")) {                  // repartir d'un oracle déjà réduit
        ifstream g(f, ios::binary); u64 q[2]; size_t n = 0; vector<char> had(N, 0); while (g.read((char*)q, 16)) { auto it = wid.find({q[0], q[1] & ((1ULL << 50) - 1)}); if (it == wid.end()) continue; int w = it->second; for (size_t k = 0; k < opts[w].size(); k++) if (opts[w][k].move == int(q[1] >> 50)) { choice[w] = int(k); n++; } }
        cout << "depart : " << n << " reponses reprises" << endl;
    }
    rebuild(); cout << "glouton " << total + 1 << endl;
    auto t0 = chrono::steady_clock::now(); auto el = [&] { return chrono::duration<double>(chrono::steady_clock::now() - t0).count(); };
    long best = total, tries = 0, good = 0; vector<int> keep = choice; double told = 0; uniform_real_distribution<double> U(0, 1);
    vector<int> order;
    while (el() < secs) {
        rebuild(); if (total < best) { best = total; keep = choice; } else if (total > best * 1.003) { choice = keep; rebuild(); }
        if (el() - told > secs / 12) { told = el(); cout << int(told) << " s : " << total + 1 << ", meilleur " << best + 1 << ", essais " << tries << ", gardes " << good << endl; }
        // D'abord les positions lourdes : une autre réponse peut y retirer des milliers de positions d'un coup.
        { vector<int> ord; vector<long> size; weigh(ord, size); vector<pair<long, int>> top; for (size_t k = 1; k <= ord.size(); k++) if (size[k] >= 40 && opts[ord[k - 1]].size() > 1) top.push_back({size[k], ord[k - 1]});
          sort(top.rbegin(), top.rend()); double stop = el() + secs / 8; long won = 0, was = total;
          for (auto& [z, w] : top) { if (el() > stop) break; if (!live[w]) continue; for (int a = 0; a < int(opts[w].size()); a++) { int old = choice[w]; if (a == old) continue;
              tries++; long n0 = total; lg.clear(); schoice(w, a); if (!grow(opts[w][a].black, z + 5)) { undo(); continue; }
              drop(opts[w][old].black, size_t(min(20000L, 2 * z + 300))); if (total < n0) { won++; lg.clear(); } else undo(); } }
          if (won) cout << "  lourdes : " << won << " changements, " << was - total << " positions" << endl;
          rebuild(); if (total < best) { best = total; keep = choice; } }
        order.clear(); for (size_t w = 0; w < N; w++) if (live[w] && opts[w].size() > 1) order.push_back(int(w));
        shuffle(order.begin(), order.end(), rng); double T = 0.8 * (1 - el() / secs);
        size_t part = min<size_t>(order.size(), 60000);
        for (size_t q = 0; q < part && el() < secs; q++) {
            int w = order[q]; if (!live[w]) continue; int old = choice[w];
            int a = int(rng() % opts[w].size()); if (rng() % 2) { int g = greedy(w); if (g != old) a = g; } if (a == old) continue;
            tries++; long n0 = total; lg.clear(); schoice(w, a); long cap = 400; if (rng() % 50 == 0) cap = 20000;
            if (!grow(opts[w][a].black, cap)) { undo(); continue; }
            drop(opts[w][old].black, 300); long d = total - n0;
            if (d <= 0 || U(rng) < exp(-double(d) / max(1e-9, T))) { good++; lg.clear(); } else undo();
        }
    }
    rebuild(); if (total < best) { best = total; keep = choice; } choice = keep; rebuild();
    ofstream out(v[1], ios::binary); size_t extra = 0;
    for (size_t w = 0; w < N; w++) if (live[w]) { u64 q[2] = {wk[w].first, wk[w].second | u64(opts[w][choice[w]].move) << 50}; out.write((char*)q, 16); extra += harmless(back(wk[w])); }
    cout << "FINAL decisions " << total << " sans la position de depart, dont " << extra << " roi et piece mineure contre roi seul ; essais " << tries << endl;
    if (const char* f = getenv("GARDE")) { ofstream g(f); vector<char> d(bk.size(), 0); d[rootB] = 1; for (size_t w = 0; w < N; w++) if (live[w]) d[opts[w][choice[w]].black] = 1; for (size_t b = 0; b < bk.size(); b++) if (d[b]) { Board z = back(bk[b]); if (known.count(z.key(B))) g << "P " << z.fen(B) << "\n"; } }
    // Positions atteintes depuis chaque premier coup noir.
    Move first[256]; int fn = r.gen(B, first);
    for (int k = 0; k < fn; k++) {
        Board y = r.play(B, first[k]); auto it = wid.find(planes(y)); if (it == wid.end()) continue; int w0 = it->second;
        vector<char> s(N, 0); vector<int> st{w0}; s[w0] = 1; long n = 0; while (!st.empty()) { int w = st.back(); st.pop_back(); n++; for (int x : kids[opts[w][choice[w]].black]) if (!s[x]) { s[x] = 1; st.push_back(x); } }
        int mv = opts[w0][choice[w0]].move; auto sq = [](int q) { return string(1, char('a' + q % 5)) + char('1' + q / 5); };
        cout << "COUP " << name(first[k]) << " " << sq(mv >> 9) << sq(mv >> 3 & 31) << " " << n << endl;
    }
    if (const char* f = getenv("CHERES")) {                   // poids propre d'une position : ce qui disparaîtrait avec elle (arbre des dominateurs)
        vector<int> ord; vector<long> size; weigh(ord, size); int M = int(ord.size());
        vector<int> by(M); for (int k = 0; k < M; k++) by[k] = k + 1; sort(by.begin(), by.end(), [&](int a, int b) { return size[a] > size[b]; });
        ofstream g(f); unordered_set<Key, KeyHash> done; size_t most = getenv("NOMBRE") ? atoi(getenv("NOMBRE")) : 600, made = 0;
        for (int k : by) { if (made >= most || size[k] < 30) break; Board y = back(wk[ord[k - 1]]); Move m[256]; int n = y.gen(W, m);
            if (made < 25) cerr << size[k] << " " << y.fen(W) << endl;
            for (int j = 0; j < n; j++) { Board z = y.play(W, m[j]); Key q = z.key(B); if (known.count(q) || harmless(z) || !z.any(B) || !done.insert(q).second) continue; if (z.mate1(B)) continue; g << z.fen(B) << "\n"; made++; } }
        cout << "cheres : " << made << " essais proposes" << endl;
    }
}
