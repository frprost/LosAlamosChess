// verify.cpp : replays a Gardner minichess (5x5) oracle and checks that its side never loses. Stand-alone: own rules, no engine, no table.
//              rejoue un oracle des échecs 5x5 de Gardner et vérifie que son camp ne perd jamais. Autonome : ses propres règles, ni moteur ni table.
//   g++ -O2 -std=c++17 -o verify verify.cpp -lz
//   ./verify white.gz w            (White's oracle, first move included / oracle blanc, premier coup compris)
//   ./verify black-c4.gz b c4      (Black's oracle after 1.c4 / oracle noir après 1.c4)
// File: gzip, one byte per decision. Positions with the oracle's side to move are visited first in, first out; every opponent reply is explored, in the order below.
// The byte is the rank of the chosen move among the legal moves sorted by (from, to, promotion Q R B N), squares numbered a1=0 ... e5=24.
// First moves are named as in the article, whose squares run from b2 to f6 (b2=0 ... f6=24 here).
// A branch stops when the opponent has a bare king, when a position was already visited, or at stalemate. A game that never ends is a draw.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <zlib.h>
typedef unsigned __int128 Key;
struct Pos { char c[25]; };                                        // '.', PNBRQK (White), pnbrqk (Black)
struct Mv { int from, to; char prom; };
static const char START[] = "RNBQKPPPPP.....ppppprnbqk";
static bool isW(char c) { return c >= 'A' && c <= 'Z'; }
static bool isB(char c) { return c >= 'a'; }
static bool own(char c, bool w) { return w ? isW(c) : isB(c); }
static char up(char c) { return c >= 'a' ? char(c - 32) : c; }
static const int KN[8][2] = {{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}}, KI[8][2] = {{1,1},{1,-1},{-1,1},{-1,-1},{1,0},{-1,0},{0,1},{0,-1}};
static bool attacked(const Pos& p, int s, bool w) {                // by White (w) or Black
    int x = s % 5, y = s / 5;
    for (auto& d : KN) { int a = x + d[0], b = y + d[1]; if (a >= 0 && a < 5 && b >= 0 && b < 5) { char c = p.c[5 * b + a]; if (own(c, w) && up(c) == 'N') return true; } }
    for (int k = 0; k < 8; k++) for (int n = 1; n < 5; n++) {
        int a = x + n * KI[k][0], b = y + n * KI[k][1]; if (a < 0 || a > 4 || b < 0 || b > 4) break;
        char c = p.c[5 * b + a]; if (c == '.') continue;
        if (own(c, w)) { char u = up(c); if (u == 'Q' || (u == 'K' && n == 1) || (u == 'B' && k < 4) || (u == 'R' && k >= 4)) return true; if (u == 'P' && n == 1 && k < 4 && KI[k][1] == (w ? -1 : 1)) return true; }
        break;
    }
    return false;
}
static bool check(const Pos& p, bool w) { const char* k = (const char*)memchr(p.c, w ? 'K' : 'k', 25); return attacked(p, int(k - p.c), !w); }
static Pos play(Pos p, const Mv& m, bool w) { char c = p.c[m.from]; p.c[m.from] = '.'; p.c[m.to] = m.prom ? (w ? m.prom : char(m.prom + 32)) : c; return p; }
static int moves(const Pos& p, bool w, Mv* out) {                  // legal moves, sorted by (from, to, Q R B N)
    int n = 0;
    for (int s = 0; s < 25; s++) {
        char c = p.c[s]; if (!own(c, w)) continue; char u = up(c); int x = s % 5, y = s / 5; bool to[25] = {};
        if (u == 'P') { int b = y + (w ? 1 : -1); if (b >= 0 && b < 5) for (int d = -1; d <= 1; d++) { int a = x + d; if (a < 0 || a > 4) continue; char t = p.c[5 * b + a]; if (d ? own(t, !w) : t == '.') to[5 * b + a] = true; } }
        else if (u == 'N') { for (auto& d : KN) { int a = x + d[0], b = y + d[1]; if (a >= 0 && a < 5 && b >= 0 && b < 5 && !own(p.c[5 * b + a], w)) to[5 * b + a] = true; } }
        else for (int k = u == 'R' ? 4 : 0; k < (u == 'B' ? 4 : 8); k++) for (int i = 1; i < 5; i++) { int a = x + i * KI[k][0], b = y + i * KI[k][1]; if (a < 0 || a > 4 || b < 0 || b > 4) break; char t = p.c[5 * b + a]; if (own(t, w)) break; to[5 * b + a] = true; if (t != '.' || u == 'K') break; }
        for (int t = 0; t < 25; t++) if (to[t]) for (const char* q = u == 'P' && (t < 5 || t > 19) ? "QRBN" : " "; *q; q++) { Mv m{s, t, *q == ' ' ? char(0) : *q}; if (!check(play(p, m, w), w)) out[n++] = m; }
    }
    return n;
}
static Key pack(const Pos& p) { static const char T[] = ".PNBRQKpnbrqk"; Key k = 0; for (char c : p.c) k = k * 13 + Key(strchr(T, c) - T); return k; }
static Pos unpack(Key k) { static const char T[] = ".PNBRQKpnbrqk"; Pos p; for (int i = 24; i >= 0; i--) { p.c[i] = T[int(k % 13)]; k /= 13; } return p; }
static bool bare(const Pos& p, bool w) { for (char c : p.c) if (own(c, !w) && up(c) != 'K') return false; return true; }   // the opponent of w has only its king
struct Replay {
    bool w; std::vector<Key> q; std::vector<int32_t> tab = std::vector<int32_t>(1 << 20, -1); uint64_t replies = 0, stale = 0; std::string fail;
    static size_t hash(Key k) { uint64_t h = uint64_t(k) * 0x9e3779b97f4a7c15ULL ^ uint64_t(k >> 64) * 0xc6a4a7935bd1e995ULL; return size_t(h ^ h >> 29 ^ h >> 47); }
    void add(const Pos& p) {
        if (bare(p, w)) return; Key k = pack(p); size_t m = tab.size() - 1, h = hash(k) & m; while (tab[h] >= 0) { if (q[size_t(tab[h])] == k) return; h = (h + 1) & m; }
        Mv l[256]; if (!moves(p, w, l)) { if (check(p, w)) fail = "mated in " + std::string(p.c, 25); else stale++; return; }
        tab[h] = int32_t(q.size()); q.push_back(k);
        if (q.size() * 10 > tab.size() * 7) { std::vector<int32_t>().swap(tab); tab.assign((m + 1) * 2, -1); m = tab.size() - 1; for (size_t i = 0; i < q.size(); i++) { size_t g = hash(q[i]) & m; while (tab[g] >= 0) g = (g + 1) & m; tab[g] = int32_t(i); } }
    }
    void others(const Pos& p) { if (bare(p, w)) return; Mv l[256]; int n = moves(p, !w, l); for (int i = 0; i < n; i++) { replies++; add(play(p, l[i], !w)); } }
    bool first(const std::string& s) {                             // Black's oracle: one given White first move
        Pos p; memcpy(p.c, START, 25); Mv l[256]; int n = moves(p, true, l);
        for (int i = 0; i < n; i++) { std::string t; if (up(p.c[l[i].from]) == 'N') t = "N"; t += char('b' + l[i].to % 5); t += char('2' + l[i].to / 5); if (t == s) { add(play(p, l[i], true)); return true; } }
        return false;
    }
    template <class F> void run(F choose) {                        // choose(position, moves, number) gives a rank, or -1
        for (size_t i = 0; i < q.size() && fail.empty(); i++) { Pos p = unpack(q[i]); Mv l[256]; int n = moves(p, w, l), r = choose(p, l, n); if (r < 0 || r >= n) { fail = "no valid move in " + std::string(p.c, 25); return; } others(play(p, l[r], w)); }
    }
};
#ifndef ENCODE
int main(int c, char** v) {
    if (c < 3 || (v[2][0] == 'b' && c < 4)) { puts("usage: verify FILE.gz w | verify FILE.gz b FIRST_MOVE"); return 2; }
    std::vector<uint8_t> d; gzFile f = gzopen(v[1], "rb"); if (!f) { puts("FAIL cannot open file"); return 2; } { static uint8_t b[1 << 16]; int n; while ((n = gzread(f, b, sizeof b)) > 0) d.insert(d.end(), b, b + n); if (n < 0) { puts("FAIL bad gzip"); return 1; } gzclose(f); }
    Replay r; r.w = v[2][0] == 'w'; if (r.w) { Pos p; memcpy(p.c, START, 25); r.add(p); } else if (!r.first(v[3])) { puts("FAIL unknown first move"); return 2; }
    size_t at = 0; r.run([&](const Pos&, Mv*, int) { return at < d.size() ? int(d[at++]) : -1; });
    if (r.fail.empty() && at != d.size()) r.fail = "bytes left over";
    printf("%s %s %s: %zu decisions, %llu opponent replies checked, %llu stalemates\n", r.fail.empty() ? "PASS" : ("FAIL " + r.fail).c_str(), r.w ? "White never loses" : "Black never loses after 1.", r.w ? "" : v[3], r.q.size(), (unsigned long long)r.replies, (unsigned long long)r.stale);
    return r.fail.empty() ? 0 : 1;
}
#endif
