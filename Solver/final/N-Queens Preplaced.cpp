#include <cstdint>
#include <cstdlib>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

void place(int row, int n, uint64_t full, uint64_t fixedRows,
           const std::vector<uint64_t>& blocked,
           std::vector<int>& cols,
           std::vector<std::vector<int>>& res,
           uint64_t used, uint64_t ld, uint64_t rd) {
  if (row == n) {
    res.push_back(cols);
    return;
  }

  if ((fixedRows >> row) & 1) {   // a locked queen lives in this row: nothing to choose
    place(row + 1, n, full, fixedRows, blocked, cols, res,
          used, ld << 1, rd >> 1);
    return;
  }

  uint64_t avail = full & ~(used | ld | rd | blocked[row]);  
  while (avail) {
    uint64_t bit = avail & -avail;     // lowest free column, as one bit
    avail ^= bit;                      // remove it so the loop moves on
    cols[row] = __builtin_ctzll(bit);  // bit -> column number

    place(row + 1, n, full, fixedRows, blocked, cols, res,
      used  | bit,
      (ld | bit) << 1,
      (rd | bit) >> 1);
  }
}

}  // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
  std::vector<std::vector<int>> res;
  std::vector<int> cols(n, -1);
  std::vector<uint64_t> blocked(n, 0);
  uint64_t fixedRows = 0;
  uint64_t full = (1ULL << n) - 1;

  // STEP A if two locked queens attack each other there is no solution -> return the empty res
  for (size_t i = 0; i < preplaced.size(); ++i)
    for (size_t j = i + 1; j < preplaced.size(); ++j)
      if (preplaced[i].first == preplaced[j].first ||  // same row
          preplaced[i].second == preplaced[j].second || // same column
          preplaced[i].first - preplaced[i].second == preplaced[j].first - preplaced[j].second || // same right diagonal
          preplaced[i].first + preplaced[i].second == preplaced[j].first + preplaced[j].second) { // same left diagonal
        return res;
      }

  // STEP B: write the locked queens in once, and fill blocked[]
  for (const auto& q : preplaced) {
    const int r0 = q.first, c0 = q.second;
    cols[r0] = c0;
    fixedRows |= 1ULL << r0;
    const uint64_t colBit = 1ULL << c0;

    cols[r0] = c0;
    fixedRows |= (1ULL << r0);

    // Rows above r0: distance d = r0 - r (> 0)
    for (int r = 0; r < r0; ++r) {
      const int d = r0 - r;
      uint64_t b = colBit;
      if (c0 - d >= 0) b |= (1ULL << (c0 - d));
      if (c0 + d < n) b |= (1ULL << (c0 + d));
      blocked[r] |= b;
    }

    // Row r0 itself: distance d = 0, so only column c0 is blocked
    blocked[r0] |= colBit;

    // Rows below r0: distance d = r - r0 (> 0)
    for (int r = r0 + 1; r < n; ++r) {
      const int d = r - r0;
      uint64_t b = colBit;
      if (c0 - d >= 0) b |= (1ULL << (c0 - d));
      if (c0 + d < n) b |= (1ULL << (c0 + d));
      blocked[r] |= b;
  }
}
  place(0, n, full, fixedRows, blocked, cols, res, 0, 0, 0);
  return res;
}