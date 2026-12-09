#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

using Board = std::vector<std::pair<int, int>>;   // one board = list of (row, col)

struct Walled {
  int n = 0;
  std::vector<uint64_t> freeMask;  // freeMask[r]: bit c is 1 if (r, c) is not a wall
  std::vector<uint64_t> segMask;   // every wall-free stretch, row by row
  std::vector<int> segStart;       // row r owns segMask[segStart[r]] .. segMask[segStart[r+1]-1]
  int best = -1;
  int goal = 0;                    // a branch is cut if it cannot reach this many queens
  bool collect = false;            // false: first run finds best, true: second run stores the boards
  Board cur;                       // queens placed so far
  std::vector<Board> res;          // best boards so far

  // most queens that can still fit in rows row..n-1: 1 per stretch that has a cell nothing attacks.
  // attacks are pushed down the same way go does it: trim at walls, then shift.
  int liveStretches(int row, uint64_t colMask, uint64_t d1, uint64_t d2) const {
    int total = 0;
    for (int r = row; r < n; ++r) {
      const uint64_t attacked = colMask | d1 | d2;
      for (int s = segStart[r]; s < segStart[r + 1]; ++s)
        if (segMask[s] & ~attacked) ++total;
      const uint64_t f = freeMask[r];
      colMask &= f;
      d1 = (d1 & f) << 1;
      d2 = (d2 & f) >> 1;
    }
    return total;
  }

  // placed: queen bits put in THIS row so far. count: queens on the board so far.
  // colMask/d1/d2: attacks that arrive at this row from above.
  void go(int row, int seg, uint64_t placed, int count,
          uint64_t colMask, uint64_t d1, uint64_t d2) {
    if (row == n) {
      if (!collect) { if (count > best) { best = count; goal = best + 1; } }
      else if (count == best) { res.push_back(cur); }
      return;
    }

    const int k = segStart[row] + seg;               // this stretch's number over the whole board
    if (count + (segStart[n] - k) < goal) return;    // prune: stretches left, 1 queen max each
    if (seg == 0 && count + liveStretches(row, colMask, d1, d2) < goal) return;   // prune: only stretches with a free cell

    if (k == segStart[row + 1]) {                    // no stretches left in this row
      const uint64_t f = freeMask[row];
      go(row + 1, 0, 0, count,
         (colMask | placed) & f,                     // column attacks stop at walls
         ((d1 | placed) & f) << 1,                   // trim at walls first, then shift
         ((d2 | placed) & f) >> 1);
      return;
    }

    uint64_t cand = segMask[k] & ~(colMask | d1 | d2);  // this stretch, minus attacked cells
    while (cand) {
      const uint64_t bit = cand & -cand;
      cand ^= bit;
      cur.push_back({row, __builtin_ctzll(bit)});
      go(row, seg + 1, placed | bit, count + 1, colMask, d1, d2);   // queen here
      cur.pop_back();
    }
    go(row, seg + 1, placed, count, colMask, d1, d2);                // no queen in this stretch
  }
};

}  // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
  Walled w;
  w.n = n;
  w.freeMask.assign(n, 0);
  w.segStart.assign(n + 1, 0);

  for (int r = 0; r < n; ++r) {
    w.segStart[r] = static_cast<int>(w.segMask.size());
    uint64_t run = 0;                      // the stretch being built
    for (int c = 0; c < n; ++c) {
      if (grid[r][c] == '.') {
        run |= 1ULL << c;
        w.freeMask[r] |= 1ULL << c;
      } else {
        if (run) w.segMask.push_back(run);
        run = 0;
      }
    }
    if (run) w.segMask.push_back(run);     // the end of the row also ends a stretch
  }
  w.segStart[n] = static_cast<int>(w.segMask.size());

  w.go(0, 0, 0, 0, 0, 0, 0);               // first run: find the most queens
  w.collect = true;
  w.goal = w.best;                         // second run: store every board with that many
  w.go(0, 0, 0, 0, 0, 0, 0);
  return std::move(w.res);   // intentional: a member isn't moved automatically on return
}