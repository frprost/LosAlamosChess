// encode STRATEGIE.bin w|b SORTIE.gz [1er coup] : du format de petit/clos (camp qui tient = Blancs) au format public de verify.cpp
#define ENCODE
#include "../../docs/gardner/verify.cpp"
#include <algorithm>
#include <cstdlib>
typedef uint64_t u64; struct R { u64 a, b; bool operator<(const R& o) const { return a != o.a ? a < o.a : (b & ((1ULL << 50) - 1)) < (o.b & ((1ULL << 50) - 1)); } };
int main(int c, char** v) {
    std::vector<R> S; FILE* f = fopen(v[1], "rb"); fseek(f, 0, SEEK_END); S.resize(size_t(ftell(f)) / 16); rewind(f); if (fread(S.data(), 16, S.size(), f) != S.size()) return 1; fclose(f); std::sort(S.begin(), S.end());
    Replay r; r.w = v[2][0] == 'w'; Pos st; memcpy(st.c, START, 25); if (r.w) r.add(st); else if (!r.first(v[4])) return 2;
    gzFile o = gzopen(v[3], "wb9"); int bad = 0;
    r.run([&](const Pos& p, Mv* l, int n) {
        int from, to; char pr = 0;
        if (r.w && !memcmp(p.c, START, 25)) { from = 5; to = 10; } else {
            u64 x = 0, y = 0, z = 0, w = 0; for (int s = 0; s < 25; s++) { char q = p.c[s]; if (q == '.') continue; int t = r.w ? s : 5 * (4 - s / 5) + s % 5, k = int(strchr("PNBRQK", up(q)) - "PNBRQK") + 1; x |= u64(k & 1) << t; y |= u64(k >> 1 & 1) << t; z |= u64(k >> 2 & 1) << t; w |= u64(isW(q) == r.w) << t; }
            R k{x | y << 25, z | w << 25}; auto it = std::lower_bound(S.begin(), S.end(), k); if (it == S.end() || it->a != k.a || (it->b & ((1ULL << 50) - 1)) != k.b) { bad++; return -1; }
            int m = int(it->b >> 50); from = m >> 9; to = m >> 3 & 63; if (!r.w) { from = 5 * (4 - from / 5) + from % 5; to = 5 * (4 - to / 5) + to % 5; }
            if (up(p.c[from]) == 'P' && (to < 5 || to > 19)) pr = "PNBRQK"[m & 7];
        }
        for (int i = 0; i < n; i++) if (l[i].from == from && l[i].to == to && l[i].prom == pr) { unsigned char q = (unsigned char)i; gzwrite(o, &q, 1); return i; }
        return -1; });
    gzclose(o); printf("%s %zu decisions, %llu replies %s\n", v[3], r.q.size(), (unsigned long long)r.replies, r.fail.c_str()); return r.fail.empty() ? 0 : 1;
}
