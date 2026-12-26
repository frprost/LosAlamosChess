// exporte SET SORTIE FEN : transforme un ensemble de positions trait aux Noirs (P fen) en stratégie blanche au format du vérificateur
// indépendant de Cunningham (5x5-supplement/src/check.cpp, camp 0, mode safe), et compte les décisions comme lui : positions trait aux
// Blancs distinctes, sans fusionner les images en miroir. Aucune recherche : une position sans réponse dans l'ensemble est une erreur.
#include "echecs.h"
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;
static pair<u64, u64> planes(const Board& b) {              // type 1 à 6 sur trois plans, puis le plan des pièces blanches
    u64 x = 0, y = 0, z = 0;
    for (int p = 0; p < 6; p++) { if ((p + 1) & 1) x |= b.a[p]; if ((p + 1) & 2) y |= b.a[p]; if ((p + 1) & 4) z |= b.a[p]; }
    return {x | y << 25, z | b.c[W] << 25};
}
int main(int c, char** v) {
    if (c < 4) { cerr << "usage : exporte SET SORTIE FEN" << endl; return 2; }
    init(); unordered_set<Key, KeyHash> set; string l; int side;
    { ifstream f(v[1]); if (!f) { cerr << "illisible " << v[1] << endl; return 2; }
      while (getline(f, l)) if (l.size() > 9) { if (l[0] == 'F') { cerr << "feuille F : preuve sous condition refusee" << endl; return 1; } if (l[0] == 'P') set.insert(Board::parse(l.substr(2), side).key(B)); } }
    string fen; for (int i = 3; i < c; i++) fen += (i > 3 ? " " : "") + string(v[i]);
    Board root = Board::parse(fen, side); struct Hash { size_t operator()(const pair<u64, u64>& p) const { return (p.first * 0x9e3779b97f4a7c15ULL) ^ (p.second * 0xc6a4a7935bd1e995ULL) >> 7; } };
    unordered_set<pair<u64, u64>, Hash> seen; vector<Board> todo; unordered_set<Key, KeyHash> used; ofstream out(v[2], ios::binary); u64 replies = 0, after = 0;
    auto black = [&](const Board& z) {                      // toutes les réponses noires ; roi noir seul : leur vérificateur s'arrête là
        if (!(z.c[B] & ~z.a[K])) return;
        Move m[256]; int n = z.gen(B, m); replies += n; if (set.count(z.key(B))) used.insert(z.key(B));
        for (int i = 0; i < n; i++) { Board y = z.play(B, m[i]); if (seen.insert(planes(y)).second) todo.push_back(y); }
    };
    if (side == W) { seen.insert(planes(root)); todo.push_back(root); } else black(root);
    while (!todo.empty()) {
        Board y = todo.back(); todo.pop_back(); if (!(y.c[B] & ~y.a[K])) { seen.erase(planes(y)); continue; }
        Move m[256]; int n = y.gen(W, m), pick = -1;
        if (!n) { if (y.check(W)) { cerr << "MAT des Blancs " << y.fen(W) << endl; return 1; } seen.erase(planes(y)); continue; }
        for (int i = 0; i < n && pick < 0; i++) { Board z = y.play(W, m[i]); if (set.count(z.key(B)) || harmless(z) || !z.any(B)) pick = i; }
        if (pick < 0) { cerr << "SANS REPONSE " << y.fen(W) << endl; return 1; }
        after += harmless(y); auto [a, b] = planes(y);
        u64 r[2] = {a, b | u64(m[pick].from << 9 | m[pick].to << 3 | m[pick].as) << 50}; out.write((char*)r, 16); black(y.play(W, m[pick]));
    }
    out.close(); cout << "decisions " << seen.size() << " (dont " << after << " apres roi et piece mineure contre roi seul) reponses " << replies << " positions utilisees " << used.size() << " sur " << set.size() << endl;
}
