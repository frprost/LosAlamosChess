// coups ecrit ORACLE.set SORTIE.l6c fen FEN : range un oracle blanc fermé en ne gardant que les coups, sans les positions (FEN : trait aux Noirs).
// coups lit FICHIER.l6c [SORTIE.set] : rejoue tout depuis la position de départ, inscrite dans le fichier, contrôle chaque coup noir légal, refuse
//   si les Blancs peuvent être mat, et peut réécrire l'oracle pour « prouveur verifie ». C'est cette relecture qui fait la preuve, pas le fichier seul.
// Principe (repris de 5x5/coups.cpp) : un petit modèle entier classe les coups légaux ; on garde le rang du coup, en code de Huffman ; chaque
// bit est le XOR de 4 cases d'une table, désignées par le hachage de la position. Les positions en miroir sont fusionnées : tout se joue sur le
// représentant de Board::key. Un oracle qui contient des feuilles F est refusé.
#include "../prouveur/echecs.h"
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;
static u64 mix(u64 h) { h ^= h >> 32; h *= 0xd6e8feb86659fd93ULL; h ^= h >> 32; h *= 0xd6e8feb86659fd93ULL; return h ^ h >> 32; }
using KS = unordered_set<Key, KeyHash>;
constexpr int T = 390, NP = 3 * T, CTX = 6, RANGS = 128;
static int8_t poids[NP];                                      // modèle, en seizièmes
static int feats(const Board& y, Move m, bool chk, int* f) {  // caractéristiques d'un coup blanc
    int g = y.men() <= 8 ? 0 : y.men() <= 12 ? 1 : 2, n = 0, cap = y.type(m.to); u64 o = y.occ() ^ bit(m.from); auto add = [&](int i) { f[n++] = g * T + i; };
    bool danger = y.attacked(B, m.to, o), menace = m.piece != K && y.attacked(B, m.from, y.occ());
    add(m.piece * 36 + m.to); add(180 + m.piece * 36 + m.from); if (cap != NONE) add(360 + cap + (danger ? 6 : 0)); else if (danger) add(372 + m.piece);
    if (menace) add(378 + m.piece); if (chk) add(danger ? 384 : 385); if (m.as != m.piece) add(386 + m.as); return n;
}
struct Rang { Move m[256]; int n, ordre[256]; };
static void classe(const Board& y, Rang& r) {                 // calcul entier : même ordre à l'écriture et à la lecture
    r.n = y.gen(W, r.m); int s[256], f[16];
    for (int i = 0; i < r.n; i++) { Board z = y.play(W, r.m[i]); bool c = z.check(B); int k = feats(y, r.m[i], c, f); s[i] = c && !z.any(B) ? 1 << 20 : 0; for (int j = 0; j < k; j++) s[i] += poids[f[j]]; r.ordre[i] = i; }
    stable_sort(r.ordre, r.ordre + r.n, [&](int a, int b) { return s[a] > s[b]; });
}
static int ctx(int n) { return n <= 2 ? 0 : n <= 4 ? 1 : n <= 7 ? 2 : n <= 11 ? 3 : n <= 16 ? 4 : 5; }
static uint8_t lens[CTX][RANGS]; static uint32_t code[CTX][RANGS];
static void canon() { for (int c = 0; c < CTX; c++) { uint32_t x = 0; for (int l = 1; l <= 24; l++) { for (int i = 0; i < RANGS; i++) if (lens[c][i] == l) code[c][i] = x++; x <<= 1; } } }
static void huff(int c, vector<u64> n) {
    struct Nd { u64 w; int l, r; }; vector<Nd> t; priority_queue<pair<u64, int>, vector<pair<u64, int>>, greater<>> q;
    for (int i = 0; i < RANGS; i++) { t.push_back({n[i], -1, -1}); if (n[i]) q.push({n[i], i}); }
    if (q.size() == 1) { lens[c][q.top().second] = 1; return; }
    while (q.size() > 1) { auto a = q.top(); q.pop(); auto b = q.top(); q.pop(); t.push_back({0, a.second, b.second}); q.push({a.first + b.first, int(t.size()) - 1}); }
    if (q.empty()) return; vector<pair<int, int>> st{{q.top().second, 0}};
    while (!st.empty()) { auto [x, d] = st.back(); st.pop_back(); if (t[x].l < 0) { if (d > 24) throw runtime_error("code trop long"); lens[c][x] = uint8_t(d); } else { st.push_back({t[x].l, d + 1}); st.push_back({t[x].r, d + 1}); } }
}
struct Tete { char nom[4]; uint32_t segs, lg, graine; Key racine; }; static Tete tete; static vector<uint8_t> table_;
static void cases(const Key& p, int i, u64 v[4]) {
    u64 h = mix(p.hash() + (u64(tete.graine) << 32 | u64(i + 1)) * 0x9e3779b97f4a7c15ULL), g = mix(h ^ 0x5851f42d4c957f2dULL); u64 s = u64((u128(h) * (tete.segs - 3)) >> 64), m = (1ULL << tete.lg) - 1;
    for (int j = 0; j < 4; j++) v[j] = ((s + j) << tete.lg) + (g >> (16 * j) & m);
}
static int lisbit(const Key& p, int i) { u64 v[4]; cases(p, i, v); int x = 0; for (u64 c : v) x ^= table_[c >> 3] >> (c & 7) & 1; return x; }
// joue(y, x) : coup blanc x dans la position canonique y. noires : positions noires atteintes ; blanches : positions où un coup est choisi.
template <class F> static u64 parcours(const Key& racine, F joue, u64& rep, KS& noires, vector<Key>* blanches) {
    KS vu; vector<Key> st; u64 dec = 0; rep = 0; noires.clear();
    auto ouvre = [&](const Board& z) { Move m[256]; int n = z.gen(B, m); rep += n; for (int i = 0; i < n; i++) { Board q = z.play(B, m[i]); if (harmless(q)) continue; Key k = q.key(W); if (vu.insert(k).second) st.push_back(k); } };
    noires.insert(racine); ouvre(Board::from(racine));
    while (!st.empty()) {
        Key k = st.back(); st.pop_back(); Board y = Board::from(k); Move x; if (!y.any(W)) { if (y.check(W)) throw runtime_error("MAT des Blancs " + y.fen(W)); continue; }
        if (!joue(y, x)) throw runtime_error("sans reponse " + y.fen(W));
        dec++; if (blanches) blanches->push_back(k); Board z = y.play(W, x); if (harmless(z) || !z.any(B)) continue; Key q = z.key(B); if (noires.insert(q).second) ouvre(Board::from(q));
    }
    return dec;
}
static int ecrit(const char* in, const char* out, const string& fen) {
    KS orc; { ifstream f(in); if (!f) throw runtime_error("oracle illisible"); string l; int sd; while (getline(f, l)) { if (l.size() < 3) continue; if (l[0] == 'F') throw runtime_error("feuille F dans l'oracle : resultat sous condition, pas ferme"); if (l[0] == 'P') orc.insert(Board::parse(l.substr(2), sd).key(B)); } }
    int cote; Key racine = Board::parse(fen, cote).key(B); if (cote != B || !orc.count(racine)) throw runtime_error("racine absente, ou trait aux Blancs");
    auto permis = [&](const Board& z) { return harmless(z) || !z.any(B) || orc.count(z.key(B)); };   // coups qui restent dans l'oracle : tous permis
    auto trouve = [&](const Board& y, Move& x) { Move m[256]; int n = y.gen(W, m); for (int i = 0; i < n; i++) if (permis(y.play(W, m[i]))) { x = m[i]; return true; } return false; };
    KS noires; vector<Key> bl; u64 rep, dec = parcours(racine, trouve, rep, noires, &bl); cout << "oracle lu : " << orc.size() << " positions ; premier parcours " << dec << " decisions, " << noires.size() << " positions noires" << endl;
    auto back = [](const Key& k) { return Board::from(k); };
    vector<float> w(NP); for (int e = 0; e < 4; e++) { double perte = 0; u64 s = 88172645463325252ULL + e; float pas = 0.06f / (1 + 2 * e);
        for (size_t k = 0; k < bl.size(); k++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; Board y = back(bl[s % bl.size()]); Move m[256]; int n = y.gen(W, m); if (n < 2) continue; static int f[256][16]; int c[256]; bool ok[256]; float v[256], hi = -1e9f; bool mat = false;
            for (int i = 0; i < n; i++) { Board z = y.play(W, m[i]); bool ch = z.check(B); if (ch && !z.any(B)) { mat = true; break; } ok[i] = permis(z); c[i] = feats(y, m[i], ch, f[i]); v[i] = 0; for (int j = 0; j < c[i]; j++) v[i] += w[f[i][j]]; hi = max(hi, v[i]); }
            if (mat) continue; float a = 0, b = 0; for (int i = 0; i < n; i++) { v[i] = exp(v[i] - hi); a += v[i]; if (ok[i]) b += v[i]; } perte -= log2(b / a + 1e-12f);
            for (int i = 0; i < n; i++) { float g = (ok[i] ? v[i] / b : 0) - v[i] / a; for (int j = 0; j < c[i]; j++) w[f[i][j]] += pas * g; } }
        cout << "modele, passe " << e + 1 << " : " << perte / double(bl.size()) << " bit par position" << endl; }
    for (int i = 0; i < NP; i++) poids[i] = int8_t(max(-127.f, min(127.f, roundf(w[i] * 16))));
    Rang r; auto choisit = [&](const Board& y, Move& x) { classe(y, r); for (int i = 0; i < r.n; i++) if (permis(y.play(W, r.m[r.ordre[i]]))) { x = r.m[r.ordre[i]]; return true; } return false; };
    vector<Key> fin; dec = parcours(racine, choisit, rep, noires, &fin); cout << "coups les plus previsibles : " << dec << " decisions, " << noires.size() << " positions noires" << endl;
    vector<vector<u64>> nb(CTX, vector<u64>(RANGS)); vector<pair<int, int>> rg(fin.size()); u64 forces = 0, premiers = 0;
    for (size_t k = 0; k < fin.size(); k++) { Board y = back(fin[k]); Move x; choisit(y, x); int i = 0; while (memcmp(&r.m[r.ordre[i]], &x, sizeof x)) i++; if (i >= RANGS) throw runtime_error("rang"); rg[k] = {r.n < 2 ? -1 : ctx(r.n), i}; if (r.n < 2) forces++; else { nb[rg[k].first][i]++; premiers += !i; } }
    for (int c = 0; c < CTX; c++) huff(c, nb[c]); canon();
    struct Eq { uint32_t k; uint8_t i, v; }; vector<Eq> eq; for (size_t k = 0; k < fin.size(); k++) if (rg[k].first >= 0) { int l = lens[rg[k].first][rg[k].second]; uint32_t c = code[rg[k].first][rg[k].second]; for (int i = 0; i < l; i++) eq.push_back({uint32_t(k), uint8_t(i), uint8_t(c >> (l - 1 - i) & 1)}); }
    cout << "coup force " << forces << ", premier du classement " << premiers << ", bits a garder " << eq.size() << endl; memcpy(tete.nom, "L6C1", 4); tete.racine = racine;
    for (int essai = 0;; essai++) {
        if (essai > 400) throw runtime_error("table impossible"); double fac = 1.03 + 0.005 * (essai / 6); tete.lg = 11 + essai % 3; tete.graine = essai; tete.segs = uint32_t(ceil(double(eq.size()) * fac / (1 << tete.lg))) + 3; size_t N = size_t(tete.segs) << tete.lg;
        vector<uint32_t> deg(N), xo(N); u64 v[4]; for (uint32_t e = 0; e < eq.size(); e++) { cases(fin[eq[e].k], eq[e].i, v); for (u64 c : v) { deg[c]++; xo[c] ^= e; } }
        vector<pair<uint32_t, uint32_t>> ord; vector<uint32_t> st; for (uint32_t c = 0; c < N; c++) if (deg[c] == 1) st.push_back(c);
        while (!st.empty()) { uint32_t c = st.back(); st.pop_back(); if (deg[c] != 1) continue; uint32_t e = xo[c]; ord.push_back({e, c}); cases(fin[eq[e].k], eq[e].i, v); for (u64 d : v) { deg[d]--; xo[d] ^= e; if (deg[d] == 1) st.push_back(uint32_t(d)); } }
        if (ord.size() < eq.size()) continue;
        table_.assign(N / 8, 0); for (size_t j = ord.size(); j--;) { auto [e, c] = ord[j]; if (lisbit(fin[eq[e].k], eq[e].i) != eq[e].v) table_[c >> 3] ^= uint8_t(1 << (c & 7)); }
        cout << "table : " << N << " bits, " << double(N) / double(eq.size()) << " par bit utile" << endl; break;
    }
    ofstream f(out, ios::binary); f.write((char*)&tete, sizeof tete); f.write((char*)poids, NP); f.write((char*)lens, sizeof lens); f.write((char*)table_.data(), long(table_.size())); cout << "fichier : " << f.tellp() << " octets, " << 8. * double(f.tellp()) / double(dec) << " bits par decision" << endl; return 0;
}
static int lit(const char* in, const char* out) {
    ifstream f(in, ios::binary); f.read((char*)&tete, sizeof tete); if (!f || memcmp(tete.nom, "L6C1", 4) || tete.lg > 20 || tete.segs < 4) throw runtime_error("fichier illisible"); f.read((char*)poids, NP); f.read((char*)lens, sizeof lens);
    table_.resize((size_t(tete.segs) << tete.lg) / 8); f.read((char*)table_.data(), long(table_.size())); if (!f) throw runtime_error("fichier tronque"); canon();
    Rang r; u64 rep; KS noires;
    auto joue = [&](const Board& y, Move& x) { classe(y, r); Key p = y.key(W); int i = 0; if (r.n > 1) { int c = ctx(r.n); uint32_t v = 0; i = -1; for (int l = 1; l <= 24 && i < 0; l++) { v = v << 1 | uint32_t(lisbit(p, l - 1)); for (int k = 0; k < RANGS; k++) if (lens[c][k] == l && code[c][k] == v) i = k; } if (i < 0 || i >= r.n) return false; }
        x = r.m[r.ordre[i]]; return true; };
    cout << "position prouvee : " << Board::from(tete.racine).fen(B) << endl; u64 dec = parcours(tete.racine, joue, rep, noires, nullptr);
    if (out) { ofstream o(out); for (auto& k : noires) { string t = Board::from(k).fen(B); o << "P " << t.substr(0, t.find(' ')) << " b\n"; } if (!o.flush()) throw runtime_error("ecriture"); }
    cout << "NULLE au moins pour les Blancs : " << dec << " decisions rejouees, " << noires.size() << " positions noires, " << rep << " coups noirs, aucun mat des Blancs" << endl; return 0;
}
int main(int c, char** v) try {
    init(); if (c == 6 && !strcmp(v[1], "ecrit") && !strcmp(v[4], "fen")) return ecrit(v[2], v[3], v[5]); if ((c == 3 || c == 4) && !strcmp(v[1], "lit")) return lit(v[2], c == 4 ? v[3] : nullptr); cerr << "usage : coups ecrit ORACLE.set SORTIE.l6c fen FEN | coups lit FICHIER.l6c [SORTIE.set]" << endl; return 2;
} catch (const exception& e) { cerr << "REFUSE : " << e.what() << endl; return 1; }
