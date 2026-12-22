/*
  Stockfish, a UCI chess playing engine derived from Glaurung 2.1
  Copyright (C) 2004-2026 The Stockfish developers (see AUTHORS file)

  Stockfish is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  Stockfish is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "benchmark.h"
#include "engine.h"
#include "numa.h"
#include "misc.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <vector>

namespace {

// clang-format off
const std::vector<std::string> Defaults = {
  "rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1",
  "rn1knr/p1qppp/1pp3/NP3P/P1PPP1/R1QKNR w - - 0 4",
  "1r3r/RPk1p1/5p/5P/3P2/3K1R w - - 1 19",
  "6/r2K2/4RP/6/3k2/6 w - - 1 34",
  "rnqknr/p1pp1p/4P1/pPP1P1/P2P2/R1QKNR b - - 0 6",
  "6/R5/np1kp1/6/P2PK1/6 b - - 0 21",
  "Rn4/4k1/4p1/1K4/3P2/6 b - - 10 36",
  "rnqknr/1p3p/pPpp1p/P1P3/1N1PP1/RNQK1R w - - 0 9",
  "k1r3/5p/p2n2/P1N3/3P1K/R5 w - - 2 24",
  "4r1/k5/6/3N1p/3Pn1/3KR1 w - - 0 39",
  "r2k1r/p4p/nnP3/p2P2/P2KP1/R3NR b - - 2 11",
  "4kr/p5/3PP1/p5/Pn2Kp/5R b - - 5 26",
  "4k1/3P2/p3PK/p5/P1n3/6 b - - 0 41",
  "r2kr1/1p1n1p/p2p2/1P2N1/P2P1P/2RK1R w - - 5 14",
  "6/1pk2p/3p2/1P3P/1R1P1K/2r3 w - - 11 29",
  "6/2KP1p/6/5P/6/1qk3 w - - 0 44",
  "2r1nr/pR2k1/3pP1/2qQ1p/P2NP1/4KR b - - 1 16",
  "6/4k1/p1K1P1/2N3/P1n3/6 b - - 7 31",
  "rn1knr/pq1ppp/1pp3/2PN1P/PP1PP1/RNQK1R w - - 0 4",
  "rk4/pp1n1r/2p1N1/P4N/1PK3/2R1R1 w - - 6 19",
  "1k4/1N4/K1p3/P5/1P4/6 w - - 1 32",
  "rnqkr1/ppp1pp/6/P2PPN/1P1N2/R1QKR1 b - - 0 8",
  "1k2r1/3pp1/np4/3PPN/3N2/3K2 b - - 0 21",
  "6/4p1/2k1P1/6/1p4/1K4 b - - 0 33",
  "r1k1r1/3ppp/np4/1N1P1N/P1K1PP/5R b - - 1 11",
  "6/3k1p/2np2/rK4/6/2R3 w - - 0 24",
  "rnq1nr/1pp1kp/p2p2/2N3/PPPPPP/R1QK1R w - - 0 4",
  "rn4/3k1p/p2p1n/P2p1N/1Pr1PP/1K1RR1 w - - 2 15",
  "6/p3k1/p3P1/3P2/r5/1K4 b - - 1 26",
  "r1qknr/pppp2/4p1/P3PN/P1PPK1/R1Q2R b - - 1 6",
  "1r4/pp2k1/3nP1/P1pPK1/P5/2R3 b - - 3 17",
  "6/1NnPk1/2n3/6/r1K1P1/5r w - - 7 29",
  "r2k1r/pqnp1P/np1pp1/P5/1PPNP1/R1Q1KR b - - 0 10",
  "r2k1r/2np2/np1N2/6/1PP1P1/3RK1 w - - 4 21",
  "rnqk1r/1ppppp/p5/PnPPP1/1P3P/RNQKNR b - - 0 4",
  "rn2k1/1p1q2/p2pN1/P1PPp1/1P4/RK2N1 b - - 1 14",
  "6/1p4/p3k1/P1Pqp1/1KN2r/2R3 b - - 9 24",
  "1r1knr/1qpnpp/p1p3/P1p1PP/1P1PK1/R1Q1NR w - - 0 8",
  "1r1kr1/1qp2p/p5/P1pPpP/2N1R1/3R1K b - - 1 17",
  "4r1/2p3/p1k2p/P1p3/3p2/2R1K1 w - - 0 27",
  "2kr2/6/1ppqRp/N5/P1QP1P/3K2 w - - 0 16",
  "2kN2/4Q1/6/5p/P1KP1P/6 b - - 1 23",
  "1rk1nr/p2q1p/1ppPp1/N1P3/PQ1PNP/1R1KR1 b - - 0 10",
  "6/2P3/6/1K1k2/6/6 w - - 0 1",
  "3k2/6/3K2/3P2/6/6 w - - 0 1",
  "k5/2Q3/1K4/6/6/6 b - - 0 1",
  "5k/3Q2/5K/6/6/6 b - - 0 1",
  "3k2/6/3N2/2N1K1/6/5r w - - 0 1"
};
// clang-format on

// clang-format off
// human-randomly picked 5 games with <60 moves from
// https://tests.stockfishchess.org/tests/view/665c71f9fd45fb0f907c21e0
// only moves for one side
const std::vector<std::vector<std::string>> BenchmarkPositions = {
  {
    "rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1",
    "rnqknr/pp1ppp/2p3/5P/PPPPP1/RNQKNR w - - 0 2",
    "rn1knr/ppqppp/2p3/N4P/PPPPP1/R1QKNR w - - 2 3",
    "rn1knr/p1qppp/1pp3/NP3P/P1PPP1/R1QKNR w - - 0 4",
    "rn1knr/p1qpp1/1pp2p/1P3P/P1PPP1/RNQKNR w - - 0 5",
    "rn1knr/p1q1p1/1ppp1p/1PP2P/P2PP1/RNQKNR w - - 0 6",
    "rn1knr/p1q1p1/1pp2p/1PPp1P/P1NPP1/RNQK1R w - - 0 7",
    "rn1knr/p1q1p1/1p3p/1PPp1P/P1NP2/RNQK1R w - - 0 8",
    "rn1knr/pq2p1/1p3p/PPPp1P/2NP2/RNQK1R w - - 1 9",
    "rn1knr/1q2p1/1p3p/PPPp1P/3P2/RNQK1R w - - 0 10",
    "r2knr/1q1np1/1P3p/PP1p1P/3P2/RNQK1R w - - 1 11",
    "r2knr/1q2p1/1P3p/PPnp1P/3P2/R1QK1R w - - 0 12",
    "r2k1r/1q2p1/1P1n1p/PPQp1P/3P2/R2K1R w - - 1 13",
    "r2k1r/3qp1/PP1n1p/1PQp1P/3P2/R2K1R w - - 1 14",
    "r2k1r/4p1/PP1n1p/1q1Q1P/3P2/R2K1R w - - 0 15",
    "r2k1r/4p1/PP3p/1n3P/3P2/R2K1R w - - 0 16",
    "1r1k1r/1P2p1/P4p/1n3P/3P2/R2K1R w - - 1 17",
    "1r1k1r/nP2p1/5p/5P/3P2/R2K1R w - - 0 18",
    "1r3r/RPk1p1/5p/5P/3P2/3K1R w - - 1 19",
    "1r2r1/RPk1p1/5p/5P/3P2/3KR1 w - - 3 20",
    "4r1/Rrk1p1/5p/5P/2KP2/4R1 w - - 0 21",
    "4r1/1k2p1/5p/5P/2KP2/4R1 w - - 0 22",
    "4r1/2k1p1/5p/3K1P/3P2/4R1 w - - 2 23",
    "r5/2k1p1/4Kp/5P/3P2/4R1 w - - 4 24",
    "r5/4K1/2k2p/5P/3P2/4R1 w - - 1 25",
    "r5/6/5K/3k1P/3P2/4R1 w - - 1 26",
    "6/4R1/r4K/3k1P/3P2/6 w - - 3 27",
    "6/4RK/r5/5P/3k2/6 w - - 0 28",
    "6/r4K/4R1/5P/3k2/6 w - - 2 29",
    "r4K/6/4R1/5P/3k2/6 w - - 4 30",
    "6/r3K1/4R1/5P/3k2/6 w - - 6 31",
    "6/6/r2KR1/5P/3k2/6 w - - 8 32",
    "6/3K2/4R1/r4P/3k2/6 w - - 10 33",
    "6/r2K2/4RP/6/3k2/6 w - - 1 34",
    "6/6/r1K1RP/6/3k2/6 w - - 3 35",
    "6/r2K2/4RP/6/3k2/6 w - - 5 36",
    "r3K1/6/4RP/6/3k2/6 w - - 7 37",
    "6/r3K1/4RP/6/3k2/6 w - - 9 38",
    "6/5r/3KRP/6/3k2/6 w - - 11 39",
    "4R1/6/3K1r/6/3k2/6 w - - 0 40",
    "6/6/3KR1/6/3k2/5r w - - 2 41",
    "6/3K2/4R1/3k2/6/5r w - - 4 42",
    "4R1/3K2/6/3k2/6/r5 w - - 6 43",
    "4R1/4K1/6/3k2/6/1r4 w - - 8 44",
    "R5/4K1/6/3k2/6/5r w - - 10 45",
    "6/4K1/6/R5/2k3/5r w - - 12 46"
  },
  {
    "rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1",
    "r1qknr/pppppp/n5/N5/PPPPPP/R1QKNR w - - 2 2",
    "r1qknr/pppp1p/n3p1/N1P3/PP1PPP/R1QKNR w - - 0 3",
    "r1qknr/p1pp1p/np2p1/N1P1P1/PP1P1P/R1QKNR w - - 0 4",
    "rnqknr/p1pp1p/1p2p1/NPP1P1/P2P1P/R1QKNR w - - 1 5",
    "rnqknr/p1pp1p/4p1/pPP1PP/P2P2/R1QKNR w - - 0 6",
    "rnqknr/p1p2p/4p1/pPP1P1/P2P2/R1QKNR w - - 0 7",
    "r1qknr/p1p2p/n1P1p1/pP2P1/P2P2/R1QKNR w - - 1 8",
    "1rqknr/p1p2p/n1P1p1/QP2P1/P2P2/R2KNR w - - 1 9",
    "2qknr/p1p2p/nrP1p1/QP2P1/P1NP2/R2K1R w - - 3 10",
    "2qknr/p1p3/nrP1pp/QP2P1/P1NP2/2RK1R w - - 0 11",
    "2qkn1/p1p3/nrP1pr/QP4/P1NP2/2RK1R w - - 0 12",
    "2qk2/p1p3/nrP1pn/QP4/P1NP2/2RK2 w - - 0 13",
    "2qk2/p5/npP1pn/QP4/P2P2/2RK2 w - - 0 14",
    "3k2/p5/qpP1pn/1P4/P2P2/2RK2 w - - 0 15",
    "3k2/p5/PpP1p1/3n2/P2P2/2RK2 w - - 1 16",
    "6/p1k3/PpP1p1/3n2/P2P2/1R1K2 w - - 3 17",
    "6/p5/Ppk1p1/3n2/P2PK1/1R4 w - - 0 18",
    "6/p5/Pp1kp1/3n2/P2PK1/5R w - - 2 19",
    "5R/p1n3/Pp1kp1/6/P2PK1/6 w - - 4 20",
    "6/p4R/np1kp1/6/P2PK1/6 w - - 0 21",
    "6/R5/1p1kp1/6/Pn1PK1/6 w - - 1 22",
    "6/1R4/1pk1p1/6/Pn1PK1/6 w - - 3 23",
    "6/5R/1p1kp1/6/Pn1PK1/6 w - - 5 24",
    "6/R5/1p1kp1/3n2/P2PK1/6 w - - 7 25",
    "6/R5/1pk1p1/3n2/P2P2/3K2 w - - 9 26",
    "6/R5/1pk1p1/6/P1KP2/4n1 w - - 11 27",
    "6/R5/1pk1p1/3n2/P2P2/2K3 w - - 13 28",
    "6/R5/1pk1p1/6/Pn1P2/3K2 w - - 15 29",
    "6/R5/1pk1p1/3n2/P1KP2/6 w - - 17 30",
    "6/R5/2k1p1/p2n2/2KP2/6 w - - 0 31",
    "6/6/1nk1p1/R5/2KP2/6 w - - 1 32",
    "6/3n2/2k1p1/R5/3P2/2K3 w - - 3 33",
    "6/3n2/3kp1/R5/2KP2/6 w - - 5 34",
    "6/3nk1/R3p1/6/2KP2/6 w - - 7 35",
    "1n4/4k1/R3p1/1K4/3P2/6 w - - 9 36",
    "Rn4/4k1/6/1K2p1/3P2/6 w - - 0 37",
    "R5/3nk1/6/1K2P1/6/6 w - - 1 38",
    "R5/4k1/2K3/4n1/6/6 w - - 0 39",
    "R5/4kn/6/3K2/6/6 w - - 2 40",
    "4k1/R4n/6/3K2/6/6 w - - 4 41",
    "3nk1/R5/4K1/6/6/6 w - - 6 42",
    "4k1/R4n/6/3K2/6/6 w - - 8 43",
    "3nk1/2R3/6/3K2/6/6 w - - 10 44",
    "4k1/2R2n/6/4K1/6/6 w - - 12 45",
    "3nk1/2R3/6/3K2/6/6 w - - 14 46"
  },
  {
    "rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1",
    "r1qknr/pppppp/n5/3N2/PPPPPP/RNQK1R w - - 2 2",
    "r1qk1r/pppppp/n4n/P2N2/1PPPPP/RNQK1R w - - 1 3",
    "r1qknr/pppppp/n5/P1PN2/1P1PPP/RNQK1R w - - 1 4",
    "rnqknr/pppppp/6/PPPN2/3PPP/RNQK1R w - - 1 5",
    "rnqknr/1ppppp/p5/PPP3/1N1PPP/RNQK1R w - - 0 6",
    "rnqknr/1pp1pp/pP1p2/P1P3/1N1PPP/RNQK1R w - - 0 7",
    "rnqknr/1p2pp/pPpp2/P1P2P/1N1PP1/RNQK1R w - - 0 8",
    "rnqknr/1p3p/pPpp1p/P1P3/1N1PP1/RNQK1R w - - 0 9",
    "rnqknr/1p3p/pPpp2/P1P2p/1N1PPR/RNQK2 w - - 0 10",
    "rnqknr/1p3p/pPp3/P1Pp1R/1N1PP1/RNQK2 w - - 0 11",
    "r1qknr/1p1n1p/pPp3/P1Pp1R/1N1PP1/RNQ1K1 w - - 2 12",
    "r1qknr/1p3p/pnp3/P1PP1R/1N1P2/RNQ1K1 w - - 0 13",
    "r1qknr/1p3p/p1p3/P1Pn1R/1N1P1K/RNQ3 w - - 0 14",
    "r1qknr/1p3p/p5/P1Pp1R/3P1K/RNQ3 w - - 0 15",
    "r1q1nr/1pk2p/p5/P1PR2/3P1K/RNQ3 w - - 1 16",
    "rkq1nr/1p3p/p5/P1PR2/1Q1P1K/RN4 w - - 3 17",
    "rkq2r/1pn2p/p1P3/P2R2/1Q1P1K/RN4 w - - 1 18",
    "rkq2r/1p3p/p1PR2/Pn4/1Q1P1K/RN4 w - - 3 19",
    "rk3r/1Pq2p/p2R2/Pn4/1Q1P1K/RN4 w - - 1 20",
    "k4r/2q2p/p2R2/Pn4/1Q1P1K/RN4 w - - 0 21",
    "k4r/5p/p2q2/PnQ3/3P1K/RN4 w - - 0 22",
    "k4r/5p/p2n2/P5/3P1K/RN4 w - - 0 23",
    "k1r3/5p/p2n2/P1N3/3P1K/R5 w - - 2 24",
    "k1r3/6/p2n1p/P1N3/3P1K/5R w - - 0 25",
    "k1r3/6/N4p/Pn4/3P1K/5R w - - 1 26",
    "k1r3/6/N5/Pn3p/3PK1/5R w - - 0 27",
    "k2r2/6/N5/Pn1K1p/3P2/5R w - - 2 28",
    "k2r2/6/N2n2/P4p/2KP2/5R w - - 4 29",
    "k2r2/6/N5/P1K2p/3Pn1/5R w - - 6 30",
    "k2r2/6/N2n2/P4p/2KP2/5R w - - 8 31",
    "3r2/1k4/N2n2/P4p/3P2/3K1R w - - 10 32",
    "4r1/1k4/3n2/P4p/1N1P2/3K1R w - - 12 33",
    "4r1/6/Pk1n2/5p/1N1P2/3K1R w - - 1 34",
    "4r1/6/P1kn2/3N1p/3P2/3K1R w - - 3 35",
    "4r1/6/Pk1n2/5p/1N1P2/3K1R w - - 5 36",
    "4r1/6/Pk4/5p/1N1Pn1/3KR1 w - - 7 37",
    "4r1/Pk4/6/5p/1N1Pn1/3KR1 w - - 1 38",
    "4r1/k5/6/3N1p/3Pn1/3KR1 w - - 0 39",
    "4r1/k5/6/6/3Pnp/2NKR1 w - - 0 40",
    "4r1/k5/6/6/3PN1/3Kq1 w - - 0 41",
    "4r1/6/1k4/6/3PN1/4K1 w - - 1 42",
    "4r1/2k3/6/3P2/4N1/4K1 w - - 1 43",
    "r5/2k3/6/3P2/3KN1/6 w - - 3 44",
    "6/2k3/6/2NP2/3K2/r5 w - - 5 45",
    "6/2k3/6/r1NPK1/6/6 w - - 7 46"
  },
  {
    "rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1",
    "rnqknr/pppp1p/4p1/2P3/PP1PPP/RNQKNR w - - 0 2",
    "rnqknr/p1pp1p/1p2p1/N1P3/PP1PPP/R1QKNR w - - 0 3",
    "rnqknr/p1pp1p/4p1/p1P2P/PP1PP1/R1QKNR w - - 0 4",
    "rnqknr/p1p2p/3pp1/pPP2P/P2PP1/R1QKNR w - - 0 5",
    "rn1knr/p1p2p/3pq1/pPP3/P2PP1/R1QKNR w - - 0 6",
    "r2knr/p1pn1p/3Pq1/pP4/P2PP1/R1QKNR w - - 1 7",
    "r2knr/p1p2p/1nQPq1/pP4/P2PP1/R2KNR w - - 3 8",
    "r2k1r/p1n2p/1nQ1q1/pP4/P2PP1/R2KNR w - - 0 9",
    "r2k1r/p1n2p/1nq3/pP1P2/P3P1/R2KNR w - - 0 10",
    "r2k1r/p4p/nnP3/p2P2/P3P1/R2KNR w - - 1 11",
    "r2k1r/p5/nnP2p/p2P2/P2KP1/R3NR w - - 0 12",
    "r2k1r/p5/n1P2p/p2P2/P1nKP1/R4R w - - 0 13",
    "1r1k1r/p5/n1P2p/p2P2/P1K1P1/R4R w - - 1 14",
    "1r1k1r/p5/2P2p/p2P2/PnK1P1/1R3R w - - 3 15",
    "1r1k1r/p5/2P3/p2PPp/PnK3/1R3R w - - 0 16",
    "1r1k1r/p5/2P3/p2PP1/Pn1K1p/1R3R w - - 0 17",
    "1r1k1r/p5/n1P3/p2PP1/P2K1p/2R2R w - - 2 18",
    "3k1r/p5/n1PP2/p3P1/Pr1K1p/2R2R w - - 1 19",
    "3k1r/p1n3/2PP2/p3P1/PrRK1p/5R w - - 3 20",
    "3k1r/p5/n1PP2/p1K1P1/PrR2p/5R w - - 5 21",
    "3k1r/p5/n1PP2/p3P1/P1rK1p/5R w - - 0 22",
    "3k1r/p5/2PP2/p3P1/PnK2p/5R w - - 1 23",
    "3k1r/p5/2nPP1/p5/P1K2p/5R w - - 0 24",
    "3k1r/p5/3PP1/p2K2/Pn3p/5R w - - 2 25",
    "4kr/p5/3PP1/p3K1/Pn3p/5R w - - 4 26",
    "4kr/p5/n2PP1/p5/P3Kp/5R w - - 6 27",
    "4k1/p5/n2PP1/p4r/P2K1p/5R w - - 8 28",
    "4kr/p5/n2PP1/p5/P3Kp/5R w - - 10 29",
    "4kr/p5/3PP1/p5/Pn1K1p/5R w - - 12 30",
    "4kr/6/p2PP1/p5/Pn2Kp/5R w - - 0 31",
    "4k1/6/p2PP1/p5/Pn2Kr/6 w - - 0 32",
    "4k1/6/p2PP1/p5/P4K/3n2 w - - 1 33",
    "4k1/6/p2PP1/p1n2K/P5/6 w - - 3 34",
    "4k1/6/p2PPK/p5/P3n1/6 w - - 5 35",
    "4k1/6/p2PP1/p3K1/P5/2n3 w - - 7 36",
    "4k1/6/p2PPK/p5/P3n1/6 w - - 9 37",
    "4k1/6/p2PP1/p3K1/P5/2n3 w - - 11 38",
    "4k1/6/p2PPK/p2n2/P5/6 w - - 13 39",
    "4k1/6/pn1PP1/p3K1/P5/6 w - - 15 40",
    "4k1/6/p2PPK/p5/P1n3/6 w - - 17 41",
    "3k2/3P2/p3PK/p5/P1n3/6 w - - 1 42",
    "3k2/3P1K/p2nP1/p5/P5/6 w - - 3 43",
    "3k1K/3P2/p3P1/p4n/P5/6 w - - 5 44",
    "3k2/3P1K/p2nP1/p5/P5/6 w - - 7 45",
    "3k1K/3P2/p3P1/p4n/P5/6 w - - 9 46"
  },
  {
    "rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1",
    "rnqk1r/pppppp/5n/1P4/P1PPPP/RNQKNR w - - 1 2",
    "rnqkr1/pppppp/5n/1P3N/P1PPPP/RNQK1R w - - 3 3",
    "rnqkr1/ppp1pp/3p1n/1P2PN/P1PP1P/RNQK1R w - - 0 4",
    "rnqkr1/pppnpp/3p2/1P2P1/P1PP1P/RNQKNR w - - 2 5",
    "rnqkr1/1ppnpp/p2p2/1PP1P1/P2P1P/RNQKNR w - - 0 6",
    "rnqkr1/1ppn1p/p2p2/1P2P1/P2P1P/RNQKNR w - - 0 7",
    "rnqkr1/1pp2p/pn1p2/NP2P1/P2P1P/R1QKNR w - - 2 8",
    "rnqkr1/1p3p/pn1p2/NP4/P2P1P/R1QKNR w - - 0 9",
    "rnk1r1/1p3p/pn1p2/NP4/P2P1P/R2KNR w - - 0 10",
    "rnk1r1/1p3p/p2p2/1P4/P1nP1P/R2KNR w - - 0 11",
    "rn2r1/1pk2p/p2p2/1P4/P1NP1P/R2K1R w - - 1 12",
    "r3r1/1pkn1p/p2p2/1P4/P1NP1P/2RK1R w - - 3 13",
    "r2kr1/1p1n1p/p2p2/1P2N1/P2P1P/2RK1R w - - 5 14",
    "r3r1/1p1k1p/p2p2/1P4/P2P1P/2RK1R w - - 0 15",
    "r3r1/1p1k1p/3p2/1p4/P1KP1P/2R2R w - - 0 16",
    "4r1/1p1k1p/3p2/rP4/2KP1P/2R2R w - - 1 17",
    "4r1/1p1k1p/3p2/1P4/r1KP1P/1R3R w - - 3 18",
    "2r3/1p1k1p/3p2/1P1K2/r2P1P/1R3R w - - 5 19",
    "2r3/1p1k1p/3p2/1P1K2/1r1P1P/R4R w - - 7 20",
    "r5/1p1k1p/3p2/1P1K2/1r1P1P/RR4 w - - 9 21",
    "6/1p1k1p/3p2/1P1K2/1R1P1P/r5 w - - 0 22",
    "6/1p1k1p/3p2/1P4/1R1PKP/2r3 w - - 2 23",
    "6/1pk2p/3p2/1P3P/1R1PK1/2r3 w - - 1 24",
    "6/1p1k1p/3p2/1P1K1P/1R1P2/2r3 w - - 3 25",
    "6/1p1k1p/3p2/1P3P/1R1PK1/r5 w - - 5 26",
    "6/1p1k1p/3p2/1P3P/1R1P1K/3r2 w - - 7 27",
    "6/1p1k1p/3p2/1P3P/1R1PK1/2r3 w - - 9 28",
    "6/1pk2p/3p2/1P3P/1R1P1K/2r3 w - - 11 29",
    "6/1p3p/1k1p2/1P3P/1R1PK1/2r3 w - - 13 30",
    "6/1p3p/3p2/1k3P/R2PK1/2r3 w - - 0 31",
    "R5/5p/1p1p2/1k3P/3PK1/2r3 w - - 0 32",
    "R5/5p/1p1p2/3K1P/1k1P2/2r3 w - - 2 33",
    "5R/2r2p/1p1p2/3K1P/1k1P2/6 w - - 4 34",
    "5R/r4p/1p1K2/5P/1k1P2/6 w - - 1 35",
    "1R4/r4p/3K2/1p3P/1k1P2/6 w - - 0 36",
    "1R4/r4p/3K2/1p1P1P/2k3/6 w - - 1 37",
    "2R3/r4p/3K2/1p1P1P/3k2/6 w - - 3 38",
    "1R4/r4p/3K2/1p1P1P/2k3/6 w - - 5 39",
    "2R3/r4p/3K2/1p1P1P/6/1k4 w - - 7 40",
    "6/2r2p/3K2/1p1P1P/6/1k4 w - - 0 41",
    "6/2K2p/6/3P1P/1p4/1k4 w - - 0 42",
    "6/2K2p/3P2/5P/1p4/2k3 w - - 1 43",
    "6/2KP1p/6/5P/6/1qk3 w - - 0 44",
    "3Q2/2K2p/6/5P/2q3/2k3 w - - 1 45",
    "3Q2/5p/3K2/5P/3q2/2k3 w - - 3 46"
  },
  {
    "rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1",
    "rnqknr/p1pppp/1p4/5P/PPPPP1/RNQKNR w - - 0 2",
    "rn1knr/pqpppp/1p4/3N1P/PPPPP1/RNQK1R w - - 2 3",
    "rn1knr/pq1ppp/1pp3/2PN1P/PP1PP1/RNQK1R w - - 0 4",
    "r2knr/pq1ppp/npp3/2P2P/PP1PPN/RNQK1R w - - 2 5",
    "2rknr/pq1ppp/npp3/2PP1P/PP2PN/RNQK1R w - - 1 6",
    "2rknr/pq1ppp/np4/2Pp1P/PP2PN/RNQ1KR w - - 0 7",
    "2rknr/pq2pp/np1p2/2PN1P/PP2P1/RNQ1KR w - - 0 8",
    "2rknr/pqn1pp/1p1p2/2PN1P/PP2P1/RN1QKR w - - 2 9",
    "2rknr/p1q1pp/1p1p2/2P2P/PP2P1/RN1QKR w - - 0 10",
    "2rknr/p1q1pp/3p2/2p2P/PP1QP1/RN2KR w - - 0 11",
    "2rknr/p1q1p1/3p1p/2P2P/P2QP1/RN2KR w - - 0 12",
    "2rknr/p1q3/3ppp/2PQ1P/P3P1/RN2KR w - - 0 13",
    "2r1nr/p1q1k1/3pPp/2PQ2/P3P1/RN2KR w - - 1 14",
    "2r1nr/p3k1/3pPp/2qQ2/P2NP1/R3KR w - - 0 15",
    "2r1nr/p3k1/3pP1/2qQ1p/P2NP1/1R2KR w - - 0 16",
    "4nr/pRr1k1/3pP1/2qQ1p/P2NP1/4KR w - - 2 17",
    "4n1/pRr1k1/3pP1/2qQ1r/P2NP1/4K1 w - - 0 18",
    "6/p1n1k1/3pP1/2qQ1r/P2NP1/4K1 w - - 0 19",
    "6/p1n1k1/3pP1/5q/P2NP1/4K1 w - - 0 20",
    "6/2n1k1/p2pP1/5P/P2N2/4K1 w - - 0 21",
    "6/2n3/p1NpPk/5P/P5/4K1 w - - 2 22",
    "6/2n3/p1N1Pk/3p1P/P3K1/6 w - - 0 23",
    "6/2n3/p1N1Pk/5P/P2p1K/6 w - - 0 24",
    "6/6/p3Pk/3nNP/P2p1K/6 w - - 2 25",
    "6/6/p3Pk/3nNP/P3K1/3q2 w - - 0 26",
    "6/4n1/p3Pk/5P/P3K1/3N2 w - - 1 27",
    "6/6/p3Pk/2N2n/P3K1/6 w - - 0 28",
    "6/6/p3Pk/2NK2/P5/4n1 w - - 2 29",
    "6/6/p2KPk/2N3/P1n3/6 w - - 4 30",
    "6/2K1k1/p3P1/2N3/P1n3/6 w - - 6 31",
    "6/4k1/2K1P1/p1N3/P1n3/6 w - - 0 32",
    "6/4k1/4P1/pKN3/P5/4n1 w - - 2 33",
    "3k2/6/4P1/K1N3/P5/4n1 w - - 1 34",
    "3k2/6/1K2P1/2N3/P1n3/6 w - - 3 35",
    "6/2k3/K3P1/2N3/P1n3/6 w - - 5 36",
    "6/2k1P1/K2n2/2N3/P5/6 w - - 1 37",
    "6/4P1/K1kn2/P1N3/6/6 w - - 1 38",
    "4n1/4P1/K1k3/P5/4N1/6 w - - 3 39",
    "4n1/K2kP1/6/P5/4N1/6 w - - 5 40",
    "1K2n1/4k1/6/P5/4N1/6 w - - 0 41",
    "1K2n1/3k2/P5/6/4N1/6 w - - 1 42",
    "1K4/P1nk2/6/6/4N1/6 w - - 1 43",
    "1K4/P1n3/3k1N/6/6/6 w - - 3 44",
    "6/PK4/3knN/6/6/6 w - - 5 45",
    "Q5/1K4/4nN/4k1/6/6 w - - 1 46"
  }
};
// clang-format on

}  // namespace

namespace Stockfish::Benchmark {

// Builds a list of UCI commands to be run by bench. There
// are five parameters: TT size in MB, number of search threads that
// should be used, the limit value spent for each position, a file name
// where to look for positions in FEN format, and the type of the limit:
// depth, perft, nodes and movetime (in milliseconds). Examples:
//
// bench                            : search default positions up to depth 13
// bench 64 1 15                    : search default positions up to depth 15 (TT = 64MB)
// bench 64 1 100000 default nodes  : search default positions for 100K nodes each
// bench 64 4 5000 current movetime : search current position with 4 threads for 5 sec
// bench 16 1 5 blah perft          : run a perft 5 on positions in file "blah"
std::vector<std::string> setup_bench(const std::string& currentFen, std::istream& is) {

    std::vector<std::string> fens, list;
    std::string              go, token;

    // Assign default values to missing arguments
    std::string ttSize    = (is >> token) ? token : "16";
    std::string threads   = (is >> token) ? token : "1";
    std::string limit     = (is >> token) ? token : "13";
    std::string fenFile   = (is >> token) ? token : "default";
    std::string limitType = (is >> token) ? token : "depth";

    go = limitType == "eval" ? "eval" : "go " + limitType + " " + limit;

    if (fenFile == "default")
        fens = Defaults;

    else if (fenFile == "current")
        fens.push_back(currentFen);

    else
    {
        std::string   fen;
        std::ifstream file(fenFile);

        if (!file.is_open())
        {
            std::cerr << "Unable to open file " << fenFile << std::endl;
            exit(EXIT_FAILURE);
        }

        while (getline(file, fen))
            if (!fen.empty())
                fens.push_back(fen);

        file.close();
    }

    list.emplace_back("setoption name Threads value " + threads);
    list.emplace_back("setoption name Hash value " + ttSize);
    list.emplace_back("ucinewgame");

    for (const std::string& fen : fens)
        if (fen.find("setoption") != std::string::npos)
            list.emplace_back(fen);
        else
        {
            list.emplace_back("position fen " + fen);
            list.emplace_back(go);
        }

    return list;
}

BenchmarkSetup setup_benchmark(std::istream& is) {
    // TT_SIZE_PER_THREAD is chosen such that roughly half of the hash is used all positions
    // for the current sequence have been searched.
    static constexpr int TT_SIZE_PER_THREAD = 128;

    static constexpr int DEFAULT_DURATION_S = 150;

    static constexpr int MaxDurationS = std::numeric_limits<int>::max() / 1000;

    BenchmarkSetup setup{};

    auto clamped = [](const char* what, i64 value, i64 lo, i64 hi) {
        const i64 fixed = std::clamp(value, lo, hi);
        if (fixed != value)
            std::cerr << "info string speedtest: " << what << ' ' << value << " is outside [" << lo
                      << ", " << hi << "]; using " << fixed << std::endl;
        return int(fixed);
    };

    // Assign default values to missing arguments
    i64 desiredTimeS;
    i64 requested;

    if (!(is >> requested))
        setup.threads = int(get_hardware_concurrency());
    else
    {
        setup.threads = clamped("threads", requested, 1, MaxThreads);
        setup.originalInvocation += std::to_string(setup.threads);
    }

    if (!(is >> requested))
        setup.ttSize = clamped("hash", i64(TT_SIZE_PER_THREAD) * setup.threads, 1, MaxHashMB);
    else
    {
        setup.ttSize = clamped("hash", requested, 1, MaxHashMB);
        setup.originalInvocation += " " + std::to_string(setup.ttSize);
    }

    if (!(is >> desiredTimeS))
        desiredTimeS = DEFAULT_DURATION_S;
    else
    {
        desiredTimeS = clamped("seconds", desiredTimeS, 1, MaxDurationS);
        setup.originalInvocation += " " + std::to_string(desiredTimeS);
    }

    setup.filledInvocation += std::to_string(setup.threads) + " " + std::to_string(setup.ttSize)
                            + " " + std::to_string(desiredTimeS);

    auto getCorrectedTime = [&](int ply) {
        // time per move is fit roughly based on LTC games
        // seconds = 50/{ply+15}
        // ms = 50000/{ply+15}
        // with this fit 10th move gets 2000ms
        // adjust for desired 10th move time
        return 50000.0 / (static_cast<double>(ply) + 15.0);
    };

    float totalTime = 0;
    for (const auto& game : BenchmarkPositions)
        for (usize i = 0; i < game.size(); ++i)
            totalTime += float(getCorrectedTime(int(i + 1)));

    float timeScaleFactor = static_cast<float>(desiredTimeS * 1000) / totalTime;

    for (const auto& game : BenchmarkPositions)
    {
        setup.commands.emplace_back("ucinewgame");
        int ply = 1;
        for (const std::string& fen : game)
        {
            setup.commands.emplace_back("position fen " + fen);
            const int correctedTime = static_cast<int>(getCorrectedTime(ply++) * timeScaleFactor);
            setup.commands.emplace_back("go movetime " + std::to_string(correctedTime));
        }
    }

    return setup;
}

}  // namespace Stockfish
