#pragma once

#include "dtsort5_full.hh"

#include <array>
#include <cstdint>
#include <iterator>
#include <utility>

/**
 * Stable Ford-Johnson (merge-insertion) sort specialized for ten elements.
 *
 * The algorithm sorts indices and applies one final permutation, so payloads
 * are not moved while the comparison schedule is being evaluated. Its
 * worst-case comparison count is 5 + 7 + 2 + 2 + 3 + 3 = 22.
 */
template <typename RandomAccessIterator, typename Compare>
DT_ALWAYS_INLINE
inline DT_RETURN_TYPE
dtsort10fj(const RandomAccessIterator &first,
           [[maybe_unused]] const RandomAccessIterator &last,
           const Compare &compare) {
  assert(last - first == 10);

  using index_t = std::uint8_t;
  struct Pair {
    index_t lower;
    index_t upper;
  };

  // Compare by value, then by original position for stable ordering. Choosing
  // the comparison direction from the indices needs only one comparator call.
  auto lessIndex = [&](index_t lhs, index_t rhs) {
    if (lhs < rhs)
      return !compare(*(first + rhs), *(first + lhs));
    return compare(*(first + lhs), *(first + rhs));
  };

  std::array<Pair, 5> pairs;
  for (index_t i = 0; i < 5; ++i) {
    index_t lhs = 2 * i;
    index_t rhs = lhs + 1;
    if (lessIndex(rhs, lhs))
      pairs[i] = {rhs, lhs};
    else
      pairs[i] = {lhs, rhs};
  }

  dtsort5(pairs.begin(), pairs.end(),
          [&](const Pair &lhs, const Pair &rhs) {
            return lessIndex(lhs.upper, rhs.upper);
          });

  // b1 is known to precede a1. The remaining maxima are already ordered.
  std::array<index_t, 10> chain{};
  size_t chainSize = 0;
  chain[chainSize++] = pairs[0].lower;
  for (const Pair &pair : pairs)
    chain[chainSize++] = pair.upper;

  auto insertPending = [&](index_t pending, index_t partner) {
    size_t bound = 0;
    while (chain[bound] != partner)
      ++bound;

    // The partner is excluded: pending < partner is already known.
    size_t lower = 0;
    size_t upper = bound;
    while (lower < upper) {
      size_t middle = lower + (upper - lower) / 2;
      if (lessIndex(pending, chain[middle]))
        upper = middle;
      else
        lower = middle + 1;
    }

    for (size_t i = chainSize; i > lower; --i)
      chain[i] = chain[i - 1];
    chain[lower] = pending;
    ++chainSize;
  };

  // Jacobsthal insertion order keeps each search window at 2^k - 1 entries.
  insertPending(pairs[2].lower, pairs[2].upper); // b3
  insertPending(pairs[1].lower, pairs[1].upper); // b2
  insertPending(pairs[4].lower, pairs[4].upper); // b5
  insertPending(pairs[3].lower, pairs[3].upper); // b4

  bool alreadySorted = true;
  for (index_t i = 0; i < 10; ++i) {
    if (chain[i] != i) {
      alreadySorted = false;
      break;
    }
  }
  if (alreadySorted)
    DT_RETURN_SORTED

  using value_t =
      typename std::iterator_traits<RandomAccessIterator>::value_type;
  std::array<bool, 10> moved{};
  for (index_t start = 0; start < 10; ++start) {
    if (moved[start] || chain[start] == start)
      continue;

    value_t temporary(std::move(*(first + start)));
    index_t current = start;
    while (chain[current] != start) {
      index_t source = chain[current];
      *(first + current) = std::move(*(first + source));
      moved[current] = true;
      current = source;
    }
    *(first + current) = std::move(temporary);
    moved[current] = true;
  }

  DT_RETURN
}
