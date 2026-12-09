#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"

namespace {  // names in here belong to this file only

void place(int row, int n, uint64_t full,
           std::vector<int>& cols,
           std::vector<std::vector<int>>& res,
           uint64_t used, uint64_t ld, uint64_t rd) {
  if (row == n) {
    res.push_back(cols);
    return;
  }

  uint64_t avail = full & ~(used | ld | rd);  // columns available for this row
  while (avail) {
    uint64_t bit = avail & -avail;     // lowest free column, as one bit
    avail ^= bit;                      // remove it so the loop moves on
    cols[row] = __builtin_ctzll(bit);  // bit -> column number

    place(row + 1, n, full, cols, res,
          used  | bit,
          (ld | bit) << 1,
          (rd | bit) >> 1);  
  }
}


}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> res;
  std::vector<int> cols(n, -1);

  uint64_t full = (1ULL << n) - 1;

  place(0, n, full, cols, res, 0, 0, 0);
  return res;
}