#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace bucket_detail {

template <typename T, typename Predicate>
void insertionSort(std::vector<T>& bucket, Predicate order) {
    for (auto current = std::next(bucket.begin(), bucket.empty() ? 0 : 1);
         current != bucket.end(); ++current) {
        auto position = current;
        while (position != bucket.begin() && order(*position, *std::prev(position))) {
            std::iter_swap(position, std::prev(position));
            --position;
        }
    }
}

template <typename T, typename Predicate>
std::vector<T> collect(std::vector<std::vector<T>>& buckets, Predicate order, bool reverse = false) {
    std::vector<T> result;
    auto append = [&](auto& bucket) {
        insertionSort(bucket, order);
        result.insert(result.end(), std::make_move_iterator(bucket.begin()),
                      std::make_move_iterator(bucket.end()));
    };
    if (reverse) {
        std::for_each(buckets.rbegin(), buckets.rend(), append);
    } else {
        std::for_each(buckets.begin(), buckets.end(), append);
    }
    return result;
}

inline std::size_t bucketIndex(long double value, long double minimum,
                               long double maximum, std::size_t count) {
    if (minimum == maximum) {
        return 0;
    }
    // Halving before subtraction avoids overflow for extreme floating-point keys.
    const auto width = maximum - minimum;
    const auto ratio = std::isfinite(width) ? (value - minimum) / width
        : (value / 2 - minimum / 2) / (maximum / 2 - minimum / 2);
    return std::min(count - 1, static_cast<std::size_t>(ratio * count));
}

} // namespace bucket_detail

// Generic bucket sort: sample ordered splitters, then distribute by comparator.
// Works for non-numeric values too (e.g. strings or custom objects).
template <typename Container, typename Predicate = std::less<>>
void bucketSort(Container& container, Predicate order = {}) {
    using T = typename std::iterator_traits<decltype(std::begin(container))>::value_type;
    std::vector<T> values(std::begin(container), std::end(container));
    if (values.size() < 2) {
        return;
    }
    const auto count = static_cast<std::size_t>(std::sqrt(values.size())) + 1;
    std::vector<T> splitters;
    for (std::size_t index = 1; index < count; ++index) {
        splitters.push_back(values[index * values.size() / count]);
    }
    bucket_detail::insertionSort(splitters, order);
    std::vector<std::vector<T>> buckets(count);
    for (const auto& value : values) {
        const auto position = std::upper_bound(splitters.begin(), splitters.end(), value, order);
        buckets[static_cast<std::size_t>(position - splitters.begin())].push_back(value);
    }
    auto result = bucket_detail::collect(buckets, order);
    std::move(result.begin(), result.end(), std::begin(container));
}

// Classical numeric bucket sort. The key must be finite and the comparator
// must order buckets monotonically by key (ascending or descending).
template <typename Container, typename KeyExtractor, typename Predicate>
void bucketSort(Container& container, KeyExtractor key, Predicate order) {
    using T = typename std::iterator_traits<decltype(std::begin(container))>::value_type;
    using Key = std::decay_t<decltype(key(std::declval<const T&>()))>;
    static_assert(std::is_arithmetic_v<Key>, "Bucket key must be numeric");
    std::vector<T> values(std::begin(container), std::end(container));
    if (values.empty()) {
        return;
    }
    std::vector<long double> keys;
    for (const auto& value : values) {
        const auto numeric = static_cast<long double>(key(value));
        if (!std::isfinite(numeric)) {
            throw std::invalid_argument("Bucket key must be finite");
        }
        keys.push_back(numeric);
    }
    const auto bounds = std::minmax_element(keys.begin(), keys.end());
    const auto minIndex = static_cast<std::size_t>(bounds.first - keys.begin());
    const auto maxIndex = static_cast<std::size_t>(bounds.second - keys.begin());
    const bool reverse = *bounds.first != *bounds.second && order(values[maxIndex], values[minIndex]);
    std::vector<std::vector<T>> buckets(values.size());
    for (std::size_t index = 0; index < values.size(); ++index) {
        const auto bucket = bucket_detail::bucketIndex(keys[index], *bounds.first, *bounds.second, buckets.size());
        buckets[bucket].push_back(values[index]);
    }
    auto result = bucket_detail::collect(buckets, order, reverse);
    if (!std::is_sorted(result.begin(), result.end(), order)) {
        throw std::invalid_argument("Comparator is inconsistent with bucket key");
    }
    std::move(result.begin(), result.end(), std::begin(container));
}
