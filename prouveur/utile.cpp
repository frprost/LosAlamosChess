// Prouve que les Blancs ne perdent pas, sans évaluation acceptée comme preuve, puis réduit l'oracle.
// Recherche en profondeur guidée par des nombres de preuve ; un cycle n'est admis que fermé.
//   prouveur perft N FEN
//   prouveur prouve SORTIE.set [option valeur]... fen FEN     options : fils secondes lemme noeuds bits
//   prouveur coups  PREFIXE   [option valeur]... fen FEN       un oracle par coup noir
//   prouveur chaine PREFIXE   [option valeur]... positions FICHIER   une position apres l'autre, en gardant tout
//   prouveur lot    SORTIE.set [option valeur]... positions FICHIER   chaque position à son tour, écrit les nouvelles preuves
//   prouveur reduit SORTIE.set [passes N] entree A.set [entree B.set]... fen FEN
//   prouveur verifie A.set [fen FEN]
//   prouveur front  NOM       [option valeur]... lemme BASE.set fen FEN
//       étudie ensemble toutes les positions qui dépendent les unes des autres ; état dans NOM.front, .acquis, .bannies, .finales
//   option coupe N : une position jugée à +N centipions ou plus par le moteur devient une feuille « F » à finir.
//       Le résultat est alors conditionnel, ce n'est pas une preuve ; sans l'option, une base contenant des F est refusée.
//   option proximite 1 : préférer les coups blancs proches de positions déjà prouvées (ordre des coups seulement)
//   prouveur cles A.set                                        contrôle du codage des positions
// Mémoire : bits N (table de 2^N cases au plus, 16 octets par case ; elle grandit selon le besoin),
//   menage P (nettoyage au-delà de P % quand la table ne peut plus grandir), garde N (finales de N pièces ou moins).
#include <map>
#include <queue>
#include "echecs.h"
#include <atomic>
#include <chrono>
#include <climits>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <sstream>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <malloc.h>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <pthread.h>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;
using PN32 = unsigned;
constexpr PN32 INF = 1u << 30;
struct PN { PN32 p, d; };
static double now() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }

template <class T> T* reserve_(size_t n) {
    void* p = mmap(nullptr, n * sizeof(T), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) throw runtime_error("memoire");
    madvise(p, n * sizeof(T), MADV_HUGEPAGE);
    return (T*)p;
}
// Positions prouvées, clés exactes, partagées entre les fils. La table commence petite ; elle ne change
// de taille (fit) que lorsqu'aucun fil ne cherche.
struct Store {
    static constexpr u64 BUSY = 1;                      // jamais une clé : le bit de présence manque
    u64 mask = 0; Key* t = nullptr; int bits = 0; atomic<u64> n[2]{}; atomic<bool> full{false};
    // Filtre des positions trait aux Blancs : un bit par empreinte, 4 Mo, tient dans le cache. Bit absent = position absente.
    // Presque toutes ces questions ont pour réponse non ; le filtre évite alors un accès à la grande table.
    static constexpr int SIFT = 25; unique_ptr<atomic<u64>[]> sift{new atomic<u64>[size_t(1) << (SIFT - 6)]()};
    static u64 spot(u64 h) { return (h * 0x9e3779b97f4a7c15ULL) >> (64 - SIFT); }
    void fetch(u64 h) const { __builtin_prefetch(&t[h & mask]); }
    explicit Store(int b) { open(b); }
    ~Store() { munmap((void*)t, (mask + 1) * sizeof(Key)); }
    Store(const Store&) = delete;
    void open(int b) { bits = b; mask = (1ULL << b) - 1; t = reserve_<Key>(mask + 1); n[0] = n[1] = 0; full = false; for (size_t i = 0; i < size_t(1) << (SIFT - 6); i++) sift[i].store(0, memory_order_relaxed); }
    u64 size() const { return n[0] + n[1]; }
    bool has(const Key& k) const {
        const u64 h = k.hash();
        if (k.side() == W) { u64 s = spot(h); if (!(sift[s >> 6].load(memory_order_relaxed) >> (s & 63) & 1)) return false; }
        for (u64 i = h & mask;; i = (i + 1) & mask) {
            u64 b = __atomic_load_n(&t[i].b, __ATOMIC_ACQUIRE);
            if (!b) return false;
            if (b == k.b && t[i].a == k.a) return true;
        }
    }
    bool add(const Key& k) {
        if (k.side() == W) { u64 s = spot(k.hash()); auto& w = sift[s >> 6]; u64 m = 1ULL << (s & 63); if (!(w.load(memory_order_relaxed) & m)) w.fetch_or(m, memory_order_relaxed); }
        for (u64 i = k.hash() & mask;; i = (i + 1) & mask) {
            u64 b = __atomic_load_n(&t[i].b, __ATOMIC_ACQUIRE);
            if (!b && __atomic_compare_exchange_n(&t[i].b, &b, BUSY, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
                t[i].a = k.a;
                __atomic_store_n(&t[i].b, k.b, __ATOMIC_RELEASE);
                ++n[k.side()];
                // À 65 % on demande l'arrêt ; les groupes en cours de validation finissent d'entrer.
                if (u64 z = size(); z > mask / 100 * 65) { full = true; if (z > mask / 100 * 97) { cerr << "table pleine" << endl; _Exit(3); } }
                return true;
            }
            if (b == k.b && t[i].a == k.a) return false;
        }
    }
    template <class F> void each(F f) const { for (u64 i = 0; i <= mask; i++) if (t[i].b & Key::USED) f(t[i]); }
    // Même contenu, ou seulement keep, dans une table de 2^b cases.
    void fit(int b) {
        Key* old = t; u64 m = mask; open(b);
        for (u64 i = 0; i <= m; i++) if (old[i].b & Key::USED) add(old[i]);
        munmap((void*)old, (m + 1) * sizeof(Key));
    }
    void reset(const vector<Key>& keep, int b) {
        munmap((void*)t, (mask + 1) * sizeof(Key)); open(b);
        for (auto& k : keep) add(k);
    }
};
static double resident() { ifstream f("/proc/self/statm"); u64 a = 0, b = 0; f >> a >> b; return b * 4096.0 / 1e9; }
// Mémoire de travail commune à tous les fils : seulement des estimations, jamais une preuve.
struct Work {
    struct Slot { u64 h, v; };                          // v : p 24 bits, d 24 bits, effort 16 bits
    u64 mask; Slot* t;
    explicit Work(int bits) : mask((1ULL << bits) - 1), t(reserve_<Slot>(mask + 1)) {}
    ~Work() { munmap((void*)t, (mask + 1) * sizeof(Slot)); }
    Work(const Work&) = delete;
    static u64 pack(PN v, u64 effort) {
        u64 e = 0; while (effort) { effort >>= 1; e++; }
        return u64(min(v.p, (1u << 24) - 1)) | u64(min(v.d, (1u << 24) - 1)) << 24 | e << 48;
    }
    // Les deux mots sont liés par un ou exclusif : une écriture croisée rend l'entrée illisible, pas fausse.
    void clear() { memset((void*)t, 0, (mask + 1) * sizeof(Slot)); }
    void fetch(u64 h) const { __builtin_prefetch(&t[h & mask & ~3ULL]); }
    bool get(u64 h, PN& v) const {
        for (u64 i = 0; i < 4; i++) {
            const Slot& s = t[(h & mask & ~3ULL) + i];
            u64 x = __atomic_load_n(&s.v, __ATOMIC_RELAXED), y = __atomic_load_n(&s.h, __ATOMIC_RELAXED);
            if ((x ^ y) == h && x) { v = {PN32(x & 0xffffff), PN32(x >> 24 & 0xffffff)}; if (!v.d) v.p = INF; return true; }
        }
        return false;
    }
    void put(u64 h, PN v, u64 effort) {
        u64 best = 0, low = ~0ULL, w = pack(v, effort);
        for (u64 i = 0; i < 4; i++) {
            u64 j = (h & mask & ~3ULL) + i, x = __atomic_load_n(&t[j].v, __ATOMIC_RELAXED), y = __atomic_load_n(&t[j].h, __ATOMIC_RELAXED);
            if ((x ^ y) == h) { best = j; break; }
            if ((x >> 48) < low) { low = x >> 48; best = j; }
        }
        __atomic_store_n(&t[best].v, w, __ATOMIC_RELAXED); __atomic_store_n(&t[best].h, h ^ w, __ATOMIC_RELAXED);
    }
};
// Feuilles « à finir » : positions trait aux Noirs admises sur l'avis du moteur (option coupe), PAS prouvées.
// Écrites « F fen score ». Un fichier qui en contient n'est lu qu'en mode coupe ou par verifie.
static unordered_map<Key, int, KeyHash> leaves;
static bool leavesAllowed = false;
static void put(ostream& f, const Key& k) {
    auto it = leaves.find(k); f << (it == leaves.end() ? "P " : "F ") << Board::from(k).fen(B);
    if (it != leaves.end()) f << " ; " << it->second;
    f << "\n";
}
static size_t load(Store& s, const string& file) {
    ifstream f(file); if (!f) throw runtime_error("illisible : " + file);
    string l; size_t n = 0;
    while (getline(f, l)) {
        if (l.size() < 3 || (l[0] != 'P' && l[0] != 'F')) continue;
        int side; Board b = Board::parse(l.substr(2, l.find(" ;") - 2), side);
        if (l[0] == 'F') {
            if (!leavesAllowed) throw runtime_error("oracle sous condition refuse en mode preuve : " + file);
            size_t at = l.find("; "); leaves[b.key(B)] = at == string::npos ? 0 : stoi(l.substr(at + 2));
        }
        if (!side) throw runtime_error("trait aux Blancs : " + l);
        n += s.add(b.key(B)); if (s.full) s.fit(s.bits + 1);
    }
    return n;
}
static const int val[6] = {1, 3, 5, 9, 0, 0};
static int material(const Board& b, int u) { int v = 0; for (int p = 0; p < 4; p++) v += val[p] * cnt(b.of(u, p)); return v; }

// quiet : plusieurs recherches en même temps, donc pas d'affichage et pas de changement de taille de la table.
struct Opt { bool quiet = false, near = false, flow = false; double calm = 120; int threads = 4, seconds = 300, bits = 28, tt = 26, depth = 1500, loss = 3, heavy = 1, passes = 20; u64 nodes = ~0ULL; vector<string> lemma, in; string fen, chain; int wide = 3; double slot = 60; int tries = 2; string out; int hash = 1024, prelude = 30000, cut = 0; int leaf = 20, guide = 7200, branch = 3, levels = 4, think = 2000; string engine; int from = 1, keep = 5, clean = 50, slice = 0, vary = 0, noise = 3, seed = 1; };

// Positions admises provisoirement par le mode guidé : celles en cours d'étude (étage i, valeur i) et celles
// qui en dépendent (valeur : le plus haut étage dont elles dépendent). Lecture seule pendant une recherche.
struct Loan {
    vector<Key> path, stack; unordered_map<Key, int, KeyHash> low;
    int need = INT_MAX;                                 // dépendance laissée par la dernière recherche
    void drop(size_t m) { while (stack.size() > m) { low.erase(stack.back()); stack.pop_back(); } }
    void add(const Key& k, int v) { auto [it, fresh] = low.emplace(k, v); if (fresh) stack.push_back(k); else it->second = min(it->second, v); }
};
// Proximité (option proximite 1) : préférer les coups blancs qui mènent près de positions déjà prouvées. Compteurs par structure de pions
// et matériel, puis par pièce blanche sur sa case. Ils ne changent que l'ordre des coups : une position proche n'est jamais une preuve.
struct Near {
    static constexpr int BITS = 24;
    unique_ptr<atomic<unsigned>[]> t;
    bool on() const { return bool(t); }
    void open() { t.reset(new atomic<unsigned>[size_t(1) << BITS]()); }
    template <class F> static void each(const Key& k, F f) {
        Board b = Board::from(k); u64 w = b.c[W], x = b.c[B], m = 0;
        auto mix = [](u64 h, u64 v) { h = (h ^ v) * 0x9e3779b97f4a7c15ULL; return h ^ h >> 29; };
        for (int p = N; p < K; p++) m = m * 64 + 8 * cnt(x & b.a[p]) + cnt(w & b.a[p]);
        u64 h = mix(mix(mix(1, b.a[P] & w), b.a[P] & x), m);
        f(size_t(mix(h, 99) >> (64 - BITS)), true);
        for (int p = N; p <= K; p++) for (u64 y = w & b.a[p]; y;) { int q = pop(y); f(size_t(mix(h, 100 + 64 * p + q) >> (64 - BITS)), false); }
    }
    void add(const Key& k) { each(k, [&](size_t i, bool) { t[i].fetch_add(1, memory_order_relaxed); }); }
    int score(const Key& k) const {
        int all = 0, sum = 0, n = 0;
        each(k, [&](size_t i, bool root) { unsigned c = t[i].load(memory_order_relaxed); int l = c ? 32 - __builtin_clz(c) : 0; if (root) all = l; else { sum += l; n++; } });
        return (all + 2 * sum / n) / 3;                 // n >= 1 : le roi blanc
    }
};
static Near nearby;
struct Prover {
    struct Pend { Key k; };
    struct Seg { size_t start; int low; };
    struct Stop {};
    Store& db; Work& tt; Opt o; int id; atomic<bool>& stop;
    u64 nodes = 0, cycles = 0; int high = 0; double end;
    unordered_map<Key, int, KeyHash> active;
    unordered_map<Key, size_t, KeyHash> pendAt;
    vector<Key> pend; vector<Seg> seg; const Loan* loan = nullptr; int need = INT_MAX;
    mt19937_64 rng;
    Prover(Store& s, Work& w, const Opt& op, int i, atomic<bool>& st) : db(s), tt(w), o(op), id(i), stop(st), end(now() + op.seconds), rng(i) {}
    struct Res { PN v; int need = INT_MAX; };
    static constexpr PN YES{0, INF}, NO{INF, 0};

    void cut(size_t m, bool commit) {
        while (pend.size() > m) { if (commit && db.add(pend.back()) && nearby.on() && pend.back().side() == B) nearby.add(pend.back()); pendAt.erase(pend.back()); pend.pop_back(); }
        while (!seg.empty() && seg.back().start >= m) seg.pop_back();
    }
    int lowOf(const Key& k) {
        auto it = pendAt.find(k); if (it == pendAt.end()) return -1;
        size_t i = it->second, a = 0, b = seg.size();
        while (b - a > 1) { size_t m = (a + b) / 2; if (seg[m].start <= i) a = m; else b = m; }
        return seg[a].low;
    }
    // Déjà réglée ? Rend la dépendance, INT_MAX si prouvée, -1 sinon.
    int known(const Key& k) {
        if (db.has(k)) return INT_MAX;
        if (auto it = active.find(k); it != active.end()) { cycles++; return it->second; }
        if (int l = lowOf(k); l >= 0) return l;
        if (loan) if (auto it = loan->low.find(k); it != loan->low.end()) { cycles++; return it->second; }
        return -1;
    }
    // Estimation du travail pour une position trait aux Noirs, après un coup blanc.
    PN guessBlack(const Board& z, int replies, int uncovered) {
        int b = material(z, B), d = material(z, W) - b;
        PN32 p = 1 + uncovered + o.heavy * b / 2 + (d < 0 ? -d * o.loss : 0);
        if (id) p += rng() % (1 + p / o.noise);
        (void)replies;
        return {p, 1};
    }
    PN guessWhite(const Board& z) {
        int b = material(z, B), d = material(z, W) - b;
        return {PN32(1 + o.heavy * b / 4 + (d < 0 ? -d * o.loss / 2 : 0)), PN32(max(1, 4 + d))};
    }
    Res step(const Board& b, int side, const Key& k, int h, PN32 pt, PN32 dt) {
        if (int l = known(k); l >= 0) return {YES, l};
        if (h >= o.depth) return {NO};
        if (((++nodes) & 4095) == 0 && (stop || db.full || now() > end || nodes > o.nodes)) throw Stop{};
        high = max(high, h);
        size_t base = pend.size(); u64 n0 = nodes;
        active.emplace(k, h);
        Res r = side ? black(b, k, h, pt, dt) : white(b, k, h, pt, dt);
        active.erase(k);
        if (r.v.p) { cut(base, false); tt.put(k.hash(), r.v.d ? r.v : NO, nodes - n0 + 1); }
        else if (r.need >= h) { cut(base, true); if (db.add(k) && nearby.on() && side == B) nearby.add(k); r.need = INT_MAX; }
        else {
            pendAt.emplace(k, pend.size()); pend.push_back(k);
            while (!seg.empty() && seg.back().start >= base) seg.pop_back();
            seg.push_back({base, r.need});
            tt.put(k.hash(), {1, 1000}, nodes - n0 + 1);
        }
        return r;
    }
    struct Child { Board z; Key k; PN v; int order; };
    static vector<Child>& pool(vector<vector<Child>>& v, int h) { if ((int)v.size() <= h) v.resize(h + 64); v[h].clear(); return v[h]; }
    vector<vector<Child>> frames = vector<vector<Child>>(2000);

    Res white(const Board& b, const Key& k, int h, PN32 pt, PN32 dt) {
        Move l[256]; int n = b.gen(W, l);
        if (!n) return {b.check(W) ? NO : YES};
        auto& c = pool(frames, h);
        int best = -1;                                   // dépendance la plus haute trouvée : la moins liée
        for (int i = 0; i < n; i++) {
            Board z = b.play(W, l[i]);
            if (harmless(z)) return {YES};
            Key kz = z.key(B); u64 hz = kz.hash(); db.fetch(hz); tt.fetch(hz);
            c.push_back({z, kz, {0, 0}, 0});
        }
        size_t kept = 0;
        for (size_t i = 0; i < c.size(); i++) {
            int s = known(c[i].k);
            if (s == INT_MAX) return {YES};
            if (s >= 0) { best = max(best, s); continue; }
            if (kept != i) c[kept] = c[i];
            kept++;
        }
        c.resize(kept);
        // Une dépendance provisoire suffit : elle sera validée ou annulée avec son cycle.
        if (best >= 0) return {YES, best};
        size_t m = 0;
        for (size_t i = 0; i < c.size(); i++) {
            Child& x = c[i];
            if (!tt.get(x.k.hash(), x.v)) {
                Move r[256]; int nr = x.z.gen(B, r), open = 0; bool dead = false;
                if (!nr) return {YES};
                for (int j = 0; j < nr; j++) {
                    Board y = x.z.play(B, r[j]);
                    if (harmless(y)) continue;
                    Key ky = y.key(W);
                    if (db.has(ky)) continue;
                    if (y.check(W) && !y.any(W)) { dead = true; break; }
                    open++;
                }
                if (dead) { tt.put(x.k.hash(), NO, 1); continue; }
                x.v = guessBlack(x.z, nr, open);
                if (nearby.on()) x.v.p = PN32(max(1, int(x.v.p) - nearby.score(x.k)));
            }
            if (!x.v.d) continue;
            c[m++] = x;
        }
        c.resize(m);
        return loop(b, k, h, pt, dt, W);
    }
    Res black(const Board& b, const Key& k, int h, PN32 pt, PN32 dt) {
        if (harmless(b)) return {YES};
        Move l[256]; int n = b.gen(B, l), need = INT_MAX;
        auto& c = pool(frames, h);
        for (int i = 0; i < n; i++) {
            Board z = b.play(B, l[i]);
            if (harmless(z)) continue;
            Key kz = z.key(W);
            int s = known(kz);
            if (s >= 0) { need = min(need, s); continue; }
            bool dup = false; for (auto& x : c) if (x.k == kz) { dup = true; break; }
            if (dup) continue;
            PN v;
            if (!tt.get(kz.hash(), v)) v = guessWhite(z);
            if (!v.d) return {NO};
            c.push_back({z, kz, v, 0});
        }
        return loop(b, k, h, pt, dt, B, need);
    }
    // Boucle commune. us = W : un fils prouvé suffit ; us = B : il les faut tous.
    Res loop(const Board&, const Key&, int h, PN32 pt, PN32 dt, int side, int need = INT_MAX) {
        bool us = side == W;
        while (!frames[h].empty()) {
            auto& c = frames[h];
            PN32 first = INF, second = INF, mx = 0; size_t best = 0; u64 sum = 0;
            for (size_t i = 0; i < c.size(); i++) {
                PN32 a = us ? c[i].v.p : c[i].v.d, d = us ? c[i].v.d : c[i].v.p;
                mx = max(mx, d); sum += d;
                if (a < first) { second = first; first = a; best = i; } else second = min(second, a);
            }
            PN32 agg = min<u64>(INF - 1, mx + (us ? c.size() - 1 : (sum - mx) / 2));
            PN v = us ? PN{first, agg} : PN{agg, first};
            if (v.p >= pt || v.d >= dt) return {v};
            Child x = c[best];
            PN32 a = min<PN32>(us ? pt : dt, second == INF ? INF : second + 1 + second / 4);
            PN32 q = min<u64>(INF, u64(us ? dt : pt) - agg + (us ? x.v.d : x.v.p));
            Res r = step(x.z, !side, x.k, h + 1, us ? a : q, us ? q : a);
            auto& e = frames[h];
            if (!r.v.p) {
                if (us) return {YES, r.need};
                need = min(need, r.need);
                e[best] = e.back(); e.pop_back();
            }
            else if (!r.v.d) {
                if (!us) return {NO};
                e[best] = e.back(); e.pop_back();
            }
            else {
                if (e[best].v.p == r.v.p && e[best].v.d == r.v.d) (us ? r.v.p : r.v.d)++;
                e[best].v = r.v;
            }
        }
        return us ? Res{NO} : Res{YES, need};
    }
    // 1 prouvée, 0 réfutée (ou profondeur atteinte), -1 arrêtée
    int go(const Board& b, int side) {
        try { Res r = step(b, side, b.key(side), loan ? loan->path.size() : 0, INF, INF); need = r.need; return r.v.p == 0; }
        catch (Stop&) { active.clear(); pend.clear(); pendAt.clear(); seg.clear(); return -1; }
    }
};

// Oracle accessible depuis la racine : un coup blanc par coup noir, choisi parmi les positions prouvées.
// Positions choisies dans l'ordre, avec un compteur d'usage : environ 28 octets par position.
struct Index {
    vector<Key> key; vector<unsigned> use, slot = vector<unsigned>(1024, 0);
    size_t size() const { return key.size(); }
    int find(const Key& k) const {
        for (u64 m = slot.size() - 1, i = k.hash() & m;; i = (i + 1) & m) { if (!slot[i]) return -1; if (key[slot[i] - 1] == k) return slot[i] - 1; }
    }
    void put(const Key& k) {
        if (2 * (key.size() + 1) > slot.size()) {
            vector<unsigned>(2 * slot.size(), 0).swap(slot);
            for (size_t j = 0; j < key.size(); j++) place(key[j], j + 1);
        }
        key.push_back(k); use.push_back(0); place(k, key.size());
    }
    void place(const Key& k, unsigned v) { u64 m = slot.size() - 1, i = k.hash() & m; while (slot[i]) i = (i + 1) & m; slot[i] = v; }
};
using Roots = vector<Key>;                              // le trait est dans la clé
struct Policy {
    Store& db; Index in; u64 replies = 0;
    explicit Policy(Store& s) : db(s) {}
    bool build(const Roots& roots, const Index* prev, u64 seed) {
        mt19937_64 rng(seed); replies = 0;
        vector<Key> todo, later;
        auto take = [&](const Key& k) { if (in.find(k) < 0) { in.put(k); todo.push_back(k); } };
        for (auto& k : roots) if (k.side() == B) take(k); else later.push_back(k);
        // Les choix forcés ou gratuits d'abord, les choix libres seulement quand il ne reste qu'eux.
        while (!todo.empty() || !later.empty()) {
            if (!todo.empty()) {
                if (!leaves.empty() && leaves.count(todo.back())) { todo.pop_back(); continue; }   // feuille à finir : on s'arrête là
                Board b = Board::from(todo.back()); todo.pop_back();
                if (harmless(b)) continue;
                Move l[256]; int n = b.gen(B, l); replies += n;
                for (int i = 0; i < n; i++) if (Board y = b.play(B, l[i]); !harmless(y)) later.push_back(y.raw(W));
                continue;
            }
            Board b = Board::from(later.back()); later.pop_back();      // trait aux Blancs
            if (harmless(b)) continue;
            Move l[256]; int n = b.gen(W, l);
            if (!n) { if (b.check(W)) { cerr << "mat " << b.fen(W) << endl; return false; } continue; }
            double cost = 1e300; Key pk{}; bool free = false, found = false;
            for (int i = 0; i < n && !free; i++) {
                Board z = b.play(W, l[i]);
                if (harmless(z)) { free = true; break; }
                Key k = z.key(B);
                if (int at = in.find(k); at >= 0) { in.use[at]++; free = true; break; }
                if (!db.has(k)) { if (!z.any(B)) free = true; continue; }
                double c = 0;
                if (prev) { int at = prev->find(k); c = at >= 0 ? -double(prev->use[at]) : 1e6; }
                if (c >= 0) {
                    Move r[256]; int nr = z.gen(B, r), fresh = 0;
                    for (int j = 0; j < nr; j++) {
                        Board y = z.play(B, r[j]); if (harmless(y)) continue;
                        Move w[256]; int nw = y.gen(W, w); bool cov = false;
                        for (int q = 0; q < nw && !cov; q++) { Board x = y.play(W, w[q]); cov = harmless(x) || in.find(x.key(B)) >= 0; }
                        fresh += !cov;
                    }
                    c += 100.0 * fresh + 20 * cnt(z.c[B]) + 2 * nr;
                }
                if (!leaves.empty() && leaves.count(k)) c += 3000;     // une position prouvée vaut mieux qu'une feuille
                c += (rng() % 1000) * (seed ? 0.004 : 0.0005);
                if (c < cost) { cost = c; pk = k; found = true; }
            }
            if (free) continue;
            if (!found) { cerr << "trou " << b.fen(W) << endl; return false; }
            take(pk);
        }
        return true;
    }
    void save(const string& file) { ofstream f(file); for (auto& k : in.key) put(f, k); }
};
static bool verify(Store& s, const vector<Key>& keys, const Board* root) {
    u64 bad = 0, replies = 0;
    if (root && !s.has(root->key(B))) { cout << "racine absente" << endl; return false; }
    // Contrôle en parallèle ; chaque coup noir sans réponse est écrit dans verifie-erreurs.txt si la variable ERREURS donne un nom de fichier.
    { atomic<size_t> next{0}; atomic<u64> nb{0}, nr{0}; mutex mu; vector<thread> th; ofstream log; if (const char* f = getenv("ERREURS")) log.open(f);
      for (unsigned t = 0; t < max(1u, thread::hardware_concurrency() / 2); t++) th.emplace_back([&] {
          u64 r = 0;
          for (size_t from; (from = next.fetch_add(4096)) < keys.size();) for (size_t q = from; q < min(keys.size(), from + 4096); q++) {
              const Key& k = keys[q]; if (!leaves.empty() && leaves.count(k)) continue;
              Board b = Board::from(k); Move l[256], w[256]; int n = b.gen(B, l);
              for (int i = 0; i < n; i++) {
                  Board y = b.play(B, l[i]); r++;
                  if (harmless(y)) continue;
                  int m = y.gen(W, w); bool ok = !m && !y.check(W);
                  for (int j = 0; j < m && !ok; j++) { Board z = y.play(W, w[j]); ok = harmless(z) || !z.any(B) || s.has(z.key(B)); }
                  if (!ok) { lock_guard<mutex> g(mu); if (nb++ < 5) cout << "NON COUVERT " << b.fen(B) << " " << name(l[i]) << endl; if (log) log << b.fen(B) << " " << name(l[i]) << "\n"; }
              }
          }
          nr += r; });
      for (auto& x : th) x.join();
      bad = nb; replies = nr; }
    if (!leaves.empty()) cout << "SOUS CONDITION : " << leaves.size() << " feuilles a finir" << endl;
    cout << "verifie " << keys.size() << " positions " << replies << " coups noirs " << bad << " erreurs" << endl;
    return !bad;
}
static vector<Key> keysOf(const string& file) {
    ifstream f(file); string l; vector<Key> v;
    while (getline(f, l)) if (l.size() > 2 && l[0] == 'P') { int s; v.push_back(Board::parse(l.substr(2), s).key(B)); }
    return v;
}
static Index reduce(Store& db, const Roots& roots, int passes, bool talk) {
    Index best; { Policy p(db); if (!p.build(roots, nullptr, 0)) throw runtime_error("oracle non ferme"); swap(best, p.in); }
    if (talk) cout << "passe 0 : " << best.size() << endl;
    for (int i = 1; i <= passes; i++) {
        Policy p(db); if (!p.build(roots, &best, i)) throw runtime_error("oracle non ferme");
        if (talk) cout << "passe " << i << " : " << p.in.size() << (p.in.size() < best.size() ? " *" : "") << endl;
        if (p.in.size() <= best.size()) swap(best, p.in);
    }
    return best;
}
static void save(const Index& x, const string& file) { ofstream f(file); for (auto& k : x.key) put(f, k); }
// Ménage : on garde l'oracle des racines et toutes les petites finales prouvées. Les deux ensembles sont
// fermés (une réponse n'augmente jamais le nombre de pièces), donc rien de gardé ne perd sa preuve.
// Les positions trait aux Blancs se retrouvent en un coup : elles ne sont pas gardées.
static u64 epoch = 0;                                  // change à chaque ménage : les reprises gardées avant ne valent plus
static void clean(Store& db, const Roots& roots, const Opt& o) {
    double t = now(); u64 before = db.size(); epoch++;
    vector<Key> keep = reduce(db, roots, 0, false).key; size_t need = keep.size();
    db.each([&](const Key& k) { if (k.side() == B && k.men() <= o.keep) keep.push_back(k); });
    int b = 20; while (b < o.bits && (1ULL << b) < 4 * keep.size()) b++;
    db.reset(keep, b); vector<Key>().swap(keep); malloc_trim(0);
    cout << "    menage : " << before << " -> " << db.size() << " positions (" << need << " de l'oracle, finales jusqu'a " << o.keep
         << " pieces), table 2^" << db.bits << ", memoire " << resident() << " Go, " << now() - t << " s" << endl;
}
// Table remplie : l'agrandir tant que c'est permis, sinon faire le ménage. Faux si rien n'y fait.
static bool room(Store& db, const Roots& roots, const Opt& o) {
    if (db.bits < o.bits) { db.fit(db.bits + 1); return true; }
    if (roots.empty()) return false;
    clean(db, roots, o); return db.size() < (db.mask + 1) / 100 * 45;
}
static int prove1(Store& db, Work& tt, const Opt& o, const Board& b, int side, u64& nodes) {
    atomic<bool> stop{false}; atomic<int> res{-1}; atomic<u64> total{0}; atomic<int> high{0};
    struct Arg { function<void()> f; };
    vector<Arg> args(o.threads); vector<pthread_t> th(o.threads);
    pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 256ul << 20);
    for (int i = 0; i < o.threads; i++) {
        args[i].f = [&, i] {
            Prover p(db, tt, o, i, stop); int r = p.go(b, side);
            total += p.nodes; int h = high; while (p.high > h && !high.compare_exchange_weak(h, p.high)) {}
            if (r >= 0) { int e = -1; if (r == 1) res = 1; else res.compare_exchange_strong(e, 0); if (r == 1 || i == 0) stop = true; }
        };
        pthread_create(&th[i], &at, [](void* x) -> void* { ((Arg*)x)->f(); return nullptr; }, &args[i]);
    }
    for (auto t : th) pthread_join(t, nullptr);
    nodes += total; (void)high;
    return res;
}
static int prove(Store& db, Work& tt, Opt o, const Board& b, int side, u64& nodes, const Roots& kept) {
    double end = now() + o.seconds;
    for (;;) {
        int r = prove1(db, tt, o, b, side, nodes);
        if (r >= 0 || !db.full || now() > end) return r;
        if (!room(db, kept, o)) { cout << "      memoire insuffisante" << endl; return -1; }
        o.seconds = max(1.0, end - now());
    }
}
static void dump(Store& db, const string& out) {
    { ofstream g(out + ".tmp"); db.each([&](const Key& k) { if (k.side() == B) put(g, k); }); }
    rename((out + ".tmp").c_str(), (out + ".prouve").c_str());
}
// Chaque fil prend un coup noir différent, par tranches de temps doublées à chaque tour.
static int split(Store& db, Work& tt, const Opt& o, const Board& b, u64& nodes, const Roots& kept, vector<Board>* open = nullptr, Loan* loan = nullptr) {
    struct Job { Board z; string n; bool done = false; int busy = 0; int tries = 0; int need = INT_MAX; vector<Key> pend{}; };
    vector<Job> jobs; Move l[256]; int n = b.gen(B, l);
    for (int i = 0; i < n; i++) jobs.push_back({b.play(B, l[i]), name(l[i])});
    double end = now() + o.seconds; mutex mu; atomic<bool> stop{false}; atomic<u64> total{0}; bool lost = false;
    struct Arg { function<void()> f; };
    vector<unique_ptr<Work>> mine(o.threads); if (o.vary) for (auto& x : mine) x.reset(new Work(o.tt));
    vector<mt19937_64> dices; for (int i = 0; i < o.threads; i++) dices.emplace_back(o.seed * 1000 + i);
    vector<Arg> args(o.threads); vector<pthread_t> th(o.threads);
    pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 256ul << 20);
    for (int round = 0;; round++) {
    for (int i = 0; i < o.threads; i++) {
        args[i].f = [&, i] {
            Work* own = mine[i].get(); mt19937_64& dice = dices[i];
            while (now() < end && !stop && !db.full) {
                int j = -1;
                { lock_guard g(mu);
                  for (int k = 0; k < n; k++) if (!jobs[k].done && (j < 0 || make_pair(jobs[k].busy, jobs[k].tries) < make_pair(jobs[j].busy, jobs[j].tries))) j = k;
                  if (j < 0) { stop = true; return; }
                  jobs[j].busy++; jobs[j].tries++; }
                Opt q = o; q.seconds = min<double>(max(1.0, end - now()), min(600.0, double(o.slice) * (1 << min(6, jobs[j].tries / 2))));
                int id = jobs[j].busy > 1 ? i + 1 : 0;
                if (o.vary) {                                  // tentative neuve : autres réglages, mémoire vide
                    own->clear(); id = int(dice() >> 34) | 1;
                    q.loss = 1 + dice() % 6; q.heavy = dice() % 5; q.noise = 1 + dice() % 6;
                }
                double t = now(); Prover p(db, o.vary ? *own : tt, q, id, stop); p.loan = loan; int r = p.go(jobs[j].z, W); total += p.nodes;
                lock_guard g(mu); jobs[j].busy--;
                if (r == 1 && !jobs[j].done) {
                    jobs[j].done = true; jobs[j].need = p.need; if (p.need != INT_MAX) jobs[j].pend = p.pend;
                    int left = 0; for (auto& x : jobs) left += !x.done;
                    if (!o.quiet) cout << "      " << jobs[j].n << " prouve en " << now() - t << " s, reste " << left << " sur " << n << endl;
                    if (!left) stop = true;
                }
                if (r == 0) { if (!o.quiet) cout << "      " << jobs[j].n << " REFUTE" << endl; lost = true; stop = true; }
            }
        };
        pthread_create(&th[i], &at, [](void* x) -> void* { ((Arg*)x)->f(); return nullptr; }, &args[i]);
    }
    for (auto t : th) pthread_join(t, nullptr);
    if (!db.full || stop || lost || now() > end || o.quiet) break;
    Roots r = kept; for (auto& x : jobs) if (x.done && x.need == INT_MAX && !harmless(x.z)) r.push_back(x.z.raw(W));
    if (!room(db, r, o)) { cout << "      memoire insuffisante" << endl; break; }
    }
    nodes = total; string left; for (auto& x : jobs) if (!x.done) left += " " + x.n;
    if (lost) return 0;
    if (loan) {
        loan->need = INT_MAX;                           // un coup noir peut dépendre d'un étage sans rien laisser en attente
        for (auto& x : jobs) if (x.done) { loan->need = min(loan->need, x.need); if (x.need != INT_MAX) for (auto& k : x.pend) loan->add(k, x.need); }
    }
    if (open) for (auto& x : jobs) if (!x.done) open->push_back(x.z);
    if (!left.empty()) { if (!o.quiet) cout << "      reste :" << left << endl; return -1; }
    if (!loan) db.add(b.key(B));
    return 1;
}
// AlamosFish en conseiller : il propose des coups blancs, il ne prouve jamais rien.
struct Engine {
    FILE *in, *out; pid_t pid; int using_ = 0;          // nombre de fils déjà réglé : le renvoyer viderait la table du moteur
    explicit Engine(const string& path, int hash) {
        int a[2], b[2]; if (pipe(a) || pipe(b)) throw runtime_error("pipe");
        pid = fork();
        if (!pid) { dup2(a[0], 0); dup2(b[1], 1); for (int f : {a[0], a[1], b[0], b[1]}) close(f); execl(path.c_str(), path.c_str(), nullptr); _exit(1); }
        close(a[0]); close(b[1]); in = fdopen(a[1], "w"); out = fdopen(b[0], "r"); fprintf(in, "setoption name Hash value %d\n", hash); fflush(in);
    }
    ~Engine() { fputs("quit\n", in); fclose(in); fclose(out); waitpid(pid, nullptr, 0); }
    vector<pair<int, string>> ask(const Board& b, int lines, int ms, int threads, int side = W) {
        if (threads != using_) { fprintf(in, "setoption name Threads value %d\n", threads); using_ = threads; }
        fprintf(in, "setoption name MultiPV value %d\nposition fen %s\ngo movetime %d\n", lines, b.fen(side).c_str(), ms); fflush(in);
        vector<pair<int, string>> v(lines, {-99999, ""}); char l[8192];
        while (fgets(l, sizeof l, out)) {
            if (!strncmp(l, "bestmove", 8)) break;
            istringstream f(l); string w, m; int n = 0, sc = 0; bool ok = false;
            while (f >> w) {
                if (w == "multipv") f >> n;
                else if (w == "score") { f >> w >> sc; if (w == "mate") sc = sc > 0 ? 30000 - sc : -30000 - sc; }
                else if (w == "pv") { f >> m; ok = true; break; }
            }
            if (ok && n >= 1 && n <= lines) v[n - 1] = {sc, m};
        }
        v.erase(remove_if(v.begin(), v.end(), [](auto& x) { return x.second.empty(); }), v.end());
        return v;
    }
};
// Prouve b (trait aux Noirs) ; chaque coup noir qui résiste est repris après les coups blancs conseillés.
// Réponses noires encore sans réponse blanche prouvée.
// Les Noirs n'ont plus aucun coup : mat ou pat. Rien à prouver après, et le prouveur ne range pas ces positions dans la table.
static bool over(const Board& z) { Move l[256]; return !z.gen(B, l); }
static int uncovered(const Store& db, const Board& b) {
    Move l[256], w[256]; int n = b.gen(B, l), open = 0;
    for (int i = 0; i < n; i++) {
        Board y = b.play(B, l[i]); if (harmless(y)) continue;
        int m = y.gen(W, w); bool ok = !m && !y.check(W);
        for (int j = 0; j < m && !ok; j++) { Board z = y.play(W, w[j]); ok = harmless(z) || db.has(z.key(B)) || over(z); }
        open += !ok;
    }
    return open;
}
static double lastDump = 0;
// Ce qu'un étage interrompu avait déjà fermé sous sa seule réserve : repris si on revient par le même chemin.
// Ces positions ne s'appuient que sur la table et sur cet étage, qui est de nouveau en cours : rien n'est supposé de plus.
struct Memo {
    mutex m; unordered_map<u64, vector<Key>> at; size_t total = 0;
    static u64 id(const vector<Key>& path) { u64 h = 1469598103934665603ULL ^ epoch; for (auto& k : path) for (u64 x : {k.a, k.b}) { h ^= x; h *= 1099511628211ULL; h ^= h >> 29; } return h; }
    // Contrôle coup par coup : on ne garde que ce qui a une réponse à tout dans la table, dans l'ensemble gardé ou sur l'étage.
    void keep(const Store& db, const Loan& l, size_t mark) {
        // Trait aux Noirs seulement : une position trait aux Blancs se retrouve en un coup à partir de celles-ci.
        unordered_set<Key, KeyHash> in; for (size_t i = mark; i < l.stack.size(); i++) if (l.stack[i].side() == B) in.insert(l.stack[i]);
        if (in.empty()) return;
        in.insert(l.path.back()); Move a[256], w[256];
        for (bool again = true; again;) {
            again = false; vector<Key> bad;
            for (auto& k : in) {
                if (k == l.path.back()) continue;
                Board b = Board::from(k); int n = b.gen(B, a); bool ok = true;
                for (int i = 0; i < n && ok; i++) {
                    Board y = b.play(B, a[i]); if (harmless(y)) continue;
                    int c = y.gen(W, w); ok = !c && !y.check(W);
                    for (int j = 0; j < c && !ok; j++) { Board z = y.play(W, w[j]); Key kz = z.key(B); ok = harmless(z) || db.has(kz) || in.count(kz); }
                }
                if (!ok) bad.push_back(k);
            }
            for (auto& k : bad) { in.erase(k); again = true; }
        }
        in.erase(l.path.back()); vector<Key> v(in.begin(), in.end());
        if (v.empty()) return;
        lock_guard g(m); auto& old = at[id(l.path)]; if (old.size() >= v.size()) return;
        total += v.size() - old.size(); old.swap(v); if (total > 40000000) { at.clear(); total = 0; }
    }
    vector<Key> back(const Loan& l) { lock_guard g(m); auto it = at.find(id(l.path)); return it == at.end() ? vector<Key>{} : it->second; }
};
static Memo memo;
// Rend -1 si rien n'est prouvé, INT_MAX si la preuve est complète, sinon l'étage dont elle dépend encore.
static int guided(Store& db, Work& tt, const Opt& o, Engine& e, const Board& b, Loan& loan, u64& nodes, double end) {
    Key k = b.key(B); if (harmless(b) || db.has(k)) return INT_MAX;
    if (auto it = loan.low.find(k); it != loan.low.end()) return it->second;
    if (now() > end) return -1;
    int level = loan.path.size(); size_t mark = loan.stack.size(); string pad(4 * level, ' ');
    vector<Board> open; u64 n = 0; Opt q = o; q.seed = int(now() * 1000) & 0xffffff;
    cout << pad << "etage " << level << " " << b.fen(B) << endl;
    loan.path.push_back(k); loan.low[k] = level;
    { auto b = memo.back(loan); for (auto& x : b) loan.add(x, level); if (!b.empty()) cout << pad << "  repris : " << b.size() << " positions" << endl; }
    auto fail = [&] { { memo.keep(db, loan, mark); } loan.drop(mark); loan.low.erase(k); loan.path.pop_back(); return -1; };
    int r = split(db, tt, q, b, n, {}, &open, &loan); nodes += n;
    if (now() - lastDump > 600) { dump(db, o.out); lastDump = now(); }
    if (!r || (r < 0 && level >= o.levels)) return fail();
    if (r < 0 && level && (int)open.size() > o.wide) { cout << pad << "  trop large : " << open.size() << " reponses" << endl; return fail(); }
    int need = loan.need, left = 0;
    if (!level) {                                       // à la racine : d'abord les réponses où les Blancs gagnent nettement
        vector<pair<int, Board>> v; for (auto& y : open) { auto a = e.ask(y, 1, o.think, o.threads); v.push_back({a.empty() ? -9999 : a[0].first, y}); }
        stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first > b.first; });
        for (size_t i = 0; i < v.size(); i++) { open[i] = v[i].second; cout << "=> a faire (" << v[i].first << ") " << open[i].fen(W) << endl; }
    }
    for (auto& y : open) {
        int got = -1;
        // Classement par travail restant ; un gain net (+1,5 ou plus) passe devant, car il ferme vite.
        struct Cand { int cost, score, open; string m; Board z; }; vector<Cand> cs;
        Move l[256]; int c = y.gen(W, l);
        for (int i = 0; i < c; i++) {                   // un retour sur une position en cours ferme tout de suite
            Board z = y.play(W, l[i]);
            if (auto it = loan.low.find(z.key(B)); harmless(z) || db.has(z.key(B))) got = INT_MAX; else if (it != loan.low.end()) got = max(got, it->second);
        }
        vector<pair<int, string>> tips;
        auto cut = [&] {                                // gain net selon le moteur : feuille à finir plus tard
            if (!o.cut || tips.empty() || tips[0].first < o.cut) return;
            for (int i = 0; i < c && got < 0; i++) if (name(l[i]) == tips[0].second) {
                Key z = y.play(W, l[i]).key(B); leaves[z] = tips[0].first; db.add(z); got = INT_MAX;
                cout << pad << "  FEUILLE " << tips[0].second << " (" << tips[0].first << ") " << y.fen(W) << endl;
            }
        };
        if (got < 0) { tips = e.ask(y, o.branch, o.think, o.threads); cut(); }
        if (got < 0 && !level && o.prelude > o.think) { tips = e.ask(y, o.branch, o.prelude, o.threads); cut(); }
        if (got < 0) for (auto& [score, m] : tips)
            for (int i = 0; i < c; i++) if (score >= -150 && name(l[i]) == m) {
                Board z = y.play(W, l[i]); int u = uncovered(db, z); cs.push_back({o.cut ? u - score / 5 : 3 * u - min(score, 900) / (score >= 150 ? 20 : 100), score, u, m, z});
            }
        stable_sort(cs.begin(), cs.end(), [](const Cand& a, const Cand& b) { return a.cost < b.cost; });
        if (!level && (int)cs.size() > o.tries) cs.erase(cs.begin() + o.tries, cs.end());
        for (auto& x : cs) {
            cout << pad << "  conseil " << x.m << " (" << x.score << ", cout " << x.cost << ")" << endl;
            // Temps partagé : à la racine une part fixe par coup, plus bas la moitié du temps restant, sauf pour le dernier coup.
            double t = now(), stop = !level ? min(end, t + o.slot * (x.open <= 1 ? 4 : x.open <= 3 ? 2 : 1)) : &x == &cs.back() ? end : t + (end - t) * (x.open <= 1 ? 0.9 : x.open <= 3 || (o.cut && x.score >= 100) ? 0.75 : o.cut ? 0.4 : 0.5);
            got = guided(db, tt, o, e, x.z, loan, nodes, stop);
            if (got >= 0 || now() > end) break;
        }
        if (got < 0 && level) return fail();
        if (got < 0) { left++; cout << "=> reste ouvert : " << y.fen(W) << endl; if (now() > end) break; continue; }   // à la racine, on passe à la réponse suivante
        if (!level) cout << "=> reponse fermee : " << y.fen(W) << endl;
        need = min(need, got);
    }
    if (left) { cout << "=> " << left << " reponses ouvertes sur " << open.size() << endl; return fail(); }
    loan.path.pop_back(); loan.low.erase(k);
    if (need >= level) {                                // plus aucune dépendance au-dessus : tout est prouvé
        for (size_t i = mark; i < loan.stack.size(); i++) db.add(loan.stack[i]);
        loan.drop(mark); db.add(k); cout << pad << "etage " << level << " PROUVE" << endl; return INT_MAX;
    }
    loan.add(k, need); for (size_t i = mark; i < loan.stack.size(); i++) loan.low[loan.stack[i]] = need;
    cout << pad << "etage " << level << " ferme sous reserve de l'etage " << need << endl; return need;
}
// Dans les finales, les Blancs cherchent à couper l'oracle : éliminer les pions noirs, les attaquer, échanger les tours.
// Sans pion ni tour, un cavalier seul ne mate pas. y : avant le coup blanc, z : après.
static int simplify(const Board& y, const Board& z) {
    if (z.men() > 10) return 0;
    u64 p = z.of(B, P), o = z.occ(), heavy = z.of(B, R) | z.of(B, Q); int before = cnt(y.of(B, P)), v = 0;
    if (cnt(p) < before) v += p ? 8 : 16;
    if (y.of(B, R) | y.of(B, Q)) v += heavy ? 0 : 12;
    for (u64 s = p; s;) if (z.attacked(W, pop(s), o)) v += cnt(p) == 1 ? 8 : 3;
    for (u64 s = z.of(W, R); s;) { int f = pop(s); if ((rookA(f, o) & z.of(B, R)) && z.attacked(W, f, o ^ bit(f))) { v += 8; break; } }
    return v;
}
// Mode front : un ensemble de positions supposées (feuilles, trait aux Noirs), étudiées ensemble. Chacune reçoit une réponse blanche
// à chaque coup noir, prise dans la table ou ajoutée comme nouvelle supposition. Quand il n'en reste aucune, chaque position a une
// réponse à tout dans l'ensemble : les Blancs ne perdent jamais, cycles compris. verifie contrôle exactement cela.
// Une supposition que le moteur juge perdue est bannie (SORTIE.bannies) ; au redémarrage, ce qui s'appuyait dessus redevient ouvert.
static int front(Store& db, Work& tt, const Opt& o, Engine& e, const Board* root, const string& out) {
    // Même taille que db : recopier une table dans une plus petite, dans l'ordre de ses cases, forme des amas et ne finit plus.
    Store base(db.bits); db.each([&](const Key& k) { if (k.side() == B) { base.add(k); if (base.full) base.fit(base.bits + 1); } });
    unordered_set<Key, KeyHash> banned; string l; int sd;
    // SORTIE.finales : finales entières interdites aux Blancs, par exemple « KRPPvkq ».
    unordered_set<string> classes; { ifstream f(out + ".finales"); while (getline(f, l)) classes.insert(l); }
    auto ending = [](const Key& k) {
        string f = Board::from(k).fen(B), x; f = f.substr(0, f.find(' '));
        for (char c : string("KQRNPvkqrnp")) if (c == 'v') x += 'v'; else for (char d : f) if (d == c) x += c;
        return x;
    };
    // SORTIE.gains : positions d'une finale interdite où les Blancs gagnent (ou qui sont déjà réglées) ; elles restent permises.
    unordered_set<Key, KeyHash> fine; { ifstream f(out + ".gains"); while (getline(f, l)) if (l.size() > 9) fine.insert(Board::parse(l, sd).key(B)); }
    auto barred = [&](const Key& k) { return banned.count(k) || (!classes.empty() && !fine.count(k) && classes.count(ending(k))); };
    { ifstream f(out + ".bannies"); while (getline(f, l)) if (l.size() > 9) banned.insert(Board::parse(l, sd).key(B)); }
    size_t sure = 0; { ifstream f(out + ".acquis"); while (getline(f, l)) if (l.size() > 9) { Key k = Board::parse(l.substr(2), sd).key(B); if (base.add(k)) { sure++; if (nearby.on()) nearby.add(k); } if (base.full) base.fit(base.bits + 1); db.add(k); if (db.full) db.fit(db.bits + 1); } }
    // SORTIE.coupes : positions admises sur l'avis du moteur (option coupe), feuilles F à finir plus tard.
    size_t cuts = 0;
    auto admit = [&](const Key& k, int score) { base.add(k); if (base.full) base.fit(base.bits + 1); db.add(k); if (db.full) db.fit(db.bits + 1); leaves[k] = score; cuts++; };
    if (o.cut) { ifstream f(out + ".coupes"); while (getline(f, l)) if (l.size() > 9) { Key k = Board::parse(l.substr(2, l.find(" ;") - 2), sd).key(B); if (!base.has(k)) admit(k, stoi(l.substr(l.find("; ") + 2))); } }
    auto leaf = [&](const Key& k, int score) { admit(k, score); ofstream(out + ".coupes", ios::app) << "F " << Board::from(k).fen(B) << " ; " << score << "\n"; };
    vector<Key> got; size_t undone = 0;
    { ifstream f(out + ".front"); while (getline(f, l)) if (l.size() > 9) {
        Key k = Board::parse(l.substr(2, l.find(" ;") - 2), sd).key(B); if ((l[0] == 'F' && barred(k)) || base.has(k)) continue;
        got.push_back(k); db.add(k); if (db.full) db.fit(db.bits + 1); if (l[0] == 'F') leaves[k] = 0; } }
    for (auto& k : got) if (!leaves.count(k) && uncovered(db, Board::from(k))) { leaves[k] = 0; undone++; }
    auto pieces = [](const Board& b) { return cnt(b.c[W] | b.c[B]); };
    // À 13 pièces et plus, un coup nettement moins bon que le premier choix du moteur ouvre des branches entières à prouver : il coûte plus cher.
    // Cela change l'ordre des essais, jamais ce qui compte comme preuve.
    auto behind = [&](const Board& z, int top, int score) { return pieces(z) >= 13 ? max(0, min(min(top, 300) - min(score, 300), 80)) / 2 : 0; };
    using Item = pair<pair<int, long>, Key>; auto after = [](const Item& a, const Item& b) { return a.first > b.first; };
    priority_queue<Item, vector<Item>, decltype(after)> todo(after); long seq = 0;
    auto push = [&](const Key& k) { Board b = Board::from(k); todo.push({{3 * pieces(b) + uncovered(db, b), --seq}, k}); };
    if (root && !db.has(root->key(B))) { Key k = root->key(B); db.add(k); leaves[k] = 0; }
    // Mise au net. 1) Ce qui a réponse à tout sans passer par une supposition ouverte est acquis pour de bon (cycles compris).
    // 2) Du reste, on ne garde que ce qui sert à la racine ; une position gardée à laquelle il manque une réponse est ouverte.
    function<void()> settle = [&] {
        double t = now(); unordered_set<Key, KeyHash> own, s, aside; db.each([&](const Key& x) { if (x.side() == B && !base.has(x)) { if (!barred(x)) own.insert(x); else if (!leaves.count(x)) aside.insert(x); } });
        // Interdire une finale empêche d'y ajouter des suppositions ; ce que le prouveur y a prouvé reste bon à prendre.
        for (auto& x : own) if (!leaves.count(x)) s.insert(x);
        s.insert(aside.begin(), aside.end()); const size_t asideSize = aside.size();
        auto covers = [&](const Board& b, auto has) {
            Move l[256], w[256]; int c = b.gen(B, l);
            for (int i = 0; i < c; i++) {
                Board y = b.play(B, l[i]); if (harmless(y)) continue;
                int m = y.gen(W, w); bool ok = !m && !y.check(W);
                for (int j = 0; j < m && !ok; j++) { Board z = y.play(W, w[j]); ok = harmless(z) || has(z.key(B)) || over(z); }
                if (!ok) return false;
            }
            return true;
        };
        for (bool go = true; go;) {
            vector<Key> v(s.begin(), s.end()); vector<char> bad(v.size()); vector<thread> th;
            for (int i = 0; i < o.threads; i++) th.emplace_back([&, i] { for (size_t j = i; j < v.size(); j += o.threads) bad[j] = !covers(Board::from(v[j]), [&](const Key& x) { return base.has(x) || s.count(x); }); });
            for (auto& x : th) x.join();
            go = false; for (size_t j = 0; j < v.size(); j++) if (bad[j]) { s.erase(v[j]); go = true; }
        }
        { ofstream f(out + ".acquis", ios::app); for (auto& x : s) { f << "P " << Board::from(x).fen(B) << "\n"; base.add(x); if (base.full) base.fit(base.bits + 1); } }
        sure += s.size();
        size_t saved = 0, kept = 0; for (auto& x : s) (own.count(x) ? kept : saved)++;
        for (auto it = leaves.begin(); it != leaves.end();) if (own.count(it->first) || !base.has(it->first)) it = leaves.erase(it); else ++it;
        // Prouvé dans une finale interdite, mais en s'appuyant sur une supposition permise : on le garde sous la même réserve, sans rien y supposer de plus.
        size_t lent = 0;
        for (auto it = aside.begin(); it != aside.end();) if (base.has(*it) || banned.count(*it)) it = aside.erase(it); else ++it;
        for (bool go = !aside.empty(); go;) {
            vector<Key> v(aside.begin(), aside.end()); vector<char> bad(v.size()); vector<thread> th;
            for (int i = 0; i < o.threads; i++) th.emplace_back([&, i] { for (size_t j = i; j < v.size(); j += o.threads) bad[j] = !covers(Board::from(v[j]), [&](const Key& x) { return base.has(x) || own.count(x) || aside.count(x); }); });
            for (auto& x : th) x.join();
            go = false; for (size_t j = 0; j < v.size(); j++) if (bad[j]) { aside.erase(v[j]); go = true; }
        }
        for (auto& x : aside) lent += own.insert(x).second;
        db.reset({}, max(db.bits, base.bits)); base.each([&](const Key& x) { db.add(x); });
        vector<Key> need; unordered_set<Key, KeyHash> in; size_t opened = 0;
        auto want = [&](const Key& x) { if (in.insert(x).second) need.push_back(x); };
        if (root && !base.has(root->key(B))) want(root->key(B));
        while (!todo.empty()) todo.pop();
        for (size_t i = 0; i < need.size(); i++) {
            Board b = Board::from(need[i]); Move l[256], w[256]; int c = b.gen(B, l); bool miss = false;
            for (int j = 0; j < c; j++) {
                Board y = b.play(B, l[j]); if (harmless(y)) continue;
                int m = y.gen(W, w), best = !m && !y.check(W) ? 9 : 0; Key pick{};
                for (int q = 0; q < m && best < 9; q++) {
                    Board z = y.play(W, w[q]); Key x = z.key(B);
                    int v = harmless(z) || base.has(x) || in.count(x) || over(z) ? 9 : own.count(x) ? 1 : 0;
                    if (v > best) { best = v; pick = x; }
                }
                if (!best) miss = true; else if (best == 1) want(pick);
            }
            if (miss) { leaves[need[i]] = 0; opened++; }
        }
        // Une finale où les Blancs ont au moins 2 points de moins et qui prolifère est interdite : ils doivent passer ailleurs.
        { map<string, int> many, vast; for (auto& x : need) { Board b = Board::from(x); if (material(b, B) - material(b, W) >= 2) many[ending(x)]++; else if (b.men() <= 10) vast[ending(x)]++; }
          // Une finale équilibrée mais immense coûte plus que le détour : interdite au-delà de 30 000 positions.
          for (auto& [f, c] : vast) if (c > 30000) many[f] = c;
          bool more = false; for (auto& [f, c] : many) if (c > 200 && classes.insert(f).second) { ofstream(out + ".finales", ios::app) << f << "\n"; cout << "  finale interdite " << f << " (" << c << ")" << endl; more = true; }
          if (more) { for (auto& x : own) db.add(x); for (auto& x : need) if (leaves.count(x)) db.add(x); settle(); return; } }
        for (auto& x : need) db.add(x);
        for (auto& x : need) if (leaves.count(x)) push(x);
        cout << "  mise au net : acquises " << s.size() << " (total " << sure << "), utiles " << need.size() << " sur " << own.size() - kept - lent << ", finales interdites " << saved << " gardees, " << lent << " sous reserve sur " << asideSize << ", ouvertes " << opened << ", " << now() - t << " s" << endl;
    };
    settle();
    cout << "front : repris " << got.size() << ", rouverts " << undone << ", bannies " << banned.size() << ", a traiter " << todo.size() << endl;
    auto keep = [&] { { ofstream g(out + ".tmp"); db.each([&](const Key& k) { if (k.side() == B && !base.has(k)) put(g, k); }); } rename((out + ".tmp").c_str(), (out + ".front").c_str()); };
    vector<unique_ptr<Engine>> team; for (int i = 0; i < o.threads; i++) team.emplace_back(new Engine(o.engine, 256));
    // Gain net des Blancs, confirmé par une réflexion plus longue : rend la note, ou 0.
    auto wins = [&](Engine* g, const Board& b, int* note = nullptr) {
        if (!o.cut || (root && b.key(B) == root->key(B))) return 0;
        auto a = g->ask(b, 1, 2 * o.think, 1, B); if (note && !a.empty()) *note = a[0].first; if (a.empty() || a[0].first > -o.cut) return 0;
        a = g->ask(b, 1, 10 * o.think, 1, B); return a.empty() || a[0].first > -o.cut ? 0 : -a[0].first;
    };
    // Avant de mettre de côté une position gagnante, une seconde de prouveur : fermée, elle est prouvée et ne devient pas une feuille F.
    size_t spared = 0;
    auto spare = [&](const vector<Key>& v, vector<int>& won) {
        atomic<size_t> next{0}; vector<thread> th;
        for (size_t i = 0; i < team.size(); i++) th.emplace_back([&, i] { for (size_t j; (j = next++) < v.size();) {
            if (!won[j]) continue;
            Board b = Board::from(v[j]); Opt q = o; q.quiet = true; q.threads = 1; q.seconds = 1; q.slice = 1; q.seed = (int(now() * 1000) & 0xffffff) + 7919 * int(i); u64 c = 0;
            if (uncovered(db, b)) split(db, tt, q, b, c, {}, nullptr, nullptr); } });
        for (auto& x : th) x.join();
        if (db.full) db.fit(db.bits + 1);
        for (size_t j = 0; j < v.size(); j++) if (won[j] && !uncovered(db, Board::from(v[j]))) { won[j] = 0; spared++; }
    };
    if (o.cut) {                                        // à la reprise, seules les positions ouvertes sont revues : relire toutes les suppositions prenait plus de vingt minutes sur un gros coup
        vector<Key> v; for (auto& x : leaves) if (!base.has(x.first)) v.push_back(x.first); vector<int> won(v.size()); atomic<size_t> next{0}; vector<thread> th;
        for (auto& x : team) th.emplace_back([&, g = x.get()] { for (size_t j; (j = next++) < v.size();) won[j] = wins(g, Board::from(v[j])); });
        for (auto& x : th) x.join();
        spare(v, won);
        size_t c = 0; for (size_t j = 0; j < v.size(); j++) if (won[j]) { leaf(v[j], won[j]); c++; }
        cout << "  coupe : " << c << " gagnantes sur " << v.size() << " passees en revue, fermees par le prouveur " << spared << endl; if (c) settle();
    }
    double t0 = now(), told = t0, saved = t0; u64 n = 0, done = 0, asked = 0; int ret = 0;
    // Début d'étape : avec une table commune à tous les moteurs, une longue réflexion sur la racine et sur ses réponses ouvertes sert à toute la suite.
    if (root && getenv("LAF_DEPART") && pieces(*root) >= 13 && !todo.empty()) {
        e.ask(*root, 1, 120000, o.threads, B); Move l[256], w[256]; int c = root->gen(B, l), k = 0;
        for (int i = 0; i < c; i++) {
            Board y = root->play(B, l[i]); int m = y.gen(W, w); bool ok = harmless(y) || (!m && !y.check(W));
            for (int j = 0; j < m && !ok; j++) { Board z = y.play(W, w[j]); ok = harmless(z) || base.has(z.key(B)) || over(z); }
            if (ok) continue;
            auto a = e.ask(y, 6, 20000, o.threads); k++; cout << "  depart " << name(l[i]) << " :"; for (auto& [v, x] : a) cout << " " << x << " " << v; cout << endl;
        }
        cout << "  reflexion de depart : " << k << " reponses, " << int(now() - t0) << " s" << endl; told = now();
    }
    // Option continu 1 : pas d'attente entre lots. Chaque fil a son moteur, prend une position, la traite de bout en bout, puis passe à la suivante.
    // mu protège leaves, todo, base, banned, fine et les fichiers. db accepte les ajouts simultanés mais ne change de taille, comme pour
    // la mise au net et l'écriture de .front, que lorsque tous les fils sont rentrés (join).
    // Après un bannissement, la mise au net attend au plus o.calm secondes : d'ici là, ce qui s'appuyait dessus paraît couvert, puis redevient ouvert.
    if (o.flow) {
        mutex mu; condition_variable cv; unordered_set<Key, KeyHash> busy; long turns = 0; bool any = false, dead = false; double since = 0, idle = 0;
        while (!todo.empty() && !dead) {
            if (now() - t0 > o.guide) { ret = 1; break; }
            bool halt = false;                               // plus de nouvelle position : les fils finissent la leur et rentrent
            auto must = [&] { return halt || dead || db.full || now() - t0 > o.guide || now() - saved > 600 || (any && now() - since > o.calm); };
            auto usable = [&](const Key& k) { return leaves.count(k) && !base.has(k) && !busy.count(k) && !banned.count(k); };
            auto pick = [&](Key& k) {                        // sous mu
                if (++turns % 3 == 0) {                      // une position sur trois a 10 pièces ou plus, les moins grosses d'abord
                    int best = INT_MAX; for (auto& x : leaves) {
                        Board b = Board::from(x.first); int p = pieces(b); if (p < 10 || 100 * p >= best || !usable(x.first)) continue;
                        int c = 100 * p + uncovered(db, b); if (c < best) { best = c; k = x.first; } }
                    if (best < INT_MAX) return true;
                }
                while (!todo.empty()) { k = todo.top().second; todo.pop(); if (usable(k)) return true; }
                return false;
            };
            auto work = [&](int i) {
                Engine* g = team[i].get(); unique_lock<mutex> lk(mu);
                auto free1 = [&](const Board& y) {
                    Move w[256]; int c = y.gen(W, w); bool ok = harmless(y) || (!c && !y.check(W));
                    for (int j = 0; j < c && !ok; j++) { Board z = y.play(W, w[j]); ok = harmless(z) || db.has(z.key(B)) || over(z); }
                    return ok;
                };
                auto proof = [&](const Board& b, int secs, int slice) {
                    Opt q = o; q.quiet = true; q.threads = 1; q.seconds = secs; q.slice = slice; q.seed = (int(now() * 1000) & 0xffffff) + 7919 * i; u64 c = 0;
                    if (uncovered(db, b)) split(db, tt, q, b, c, {}, nullptr, nullptr);
                    return c;
                };
                for (;;) {
                    Key k{};
                    for (;;) {
                        if (must()) { halt = true; cv.notify_all(); return; }
                        if (pick(k)) break;
                        if (busy.empty()) { halt = true; cv.notify_all(); return; }
                        double t = now(); cv.wait_for(lk, chrono::milliseconds(500)); idle += now() - t;
                    }
                    busy.insert(k); lk.unlock();
                    Board b = Board::from(k); int big = pieces(b), won = wins(g, b); bool bad = false; u64 c = 0; string why;
                    if (won) { c += proof(b, 1, 1); }
                    else if (material(b, B) > material(b, W)) {
                        auto a = g->ask(b, 1, 2 * o.think, 1, B);
                        if (!a.empty() && a[0].first >= 70) { a = g->ask(b, 1, 10 * o.think, 1, B); bad = !a.empty() && a[0].first >= 70; }
                    }
                    if (!won && !bad) c += proof(b, big <= 10 ? max(o.seconds, 30) : o.seconds, big <= 10 ? max(o.slice, 3) : o.slice);
                    // Table pleine : le prouveur a été coupé avant l'heure, la position sera reprise.
                    if (!won && !bad && !db.full && uncovered(db, b)) {
                        if (big >= 10) g->ask(b, 1, big >= 13 ? 60000 : big >= 12 ? 30000 : 5000, 1, B);
                        Move l[256]; int m = b.gen(B, l);
                        for (int j = 0; j < m && !bad; j++) {
                            Board y = b.play(B, l[j]); if (free1(y)) continue;
                            Move w[256]; int cw = y.gen(W, w), best = INT_MAX; Key to{}; vector<pair<int, string>> tips; u64 count = 0; vector<Key> gain;
                            for (int again = 0; again < 2 && best == INT_MAX; again++) {   // avant de bannir, une réflexion bien plus longue
                                tips = again ? g->ask(y, 2 * o.branch, (pieces(y) >= 8 ? 30 : 8) * o.think, 1) : big >= 13 ? g->ask(y, 10, 10 * o.think, 1) : g->ask(y, big < 10 && y.men() <= 9 ? 2 * o.branch : o.branch, o.think, 1);
                                count++; lock_guard<mutex> h(mu);
                                for (auto& [score, s] : tips) for (int q = 0; q < cw; q++) if (score >= -40 && name(w[q]) == s) {
                                    Board z = y.play(W, w[q]); Key x = z.key(B); if (banned.count(x)) continue;
                                    if (barred(x)) { if (score < 150 && uncovered(db, z)) continue; fine.insert(x); gain.push_back(x); }
                                    int cost = 3 * uncovered(db, z) + 4 * pieces(z) - min(score, 300) / (score >= 150 ? 20 : 100) + max(0, -score) / 3 + 6 * max(0, material(z, B) - material(z, W)) - simplify(y, z) - (o.cut && score >= o.cut ? 2000 : 0) + behind(z, tips.front().first, score);
                                    if (cost < best) { best = cost; to = x; }
                                }
                                for (auto& x : gain) ofstream(out + ".gains", ios::app) << Board::from(x).fen(B) << "\n";
                                gain.clear();
                                if (best < INT_MAX && !free1(y)) { db.add(to); leaves[to] = 0; push(to); cv.notify_one(); }
                            }
                            { lock_guard<mutex> h(mu); asked += count; }
                            if (best == INT_MAX && !free1(y)) { bad = true; why = "sans issue (" + to_string(tips.empty() ? -9999 : tips[0].first) + ") " + y.fen(W); }
                        }
                    }
                    lk.lock(); busy.erase(k); n += c; cv.notify_all();
                    if (won && uncovered(db, b)) {
                        base.add(k); if (base.full) base.fit(base.bits + 1);
                        db.add(k); leaves[k] = won; cuts++; ofstream(out + ".coupes", ios::app) << "F " << b.fen(B) << " ; " << won << "\n"; done++;
                    } else if (bad) {
                        if (!why.empty()) cout << why << endl;
                        if (root && k == root->key(B)) { cout << "racine sans issue" << endl; dead = true; continue; }
                        ofstream(out + ".bannies", ios::app) << b.fen(B) << "\n"; cout << "bannie " << b.fen(B) << endl; banned.insert(k); if (!any) { any = true; since = now(); }
                    } else if (uncovered(db, b)) push(k); else { if (won) spared++; leaves.erase(k); done++; }
                    if (now() - told > 60) { told = now(); map<int, int> by; for (auto& x : leaves) if (!base.has(x.first)) by[pieces(Board::from(x.first))]++;
                        cout << int(told - t0) << " s : traitees " << done << ", ouvertes " << leaves.size() << ", conseils " << asked << ", coupes " << cuts << ", evitees " << spared << ", table " << db.n[B] << ", noeuds " << n << ", par pieces"; for (auto& [p, c] : by) cout << " " << p << ":" << c; cout << endl; }
                }
            };
            vector<double> back(team.size()); vector<thread> th; for (size_t i = 0; i < team.size(); i++) th.emplace_back([&, i] { work(int(i)); back[i] = now(); });
            for (auto& x : th) x.join();
            for (double x : back) idle += now() - x;
            if (dead) { keep(); return 2; }
            if (db.full) db.fit(db.bits + 1);
            if (any) { any = false; settle(); }
            if (now() - saved > 600) { settle(); keep(); saved = now(); }
        }
        cout << "  continu : attente sans travail " << idle << " s cumulees" << endl;
    }
    long turn = 0;
    while (!o.flow && !todo.empty()) {
        if (now() - t0 > o.guide) { ret = 1; break; }
        // Un lot de positions : le prouveur d'abord, puis tous les avis demandés ensemble, un moteur à un fil par question.
        struct Ask { size_t at; Board y; vector<pair<int, string>> tips, more; }; vector<Key> lot; vector<Ask> asks;
        // Un lot sur trois va aux positions de 10 pièces et plus, les moins grosses d'abord : sinon les petites finales occupent tout le temps.
        if (++turn % 3 == 0) {
            vector<pair<int, Key>> mid; for (auto& x : leaves) if (!base.has(x.first)) { Board b = Board::from(x.first); if (pieces(b) >= 10) mid.push_back({100 * pieces(b) + uncovered(db, b), x.first}); }
            size_t m = min(mid.size(), team.size()); partial_sort(mid.begin(), mid.begin() + long(m), mid.end(), [](auto& p, auto& q) { return p.first < q.first; });
            for (size_t i = 0; i < m; i++) lot.push_back(mid[i].second);
        }
        while (!todo.empty() && lot.size() < team.size()) { Key k = todo.top().second; todo.pop(); if (leaves.count(k) && !base.has(k) && find(lot.begin(), lot.end(), k) == lot.end()) lot.push_back(k); }
        auto free1 = [&](const Board& y) {
            Move w[256]; int c = y.gen(W, w); bool ok = harmless(y) || (!c && !y.check(W));
            for (int i = 0; i < c && !ok; i++) { Board z = y.play(W, w[i]); ok = harmless(z) || db.has(z.key(B)) || over(z); }
            return ok;
        };
        // Les Blancs ont moins de matériel : le moteur juge d'abord la position elle-même, trait aux Noirs. Perdue, elle est bannie sans étude.
        vector<char> bad(lot.size()); vector<int> won(lot.size());
        { atomic<size_t> next{0}; vector<thread> th;
          for (auto& x : team) th.emplace_back([&, g = x.get()] { for (size_t j; (j = next++) < lot.size();) {
              Board b = Board::from(lot[j]); int note = INT_MIN; if ((won[j] = wins(g, b, &note))) { bad[j] = 2; continue; }
              // Règle miroir : un point ou plus pour les Noirs, confirmé par une réflexion plus longue, et on essaie un autre coup blanc plus haut.
              // Le matériel ne suffit pas à l'exclure : des positions à matériel égal sont nettement perdues. 0,70 suffit si les Noirs ont plus de matériel.
              int limit = material(b, B) > material(b, W) ? 70 : 100;
              if (note == INT_MIN) { auto a = g->ask(b, 1, 2 * o.think, 1, B); if (!a.empty()) note = a[0].first; }
              if (note < limit) continue;
              auto a = g->ask(b, 1, 10 * o.think, 1, B); if (!a.empty() && a[0].first >= limit) bad[j] = 1; } });
          for (auto& x : th) x.join(); }
        spare(lot, won);
        for (size_t j = 0; j < lot.size(); j++) if (won[j]) leaf(lot[j], won[j]); else if (bad[j] == 2) bad[j] = 0;
        // Le prouveur travaille sur tout le lot à la fois, un fil par position.
        { atomic<size_t> next{0}; vector<thread> th; atomic<u64> sum{0};
          for (size_t i = 0; i < team.size(); i++) th.emplace_back([&, i] { for (size_t j; (j = next++) < lot.size();) {
              Board b = Board::from(lot[j]); if (bad[j] || !uncovered(db, b)) continue;
              Opt q = o; q.quiet = true; q.threads = 1; q.seed = (int(now() * 1000) & 0xffffff) + 7919 * int(i); u64 c = 0;
              // Finale : insister coûte moins que d'ouvrir. En 30 s, près de la moitié des finales bloquées se prouvent sans supposition.
              if (pieces(b) <= 10) { q.seconds = max(q.seconds, 30); q.slice = max(q.slice, 3); }
              split(db, tt, q, b, c, {}, nullptr, nullptr); sum += c; } });
          for (auto& x : th) x.join();
          n += sum; if (db.full) db.fit(db.bits + 1); }
        for (size_t j = 0; j < lot.size(); j++) {
            Board b = Board::from(lot[j]); if (bad[j] || !uncovered(db, b)) continue;
            Move l[256]; int c = b.gen(B, l); for (int i = 0; i < c; i++) { Board y = b.play(B, l[i]); if (!free1(y)) asks.push_back({j, y, {}, {}}); }
        }
        { atomic<size_t> next{0}; vector<thread> th;
          // Position chargée : un même moteur y réfléchit longuement, puis répond à toutes ses questions avec sa table déjà remplie.
          auto loaded = [&](size_t j) { return pieces(Board::from(lot[j])) >= 10; };
          for (auto& x : team) th.emplace_back([&, g = x.get()] { for (size_t j; (j = next++) < lot.size();) {
              if (!loaded(j) || none_of(asks.begin(), asks.end(), [&](const Ask& a) { return a.at == j; })) continue;
              Board b = Board::from(lot[j]); int big = pieces(b);
              g->ask(b, 1, big >= 13 ? 60000 : big >= 12 ? 30000 : 5000, 1, B);
              for (auto& a : asks) if (a.at == j) a.tips = big >= 13 ? g->ask(a.y, 10, 10 * o.think, 1) : g->ask(a.y, o.branch, o.think, 1); } });   // en haut de l'arbre, un bon choix évite des milliers de positions
          for (auto& x : th) x.join();
          th.clear(); next = 0;
          for (auto& x : team) th.emplace_back([&, g = x.get()] { for (size_t i; (i = next++) < asks.size();) if (!loaded(asks[i].at)) asks[i].tips = g->ask(asks[i].y, asks[i].y.men() <= 9 ? 2 * o.branch : o.branch, o.think, 1); });
          for (auto& x : th) x.join(); }
        asked += asks.size();
        // Questions dont aucun conseil n'est jouable : la longue réflexion d'avant rejet se fait en parallèle, un moteur à un fil par question.
        { vector<size_t> late;
          for (size_t i = 0; i < asks.size(); i++) {
              const Board& y = asks[i].y; if (bad[asks[i].at] || free1(y)) continue;
              Move w[256]; int c = y.gen(W, w); bool ok = false;
              for (auto& [score, m] : asks[i].tips) for (int q = 0; q < c && !ok; q++) if (score >= -40 && name(w[q]) == m) {
                  Board z = y.play(W, w[q]); Key k = z.key(B); ok = !barred(k) || !(banned.count(k) || (score < 150 && uncovered(db, z)));
              }
              if (!ok) late.push_back(i);
          }
          atomic<size_t> next{0}; vector<thread> th;
          for (auto& x : team) th.emplace_back([&, g = x.get()] { for (size_t j; (j = next++) < late.size();) { Ask& a = asks[late[j]]; a.more = g->ask(a.y, 2 * o.branch, (pieces(a.y) >= 8 ? 30 : 8) * o.think, 1); } });
          for (auto& x : th) x.join();
          asked += late.size(); }
        for (auto& x : asks) {
            const Board& y = x.y; if (bad[x.at] || free1(y)) continue;
            Move w[256]; int c = y.gen(W, w), best = INT_MAX; Key pick{};
            for (int again = 0; again < 2 && best == INT_MAX; again++) {          // avant de bannir, une réflexion bien plus longue
                if (again && !x.more.empty()) x.tips = x.more; else if (again) { x.tips = e.ask(y, o.branch, (pieces(y) >= 8 ? 30 : 8) * o.think, o.threads); asked++; }  // rayer une position chargée coûte cher
                for (auto& [score, m] : x.tips) for (int i = 0; i < c; i++) if (score >= -40 && name(w[i]) == m) {
                    Board z = y.play(W, w[i]); Key k = z.key(B); if (barred(k)) {
                        if (banned.count(k) || (score < 150 && uncovered(db, z))) continue;
                        fine.insert(k); ofstream(out + ".gains", ios::app) << z.fen(B) << "\n";
                    }
                    int cost = 3 * uncovered(db, z) + 4 * pieces(z) - min(score, 300) / (score >= 150 ? 20 : 100) + max(0, -score) / 3 + 6 * max(0, material(z, B) - material(z, W)) - simplify(y, z) - (o.cut && score >= o.cut ? 2000 : 0) + behind(z, x.tips.front().first, score);
                    if (cost < best) { best = cost; pick = k; }
                }
            }
            if (best == INT_MAX) { cout << "sans issue (" << (x.tips.empty() ? -9999 : x.tips[0].first) << ") " << y.fen(W) << endl; bad[x.at] = 1; continue; }
            db.add(pick); if (db.full) db.fit(db.bits + 1);
            leaves[pick] = 0; push(pick);
        }
        bool any = false;
        for (size_t j = 0; j < lot.size(); j++) {
            Board b = Board::from(lot[j]);
            if (bad[j] == 2) { done++; continue; }
            if (bad[j]) {
                if (root && lot[j] == root->key(B)) { cout << "racine sans issue" << endl; keep(); return 2; }
                ofstream(out + ".bannies", ios::app) << b.fen(B) << "\n"; cout << "bannie " << b.fen(B) << endl; banned.insert(lot[j]); any = true;
            } else if (uncovered(db, b)) push(lot[j]); else { leaves.erase(lot[j]); done++; }
        }
        // SORTIE.ajouts : positions prouvées ailleurs pendant ce temps ; lues ici, quand aucun fil ne cherche, puis versées aux acquis.
        if (const string g = out + ".ajouts"; ifstream(g).good()) {
            size_t c = 0; { ifstream f(g); ofstream a(out + ".acquis", ios::app);
                while (getline(f, l)) if (l.size() > 9 && l[0] == 'P') { Key k = Board::parse(l.substr(2), sd).key(B); if (!base.add(k)) continue;
                    c++; sure++; a << "P " << Board::from(k).fen(B) << "\n"; if (nearby.on()) nearby.add(k); leaves.erase(k); if (base.full) base.fit(base.bits + 1); db.add(k); if (db.full) db.fit(db.bits + 1); } }
            remove(g.c_str()); cout << "ajouts : " << c << " positions prouvees ailleurs" << endl; settle(); any = false; keep(); saved = now();
        }
        if (any) settle();
        if (now() - told > 60) { told = now(); map<int, int> by; for (auto& x : leaves) if (!base.has(x.first)) by[pieces(Board::from(x.first))]++;
            cout << int(told - t0) << " s : traitees " << done << ", ouvertes " << leaves.size() << ", conseils " << asked << ", coupes " << cuts << ", evitees " << spared << ", table " << db.n[B] << ", par pieces"; for (auto& [p, c] : by) cout << " " << p << ":" << c; cout << endl; }
        if (now() - saved > 600) { settle(); keep(); saved = now(); }
    }
    keep(); cout << (ret ? ret == 3 ? "a reprendre" : "arret" : "FRONT FERME") << " traitees " << done << " ouvertes " << leaves.size() << " noeuds " << n << " secondes " << now() - t0 << endl;
    return ret;
}
static u64 perft(const Board& b, int u, int d) {
    Move l[256]; int n = b.gen(u, l); if (d == 1) return n;
    u64 t = 0; for (int i = 0; i < n; i++) t += perft(b.play(u, l[i]), !u, d - 1); return t;
}
int ancien_main(int c, char** v) {
    try {
        init();
        string op = c > 1 ? v[1] : "";
        auto rest = [&](int i) { string s; for (; i < c; i++) s += (s.empty() ? "" : " ") + string(v[i]); return s; };
        if (op == "perft") { int s; Board b = Board::parse(rest(3), s); for (int d = 1; d <= atoi(v[2]); d++) cout << d << " " << perft(b, s, d) << endl; return 0; }
        if (op == "cles") {                             // chaque position relue doit redonner la même clé et la même FEN
            ifstream f(v[2]); string l; u64 n = 0, bad = 0;
            while (getline(f, l)) if (l.size() > 2) { int sd; Board b = Board::parse(l.substr(2), sd); for (int u = 0; u < 2; u++) { Key k = b.raw(u); n++; bad += Board::from(k).fen(k.side()) != b.fen(u) || !(Board::from(b.key(u)).key(u) == b.key(u)); } }
            cout << n << " cles, " << bad << " erreurs, " << sizeof(Key) << " octets" << endl; return bad != 0;
        }
        if (c < 3) { cerr << "voir l'en-tete de prouveur.cpp" << endl; return 2; }
        Opt o; string out = v[2];
        for (int i = 3; i + 1 < c; i += 2) {
            string k = v[i], x = v[i + 1];
            if (k == "fen") { o.fen = rest(i + 1); break; }
            else if (k == "fils") o.threads = stoi(x); else if (k == "secondes") o.seconds = stoi(x);
            else if (k == "bits") o.bits = stoi(x); else if (k == "tt") o.tt = stoi(x); else if (k == "prof") o.depth = stoi(x);
            else if (k == "perte") o.loss = stoi(x); else if (k == "poids") o.heavy = stoi(x);
            else if (k == "passes") o.passes = stoi(x); else if (k == "noeuds") o.nodes = stoull(x);
            else if (k == "proximite") o.near = stoi(x); else if (k == "continu") o.flow = stoi(x); else if (k == "calme") o.calm = stod(x); else if (k == "positions") o.chain = x; else if (k == "tranche") o.slice = stoi(x); else if (k == "varie") o.vary = stoi(x); else if (k == "graine") o.seed = stoi(x); else if (k == "garde") o.keep = stoi(x); else if (k == "menage") o.clean = stoi(x); else if (k == "moteur") o.engine = x; else if (k == "feuille") o.leaf = stoi(x); else if (k == "guide") o.guide = stoi(x); else if (k == "largeur") o.branch = stoi(x); else if (k == "coupe") o.cut = stoi(x); else if (k == "hash") o.hash = stoi(x); else if (k == "prelude") o.prelude = stoi(x); else if (k == "ouvertes") o.wide = stoi(x); else if (k == "part") o.slot = stod(x); else if (k == "etages") o.levels = stoi(x); else if (k == "reflexion") o.think = stoi(x); else if (k == "debut") o.from = stoi(x); else if (k == "lemme") o.lemma.push_back(x); else if (k == "entree") o.in.push_back(x);
            else throw runtime_error("option " + k);
        }
        int side = 1; Board root{}; if (!o.fen.empty()) root = Board::parse(o.fen, side);
        leavesAllowed = o.cut > 0 || op == "verifie";   // le front part toujours d'une base prouvée
        if (op == "verifie") { Store s(20); load(s, out); return !verify(s, keysOf(out), o.fen.empty() ? nullptr : &root); }
        Store db(20);
        for (auto& f : o.lemma) cout << "lemme " << f << " : " << load(db, f) << endl;
        for (auto& f : o.in) cout << "entree " << f << " : " << load(db, f) << endl;
        auto finish = [&](const Index& p) {
            save(p, out); Store s(20); for (auto& k : p.key) { s.add(k); if (s.full) s.fit(s.bits + 1); }
            cout << "oracle " << p.size() << endl; return !verify(s, p.key, side == B ? &root : nullptr);
        };
        if (op == "reduit") {
            Index p = reduce(db, {root.key(side)}, o.passes, true); return finish(p);
        }
        if (o.near) { double t = now(); nearby.open(); db.each([&](const Key& k) { if (k.side() == B) nearby.add(k); }); cout << "proximite : compteurs remplis en " << now() - t << " s" << endl; }
        Work tt(o.tt);
        Roots kept;
        auto run = [&](const Board& b, int sd, const string& label) {
            u64 nodes = 0; double t = now(); int r;
            if (sd == B && o.slice) r = split(db, tt, o, b, nodes, kept); else r = prove(db, tt, o, b, sd, nodes, kept);
            cout << label << (r == 1 ? " PROUVE" : r == 0 ? " refute" : " non resolu") << " noeuds " << nodes << " secondes " << now() - t
                 << " prouvees N " << db.n[B] << " B " << db.n[W] << " table 2^" << db.bits << " memoire " << resident() << " Go" << endl;
            return r;
        };
        if (op == "prouve") {
            if (run(root, side, root.fen(side)) != 1) return 1;
            return finish(reduce(db, {root.key(side)}, o.passes, false));
        }
        if (op == "guide") {                           // guide SORTIE moteur CHEMIN secondes (par essai) noeuds (duree totale, s) fen FEN
            Engine e(o.engine, o.hash); Loan loan; u64 n = 0; double t = now(), total = o.nodes == ~0ULL ? 1800 : double(o.nodes);
            Opt q = o; q.nodes = ~0ULL; q.wide = 99; q.out = out; lastDump = now(); bool ok = guided(db, tt, q, e, root, loan, n, t + total) == INT_MAX;
            cout << (ok ? "PROUVE" : "non resolu") << " noeuds " << n << " secondes " << now() - t << " prouvees " << db.n[B] << endl;
            dump(db, out); return !ok;
        }
        if (op == "front") { Engine e(o.engine, o.hash); return front(db, tt, o, e, side == B && !o.fen.empty() ? &root : nullptr, out); }
        if (op == "coups") {
            Move l[256]; int n = root.gen(B, l), good = 0;
            for (int i = 0; i < n; i++) good += run(root.play(B, l[i]), W, name(l[i])) == 1;
            cout << good << " coups noirs prouves sur " << n << endl;
            dump(db, out);
            return good != n;
        }
        if (op == "lot") {                             // lot SORTIE ... positions FICHIER : chaque position à son tour, sans s'arrêter aux échecs
            // Un bit par case marque ce qui était déjà là : une copie de la table prendrait plusieurs Go. Si la table a changé de taille, tout est écrit.
            if (db.size() > db.mask / 2) db.fit(db.bits + 1);
            const int size0 = db.bits; vector<bool> seen(db.mask + 1); for (u64 q = 0; q <= db.mask; q++) if (db.t[q].b & Key::USED) seen[q] = true;
            auto fresh = [&] { { ofstream g(out + ".tmp"); for (u64 q = 0; q <= db.mask; q++) if ((db.t[q].b & Key::USED) && db.t[q].side() == B && (db.bits != size0 || !seen[q])) put(g, db.t[q]); } rename((out + ".tmp").c_str(), out.c_str()); };
            ifstream f(o.chain); string l; int i = 0, ok = 0;
            while (getline(f, l)) { if (l.empty()) continue; int sd; Board b = Board::parse(l, sd); ok += run(b, sd, to_string(++i) + " " + l) == 1; if (i % 5 == 0) fresh(); }
            fresh(); cout << "lot : " << ok << " prouvees sur " << i << endl; return 0;
        }
        if (op == "chaine") {                          // chaine PREFIXE ... positions FICHIER
            unique_ptr<Engine> adviser; if (!o.engine.empty()) adviser.reset(new Engine(o.engine, o.hash));
            ifstream f(o.chain); string l; int i = 0;
            while (getline(f, l)) {
                if (l.empty()) continue;
                int sd; Board b = Board::parse(l, sd); if (++i < o.from) continue;
                int got = run(b, sd, to_string(i) + " " + l);
                if (got < 0 && adviser && sd == B) {         // le prouveur seul bloque : AlamosFish conseille
                    dump(db, out); Opt q = o; q.seconds = o.leaf; q.slice = max(1, o.leaf / 4); u64 n = 0; double t = now(), end = t + o.guide;
                    // Chaque passage repart de tout ce qui vient d'être prouvé.
                    q.wide = o.wide; q.out = out; lastDump = now();
                    do { cout << i << " passage guide, largeur " << q.wide << endl; Loan loan; got = guided(db, tt, q, *adviser, b, loan, n, end) == INT_MAX ? 1 : -1; dump(db, out); q.wide += 4; q.slot *= 1.5; q.tries++; q.seconds += o.cut ? 1 : 5; } while (got < 0 && now() < end);
                    cout << i << (got == 1 ? " PROUVE avec conseils" : " non resolu") << " noeuds " << n << " secondes " << now() - t << " prouvees N " << db.n[B] << endl;
                }
                if (got != 1) { dump(db, out); break; }
                double t0 = now(); Index p = reduce(db, {b.key(sd)}, o.passes, false);
                string file = out + "-" + (i < 10 ? "0" : "") + to_string(i) + ".set"; save(p, file);
                kept = {b.key(sd)}; size_t size = p.size(); { Index none; swap(p, none); }
                malloc_trim(0);
                size_t cut = 0; if (o.cut) { ifstream g(file); string x; while (getline(g, x)) cut += x[0] == 'F'; cout << "    feuilles a finir : " << cut << " dans l'oracle, " << leaves.size() << " en tout" << endl; }
                cout << "    reduit a " << size << " en " << now() - t0 << " s, memoire " << resident() << " Go" << endl;
                dump(db, out);
                if (db.bits >= o.bits && db.size() > (db.mask + 1) / 100 * o.clean) clean(db, kept, o);
            }
            return 0;
        }
        throw runtime_error("operation " + op);
    } catch (exception& e) { cerr << "ERREUR " << e.what() << endl; return 1; }
}

// utile SORTIE TOUT.set SURES.set FEN : depuis FEN (trait aux Noirs), un coup blanc par réponse, en s'arrêtant sur les positions sûres (prouvées sans condition).
// Écrit les positions suivies (P) et les feuilles F utilisées, avec le nombre de fois où elles servent.
int main(int c, char** v) {
    try {
        init(); leavesAllowed = true; int sd; string fen; for (int i = 4; i < c; i++) fen += string(i > 4 ? " " : "") + v[i];
        Board root = Board::parse(fen, sd); if (sd != B) throw runtime_error("trait aux Noirs attendu");
        Store su(20); cout << "sures " << load(su, v[3]) << endl; if (!leaves.empty()) throw runtime_error("les sures contiennent des F");
        Store db(20); cout << "tout " << load(db, v[2]) << ", feuilles " << leaves.size() << endl;
        Store seen(20); vector<Key> todo; unordered_map<Key, u64, KeyHash> used; u64 done = 0, holes = 0, stop = 0; double t = now();
        ofstream out(v[1]);
        auto good = [&](const Board& z, const Key& k) { return harmless(z) || !z.any(B) || su.has(k) || seen.has(k); };
        auto take = [&](const Key& k) { seen.add(k); if (seen.full) seen.fit(seen.bits + 1); if (leaves.count(k)) used[k]++; else todo.push_back(k); };
        if (!db.has(root.key(B))) throw runtime_error("racine absente"); take(root.key(B));
        while (!todo.empty()) {
            Key at = todo.back(); todo.pop_back(); Board b = Board::from(at); out << "P " << b.fen(B) << "\n";
            if (++done % 1000000 == 0) cout << done << " suivies, " << todo.size() << " en attente, " << used.size() << " F, " << now() - t << " s" << endl;
            Move l[256], w[256]; int n = b.gen(B, l);
            for (int i = 0; i < n; i++) {
                Board y = b.play(B, l[i]); if (harmless(y)) continue;
                int m = y.gen(W, w); if (!m) { if (y.check(W)) { holes++; cout << "mat " << y.fen(W) << endl; } continue; }
                bool free = false; double cost = 1e300; Key pk{};
                for (int j = 0; j < m && !free; j++) { Board z = y.play(W, w[j]); Key k = z.key(B); if (good(z, k)) { free = true; if (auto u = used.find(k); u != used.end()) u->second++; } }
                if (free) { stop++; continue; }
                for (int j = 0; j < m; j++) {
                    Board z = y.play(W, w[j]); Key k = z.key(B); if (!db.has(k)) continue;
                    double x = 20 * cnt(z.c[B]);
                    if (leaves.count(k)) x += 1e6;
                    else { Move r[256], q[256]; int nr = z.gen(B, r); for (int a = 0; a < nr; a++) { Board o = z.play(B, r[a]); if (harmless(o)) continue; int nq = o.gen(W, q); bool cov = false; for (int e = 0; e < nq && !cov; e++) { Board g = o.play(W, q[e]); cov = good(g, g.key(B)); } x += cov ? 2 : 100; } }
                    if (x < cost) { cost = x; pk = k; }
                }
                if (cost == 1e300) { holes++; if (holes < 10) cout << "trou " << y.fen(W) << endl; continue; }
                take(pk);
            }
        }
        for (auto& u : used) out << "F " << Board::from(u.first).fen(B) << " ; " << leaves[u.first] << " ; " << u.second << "\n";
        cout << "fini : " << done << " positions suivies, " << used.size() << " F utiles sur " << leaves.size() << ", " << holes << " trous, " << now() - t << " s" << endl;
        return holes != 0;
    } catch (exception& e) { cerr << "erreur : " << e.what() << endl; return 2; }
}
