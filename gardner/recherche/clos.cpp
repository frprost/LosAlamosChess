// clos SORTIE.bin GARDE.set SET... fen FEN : extrait une stratégie fermée d'un très grand ensemble de positions prouvées, en peu de mémoire.
// Une seule réponse par position : celle qui ouvre le moins de positions nouvelles. IMPOSE=fichier « FEN<tab>coup » fixe des coups.
// Même format et mêmes conventions que petit ; le résultat est relu par des programmes indépendants.
#include "echecs.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <unordered_map>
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
static struct Known {                                         // ensemble trié, compact ; tableau d'index sur le début de la clé
    vector<Key> v; void insert(const Key& k) { v.push_back(k); } size_t size() const { return v.size(); } void clear() { vector<Key>().swap(v); }
    void sorted() { sort(v.begin(), v.end(), less_()); v.erase(unique(v.begin(), v.end(), [](auto& a, auto& b) { return !memcmp(&a, &b, sizeof(Key)); }), v.end()); v.shrink_to_fit(); }
    struct less_ { bool operator()(const Key& a, const Key& b) const { return memcmp(&a, &b, sizeof(Key)) < 0; } };
    size_t count(const Key& k) const { return binary_search(v.begin(), v.end(), k, less_()); }
} known;
static bool bare(const Board& b) { return !(b.c[B] & ~b.a[K]); }

// table ouverte des positions (trait au camp qui tient), clés dans wk
static vector<Pl> wk; static vector<uint16_t> mv; static vector<int> tab(1 << 22, -1);
static size_t slot(const Pl& p, const vector<int>& t) { size_t m = t.size() - 1, h = PH()(p) & m; while (t[h] >= 0 && wk[t[h]] != p) h = (h + 1) & m; return h; }
static bool seen(const Pl& p) { return tab[slot(p, tab)] >= 0; }
static void add(const Pl& p) { size_t h = slot(p, tab); if (tab[h] >= 0) return; tab[h] = int(wk.size()); wk.push_back(p); mv.push_back(0);
    if (wk.size() * 10 > tab.size() * 7) { vector<int> n(tab.size() * 2, -1); vector<int>().swap(tab); for (size_t i = 0; i < wk.size(); i++) { size_t m = n.size() - 1, q = PH()(wk[i]) & m; while (n[q] >= 0) q = (q + 1) & m; n[q] = int(i); } tab.swap(n); } }
static void reply(const Board& z) { if (bare(z)) return; Move m[256]; int n = z.gen(B, m); for (int i = 0; i < n; i++) { Board y = z.play(B, m[i]); if (bare(y)) continue; if (!y.any(W)) { if (y.check(W)) throw runtime_error("mat : " + y.fen(W)); continue; } add(planes(y)); } }
int main(int c, char** v) {
    if (c < 6) { cerr << "usage : clos SORTIE.bin GARDE.set SET... fen FEN" << endl; return 2; }
    init(); int side, i = 3; string l, fen;
    { size_t n = 0; for (int k = 3; k < c && string(v[k]) != "fen"; k++) { ifstream f(v[k]); while (getline(f, l)) n++; } known.v.reserve(n); }
    for (; i < c && string(v[i]) != "fen"; i++) { ifstream f(v[i]); if (!f) { cerr << "illisible " << v[i] << endl; return 2; } while (getline(f, l)) if (l.size() > 9) { if (l[0] == 'F') { cerr << "feuille F refusee" << endl; return 1; } if (l[0] == 'P') known.insert(Board::parse(l.substr(2), side).key(B)); } }
    known.sorted(); for (i++; i < c; i++) fen += string(v[i]) + " ";
    Board r = Board::parse(fen, side); if (side != B) { cerr << "trait aux Noirs attendu" << endl; return 2; }
    unordered_map<Pl, int, PH> impose; size_t suivis = 0;
    if (const char* f = getenv("IMPOSE")) { ifstream g(f); if (!g) { cerr << "illisible " << f << endl; return 2; } while (getline(g, l)) { size_t t = l.find('\t'); if (t == string::npos) continue; int sd; Board b = Board::parse(l.substr(0, t), sd); Move m[256]; int n = b.gen(W, m); bool ok = false; for (int k = 0; k < n; k++) if (name(m[k]) == l.substr(t + 1)) { impose[planes(b)] = m[k].from << 9 | m[k].to << 3 | m[k].as; ok = true; } if (sd != W || !ok) { cerr << "coup impose illegal " << l << endl; return 1; } } }
    ofstream g(v[2]); g << "P " << r.fen(B) << "\n"; reply(r); size_t stock = 0;
    vector<int> pile; if (getenv("PROFOND")) for (size_t k = wk.size(); k-- > 0;) pile.push_back(int(k));
    bool prof = getenv("PROFOND"); size_t w = 0;
    while (prof ? !pile.empty() : w < wk.size()) {
        size_t at = w; if (prof) { at = size_t(pile.back()); pile.pop_back(); } else w++;
        Pl me = wk[at]; Board y = back(me); Move m[256]; int n = y.gen(W, m); auto it = impose.find(me); long best = 1L << 40; int bk = -1;
        for (int k = 0; k < n; k++) {
            int code = m[k].from << 9 | m[k].to << 3 | m[k].as; if (it != impose.end() && it->second != code) continue;
            Board z = y.play(W, m[k]); if (!(known.count(z.key(B)) || harmless(z) || !z.any(B))) continue;
            long t = 0; if (!bare(z)) { Move q[256]; int e = z.gen(B, q); for (int a = 0; a < e && t < best; a++) { Board u = z.play(B, q[a]); if (!bare(u) && u.any(W)) t += seen(planes(u)) ? 1 : 1000; } }
            if (t < best) { best = t; bk = k; }
        }
        if (bk < 0) { cerr << (it != impose.end() ? "COUP IMPOSE NON PROUVE " : "SANS REPONSE ") << y.fen(W) << endl; return 1; }
        if (it != impose.end()) suivis++;
        mv[at] = uint16_t(m[bk].from << 9 | m[bk].to << 3 | m[bk].as); Board z = y.play(W, m[bk]); if (!bare(z) && known.count(z.key(B))) { g << "P " << z.fen(B) << "\n"; stock++; }
        size_t old = wk.size(); reply(z); if (prof) for (size_t k = wk.size(); k-- > old;) pile.push_back(int(k));
        if (wk.size() > 60000000) { cerr << "trop gros" << endl; return 1; }
    }
    known.clear(); ofstream out(v[1], ios::binary); for (size_t k = 0; k < wk.size(); k++) { u64 q[2] = {wk[k].first, wk[k].second | u64(mv[k]) << 50}; out.write((char*)q, 16); }
    cout << "FINAL decisions " << wk.size() << ", coups imposes suivis " << suivis << " sur " << impose.size() << ", positions gardees " << stock << endl;
}
