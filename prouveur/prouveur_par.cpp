// Prouve que les Blancs ne perdent pas, sans évaluation acceptée comme preuve, puis réduit l'oracle.
// Recherche en profondeur guidée par des nombres de preuve ; un cycle n'est admis que fermé.
//   prouveur perft N FEN
//   prouveur prouve SORTIE.set [option valeur]... fen FEN     options : fils secondes lemme noeuds bits
//   prouveur coups  PREFIXE   [option valeur]... fen FEN       un oracle par coup noir
//   prouveur chaine PREFIXE   [option valeur]... positions FICHIER   une position apres l'autre, en gardant tout
//   prouveur reduit SORTIE.set [passes N] entree A.set [entree B.set]... fen FEN
//   prouveur verifie A.set [fen FEN]
//   prouveur cles A.set                                        contrôle du codage des positions
// Mémoire : bits N (table de 2^N cases au plus, 16 octets par case ; elle grandit selon le besoin),
//   menage P (nettoyage au-delà de P % quand la table ne peut plus grandir), garde N (finales de N pièces ou moins).
#include "echecs.h"
#include <atomic>
#include <chrono>
#include <cmath>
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
#include <condition_variable>
#include <memory>
#include <thread>
#include <mutex>
#include <pthread.h>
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
// Barrière : les chercheurs sont « dedans » ; alone() les suspend tous (en quelques ms, à un point où la
// table est fermée) pour agrandir la table ou la photographier, sans perdre leur recherche.
struct Gate {
    mutex m; condition_variable cv; atomic<bool> want{false}; int in = 0;
    void enter() { unique_lock l(m); cv.wait(l, [&] { return !want; }); in++; }
    void leave() { { lock_guard l(m); in--; } cv.notify_all(); }
    void poll() { if (want.load(memory_order_relaxed)) { leave(); enter(); } }
    template <class F> void alone(F f) {
        unique_lock l(m); cv.wait(l, [&] { return !want; }); want = true; cv.wait(l, [&] { return !in; });
        l.unlock(); f(); l.lock(); want = false; l.unlock(); cv.notify_all();
    }
};
static Gate gate;
struct Inside { Inside() { gate.enter(); } ~Inside() { gate.leave(); } };
static mutex sayLock;
struct Say {                                            // une ligne entière à la fois, avec le numéro du groupe
    ostringstream s; explicit Say(const string& tag) { s << tag; }
    ~Say() { lock_guard g(sayLock); cout << s.str() << flush; }
    template <class T> Say& operator<<(const T& x) { s << x; return *this; }
};
// Positions prouvées, clés exactes, partagées entre les fils. La table commence petite ; elle ne change
// de taille (fit) que lorsqu'aucun fil ne cherche.
struct Store {
    static constexpr u64 BUSY = 1;                      // jamais une clé : le bit de présence manque
    u64 mask = 0; Key* t = nullptr; atomic<int> bits{0}; atomic<u64> n[2]{}; atomic<bool> full{false};
    explicit Store(int b) { open(b); }
    ~Store() { munmap((void*)t, (mask + 1) * sizeof(Key)); }
    Store(const Store&) = delete;
    void open(int b) { bits = b; mask = (1ULL << b) - 1; t = reserve_<Key>(mask + 1); n[0] = n[1] = 0; full = false; }
    u64 size() const { return n[0] + n[1]; }
    bool has(const Key& k) const {
        for (u64 i = k.hash() & mask;; i = (i + 1) & mask) {
            u64 b = __atomic_load_n(&t[i].b, __ATOMIC_ACQUIRE);
            if (!b) return false;
            if (b == k.b && t[i].a == k.a) return true;
        }
    }
    bool add(const Key& k) {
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
    template <class F> void each(F f) const { for (u64 i = 0; i <= mask; i++) if (__atomic_load_n(&t[i].b, __ATOMIC_ACQUIRE) & Key::USED) f(t[i]); }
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
static void grow(Store& db, int most) { if (db.full && db.bits < most) gate.alone([&] { if (db.full && db.bits < most) db.fit(db.bits + 1); }); }
static double resident() { ifstream f("/proc/self/statm"); u64 a = 0, b = 0; f >> a >> b; return b * 4096.0 / 1e9; }
// Mémoire de travail commune à tous les fils : seulement des estimations, jamais une preuve.
struct Work {
    struct Slot { u64 h, v; };                          // v : p 24 bits, d 24 bits, effort 16 bits
    u64 mask; Slot* t; u64 salt = 0, gen = 0;
    explicit Work(int bits) : mask((1ULL << bits) - 1), t(reserve_<Slot>(mask + 1)) {}
    ~Work() { munmap((void*)t, (mask + 1) * sizeof(Slot)); }
    Work(const Work&) = delete;
    static u64 pack(PN v, u64 effort) {
        u64 e = 0; while (effort) { effort >>= 1; e++; }
        return u64(min(v.p, (1u << 24) - 1)) | u64(min(v.d, (1u << 24) - 1)) << 24 | e << 48;
    }
    // Les deux mots sont liés par un ou exclusif : une écriture croisée rend l'entrée illisible, pas fausse.
    // Oublier tout sans rien effacer : les anciennes entrées deviennent illisibles et partent les premières.
    void fresh() { gen++; u64 z = gen * 0x9e3779b97f4a7c15ULL; z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9ULL; salt = z ^ z >> 27; }
    bool get(u64 h, PN& v) const {
        h ^= salt;
        for (u64 i = 0; i < 4; i++) {
            const Slot& s = t[(h & mask & ~3ULL) + i];
            u64 x = __atomic_load_n(&s.v, __ATOMIC_RELAXED), y = __atomic_load_n(&s.h, __ATOMIC_RELAXED);
            if ((x ^ y) == h && x) { v = {PN32(x & 0xffffff), PN32(x >> 24 & 0xffffff)}; if (!v.d) v.p = INF; return true; }
        }
        return false;
    }
    void put(u64 h, PN v, u64 effort) {
        h ^= salt; u64 best = 0, low = ~0ULL, w = pack(v, effort) | (gen & 255) << 56;
        for (u64 i = 0; i < 4; i++) {
            u64 j = (h & mask & ~3ULL) + i, x = __atomic_load_n(&t[j].v, __ATOMIC_RELAXED), y = __atomic_load_n(&t[j].h, __ATOMIC_RELAXED);
            if ((x ^ y) == h) { best = j; break; }
            u64 age = x && (x >> 56) == (gen & 255) ? 1 + (x >> 48 & 255) : 0;
            if (age < low) { low = age; best = j; }
        }
        __atomic_store_n(&t[best].v, w, __ATOMIC_RELAXED); __atomic_store_n(&t[best].h, h ^ w, __ATOMIC_RELAXED);
    }
};
static size_t load(Store& s, const string& file) {
    ifstream f(file); if (!f) throw runtime_error("illisible : " + file);
    string l; size_t n = 0;
    while (getline(f, l)) {
        if (l.size() < 3 || l[0] != 'P') continue;
        int side; Board b = Board::parse(l.substr(2), side);
        if (!side) throw runtime_error("trait aux Blancs : " + l);
        n += s.add(b.key(B)); if (s.full) s.fit(s.bits + 1);
    }
    return n;
}
static const int val[6] = {1, 3, 5, 9, 0, 0};
static int material(const Board& b, int u) { int v = 0; for (int p = 0; p < 4; p++) v += val[p] * cnt(b.of(u, p)); return v; }

struct Opt { int threads = 4, seconds = 300, bits = 28, tt = 26, depth = 1500, loss = 3, heavy = 1, passes = 20; u64 nodes = ~0ULL; vector<string> lemma, in; string fen, chain; int wide = 3; double slot = 60; int tries = 2; string out; int hash = 1024, prelude = 30000; int leaf = 20, guide = 7200, branch = 3, levels = 4, think = 2000; string engine; int groups = 0; string tag; double until = 1e300; const atomic<bool>* halt = nullptr; vector<unique_ptr<Work>>* pool = nullptr; vector<Key>* anchors = nullptr; int from = 1, keep = 5, clean = 50, slice = 0, vary = 0, noise = 3, seed = 1; };

static bool halted(const Opt& o) { return o.halt && o.halt->load(memory_order_relaxed); }
static mutex anchorLock;

// Positions admises provisoirement par le mode guidé : celles en cours d'étude (étage i, valeur i) et celles
// qui en dépendent (valeur : le plus haut étage dont elles dépendent). Lecture seule pendant une recherche.
struct Loan {
    vector<Key> path, stack; unordered_map<Key, int, KeyHash> low;
    int need = INT_MAX;                                 // dépendance laissée par la dernière recherche
    void drop(size_t m) { while (stack.size() > m) { low.erase(stack.back()); stack.pop_back(); } }
    void add(const Key& k, int v) { auto [it, fresh] = low.emplace(k, v); if (fresh) stack.push_back(k); else it->second = min(it->second, v); }
};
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
    Prover(Store& s, Work& w, const Opt& op, int i, atomic<bool>& st) : db(s), tt(w), o(op), id(i), stop(st), end(min(op.until, now() + op.seconds)), rng(i) {}
    struct Res { PN v; int need = INT_MAX; };
    static constexpr PN YES{0, INF}, NO{INF, 0};

    void cut(size_t m, bool commit) {
        while (pend.size() > m) { if (commit) db.add(pend.back()); pendAt.erase(pend.back()); pend.pop_back(); }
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
        if (((++nodes) & 4095) == 0) {
            gate.poll();
            if (db.full && db.bits < o.bits) { gate.leave(); grow(db, o.bits); gate.enter(); }
            if (stop || halted(o) || db.full || now() > end || nodes > o.nodes) throw Stop{};
        }
        high = max(high, h);
        size_t base = pend.size(); u64 n0 = nodes;
        active.emplace(k, h);
        Res r = side ? black(b, k, h, pt, dt) : white(b, k, h, pt, dt);
        active.erase(k);
        if (r.v.p) { cut(base, false); tt.put(k.hash(), r.v.d ? r.v : NO, nodes - n0 + 1); }
        else if (r.need >= h) { cut(base, true); db.add(k); r.need = INT_MAX; }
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
            Key kz = z.key(B);
            int s = known(kz);
            if (s == INT_MAX) return {YES};
            if (s >= 0) { best = max(best, s); continue; }
            c.push_back({z, kz, {0, 0}, 0});
        }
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
        Inside in;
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
                c += (rng() % 1000) * (seed ? 0.004 : 0.0005);
                if (c < cost) { cost = c; pk = k; found = true; }
            }
            if (free) continue;
            if (!found) { cerr << "trou " << b.fen(W) << endl; return false; }
            take(pk);
        }
        return true;
    }
    void save(const string& file) { ofstream f(file); for (auto& k : in.key) f << "P " << Board::from(k).fen(B) << "\n"; }
};
static bool verify(Store& s, const vector<Key>& keys, const Board* root) {
    u64 bad = 0, replies = 0;
    if (root && !s.has(root->key(B))) { cout << "racine absente" << endl; return false; }
    for (auto& k : keys) {
        Board b = Board::from(k); Move l[256], w[256]; int n = b.gen(B, l);
        for (int i = 0; i < n; i++) {
            Board y = b.play(B, l[i]); replies++;
            if (harmless(y)) continue;
            int m = y.gen(W, w); bool ok = !m && !y.check(W);
            for (int j = 0; j < m && !ok; j++) { Board z = y.play(W, w[j]); ok = harmless(z) || !z.any(B) || s.has(z.key(B)); }
            if (!ok && bad++ < 5) cout << "NON COUVERT " << b.fen(B) << " " << name(l[i]) << endl;
        }
    }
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
static void save(const Index& x, const string& file) { ofstream f(file); for (auto& k : x.key) f << "P " << Board::from(k).fen(B) << "\n"; }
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
    { ofstream g(out + ".tmp"); db.each([&](const Key& k) { if (k.side() == B) g << "P " << Board::from(k).fen(B) << "\n"; }); }
    rename((out + ".tmp").c_str(), (out + ".prouve").c_str());
}
// Travail confié à un processus fils : il voit la table telle qu'elle est à cet instant, la recherche continue.
static vector<pid_t> kids; static pid_t dumper = 0; static mutex dumpLock;
static bool reap(size_t most) {
    bool ok = true;
    while (kids.size() > most) { int st = 0; waitpid(kids.front(), &st, 0); kids.erase(kids.begin()); if (st) { cout << "ERREUR : une reduction a echoue" << endl; ok = false; } }
    return ok;
}
template <class F> static pid_t aside(F f) {
    cout.flush(); pid_t p = fork(); if (p < 0) { f(); return 0; }
    if (!p) { int bad = 0; try { f(); } catch (exception& e) { cerr << "ERREUR " << e.what() << endl; bad = 1; } cout.flush(); _exit(bad); }
    return p;
}
static void settle() { if (dumper > 0) waitpid(dumper, nullptr, 0); dumper = 0; }
static void snapshot(Store& db, const string& out) {
    unique_lock l(dumpLock, try_to_lock); if (!l) return;
    settle(); { lock_guard g(sayLock); cout.flush(); }
    gate.alone([&] { dumper = aside([&] { dump(db, out); }); });
}
// Chaque fil prend un coup noir différent, par tranches de temps doublées à chaque tour.
static int split(Store& db, Work& tt, const Opt& o, const Board& b, u64& nodes, const Roots& kept, vector<Board>* open = nullptr, Loan* loan = nullptr) {
    struct Job { Board z; string n; bool done = false; int busy = 0; int tries = 0; int need = INT_MAX; vector<Key> pend{}; };
    vector<Job> jobs; Move l[256]; int n = b.gen(B, l);
    for (int i = 0; i < n; i++) jobs.push_back({b.play(B, l[i]), name(l[i])});
    double end = min(o.until, now() + o.seconds); auto halt = [&] { return halted(o) || (db.full && db.bits >= o.bits); }; mutex mu; atomic<bool> stop{false}; atomic<u64> total{0}; bool lost = false;
    struct Arg { function<void()> f; };
    vector<unique_ptr<Work>> local; auto& mine = o.pool ? *o.pool : local; if ((int)mine.size() < o.threads) mine.resize(o.threads);
    if (o.vary) for (auto& x : mine) if (!x) x.reset(new Work(o.tt));
    vector<mt19937_64> dices; for (int i = 0; i < o.threads; i++) dices.emplace_back(o.seed * 1000 + i);
    vector<Arg> args(o.threads); vector<pthread_t> th(o.threads);
    pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 256ul << 20);
    for (int round = 0;; round++) {
    for (int i = 0; i < o.threads; i++) {
        args[i].f = [&, i] {
            Work* own = mine[i].get(); mt19937_64& dice = dices[i];
            while (now() < end && !stop && !halt()) {
                grow(db, o.bits);
                int j = -1;
                { lock_guard g(mu);
                  for (int k = 0; k < n; k++) if (!jobs[k].done && (j < 0 || make_pair(jobs[k].busy, jobs[k].tries) < make_pair(jobs[j].busy, jobs[j].tries))) j = k;
                  if (j < 0) { stop = true; return; }
                  jobs[j].busy++; jobs[j].tries++; }
                Opt q = o; q.seconds = min<double>(max(1.0, end - now()), min(600.0, double(o.slice) * (1 << min(6, jobs[j].tries / 2))));
                int id = jobs[j].busy > 1 ? i + 1 : 0;
                if (o.vary) {                                  // tentative neuve : autres réglages, mémoire vide
                    own->fresh(); id = int(dice() >> 34) | 1;
                    q.loss = 1 + dice() % 6; q.heavy = dice() % 5; q.noise = 1 + dice() % 6;
                }
                double t = now(); Prover p(db, o.vary ? *own : tt, q, id, stop); p.loan = loan; int r = p.go(jobs[j].z, W); total += p.nodes;
                lock_guard g(mu); jobs[j].busy--;
                if (r == 1 && !jobs[j].done) {
                    jobs[j].done = true; jobs[j].need = p.need; if (p.need != INT_MAX) jobs[j].pend = p.pend;
                    int left = 0; for (auto& x : jobs) left += !x.done;
                    Say(o.tag) << "      " << jobs[j].n << " prouve en " << now() - t << " s, reste " << left << " sur " << n << "\n";
                    if (!left) stop = true;
                }
                if (r == 0) { Say(o.tag) << "      " << jobs[j].n << " REFUTE" << "\n"; lost = true; stop = true; }
            }
        };
        pthread_create(&th[i], &at, [](void* x) -> void* { ((Arg*)x)->f(); return nullptr; }, &args[i]);
    }
    for (auto t : th) pthread_join(t, nullptr);
    if (stop || lost || halted(o) || now() > end) break;
    grow(db, o.bits); if (!db.full) continue;
    if (kept.empty()) break;
    Roots r = kept; for (auto& x : jobs) if (x.done && x.need == INT_MAX && !harmless(x.z)) r.push_back(x.z.raw(W));
    if (!room(db, r, o)) { Say(o.tag) << "      memoire insuffisante" << "\n"; break; }
    }
    nodes = total; string left; for (auto& x : jobs) if (!x.done) left += " " + x.n;
    if (lost) return 0;
    if (loan) {
        loan->need = INT_MAX;                           // un coup noir peut dépendre d'un étage sans rien laisser en attente
        for (auto& x : jobs) if (x.done) { loan->need = min(loan->need, x.need); if (x.need != INT_MAX) for (auto& k : x.pend) loan->add(k, x.need); }
    }
    if (open) for (auto& x : jobs) if (!x.done) open->push_back(x.z);
    if (!left.empty()) { Say(o.tag) << "      reste :" << left << "\n"; return -1; }
    if (!loan) { Inside in; db.add(b.key(B)); }
    return 1;
}
// AlamosFish en conseiller : il propose des coups blancs, il ne prouve jamais rien.
struct Engine {
    FILE *in, *out; pid_t pid;
    explicit Engine(const string& path, int hash) {
        int a[2], b[2]; if (pipe(a) || pipe(b)) throw runtime_error("pipe");
        pid = fork();
        if (!pid) { dup2(a[0], 0); dup2(b[1], 1); for (int f : {a[0], a[1], b[0], b[1]}) close(f); execl(path.c_str(), path.c_str(), nullptr); _exit(1); }
        close(a[0]); close(b[1]); in = fdopen(a[1], "w"); out = fdopen(b[0], "r"); fprintf(in, "setoption name Hash value %d\n", hash); fflush(in);
    }
    ~Engine() { fputs("quit\n", in); fclose(in); fclose(out); waitpid(pid, nullptr, 0); }
    vector<pair<int, string>> ask(const Board& b, int lines, int ms, int threads) {
        fprintf(in, "setoption name Threads value %d\nsetoption name MultiPV value %d\nposition fen %s\ngo movetime %d\n", threads, lines, b.fen(W).c_str(), ms); fflush(in);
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
static int uncovered(const Store& db, const Board& b) {
    Move l[256], w[256]; int n = b.gen(B, l), open = 0;
    for (int i = 0; i < n; i++) {
        Board y = b.play(B, l[i]); if (harmless(y)) continue;
        int m = y.gen(W, w); bool ok = !m && !y.check(W);
        for (int j = 0; j < m && !ok; j++) { Board z = y.play(W, w[j]); ok = harmless(z) || db.has(z.key(B)); }
        open += !ok;
    }
    return open;
}
static atomic<double> lastDump{0};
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
    auto over = [&] { return now() > end || halted(o) || (db.full && db.bits >= o.bits); };
    Key k = b.key(B); { Inside in; if (harmless(b) || db.has(k)) return INT_MAX; }
    if (auto it = loan.low.find(k); it != loan.low.end()) return it->second;
    if (over()) return -1;
    int level = loan.path.size(); size_t mark = loan.stack.size(); string pad(4 * level, ' ');
    vector<Board> open; u64 n = 0; Opt q = o; q.seed = (int(now() * 1000) ^ int(k.hash())) & 0xffffff; q.until = end;
    Say(o.tag) << pad << "etage " << level << " " << b.fen(B) << "\n";
    loan.path.push_back(k); loan.low[k] = level;
    { auto b = memo.back(loan); for (auto& x : b) loan.add(x, level); if (!b.empty()) Say(o.tag) << pad << "  repris : " << b.size() << " positions\n"; }
    auto fail = [&] { { Inside in; memo.keep(db, loan, mark); } loan.drop(mark); loan.low.erase(k); loan.path.pop_back(); return -1; };
    int r = split(db, tt, q, b, n, {}, &open, &loan); nodes += n;
    if (double x = lastDump; now() - x > 600 && lastDump.compare_exchange_strong(x, now())) snapshot(db, o.out);
    if (!r || (r < 0 && level >= o.levels)) return fail();
    if (r < 0 && (int)open.size() > o.wide) { Say(o.tag) << pad << "  trop large : " << open.size() << " reponses" << "\n"; return fail(); }
    int need = loan.need;
    for (auto& y : open) {
        int got = -1;
        // Classement par travail restant ; un gain net (+1,5 ou plus) passe devant, car il ferme vite.
        struct Cand { int cost, score, open; string m; Board z; }; vector<Cand> cs;
        Move l[256]; int c = y.gen(W, l);
        { Inside in; for (int i = 0; i < c; i++) {      // un retour sur une position en cours ferme tout de suite
            Board z = y.play(W, l[i]);
            if (auto it = loan.low.find(z.key(B)); harmless(z) || db.has(z.key(B))) got = INT_MAX; else if (it != loan.low.end()) got = max(got, it->second);
        } }
        if (got < 0) for (auto& [score, m] : e.ask(y, o.branch, o.think, o.threads))
            for (int i = 0; i < c; i++) if (score >= -150 && name(l[i]) == m) {
                Board z = y.play(W, l[i]); Inside in; int u = uncovered(db, z); cs.push_back({3 * u - min(score, 900) / (score >= 150 ? 20 : 100), score, u, m, z});
            }
        stable_sort(cs.begin(), cs.end(), [](const Cand& a, const Cand& b) { return a.cost < b.cost; });
        for (auto& x : cs) {
            Say(o.tag) << pad << "  conseil " << x.m << " (" << x.score << ", cout " << x.cost << ")" << "\n";
            // Temps partagé : la moitié du temps restant, sauf pour le dernier coup.
            double t = now(), stop = &x == &cs.back() ? end : t + (end - t) * (x.open <= 1 ? 0.9 : x.open <= 3 ? 0.75 : 0.5);
            got = guided(db, tt, o, e, x.z, loan, nodes, stop);
            if (got >= 0 || over()) break;
        }
        if (got < 0) return fail();
        need = min(need, got);
    }
    loan.path.pop_back(); loan.low.erase(k);
    if (need >= level) {                                // plus aucune dépendance au-dessus : tout est prouvé
        { Inside in; for (size_t i = mark; i < loan.stack.size(); i++) db.add(loan.stack[i]); db.add(k); }
        if (o.anchors) { lock_guard g(anchorLock); o.anchors->push_back(k); }
        loan.drop(mark); Say(o.tag) << pad << "etage " << level << " PROUVE" << "\n"; return INT_MAX;
    }
    loan.add(k, need); for (size_t i = mark; i < loan.stack.size(); i++) loan.low[loan.stack[i]] = need;
    Say(o.tag) << pad << "etage " << level << " ferme sous reserve de l'etage " << need << "\n"; return need;
}
// Racine en parallèle : chaque groupe a son conseiller et ses fils, et prend une réponse noire différente (ou un
// autre coup blanc pour la même). Ce qui ne dépend que de la racine est mis en commun, et validé quand tout est fermé.
static int parallel(Store& db, Work& tt, const Opt& o, vector<unique_ptr<Engine>>& es, const Board& b, u64& nodes, double end) {
    struct Arm { Board z; string m; int score, cost, open, tries = 0, busy = 0; };
    struct Reply { Board y; vector<Arm> arms{}; int score = -99999, busy = 0, runs = 0, width = 0; bool done = false; atomic<bool> halt{false}; };
    Key k = b.key(B); { Inside in; if (db.has(k)) return INT_MAX; }
    Loan shared; shared.path = {k}; shared.low[k] = 0;
    int G = es.size(); vector<vector<unique_ptr<Work>>> pools(G); vector<Board> open; u64 n0 = 0;
    vector<unique_ptr<Work>> all; Opt q0 = o; q0.until = end; q0.seed = int(now() * 1000) & 0xffffff; q0.pool = &all;
    int r = split(db, tt, q0, b, n0, {}, &open, &shared); nodes += n0; if (!r) return -1;
    for (int i = 0; !all.empty() && i < (int)all.size(); i++) pools[i % G].push_back(std::move(all[i]));
    vector<unique_ptr<Reply>> rs; for (auto& y : open) { rs.emplace_back(new Reply); rs.back()->y = y; }
    auto advise = [&](Reply& x, Engine& e, int threads, int width) {
        auto got = e.ask(x.y, width, o.think, threads); Move l[256]; int c = x.y.gen(W, l); vector<Arm> v;
        if (got.empty()) return v;
        Inside in;
        for (size_t j = 0; j < got.size(); j++) for (int i = 0; i < c; i++) if ((!j || got[j].first >= -150) && name(l[i]) == got[j].second) {
            Board z = x.y.play(W, l[i]); int sc = got[j].first;
            int u = uncovered(db, z); v.push_back({z, got[j].second, sc, 3 * u - min(sc, 900) / (sc >= 150 ? 20 : 100), u});
        }
        return v;
    };
    mutex mu; int left = rs.size(); size_t asked = 0;
    auto merge = [](Reply& x, vector<Arm> v, int width) {        // de nouveaux coups s'ajoutent, les anciens gardent leurs essais
        for (auto& a : v) {
            bool old = false; for (auto& p : x.arms) if (p.m == a.m) { p.cost = a.cost; p.open = a.open; old = true; }
            if (!old) x.arms.push_back(a);
            x.score = max(x.score, a.score);
        }
        stable_sort(x.arms.begin(), x.arms.end(), [](auto& p, auto& q) { return p.cost < q.cost; }); x.width = max(x.width, width);
    };
    auto count = [&](int i) { return max(1, o.threads / G + (i < o.threads % G)); };
    auto each = [&](auto f) { vector<thread> v; for (int i = 0; i < G; i++) v.emplace_back(f, i); for (auto& t : v) t.join(); };
    each([&](int i) {
        for (;;) {
            Reply* x; { lock_guard g(mu); if (asked >= rs.size() || now() > end) return; x = rs[asked++].get(); }
            auto v = advise(*x, *es[i], count(i), o.branch); lock_guard g(mu); merge(*x, v, o.branch);
        }
    });
    for (auto& x : rs) Say("") << "=> a faire (" << x->score << ") " << x->y.fen(W) << "\n";
    each([&](int i) {
        Opt q = o; q.threads = count(i); q.pool = &pools[i]; q.tag = "[" + to_string(i) + "] ";
        for (;;) {
            Reply* x = nullptr; int at = -1, tries = 0, width = 0; Loan loan;
            {
                lock_guard g(mu); if (!left || now() > end || (db.full && db.bits >= o.bits)) return;
                for (auto& p : rs) if (!p->done && !p->arms.empty() && (!x || make_tuple(p->busy, p->runs, -p->score) < make_tuple(x->busy, x->runs, -x->score))) x = p.get();
                if (!x) return;
                int least = INT_MAX;
                for (size_t j = 0; j < x->arms.size(); j++) {
                    auto& a = x->arms[j]; least = min(least, a.tries);
                    if (at < 0 || make_pair(a.busy, a.tries) < make_pair(x->arms[at].busy, x->arms[at].tries)) at = j;
                }
                if (least > 0) width = x->width + 2;       // tout a été essayé : demander plus de coups
                x->busy++; x->runs++; loan = shared;
            }
            if (width) {
                auto v = advise(*x, *es[i], q.threads, width); lock_guard g(mu); merge(*x, v, width); at = 0;
                for (size_t j = 1; j < x->arms.size(); j++) { auto &a = x->arms[j], &c = x->arms[at]; if (make_pair(a.busy, a.tries) < make_pair(c.busy, c.tries)) at = j; }
            }
            if (!tries) { Board y; { lock_guard g(mu); y = x->y; } es[i]->ask(y, o.branch, o.prelude, q.threads); }
            Board z; string m; int thin = 1; { lock_guard g(mu); auto& a = x->arms[at]; a.busy++; tries = a.tries++; z = a.z; m = a.m; thin = a.open <= 1 ? 4 : a.open <= 3 ? 2 : 1; }
            size_t base = loan.stack.size(); int got = -1; u64 n = 0; double t = now();
            { Inside in; Move l[256]; int c = x->y.gen(W, l);  // fermée entre-temps par ce que les autres ont prouvé ?
              for (int j = 0; j < c; j++) { Board w = x->y.play(W, l[j]); Key kw = w.key(B); if (harmless(w) || db.has(kw)) got = INT_MAX; else if (loan.low.count(kw)) got = max(got, 0); } }
            if (got < 0) {
                Say(q.tag) << "=> essai " << tries + 1 << " de " << m << " sur " << x->y.fen(W) << "\n";
                q.halt = &x->halt; q.wide = o.wide + 4 * tries; q.seconds = o.leaf + 5 * tries;
                got = guided(db, tt, q, *es[i], z, loan, n, min(end, t + o.slot * thin * pow(1.5, tries)));
            }
            lock_guard g(mu); nodes += n; x->busy--; for (auto& a : x->arms) if (a.m == m) a.busy--;
            if (got < 0 || x->done) continue;
            if (got != INT_MAX) for (size_t j = base; j < loan.stack.size(); j++) shared.add(loan.stack[j], 0);
            x->done = true; x->halt = true; left--;
            Say("") << "=> reponse fermee" << (got == INT_MAX ? "" : " sous reserve de la racine") << " en " << now() - t << " s : " << x->y.fen(W) << ", reste " << left << " sur " << rs.size() << "\n";
        }
    });
    if (left) { Say("") << "=> " << left << " reponses ouvertes sur " << rs.size() << "\n"; return -1; }
    { Inside in; for (auto& x : shared.stack) db.add(x); db.add(k); }
    return INT_MAX;
}
static u64 perft(const Board& b, int u, int d) {
    Move l[256]; int n = b.gen(u, l); if (d == 1) return n;
    u64 t = 0; for (int i = 0; i < n; i++) t += perft(b.play(u, l[i]), !u, d - 1); return t;
}
int main(int c, char** v) {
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
            else if (k == "positions") o.chain = x; else if (k == "tranche") o.slice = stoi(x); else if (k == "varie") o.vary = stoi(x); else if (k == "graine") o.seed = stoi(x); else if (k == "garde") o.keep = stoi(x); else if (k == "menage") o.clean = stoi(x); else if (k == "moteur") o.engine = x; else if (k == "feuille") o.leaf = stoi(x); else if (k == "guide") o.guide = stoi(x); else if (k == "largeur") o.branch = stoi(x); else if (k == "groupes") o.groups = stoi(x); else if (k == "hash") o.hash = stoi(x); else if (k == "prelude") o.prelude = stoi(x); else if (k == "ouvertes") o.wide = stoi(x); else if (k == "part") o.slot = stod(x); else if (k == "etages") o.levels = stoi(x); else if (k == "reflexion") o.think = stoi(x); else if (k == "debut") o.from = stoi(x); else if (k == "lemme") o.lemma.push_back(x); else if (k == "entree") o.in.push_back(x);
            else throw runtime_error("option " + k);
        }
        int side = 1; Board root{}; if (!o.fen.empty()) root = Board::parse(o.fen, side);
        if (op == "verifie") { Store s(20); load(s, out); return !verify(s, keysOf(out), o.fen.empty() ? nullptr : &root); }
        if (!o.groups) o.groups = max(1, o.threads / 4);
        vector<unique_ptr<Engine>> advisers; if (!o.engine.empty()) for (int i = 0; i < min(o.groups, o.threads); i++) advisers.emplace_back(new Engine(o.engine, max(64, o.hash / max(1, min(o.groups, o.threads)))));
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
            u64 n = 0; double t = now(), total = o.nodes == ~0ULL ? 1800 : double(o.nodes);
            Opt q = o; q.nodes = ~0ULL; q.out = out; lastDump = now(); bool ok = parallel(db, tt, q, advisers, root, n, t + total) == INT_MAX; settle();
            cout << (ok ? "PROUVE" : "non resolu") << " noeuds " << n << " secondes " << now() - t << " prouvees " << db.n[B] << endl;
            dump(db, out); return !ok;
        }
        if (op == "coups") {
            Move l[256]; int n = root.gen(B, l), good = 0;
            for (int i = 0; i < n; i++) good += run(root.play(B, l[i]), W, name(l[i])) == 1;
            cout << good << " coups noirs prouves sur " << n << endl;
            dump(db, out);
            return good != n;
        }
        if (op == "chaine") {                          // chaine PREFIXE ... positions FICHIER
            ifstream f(o.chain); string l; int i = 0;
            while (getline(f, l)) {
                if (l.empty()) continue;
                int sd; Board b = Board::parse(l, sd); if (++i < o.from) continue;
                int got = run(b, sd, to_string(i) + " " + l);
                if (got < 0 && !advisers.empty() && sd == B) {         // le prouveur seul bloque : AlamosFish conseille
                    snapshot(db, out); vector<Key> anchors; Opt q = o; q.anchors = &anchors; q.seconds = o.leaf; q.slice = max(1, o.leaf / 4); u64 n = 0; double t = now(), end = t + o.guide;
                    q.out = out; lastDump = now(); cout << i << " passage guide, groupes " << advisers.size() << endl;
                    for (;;) {
                        got = parallel(db, tt, q, advisers, b, n, end) == INT_MAX ? 1 : -1;
                        if (got == 1 || now() > end || !db.full) break;
                        Roots r = kept; r.insert(r.end(), anchors.begin(), anchors.end()); settle();   // table pleine : ménage, puis reprise
                        if (r.empty()) break;
                        clean(db, r, o); if (db.size() > (db.mask + 1) / 100 * 45) { cout << "      memoire insuffisante" << endl; break; }
                    }
                    cout << i << (got == 1 ? " PROUVE avec conseils" : " non resolu") << " noeuds " << n << " secondes " << now() - t << " prouvees N " << db.n[B] << endl;
                }
                if (got != 1) { settle(); dump(db, out); break; }
                // La réduction se fait à part : la remontée passe tout de suite à l'étape suivante.
                if (!reap(1)) break;
                kept = {b.key(sd)}; snapshot(db, out);
                if (pid_t p = aside([&, i] {
                    double t0 = now(); Index p = reduce(db, {b.key(sd)}, o.passes, false);
                    save(p, out + "-" + (i < 10 ? "0" : "") + to_string(i) + ".set");
                    cout << "    reduit a " << p.size() << " en " << now() - t0 << " s, memoire " << resident() << " Go, etape " << i << endl;
                }); p > 0) kids.push_back(p);
                if (db.bits >= o.bits && db.size() > (db.mask + 1) / 100 * o.clean) clean(db, kept, o);
            }
            settle(); return !reap(0);
        }
        throw runtime_error("operation " + op);
    } catch (exception& e) { cerr << "ERREUR " << e.what() << endl; return 1; }
}
