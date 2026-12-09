#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"

namespace {  // names in here belong to this file only

void place(int row, int n, uint64_t full,
           std::vector<int>& cols,
           std::vector<std::vector<int>>& res,
           uint64_t used, uint64_t ld, uint64_t rd, uint64_t avail) {
  if (row == n) {
    res.push_back(cols);
    return;
  }

  while (avail) {
    const uint64_t bit = avail & -avail;
    avail ^= bit;
    cols[row] = __builtin_ctzll(bit);

    const uint64_t u2 = used | bit;
    const uint64_t l2 = (ld | bit) << 1;
    const uint64_t r2 = (rd | bit) >> 1;
    const uint64_t next = full & ~(u2 | l2 | r2);       // the free columns of the next row
    if (next != 0 || row + 1 == n) place(row + 1, n, full, cols, res, u2, l2, r2, next);
  }
}


}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> res;
  std::vector<int> cols(n, -1);
  uint64_t full = (1ULL << n) - 1;

  // all solutions whose row-0 queen is in column c
  auto startWith = [&](int c) {
    const uint64_t bit = 1ULL << c;
    const uint64_t l = bit << 1;
    const uint64_t r = bit >> 1;
    cols[0] = c;
    place(1, n, full, cols, res, bit, l, r, full & ~(bit | l | r));
  };


  const int half = n / 2;
  for (int c = 0; c < half; ++c) startWith(c);
  const size_t left = res.size();        // size of the left block
  if (n % 2 == 1) startWith(half);          // middle column: never mirrored

  res.reserve(res.size() + left);

  for (size_t i = left; i-- > 0; ) {         // left block, walked BACKWARDS
    std::vector<int> m(n);
    for (int r = 0; r < n; ++r) m[r] =  n - 1 - res[i][r];
    res.push_back(std::move(m));
  }
  return res;
}