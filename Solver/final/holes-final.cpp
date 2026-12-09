#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

const long long REJECT_EVERY = 1000;

struct Holed {
  int n = 0;
  uint64_t full = 0;                  // n one-bits
  bool dbg = false;                   // cached snapshotsEnabled()
  long long rejected = 0;             // counter for sampling rejected snapshots
  std::vector<uint64_t> freeMask;     // freeMask[r]: bit c = 1 if (r, c) is not a hole
  std::vector<int> cur;               // cur[r] = column of the queen in row r
  std::vector<std::vector<int>> res;  // all solutions

  auto prefix(int count) const {
    std::vector<int> partial(cur.begin(), cur.begin() + count);
    return nq::queensOf(partial);
  }

  bool shouldShowReject() {
    return ++rejected == 1 || rejected % REJECT_EVERY == 0;
  }

  // Forward checking
  bool alive(int row, uint64_t cols, uint64_t d1, uint64_t d2) const {
    uint64_t reach = 0;
    for (int k = 0; row + k < n; ++k) {
      const uint64_t blocked = cols | ((d1 << k) & full) | (d2 >> k);
      const uint64_t avail = freeMask[row + k] & ~blocked;
      if (!avail) return false; 
      reach |= avail;
    }
    return (reach | cols) == full;
  }

  void go(int row, uint64_t cols, uint64_t d1, uint64_t d2) {
    if (row == n) {
      res.push_back(cur);
      if (dbg) {
        NQ_SNAPSHOT(nq::queensOf(cur), "solution " + std::to_string(res.size()));
      }
      return;
    }

    const uint64_t cand = freeMask[row] & ~(cols | d1 | d2);  // not a hole, not attacked

    if (dbg) {
      uint64_t bad = full & ~cand;
      while (bad) {
        const uint64_t b = bad & -bad;
        bad ^= b;
        if (!shouldShowReject()) continue;
        const int c = __builtin_ctzll(b);
        if (!((freeMask[row] >> c) & 1)) {
          snapshot(prefix(row), "rejected: (" + std::to_string(row) + "," +
                                std::to_string(c) + ") is a hole");
        } else {
          auto preview = prefix(row);
          preview.push_back({row, c});
          snapshot(preview, "rejected: conflict at row " + std::to_string(row) +
                            ", col " + std::to_string(c));
        }
      }
    }

    uint64_t rest = cand;
    while (rest) {
      const uint64_t bit = rest & -rest;
      rest ^= bit;
      const int c = __builtin_ctzll(bit);

      const uint64_t nc = cols | bit;
      const uint64_t n1 = ((d1 | bit) << 1) & full;
      const uint64_t n2 = (d2 | bit) >> 1;

      cur[row] = c;
      if (dbg) {
        NQ_SNAPSHOT(prefix(row + 1),
                    "placed at row " + std::to_string(row) + ", col " + std::to_string(c));
      }

      if (alive(row + 1, nc, n1, n2)) {
        go(row + 1, nc, n1, n2);
      } else if (dbg && shouldShowReject()) {
        snapshot(prefix(row + 1), "pruned: dead end after row " + std::to_string(row) +
                                  ", col " + std::to_string(c));
      }

      cur[row] = -1;
      if (dbg) {
        NQ_SNAPSHOT(prefix(row),
                    "backtracked from row " + std::to_string(row) + ", col " + std::to_string(c));
      }
    }
  }
};

}  // namespace

std::vector<std::vector<int>> solveHoles(int n, const std::vector<std::string>& grid) {
  Holed h;
  if (n <= 0 || n > 62 || (int)grid.size() != n) return std::move(h.res);

  h.n = n;
  h.full = (1ULL << n) - 1;
  h.dbg = snapshotsEnabled();
  h.freeMask.assign(n, 0);
  h.cur.assign(n, -1);
  h.res.reserve(16384);

  for (int r = 0; r < n; ++r) {
    for (int c = 0; c < n && c < (int)grid[r].size(); ++c) {
      if (grid[r][c] != 'H') h.freeMask[r] |= 1ULL << c;
    }
  }

  if (!h.alive(0, 0, 0, 0)) return std::move(h.res);

  h.go(0, 0, 0, 0);
  return std::move(h.res);
}