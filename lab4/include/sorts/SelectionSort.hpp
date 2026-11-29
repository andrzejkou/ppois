#pragma once

#include <algorithm>
#include <functional>
#include <iterator>

// Sort a mutable range using a strict weak ordering.
template <typename Iterator, typename Predicate>
void selectionSort(Iterator first, Iterator last, Predicate order) {
    for (auto current = first; current != last; ++current) {
        auto best = current;
        for (auto candidate = std::next(current); candidate != last; ++candidate) {
            if (order(*candidate, *best)) {
                best = candidate;
            }
        }
        if (best != current) {
            std::iter_swap(current, best);
        }
    }
}

template <typename Container, typename Predicate = std::less<>>
void selectionSort(Container& container, Predicate order = {}) {
    selectionSort(std::begin(container), std::end(container), order);
}
