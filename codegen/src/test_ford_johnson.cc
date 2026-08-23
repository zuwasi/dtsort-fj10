#include "dtsort10_fj.hh"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {

struct StableItem {
  int key;
  int originalPosition;
};

void require(bool condition, const char *message) {
  if (!condition)
    throw std::runtime_error(message);
}

void verifyDistinctPermutations() {
  std::array<int, 10> input{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  size_t permutations = 0;
  size_t maximumComparisons = 0;
  std::uint64_t totalComparisons = 0;

  do {
    auto sorted = input;
    size_t comparisons = 0;
    dtsort10fj(sorted.begin(), sorted.end(), [&](int lhs, int rhs) {
      ++comparisons;
      return lhs < rhs;
    });

    require(std::is_sorted(sorted.begin(), sorted.end()),
            "Ford-Johnson failed to sort a distinct permutation");
    require(comparisons <= 22,
            "Ford-Johnson exceeded 22 comparisons");
    maximumComparisons = std::max(maximumComparisons, comparisons);
    totalComparisons += comparisons;
    ++permutations;
  } while (std::next_permutation(input.begin(), input.end()));

  require(permutations == 3628800,
          "did not check all ten-element permutations");
  require(maximumComparisons == 22,
          "Ford-Johnson did not exercise the expected worst case");

  std::cout << "Distinct permutations: " << permutations
            << ", average comparisons: "
            << static_cast<double>(totalComparisons) / permutations
            << ", maximum comparisons: " << maximumComparisons << "\n";
}

void verifyDuplicateStability() {
  constexpr std::uint32_t variationCount = 59049; // 3^10
  size_t maximumComparisons = 0;

  for (std::uint32_t variation = 0; variation < variationCount; ++variation) {
    std::array<StableItem, 10> input;
    std::uint32_t digits = variation;
    for (int i = 9; i >= 0; --i) {
      input[i] = {static_cast<int>(digits % 3), i};
      digits /= 3;
    }

    size_t comparisons = 0;
    dtsort10fj(input.begin(), input.end(),
               [&](const StableItem &lhs, const StableItem &rhs) {
                 ++comparisons;
                 return lhs.key < rhs.key;
               });

    require(comparisons <= 22,
            "duplicate input exceeded 22 comparisons");
    maximumComparisons = std::max(maximumComparisons, comparisons);
    for (size_t i = 1; i < input.size(); ++i) {
      require(input[i - 1].key <= input[i].key,
              "duplicate input was not sorted");
      if (input[i - 1].key == input[i].key) {
        require(input[i - 1].originalPosition < input[i].originalPosition,
                "equivalent elements were not stable");
      }
    }
  }

  std::cout << "Ternary duplicate variations: " << variationCount
            << ", maximum comparisons: " << maximumComparisons << "\n";
}

void verifyMoveOnlyPayloadAndComparator() {
  constexpr std::array<int, 10> keys{4, 1, 8, 0, 6, 3, 9, 2, 7, 5};
  std::array<std::unique_ptr<int>, 10> input;
  for (size_t i = 0; i < input.size(); ++i)
    input[i] = std::make_unique<int>(keys[i]);

  size_t comparisons = 0;
  dtsort10fj(input.begin(), input.end(),
             [&](const auto &lhs, const auto &rhs) {
               ++comparisons;
               return *lhs > *rhs;
             });

  require(comparisons <= 22, "move-only input exceeded 22 comparisons");
  for (size_t i = 1; i < input.size(); ++i)
    require(*input[i - 1] > *input[i],
            "move-only input with descending comparator was not sorted");
}

} // namespace

int main() {
  verifyDistinctPermutations();
  verifyDuplicateStability();
  verifyMoveOnlyPayloadAndComparator();
  std::cout << "Ford-Johnson N=10 verification PASSED.\n";
  return 0;
}
