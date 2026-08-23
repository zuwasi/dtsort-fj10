#pragma once
#include "DecisionTree.hh"
#include "GsMode.hh"
#include "Matrix.hh"
#include "PartialMatrix.hh"
#include "Solutions.hh"
#include "debug.hh"
#include <numeric>
#include <stdexcept>

/**
 * Legacy unit tests previously scattered in production headers.
 */

namespace UnitTests {

inline void require(bool condition, const char *message) {
  if (!condition)
    throw std::runtime_error(message);
}

inline void test_Matrix() {
  Debugn("test_Matrix()");
  const N_t N = 5;
  Matrix<N> m;
  Debugn("Created new Matrix()");
  Debugn(m.str_long());

  Debugn("Setting (1,0) and (2,4) to 1");
  m.set(1, 0, true);
  m.set(2, 4, true);
  Debugn(m.str_long());
  Debugn("Short representation is: " << m.str_short());
  Debugn("Lower only short representation is: " << m.str_short_lower());

  Debugn("Setting lower triangular to 0");
  m.setLowerTriangular(0);
  Debugn(m.str_long());

  Debugn("Setting upper triangular to 1");
  m.setUpperTriangular(1);
  Debugn(m.str_long());
}

inline void test_PartialMatrix() {
  PartialMatrix<4> pm;
  pm.set(1, 0, true);
  pm.set(2, 1, false);
  Debugn("test_PartialMatrix()");
  Debugn("PartialMatrix\n" << pm.str_short_lower());
  Debugn("PartialMatrix\n" << pm.str_long());
}

inline void test_PermMatrix4() {
  Debugn("test_PermMatrix4()");
  // Placeholder for legacy test
}

inline void test_GroupSortedSolutions() {
  Solutions<4> compact({2, 2});
  auto &full = Solutions<4>::getInstance();
  auto groupIndices = Matrix<4>::getGroupSortedIndices({2, 2});

  size_t compactIndex = 0;
  for (const auto &solution : full.all) {
    bool groupSorted = true;
    for (size_t index : groupIndices) {
      if (solution.data[index]) {
        groupSorted = false;
        break;
      }
    }
    if (groupSorted) {
      require(compactIndex < compact.all.size(),
              "too few compact group-sorted solutions");
      require(compact.all[compactIndex].perm.data == solution.perm.data,
              "compact group-sorted solution order differs from full set");
      ++compactIndex;
    }
  }
  require(compactIndex == 6, "wrong gs22 solution count");
  require(compactIndex == compact.all.size(),
          "too many compact group-sorted solutions");

  PartialMatrix<4> partial;
  for (size_t index : groupIndices)
    partial.set(index, false);
  std::vector<size_t> candidates(compact.all.size());
  std::iota(candidates.begin(), candidates.end(), 0);
  auto root = buildTree(partial, candidates, compact);

  for (size_t i = 0; i < compact.all.size(); ++i) {
    const DTNode<4> *node = root.get();
    while (!node->isLeaf()) {
      node = compact.all[i].data[node->splitIndex()]
                 ? node->trueChild.get()
                 : node->falseChild.get();
    }
    require(node->matchingSolutions[0] == i,
            "compact solution reached the wrong decision-tree leaf");
  }

  bool rejectedInvalidLayout = false;
  try {
    Solutions<4> invalid({3, 0, 1});
  } catch (const std::invalid_argument &) {
    rejectedInvalidLayout = true;
  }
  require(rejectedInvalidLayout, "zero-sized group was accepted");
  require(!isGsMode("gs40"), "invalid gs mode was accepted");
}

inline void run_all() {
  test_Matrix();
  test_PartialMatrix();
  test_PermMatrix4();
  test_GroupSortedSolutions();
}

} // namespace UnitTests
