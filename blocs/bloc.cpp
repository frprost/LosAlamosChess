// Ferme d'un coup toutes les positions d'une structure de pions fixe, trait aux Noirs.
//   bloc DOSSIER fils N [connues A.set]... [cibles FICHIER]... [tire SORTIE.set] pions "PIONS" BLANCS NOIRS [pions ...]...
//   PIONS : rangées d'une FEN avec les seuls pions ; BLANCS, NOIRS : pièces en plus du roi (R, N ; « - » pour aucune). Ex. pions "6/5p/p3p1/4P1/1P3P/6" RN RN
// Principe : on suppose que les Blancs tiennent partout, puis on retire toute position où un coup noir reste sans réponse blanche tenue, jusqu'à ce que
//   plus rien ne change. Ce qui reste est tenu, cycles compris (plus grand point fixe). Une sortie (prise, coup de pion) ne compte que si elle mène à une
//   position connue ou à un bloc déjà fermé. Les matériels inclus (après échanges) sont faits d'abord. Aucune évaluation n'est utilisée.
// tire : écrit les positions utiles aux cibles tenues, au format de « prouveur verifie », qui reste le juge. Les connues F comptent à partir de +300.
#include "../prouveur/echecs.h"
#include <atomic>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <memory>
#include <sys/mman.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;
static int fils = 6;
// optimiste 1 : une sortie inconnue est supposée tenue si les Blancs n'ont pas moins de matériel, sauf si elle est dans le fichier « refus ».
//   Rien n'est prouvé alors : « tire » écrit aussi SORTIE.dettes, la liste des sorties à prouver. Les blocs optimistes ne sont ni relus ni enregistrés.
static bool optimiste = false;
static double now() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }
template <class F> static void parallele(F f) { vector<thread> t; for (int i = 0; i < fils; i++) t.emplace_back(f, i); for (auto& x : t) x.join(); }

struct Connues {                                             // ensemble d'empreintes de 64 bits ; une collision serait vue par verifie
    vector<atomic<u64>> t; u64 mask = 0; atomic<u64> n{0};
    void taille(size_t k) { size_t s = 1 << 20; while (s < 2 * k) s *= 2; t = vector<atomic<u64>>(s); mask = s - 1; }
    static u64 h(const Key& k) { u64 x = k.hash(); return x ? x : 1; }
    void add(const Key& k) { u64 x = h(k); for (u64 i = x & mask;; i = (i + 1) & mask) { u64 v = t[i].load(memory_order_relaxed); if (v == x) return; if (!v) { if (t[i].compare_exchange_strong(v, x)) { n++; return; } if (v == x) return; } } }
    bool has(const Key& k) const { if (!mask) return false; u64 x = h(k); for (u64 i = x & mask;; i = (i + 1) & mask) { u64 v = t[i].load(memory_order_relaxed); if (v == x) return true; if (!v) return false; } }
};
static Connues connues, refus;
static bool egal(const Board& z) { int v = 0; const int val[4] = {1, 3, 5, 9}; for (int p = 0; p < 4; p++) v += val[p] * (cnt(z.of(W, p)) - cnt(z.of(B, p))); return v >= 0; }
static void lire(const vector<string>& noms) {
    vector<pair<const char*, size_t>> m; size_t total = 0;
    for (auto& s : noms) { int f = open(s.c_str(), O_RDONLY); struct stat st; if (f < 0 || fstat(f, &st)) throw runtime_error("illisible " + s); if (!st.st_size) continue; void* p = mmap(nullptr, size_t(st.st_size), PROT_READ, MAP_PRIVATE, f, 0); if (p == MAP_FAILED) throw runtime_error("mmap " + s); close(f); m.push_back({(const char*)p, size_t(st.st_size)}); total += size_t(st.st_size); }
    connues.taille(total / 40);
    for (auto [p, n] : m) { parallele([&, p = p, n = n](int i) {
        size_t a = n * size_t(i) / size_t(fils), b = n * size_t(i + 1) / size_t(fils); if (a) while (a < n && p[a - 1] != '\n') a++; if (b < n) while (b < n && p[b - 1] != '\n') b++;
        while (a < b) { const char* e = (const char*)memchr(p + a, '\n', n - a); if (!e) break;                    // une dernière ligne coupée est ignorée
            string l(p + a, e); a = size_t(e - p) + 1; if (l.size() < 10 || (l[0] != 'P' && l[0] != 'F')) continue;
            if (l[0] == 'F') { size_t q = l.find("; "); if (q == string::npos || stoi(l.substr(q + 2)) < 300) continue; }
            int s; Board x = Board::parse(l.substr(2), s); if (s == B) connues.add(x.key(B)); } }); munmap((void*)p, n); }
    cout << "connues : " << connues.n << endl;
}

struct Bloc { vector<u64> v; u64 cases = 0, tenues = 0; bool pret = false, libre = false; };
struct Structure { u64 wp, bp; int id[36], sq[36], nf = 0; unique_ptr<Bloc> m[81]; };
static vector<unique_ptr<Structure>> structures;
struct PairH { size_t operator()(const pair<u64, u64>& p) const { return p.first * 0x9e3779b97f4a7c15ULL ^ p.second * 0xc6a4a7935bd1e995ULL; } };
static unordered_map<pair<u64, u64>, Structure*, PairH> parPions;
static int code(int wr, int wn, int br, int bn) { return ((wr * 3 + wn) * 3 + br) * 3 + bn; }
static int codeDe(const Board& z) { if (z.a[Q]) return -1; int a = cnt(z.of(W, R)), b = cnt(z.of(W, N)), c = cnt(z.of(B, R)), d = cnt(z.of(B, N)); return max(max(a, b), max(c, d)) > 2 ? -1 : code(a, b, c, d); }
static u64 indice(const Structure& s, const Board& z) {
    u64 i = 0; for (int u = 0; u < 2; u++) for (int p : {K, R, N}) for (u64 x = z.of(u, p); x;) i = i * u64(s.nf) + u64(s.id[pop(x)]); return i;
}
static bool lisbit(const Bloc& b, u64 i) { return __atomic_load_n(&b.v[i >> 6], __ATOMIC_RELAXED) >> (i & 63) & 1; }
static Bloc* ou(const Board& z, u64& i) {                    // bloc qui contient z, et son indice
    int c = codeDe(z); if (c < 0) return nullptr; u64 w = z.of(W, P), b = z.of(B, P);
    if (auto it = parPions.find({w, b}); it != parPions.end()) { Bloc* x = it->second->m[c].get(); if (x) i = indice(*it->second, z); return x; }
    Board y = z.map(1); if (auto it = parPions.find({y.of(W, P), y.of(B, P)}); it != parPions.end()) { Bloc* x = it->second->m[c].get(); if (x) i = indice(*it->second, y); return x; }
    return nullptr;
}
struct Ici { const Structure* s; Bloc* b; int c; };
static bool tenu(const Board& z, const Ici& t, bool interieur) {   // z, trait aux Noirs, est-elle tenue ? interieur : le coup blanc reste dans le bloc en cours
    if (interieur) return lisbit(*t.b, indice(*t.s, z));
    if (harmless(z)) return true;
    u64 i; if (Bloc* b = ou(z, i); b && lisbit(*b, i)) return true;
    if (!z.any(B)) return true;
    Key k = z.key(B); return connues.has(k) || (optimiste && egal(z) && !refus.has(k));
}
static bool couverte(const Board& z, const Ici& t) {
    Move l[256], w[256]; int n = z.gen(B, l);
    for (int i = 0; i < n; i++) {
        Board y = z.play(B, l[i]); if (harmless(y)) continue; int m = y.gen(W, w); if (!m) { if (y.check(W)) return false; continue; }
        bool dedans = l[i].piece != P && !(z.c[W] & bit(l[i].to)), ok = false;
        if (dedans) for (int j = 0; j < m && !ok; j++) if (w[j].piece != P && !(y.c[B] & bit(w[j].to))) ok = tenu(y.play(W, w[j]), t, true);
        for (int j = 0; j < m && !ok; j++) if (!dedans || w[j].piece == P || (y.c[B] & bit(w[j].to))) ok = tenu(y.play(W, w[j]), t, false);
        // Pat noir après un coup intérieur : bit absent ou présent selon la position, on le vérifie en dernier.
        if (dedans) for (int j = 0; j < m && !ok; j++) if (w[j].piece != P && !(y.c[B] & bit(w[j].to))) { Board x = y.play(W, w[j]); ok = !x.any(B); }
        if (!ok) return false;
    }
    return true;
}
static void ferme(Structure& s, int c, const string& nom) {
    int q[4] = {c / 27, c / 9 % 3, c / 3 % 3, c % 3}, k = 0, camp[8], type[8]; bool suite[8];
    for (int u = 0; u < 2; u++) for (int p : {K, R, N}) for (int j = 0, m = p == K ? 1 : p == R ? q[2 * u] : q[2 * u + 1]; j < m; j++) { if (k == 8) throw runtime_error("trop de pieces"); suite[k] = j > 0; camp[k] = u; type[k++] = p; }
    s.m[c].reset(new Bloc); Bloc& b = *s.m[c]; b.cases = 1; for (int i = 0; i < k; i++) b.cases *= u64(s.nf); size_t mots = size_t((b.cases + 63) / 64);
    if (ifstream f(nom, ios::binary); !optimiste && f.good()) { b.v.resize(mots); f.read((char*)b.v.data(), long(mots * 8)); if (f && f.peek() == EOF) { for (u64 x : b.v) b.tenues += u64(cnt(x)); b.pret = true; cout << nom << " : relu, " << b.tenues << " tenues" << endl; return; } }
    b.libre = optimiste; b.v.assign(mots, 0); double t0 = now(); Ici ici{&s, &b, c};
    auto pose = [&](u64 i, Board& z) {                        // position d'indice i ; faux si impossible
        int d[8]; for (int j = k; j--;) { d[j] = int(i % u64(s.nf)); i /= u64(s.nf); }
        z = Board{}; z.a[P] = s.wp | s.bp; z.c[W] = s.wp; z.c[B] = s.bp; u64 o = 0;
        for (int j = 0; j < k; j++) { if (suite[j] && d[j] <= d[j - 1]) return false; u64 x = bit(s.sq[d[j]]); if (o & x) return false; o |= x; z.c[camp[j]] |= x; z.a[type[j]] |= x; }
        return !(kingA[z.king(W)] & bit(z.king(B))) && !z.check(W);   // trait aux Noirs : les Blancs, qui viennent de jouer, ne sont pas en échec
    };
    const size_t pas = 1024; atomic<u64> n{0};
    { atomic<size_t> next{0}; parallele([&](int) { u64 h = 0; Board z; for (size_t a; (a = next.fetch_add(pas)) < mots;) for (size_t w = a; w < min(mots, a + pas); w++) { u64 x = 0; for (int j = 0; j < 64; j++) { u64 i = w * 64 + u64(j); if (i < b.cases && pose(i, z)) x |= 1ULL << j; } b.v[w] = x; h += u64(cnt(x)); } n += h; }); }
    u64 legales = n, reste = legales; cout << nom << " : " << legales << " positions possibles" << endl;
    vector<u64> revoir, retire(mots); bool plein = true;
    for (int tour = 1;; tour++) {
        atomic<size_t> next{0}; atomic<u64> ote{0}, vus{0}; fill(retire.begin(), retire.end(), 0);
        parallele([&](int) { u64 h = 0, e = 0; Board z; for (size_t a; (a = next.fetch_add(pas)) < mots;) for (size_t w = a; w < min(mots, a + pas); w++) {
            u64 x = b.v[w] & (plein ? ~0ULL : revoir[w]); for (; x;) { int j = pop(x); e++; pose(w * 64 + u64(j), z); if (couverte(z, ici) || connues.has(z.key(B))) continue; __atomic_fetch_and(&b.v[w], ~(1ULL << j), __ATOMIC_RELAXED); retire[w] |= 1ULL << j; h++; } } ote += h; vus += e; });
        reste -= ote; cout << "  tour " << tour << (plein ? " (tout)" : "") << " : vues " << vus << ", retirees " << ote << ", tenues " << reste << ", " << now() - t0 << " s" << endl;
        if (!ote) break;
        plein = ote > legales / 100; if (plein) continue;
        // Seules les positions qui pouvaient compter sur une position retirée sont revues : un coup blanc en arrière, puis un coup noir.
        revoir.assign(mots, 0); next = 0;
        parallele([&](int) { Board z; for (size_t a; (a = next.fetch_add(pas)) < mots;) for (size_t w = a; w < min(mots, a + pas); w++) for (u64 x = retire[w]; x;) { pose(w * 64 + u64(pop(x)), z); 
            auto recule = [&](const Board& y, int u, auto&& f) { u64 o = y.occ(); for (int p : {K, R, N}) for (u64 g = y.of(u, p); g;) { int t = pop(g); u64 d = (p == K ? kingA[t] : p == N ? knightA[t] : rookA(t, o)) & ~o & ALL; while (d) { int v = pop(d); Board q2 = y; q2.c[u] ^= bit(t) | bit(v); q2.a[p] ^= bit(t) | bit(v); f(q2); } } };
            recule(z, W, [&](const Board& y) { if (kingA[y.king(W)] & bit(y.king(B))) return; recule(y, B, [&](const Board& v) { u64 i = indice(s, v); if (lisbit(b, i)) __atomic_fetch_or(&revoir[i >> 6], 1ULL << (i & 63), __ATOMIC_RELAXED); }); }); } });
    }
    b.tenues = reste; b.pret = true; if (!optimiste) { ofstream f(nom + ".tmp", ios::binary); f.write((char*)b.v.data(), long(mots * 8)); if (!f.flush()) throw runtime_error("ecriture " + nom); } rename((nom + ".tmp").c_str(), nom.c_str());
    cout << nom << " : FERME, " << reste << " tenues sur " << legales << " (" << 100. * double(reste) / double(max<u64>(1, legales)) << " %), " << now() - t0 << " s" << endl;
}
[[maybe_unused]] static bool sure(const Board& z) { u64 i; if (harmless(z) || !z.any(B)) return true; if (Bloc* b = ou(z, i); b && lisbit(*b, i)) return true; return connues.has(z.key(B)); }
int main(int c, char** v) try {
    init(); if (c < 6) { cerr << "usage : voir l'en-tete" << endl; return 2; }
    int opt = 0; string dir = v[1], tire; vector<string> kn, cb; struct D { string p, w, b; }; vector<D> ds;
    for (int i = 2; i < c;) { string k = v[i]; if (k == "pions" && i + 3 < c) { ds.push_back({v[i + 1], v[i + 2], v[i + 3]}); i += 4; continue; } if (i + 1 >= c) throw runtime_error("option " + k); string x = v[i + 1]; i += 2; if (k == "fils") fils = stoi(x); else if (k == "connues") kn.push_back(x); else if (k == "cibles") cb.push_back(x); else if (k == "tire") tire = x; else if (k == "optimiste") opt = stoi(x); else if (k == "refus") { ifstream f(x); refus.taille(1 << 20); string l; int sd; while (getline(f, l)) if (l.size() > 9) refus.add(Board::parse(l[1] == ' ' ? l.substr(2) : l, sd).key(B)); } else throw runtime_error("option " + k); }
    if (!kn.empty()) lire(kn);
    for (auto& d : ds) {
        u64 wp = 0, bp = 0; { int f = 0, r = 5; for (char ch : d.p) { if (ch == '/') { f = 0; r--; } else if (ch >= '1' && ch <= '6') f += ch - '0'; else if (ch == 'P' || ch == 'p') { if (r < 1 || r > 4 || f > 5) throw runtime_error("pions " + d.p); (ch == 'P' ? wp : bp) |= bit(6 * r + f++); } else throw runtime_error("pions " + d.p); } }
        auto s = make_unique<Structure>(); s->wp = wp; s->bp = bp; for (int i = 0; i < 36; i++) { s->id[i] = -1; if (!((wp | bp) & bit(i))) { s->id[i] = s->nf; s->sq[s->nf++] = i; } }
        Structure* p = s.get(); parPions[{wp, bp}] = p; structures.push_back(move(s)); string base = d.p; for (char& ch : base) if (ch == '/') ch = '-';
        auto nb = [](const string& t, char x) { return int(count(t.begin(), t.end(), x)); }; int m[4] = {nb(d.w, 'R'), nb(d.w, 'N'), nb(d.b, 'R'), nb(d.b, 'N')};
        for (int tot = 0; tot <= m[0] + m[1] + m[2] + m[3]; tot++) for (int a = 0; a <= m[0]; a++) for (int e = 0; e <= m[1]; e++) for (int f = 0; f <= m[2]; f++) for (int g = 0; g <= m[3]; g++) if (a + e + f + g == tot)
            { optimiste = opt && tot == m[0] + m[1] + m[2] + m[3]; ferme(*p, code(a, e, f, g), dir + "/" + base + "_" + string(size_t(a), 'R') + string(size_t(e), 'N') + "-" + string(size_t(f), 'r') + string(size_t(g), 'n') + ".bloc"); }
    }
    vector<Board> dep; for (auto& nom : cb) { ifstream f(nom); if (!f) throw runtime_error("illisible " + nom); string l; u64 n = 0, h = 0, t = 0; while (getline(f, l)) { if (l.size() < 10 || l[0] == 'P') continue; int sd; Board z = Board::parse(l[0] == 'F' ? l.substr(2) : l, sd); if (sd != B) continue; n++; u64 i; if (Bloc* b = ou(z, i)) { h++; if (lisbit(*b, i)) { t++; dep.push_back(z); } } } cout << nom << " : " << n << " cibles, " << h << " dans les blocs, " << t << " tenues" << endl; }
    if (!tire.empty()) {
        unordered_set<Key, KeyHash> pris; vector<Board> st; ofstream o(tire); auto prend = [&](const Board& z) { if (harmless(z) || !z.any(B) || connues.has(z.key(B))) return; if (pris.insert(z.key(B)).second) { st.push_back(z); string t = z.fen(B); o << "P " << t.substr(0, t.find(' ')) << " b\n"; } };
        for (auto& z : dep) prend(z);
        unordered_set<Key, KeyHash> dettes; ofstream od(tire + ".dettes");
        while (!st.empty()) { Board z = st.back(); st.pop_back(); Move l[256], w[256]; int n = z.gen(B, l); for (int i = 0; i < n; i++) { Board y = z.play(B, l[i]); if (harmless(y)) continue; int m = y.gen(W, w), best = -1, note = 0; if (!m) { if (y.check(W)) throw runtime_error("mat " + y.fen(W)); continue; }
            // Au plus simple : fin ou position connue, puis déjà prise, puis dans un bloc, et en dernier une sortie à prouver.
            for (int j = 0; j < m && note < 5; j++) { Board x = y.play(W, w[j]); Key k = x.key(B); u64 h; Bloc* b; int q = harmless(x) || !x.any(B) || connues.has(k) ? 5 : pris.count(k) ? 4 : dettes.count(k) ? 3 : (b = ou(x, h)) && lisbit(*b, h) ? 2 : opt && !b && egal(x) && !refus.has(k) ? 1 : opt && b && !b->libre && egal(x) && !refus.has(k) ? 1 : 0; if (q > note) { note = q; best = j; } }
            if (best < 0) throw runtime_error("trou " + y.fen(W)); Board x = y.play(W, w[best]); if (note == 2) prend(x); else if (note == 1 && dettes.insert(x.key(B)).second) od << x.fen(B) << "\n"; } }
        cout << "dettes : " << dettes.size() << " sorties a prouver" << endl;
        if (!o.flush()) throw runtime_error("ecriture " + tire); cout << "tire : " << pris.size() << " positions" << endl;
    }
    return 0;
} catch (const exception& e) { cerr << "ERREUR : " << e.what() << endl; return 1; }
