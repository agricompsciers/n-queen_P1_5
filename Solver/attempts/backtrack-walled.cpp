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
  Board cur;                       // queens placed so far
  std::vector<Board> res;          // best boards so far

  // placed: queen bits put in THIS row so far. count: queens on the board so far.
  // colMask/d1/d2: attacks that arrive at this row from above.
    void go(int row, int seg, uint64_t placed, int count,
          uint64_t colMask, uint64_t d1, uint64_t d2) {
    if (row == n) {
      if (count > best) { best = count; res.clear(); res.push_back(cur); }
      else if (count == best) { res.push_back(cur); }
      return;
    }

    const int k = segStart[row] + seg;               // this stretch's number over the whole board
    if (count + (segStart[n] - k) < best) return;    // prune: stretches left, 1 queen max each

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

  w.go(0, 0, 0, 0, 0, 0, 0);
  return std::move(w.res);   // intentional: a member isn't moved automatically on return
}