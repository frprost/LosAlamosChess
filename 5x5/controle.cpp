// controle PARTIES : parties au hasard en 5x5 ; vérifie clés (relecture, 2 ou 8 symétries) et FEN, et écrit un échantillon de FEN sur la sortie standard.
#include "echecs.h"
#include <iostream>
#include <random>
#include <map>
using namespace std;
int main(int, char** v) {
    init(); mt19937_64 g(5); long pos = 0, bad = 0, promo = 0, axis = 0; int side; map<Key, string> seen; long clash = 0;
    for (int k = 0; k < atoi(v[1]); k++) {
        Board b = Board::parse(k & 1 ? "bnrqk/ppppp/5/PPPPP/KQRNB w" : "kqbnr/ppppp/5/PPPPP/RNBQK w", side); int u = W;
        for (int t = 0; t < 150; t++) {
            Move l[256]; int n = b.gen(u, l); if (!n) break;
            Move m = l[g() % n]; promo += m.as != m.piece; b = b.play(u, m); u = !u; pos++; axis += b.king(W) % 5 == 2;
            Key x = b.key(u); int s2; Board c = Board::from(x), d = Board::parse(b.fen(u), s2);
            bad += !(c.key(u) == x) || !(d.raw(u) == b.raw(u)) || s2 != u || !(Board::from(b.raw(u)).raw(u) == b.raw(u));
            string least; for (int q = 0; q < (b.a[P] ? 2 : 8); q++) { Board z = b.map(q); bad += !(z.key(u) == x); string f = z.fen(u); if (least.empty() || f < least) least = f; }
            auto [it, fresh] = seen.emplace(x, least); clash += !fresh && it->second != least;   // deux positions différentes, même clé ?
            if (g() % 1000 == 0) cout << b.fen(u) << "\n";
        }
    }
    cerr << "positions " << pos << " promotions " << promo << " roi sur la colonne du milieu " << axis << " distinctes " << seen.size() << " erreurs " << bad << " confusions de cles " << clash << endl; return bad || clash;
}
