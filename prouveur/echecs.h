// Échecs de Los Alamos (6x6) : positions, coups légaux, clés exactes. Écrit à part du moteur.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <immintrin.h>
#include <stdexcept>
#include <string>
using u64 = uint64_t;
enum { P, N, R, Q, K, NONE };          // pièces
enum { W, B };                         // camps
constexpr u64 ALL = (1ULL << 36) - 1, FA = 0x041041041ULL;
constexpr u64 bit(int s) { return 1ULL << s; }
inline int lsb(u64 b) { return __builtin_ctzll(b); }
inline int cnt(u64 b) { return __builtin_popcountll(b); }
inline int pop(u64& b) { int s = lsb(b); b &= b - 1; return s; }

inline u64 knightA[36], kingA[36], pawnA[2][36], lineA[36];
struct Slider { u64 mask; const u64* t; };
inline Slider rookS[36], diagS[36];
inline u64 sliderMem[60000];
inline int sym[8][36], unsym[8];
inline u64 rookA(int s, u64 o) { return rookS[s].t[_pext_u64(o, rookS[s].mask)]; }
inline u64 diagA(int s, u64 o) { return diagS[s].t[_pext_u64(o, diagS[s].mask)]; }

inline void init() {
    u64* mem = sliderMem;
    auto ok = [](int f, int r) { return f >= 0 && r >= 0 && f < 6 && r < 6; };
    for (int s = 0; s < 36; s++) {
        int f = s % 6, r = s / 6;
        for (int t = 0; t < 36; t++) {
            int dx = t % 6 - f, dy = t / 6 - r, d = dx * dx + dy * dy;
            if (d == 5) knightA[s] |= bit(t);
            if (d && d <= 2) kingA[s] |= bit(t);
            if (d == 2) pawnA[dy < 0][s] |= bit(t);
            if (s != t && (!dx || !dy || abs(dx) == abs(dy))) lineA[s] |= bit(t);
        }
        for (int g = 0; g < 2; g++) {
            auto ray = [&](u64 o, bool trim) {
                u64 v = 0;
                for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) {
                    if (abs(dx) + abs(dy) != g + 1) continue;
                    for (int x = f + dx, y = r + dy; ok(x, y); x += dx, y += dy) {
                        if (trim && !ok(x + dx, y + dy)) break;
                        v |= bit(6 * y + x);
                        if (o & bit(6 * y + x)) break;
                    }
                }
                return v;
            };
            Slider& z = g ? diagS[s] : rookS[s];
            z.mask = ray(0, true); z.t = mem;
            int n = 1 << cnt(z.mask);
            for (int i = 0; i < n; i++) mem[i] = ray(_pdep_u64(i, z.mask), false);
            mem += n;
        }
        for (int g = 0; g < 8; g++) {              // bit 0 : gauche-droite, 1 : haut-bas, 2 : diagonale
            int x = g & 1 ? 5 - f : f, y = g & 2 ? 5 - r : r;
            if (g & 4) std::swap(x, y);
            sym[g][s] = 6 * y + x;
        }
    }
    if (mem > sliderMem + 60000) abort();
}

struct Move { uint8_t from, to, piece, as; };
// Clé exacte sur 16 octets : occupation (36 bits), puis pour chaque pièce sa couleur (1 bit) et
// « autre qu'un pion » (1 bit), puis 2 bits de type par pièce autre qu'un pion. Bits 126 : présence, 127 : trait.
using u128 = unsigned __int128;
struct Key {
    u64 a, b;
    static constexpr u64 USED = 1ULL << 62;
    bool operator==(const Key& k) const { return a == k.a && b == k.b; }
    bool operator<(const Key& k) const { return a != k.a ? a < k.a : b < k.b; }
    int side() const { return b >> 63; }
    int men() const { return cnt(a & ALL); }
    u64 hash() const {
        u64 h = a * 0x9e3779b97f4a7c15ULL ^ (b + 0x632be59bd9b4e019ULL) * 0xc6a4a7935bd1e995ULL;
        h ^= h >> 32; h *= 0xd6e8feb86659fd93ULL; return h ^ (h >> 32);
    }
};
struct KeyHash { size_t operator()(const Key& k) const { return k.hash(); } };

struct Board {
    u64 c[2], a[5];
    u64 occ() const { return c[W] | c[B]; }
    u64 of(int u, int p) const { return c[u] & a[p]; }
    int king(int u) const { return lsb(c[u] & a[K]); }
    int type(int s) const { for (int p = 0; p < 5; p++) if (a[p] & bit(s)) return p; return NONE; }
    int men() const { return cnt(occ()); }
    bool attacked(int by, int s, u64 o) const {
        return c[by] & ((knightA[s] & a[N]) | (kingA[s] & a[K]) | (pawnA[!by][s] & a[P])
                        | (rookA(s, o) & (a[R] | a[Q])) | (diagA(s, o) & a[Q]));
    }
    bool check(int u) const { return attacked(!u, king(u), occ()); }
    Board play(int u, Move m) const {
        Board z = *this;
        u64 f = bit(m.from), t = bit(m.to);
        z.c[u] ^= f | t; z.c[!u] &= ~t;
        for (u64& x : z.a) x &= ~(f | t);
        z.a[m.as] |= t;
        return z;
    }
    // Tous les coups légaux du camp u ; first : s'arrêter au premier.
    int gen(int u, Move* l, bool first = false) const {
        u64 o = occ(), own = c[u];
        int n = 0, k = king(u);
        bool inCheck = attacked(!u, k, o);
        auto add = [&](Move m) {
            if (m.piece == K) { if (attacked(!u, m.to, o ^ bit(k))) return false; }
            else if ((inCheck || (lineA[k] & bit(m.from))) && play(u, m).check(u)) return false;
            l[n++] = m; return true;
        };
        for (int p = K; p >= 0; p--)
            for (u64 s = own & a[p]; s;) {
                int f = pop(s); u64 t;
                if (p == P) {
                    int to = u ? f - 6 : f + 6;
                    t = (pawnA[u][f] & c[!u]) | (bit(to) & ~o & ALL);
                }
                else t = (p == N ? knightA[f] : p == K ? kingA[f] : p == R ? rookA(f, o) : rookA(f, o) | diagA(f, o)) & ~own;
                while (t) {
                    int x = pop(t);
                    if (p == P && (x < 6 || x >= 30)) {
                        if (add({uint8_t(f), uint8_t(x), P, Q})) {
                            l[n++] = {uint8_t(f), uint8_t(x), P, R}; l[n++] = {uint8_t(f), uint8_t(x), P, N};
                        }
                    }
                    else add({uint8_t(f), uint8_t(x), uint8_t(p), uint8_t(p)});
                    if (first && n) return n;
                }
            }
        return n;
    }
    bool any(int u) const { Move l[256]; return gen(u, l, true); }
    bool mated(int u) const { return check(u) && !any(u); }
    // Le camp u peut-il mater au coup suivant ?
    bool mate1(int u) const {
        Move l[256]; int n = gen(u, l);
        for (int i = 0; i < n; i++) { Board z = play(u, l[i]); if (z.check(!u) && !z.any(!u)) return true; }
        return false;
    }
    Board map(int g) const {
        Board z{};
        for (int u = 0; u < 2; u++) for (u64 s = c[u]; s;) z.c[u] |= bit(sym[g][pop(s)]);
        for (int p = 0; p < 5; p++) for (u64 s = a[p]; s;) z.a[p] |= bit(sym[g][pop(s)]);
        return z;
    }
    Key raw(int side) const {
        u64 o = occ(), big = o & ~a[P]; int n = cnt(o), m = cnt(big);
        if (36 + 2 * n + 2 * m > 126) throw std::runtime_error("cle trop longue");
        u128 v = _pext_u64(a[R] | a[K], big); v = v << m | _pext_u64(a[Q] | a[K], big);
        v = v << n | _pext_u64(big, o); v = v << n | _pext_u64(c[W], o); v = v << 36 | o;
        return {u64(v), u64(v >> 64) | Key::USED | u64(side) << 63};
    }
    // Un seul représentant par classe de symétrie : 2 images avec pions, 8 sans.
    Key key(int side) const {
        int k = king(W), g = k % 6 > 2;
        if (a[P]) return g ? map(1).raw(side) : raw(side);
        if (k / 6 > 2) g |= 2;
        int s = sym[g][k], f = s % 6, r = s / 6;
        if (r > f) g |= 4;
        Key x = g ? map(g).raw(side) : raw(side);
        if (r == f) { Key y = map(g | 4).raw(side); if (y < x) return y; }
        return x;
    }
    static Board from(const Key& k) {
        u128 v = u128(k.b & (Key::USED - 1)) << 64 | k.a;
        u64 o = u64(v) & ALL; int n = cnt(o); v >>= 36;
        u64 w = _pdep_u64(u64(v), o); v >>= n; u64 big = _pdep_u64(u64(v), o); v >>= n; int m = cnt(big);
        u64 q = _pdep_u64(u64(v), big); v >>= m; u64 r = _pdep_u64(u64(v), big);
        Board b{};
        b.a[P] = o & ~big; b.a[K] = q & r; b.a[Q] = q & ~r; b.a[R] = r & ~q; b.a[N] = big & ~q & ~r;
        b.c[W] = w; b.c[B] = o & ~w;
        return b;
    }
    std::string fen(int side) const {
        std::string v;
        for (int r = 5; r >= 0; r--) {
            int n = 0;
            for (int f = 0; f < 6; f++) {
                int s = 6 * r + f, p = type(s);
                if (p == NONE) { n++; continue; }
                if (n) v += char('0' + n);
                n = 0; v += (c[W] & bit(s) ? "PNRQK" : "pnrqk")[p];
            }
            if (n) v += char('0' + n);
            if (r) v += '/';
        }
        return v + (side ? " b - - 0 1" : " w - - 0 1");
    }
    static Board parse(const std::string& s, int& side) {
        Board b{}; int f = 0, r = 5; size_t i = 0;
        for (; i < s.size() && s[i] != ' '; i++) {
            char ch = s[i];
            if (ch == '/') { f = 0; r--; continue; }
            if (ch >= '1' && ch <= '6') { f += ch - '0'; continue; }
            size_t p = std::string("PNRQK").find(toupper(ch));
            if (p > 4 || f > 5 || r < 0) throw std::runtime_error("FEN " + s);
            b.a[p] |= bit(6 * r + f); b.c[ch >= 'a'] |= bit(6 * r + f); f++;
        }
        side = i + 1 < s.size() && s[i + 1] == 'b';
        if (cnt(b.of(W, K)) != 1 || cnt(b.of(B, K)) != 1) throw std::runtime_error("rois " + s);
        return b;
    }
};
inline std::string name(Move m) {
    auto c = [](int s) { return std::string(1, 'a' + s % 6) + char('1' + s / 6); };
    return c(m.from) + c(m.to) + (m.as != m.piece ? std::string(1, "pnrqk"[m.as]) : "");
}
// Les Noirs ne peuvent plus jamais mater : roi seul, ou roi et un cavalier contre roi seul.
inline bool harmless(const Board& b) {
    u64 x = b.c[B] & ~b.a[K];
    return !x || (!(x & (x - 1)) && (x & b.a[N]) && cnt(b.c[W]) == 1);
}
