// baby lit ORACLE.baby [SORTIE.bin] : relit l'oracle blanc de Baby chess depuis la position de départ, avec ce seul fichier.
//   À chaque position, le programme retrouve le coup blanc, le joue, puis suit TOUTES les réponses noires légales ; il refuse si les Blancs sont mat.
//   SORTIE.bin : l'oracle complet au format du vérificateur de Cunningham (16 octets par position), pour un contrôle indépendant.
// baby ecrit ORACLE.bin SORTIE.baby : le contraire.
// Format : aucun numéro de position. Les coups sont dans l'ordre de la relecture. Un modèle donne une probabilité à chaque coup légal, apprend du coup
// lu, et un codage arithmétique n'écrit que l'écart avec cette prévision. Miroirs fusionnés. Compiler SANS -ffast-math et avec -ffp-contract=off :
// l'écriture et la lecture doivent faire exactement les mêmes calculs.
#include "echecs.h"
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;
using Pl = pair<u64, u64>; using KS = unordered_set<Key, KeyHash>;
static u64 mix(u64 h) { h ^= h >> 32; h *= 0xd6e8feb86659fd93ULL; h ^= h >> 32; h *= 0xd6e8feb86659fd93ULL; return h ^ h >> 32; }
static Pl planes(const Board& b) {
    u64 x = 0, y = 0, z = 0; for (int p = 0; p < 6; p++) { if ((p + 1) & 1) x |= b.a[p]; if ((p + 1) & 2) y |= b.a[p]; if ((p + 1) & 4) z |= b.a[p]; }
    return {x | y << 25, z | b.c[W] << 25};
}
struct PH { size_t operator()(const Pl& p) const { return mix(p.first * 0x9e3779b97f4a7c15ULL ^ mix(p.second)); } };
static bool bare(const Board& b) { return !(b.c[B] & ~b.a[K]); }
static int image(const Board& b, int side, const Key& k) { for (int g = 0; g < 8; g++) if (b.map(g).raw(side) == k) return g; throw runtime_error("image"); }
static const char* DEPART = "kqbnr/ppppp/5/PPPPP/RNBQK w - - 0 1";
// Codage arithmétique binaire, probabilités sur 16 bits.
struct Codeur {
    uint32_t a = 0, b = ~0u, x = 0; vector<uint8_t> d; size_t p = 0; bool lit = false;
    uint8_t oct() { return p < d.size() ? d[p++] : (p++, 0); }
    void debut() { lit = true; for (int i = 0; i < 4; i++) x = x << 8 | oct(); }
    int code(int v, uint32_t p1) {
        uint32_t m = a + uint32_t(u64(b - a) * p1 >> 16); if (lit) v = x <= m; if (v) b = m; else a = m + 1;
        while (!((a ^ b) >> 24)) { if (lit) x = x << 8 | oct(); else d.push_back(uint8_t(b >> 24)); a <<= 8; b = b << 8 | 255; }
        return v;
    }
    void fin() { d.push_back(uint8_t((a >> 24) + 1)); }
};
static double expo(double x) { if (x < -40) return 0; int n = int(x * 1.4426950408889634 - 0.5); double r = x - n * 0.6931471805599453, s = 1; for (int i = 13; i; i--) s = 1 + s * r / i; return ldexp(s, n); }
// Modèle : somme de poids appris en ligne, retrouvés par hachage.
constexpr int LG = 24, NF = 26; static vector<float> pw(1u << LG), ps(1u << LG); constexpr double PAS = 0.18, EPS = 2;
struct Pos { Key k; int8_t to, pfrom, pto, ppiece; };          // position à jouer, dernier coup noir et coup blanc précédent
struct Choix { Move m[256]; int n, f[256][NF]; double v[256], p[256]; int o[256]; Key z[256]; };
static void prevoit(const Board& y, const Pos& q, const KS& noires, const KS& vu, Choix& c) {
    c.n = y.gen(W, c.m); if (c.n < 2) return; int g = y.men() <= 8 ? 0 : y.men() <= 13 ? 1 : 2; u64 occ = y.occ(); double hi = -1e9; bool ech = y.check(W);
    u64 mat = 0; for (int u = 0; u < 2; u++) for (int p = 0; p < 5; p++) mat = mat * 6 + cnt(y.of(u, p)); u64 pions = y.a[P] | (y.a[P] & y.c[W]) << 25, pb = y.a[P] & y.c[W];
    Pl pl = planes(y); u64 bl = mix((pl.first & (y.c[W] | y.c[W] << 25)) * 3 + mix(pl.second & (y.c[W] | y.c[W] << 25))), no = mix((pl.first & (y.c[B] | y.c[B] << 25)) * 5 + mix(pl.second & y.c[B]));
    for (int i = 0; i < c.n; i++) {
        Move m = c.m[i]; Board z = y.play(W, m); int cap = y.type(m.to), k = 0; u64 o = occ ^ bit(m.from), mv = m.from | m.to << 5 | m.as << 10; bool dg = y.attacked(B, m.to, o), mn = y.attacked(B, m.from, occ), df = z.attacked(W, m.to, z.occ()), ch = z.check(B);
        auto add = [&](u64 h) { c.f[i][k] = int(mix(h * 0x9e3779b97f4a7c15ULL + u64(k + 1) * 0xc6a4a7935bd1e995ULL) >> (64 - LG)); k++; };
        c.z[i] = z.key(B); Move r[256]; int nr = z.gen(B, r), neuf = 0; bool deja = noires.count(c.z[i]);
        if (!deja && !bare(z)) for (int j = 0; j < nr; j++) { Board t = z.play(B, r[j]); if (!bare(t) && !vu.count(t.key(W))) neuf++; }
        int fin = nr ? 0 : ch ? 1 : 2, nq = neuf > 9 ? 9 : neuf; u64 tac = cap | dg << 3 | mn << 4 | df << 5 | ch << 6;
        add(m.piece * 25 + m.to + 200 * g); add(m.piece * 25 + m.from + 200 * g); add(tac << 3 | m.piece); add(tac << 5 | m.as << 2 | g); add(fin << 1 | deja); add(nq | deja << 4 | fin << 5 | bare(z) << 7);
        add(u64(min(nr, 15)) << 1 | ch); add(pions * 0x2000 + mv + mix(pions)); add(mix(pb) + mv); add(bl + mv); add(no + mv); add(u64(y.king(B)) << 13 | mv); add(u64(y.king(W)) << 13 | mv);
        add(u64(q.to + 1) << 10 | m.piece << 5 | m.to); add(u64(q.to == m.to) << 8 | tac); add(u64(q.pfrom + 1) << 24 | u64(q.pto) << 19 | u64(q.ppiece) << 16 | mv); add(u64(ech) << 8 | tac << 9 | m.piece); add(mat * 4096 + m.piece * 25 + m.to); add(mat * 4096 + tac * 8 + m.piece);
        add(mix(pions) + mix(no) + mv); add(mix(pions) + u64(y.king(B)) * 977 + mv); int bk = y.king(B), x = m.to; add(u64(max(abs(bk % 5 - x % 5), abs(bk / 5 - x / 5))) << 6 | m.piece << 3 | g); add(mix(z.c[W]) + mix(z.a[P]) * 3 + m.as); add(mix(bl ^ mix(y.a[P])) + mv + u64(q.to) * 65536);
        add(mix(pions) + mix(u64(q.to + 1) << 20 | mv)); add(u64(nq) << 12 | tac << 3 | m.piece);
        double v = 0; for (int j = 0; j < NF; j++) v += pw[c.f[i][j]]; c.v[i] = v; if (v > hi) hi = v; c.o[i] = i;
    }
    double s = 0; for (int i = 0; i < c.n; i++) s += c.p[i] = expo(c.v[i] - hi) + 1e-6; for (int i = 0; i < c.n; i++) c.p[i] /= s;
    stable_sort(c.o, c.o + c.n, [&](int a, int b) { return c.p[a] > c.p[b]; });
}
static int passe(Codeur& cd, Choix& c, int vrai) {            // écrit (vrai >= 0) ou lit le coup, puis apprend
    if (c.n < 2) return 0; double reste = 1; int x = -1;
    for (int i = 0; i < c.n && x < 0; i++) { int j = c.o[i]; if (i == c.n - 1) { x = j; break; } double r = reste > 1e-9 ? c.p[j] / reste : 0.5; int p = int(r * 65536); p = p < 24 ? 24 : p > 65512 ? 65512 : p; if (cd.code(j == vrai, uint32_t(p))) x = j; reste -= c.p[j]; }
    for (int i = 0; i < c.n; i++) { double g = (i == x) - c.p[i]; if (g < 0.0005 && g > -0.0005) continue; for (int j = 0; j < NF; j++) { int f = c.f[i][j]; ps[f] += float(g * g); pw[f] += float(PAS * g / sqrt(ps[f] + EPS)); } }
    return x;
}
template <class F> static u64 parcours(Codeur& cd, F vrai, unordered_map<Key, Move, KeyHash>* coups, u64& rep) {
    int side; Board d = Board::parse(DEPART, side); KS noires, vu; vector<Pos> st{{d.key(W), -1, -1, 0, 0}}; vu.insert(st[0].k); u64 dec = 0; rep = 0; static Choix c;
    while (!st.empty()) {
        Pos q = st.back(); st.pop_back(); Board y = Board::from(q.k); if (!y.any(W)) { if (y.check(W)) throw runtime_error("MAT des Blancs " + y.fen(W)); continue; }
        prevoit(y, q, noires, vu, c); int x = passe(cd, c, vrai(y, c)); Move w = c.m[x]; dec++; if (coups) (*coups)[q.k] = w;
        Board z = y.play(W, w); if (bare(z)) continue; Key k = z.key(B); if (!noires.insert(k).second) continue; Move m[256]; int n = z.gen(B, m); rep += n;
        for (int i = 0; i < n; i++) { Board t = z.play(B, m[i]); if (bare(t)) continue; Key e = t.key(W); if (vu.insert(e).second) { int g = image(t, W, e); st.push_back({e, int8_t(sym[g][m[i].to]), int8_t(sym[g][w.from]), int8_t(sym[g][w.to]), int8_t(w.piece)}); } }
        if (cd.lit && cd.p > cd.d.size() + 8) throw runtime_error("fichier epuise");
    }
    return dec;
}
static uint32_t somme(const unordered_map<Key, Move, KeyHash>& t) { u64 s = 0; for (auto& [k, m] : t) s += mix(k.hash() + (m.from | m.to << 5 | m.as << 10)); return uint32_t(s >> 32); }
int main(int c, char** v) try {
    init(); if (c < 3) { cerr << "usage : baby lit ORACLE.baby [SORTIE.bin] | baby ecrit ORACLE.bin SORTIE.baby" << endl; return 2; }
    Codeur cd; unordered_map<Key, Move, KeyHash> coups; u64 rep; ifstream f(v[2], ios::binary); if (!f) throw runtime_error("illisible");
    if (!strcmp(v[1], "ecrit") && c == 4) {
        unordered_map<Pl, int, PH> orc; u64 r[2]; while (f.read((char*)r, 16)) orc[{r[0], r[1] & (1ULL << 50) - 1}] = int(r[1] >> 50);
        int side; Board d = Board::parse(DEPART, side); KS bonnes, vu; vector<Board> st{d}; vu.insert(d.key(W));       // positions noires couvertes
        while (!st.empty()) { Board y = st.back(); st.pop_back(); if (!y.any(W)) continue; auto it = orc.find(planes(y)); if (it == orc.end()) throw runtime_error("sans reponse " + y.fen(W)); Move m[256]; int n = y.gen(W, m), x = -1; for (int i = 0; i < n; i++) if ((m[i].from << 9 | m[i].to << 3 | m[i].as) == it->second) x = i;
            if (x < 0) throw runtime_error("coup illegal"); Board z = y.play(W, m[x]); if (bare(z) || !bonnes.insert(z.key(B)).second) continue; n = z.gen(B, m); for (int i = 0; i < n; i++) { Board t = z.play(B, m[i]); if (!bare(t) && vu.insert(t.key(W)).second) st.push_back(t); } }
        // Tout coup qui mène à une position noire couverte laisse l'oracle fermé : on écrit le plus probable.
        u64 dec = parcours(cd, [&](const Board& y, Choix& c) { if (c.n < 2) return 0; for (int i = 0; i < c.n; i++) { Board z = y.play(W, c.m[c.o[i]]); if (bare(z) || bonnes.count(c.z[c.o[i]]) || !z.any(B)) return c.o[i]; } throw runtime_error("aucun coup permis"); }, &coups, rep);
        cd.fin(); uint32_t s = somme(coups); ofstream o(v[3], ios::binary); o.write("BBY1", 4); o.write((char*)&s, 4); o.write((char*)cd.d.data(), long(cd.d.size()));
        cout << vu.size() << " positions fusionnees au depart ; ecrit " << dec << " decisions, " << o.tellp() << " octets, " << 8. * double(o.tellp()) / double(dec) << " bits par decision" << endl; return 0;
    }
    if (strcmp(v[1], "lit")) return 2;
    char nom[4]; uint32_t s = 0; f.read(nom, 4); f.read((char*)&s, 4); if (!f || memcmp(nom, "BBY1", 4)) throw runtime_error("format"); cd.d.assign(istreambuf_iterator<char>(f), {}); cd.debut();
    u64 dec = parcours(cd, [](const Board&, Choix&) { return -1; }, &coups, rep); if (somme(coups) != s) throw runtime_error("somme de controle fausse");
    cout << "NULLE au moins pour les Blancs : " << dec << " decisions (miroirs fusionnes), " << rep << " coups noirs suivis, aucun mat des Blancs" << endl;
    if (c > 3) {                                              // réécriture complète, chaque image à part
        ofstream o(v[3], ios::binary); int side; Board d = Board::parse(DEPART, side); unordered_set<Pl, PH> vu; vector<Board> st{d}; vu.insert(planes(d)); u64 n1 = 0;
        while (!st.empty()) { Board y = st.back(); st.pop_back(); if (!y.any(W)) continue; Key k = y.key(W); Move w = coups.at(k); int g = image(y, W, k); for (int s1 = 0, a = w.from, b = w.to; s1 < 25; s1++) { if (sym[g][s1] == a) w.from = uint8_t(s1); if (sym[g][s1] == b) w.to = uint8_t(s1); }
            Pl p = planes(y); u64 q[2] = {p.first, p.second | u64(w.from << 9 | w.to << 3 | w.as) << 50}; o.write((char*)q, 16); n1++; Board z = y.play(W, w); if (bare(z)) continue; Move m[256]; int n = z.gen(B, m); for (int i = 0; i < n; i++) { Board t = z.play(B, m[i]); if (!bare(t) && vu.insert(planes(t)).second) st.push_back(t); } }
        cout << "oracle complet : " << n1 << " decisions" << endl;
    }
} catch (const exception& e) { cerr << "REFUSE : " << e.what() << endl; return 1; }
