#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <ostream>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Simple undirected graph. Vertices are unique; loops and parallel edges are forbidden.
// T must be copyable and strictly ordered by operator< (and equality comparable for ==).
template <typename T>
class Graph {
public:
    using value_type = T;
    using edge_type = std::pair<T, T>;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = const T&;
    using const_reference = const T&;

private:
    using EdgeSet = std::set<edge_type>;
    using Adjacency = std::map<T, EdgeSet>;
    Adjacency adjacency_;
    // Auxiliary index: each canonical edge occurs once here and in both adjacency lists.
    EdgeSet edges_;
    size_type revision_ = 0;
    enum class Kind { Vertex, Edge, Incident, Adjacent };

    template <Kind kind, bool isConst>
    class Iterator {
        using Base = std::conditional_t<kind == Kind::Vertex,
            typename Adjacency::const_iterator, typename EdgeSet::const_iterator>;
        friend class Graph;
        template <Kind, bool> friend class Iterator;
        const Graph* owner_ = nullptr;
        const T* scope_ = nullptr;
        size_type revision_ = 0;
        Base current_{};
        Base first_{};
        Base last_{};

        Iterator(const Graph* owner, Base current, Base first, Base last, const T* scope = nullptr)
            : owner_(owner), scope_(scope), revision_(owner->revision_),
              current_(current), first_(first), last_(last) {}

        void validate() const {
            if (!owner_ || revision_ != owner_->revision_) {
                throw std::invalid_argument("Unbound or invalidated graph iterator");
            }
        }
        void validateDereference() const {
            validate();
            if (current_ == last_) {
                throw std::out_of_range("Cannot dereference end iterator");
            }
        }

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using iterator_concept = std::bidirectional_iterator_tag;
        using value_type = std::conditional_t<kind == Kind::Vertex || kind == Kind::Adjacent, T, edge_type>;
        using difference_type = std::ptrdiff_t;
        // Like std::set, keys cannot be modified through either iterator type.
        using reference = const value_type&;
        using pointer = const value_type*;

        Iterator() = default;
        template <bool enabled = isConst, typename = std::enable_if_t<enabled>>
        Iterator(const Iterator<kind, false>& other)
            : owner_(other.owner_), scope_(other.scope_), revision_(other.revision_),
              current_(other.current_), first_(other.first_), last_(other.last_) {}

        reference operator*() const {
            validateDereference();
            if constexpr (kind == Kind::Vertex) {
                return current_->first;
            } else if constexpr (kind == Kind::Adjacent) {
                return current_->first < *scope_ || *scope_ < current_->first
                    ? current_->first : current_->second;
            } else {
                return *current_;
            }
        }
        pointer operator->() const { return &operator*(); }
        Iterator& operator++() {
            validateDereference();
            ++current_;
            return *this;
        }
        Iterator operator++(int) {
            auto previous = *this;
            ++*this;
            return previous;
        }
        Iterator& operator--() {
            validate();
            if (current_ == first_) {
                throw std::out_of_range("Cannot decrement begin iterator");
            }
            --current_;
            return *this;
        }
        Iterator operator--(int) {
            auto previous = *this;
            --*this;
            return previous;
        }
        template <bool otherConst>
        bool operator==(const Iterator<kind, otherConst>& other) const {
            if (owner_ != other.owner_) {
                return false;
            }
            if (!owner_) {
                return true;
            }
            validate();
            other.validate();
            return scope_ == other.scope_ && current_ == other.current_;
        }
        template <bool otherConst>
        bool operator!=(const Iterator<kind, otherConst>& other) const {
            return !(*this == other);
        }
    };

    static edge_type canonical(const T& first, const T& second) {
        return second < first ? edge_type(second, first) : edge_type(first, second);
    }
    static bool equivalent(const T& first, const T& second) {
        return !(first < second) && !(second < first);
    }
    auto requireVertex(const T& value) const {
        auto position = adjacency_.find(value);
        if (position == adjacency_.end()) {
            throw std::out_of_range("Vertex does not exist");
        }
        return position;
    }
    auto requireVertex(const T& value) {
        auto position = adjacency_.find(value);
        if (position == adjacency_.end()) {
            throw std::out_of_range("Vertex does not exist");
        }
        return position;
    }
    template <Kind kind, bool isConst>
    auto localIterator(const T& value, bool end) const {
        auto vertex = requireVertex(value);
        const auto& list = vertex->second;
        return Iterator<kind, isConst>(this, end ? list.end() : list.begin(), list.begin(), list.end(), &vertex->first);
    }
    template <Kind kind, bool isConst>
    void validateErase(const Iterator<kind, isConst>& position) const {
        if (position.owner_ != this) {
            throw std::invalid_argument("Iterator belongs to another graph");
        }
        position.validateDereference();
    }
    void removeExistingEdge(const edge_type& edge) {
        adjacency_.at(edge.first).erase(edge);
        adjacency_.at(edge.second).erase(edge);
        edges_.erase(edge);
    }
    void invalidate() noexcept { ++revision_; }

public:
    using iterator = Iterator<Kind::Vertex, false>;
    using const_iterator = Iterator<Kind::Vertex, true>;
    using edge_iterator = Iterator<Kind::Edge, false>;
    using const_edge_iterator = Iterator<Kind::Edge, true>;
    using incident_edge_iterator = Iterator<Kind::Incident, false>;
    using const_incident_edge_iterator = Iterator<Kind::Incident, true>;
    using adjacent_vertex_iterator = Iterator<Kind::Adjacent, false>;
    using const_adjacent_vertex_iterator = Iterator<Kind::Adjacent, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    using reverse_edge_iterator = std::reverse_iterator<edge_iterator>;
    using const_reverse_edge_iterator = std::reverse_iterator<const_edge_iterator>;
    using reverse_incident_edge_iterator = std::reverse_iterator<incident_edge_iterator>;
    using const_reverse_incident_edge_iterator = std::reverse_iterator<const_incident_edge_iterator>;
    using reverse_adjacent_vertex_iterator = std::reverse_iterator<adjacent_vertex_iterator>;
    using const_reverse_adjacent_vertex_iterator = std::reverse_iterator<const_adjacent_vertex_iterator>;

    Graph() = default;
    Graph(const Graph& other) : adjacency_(other.adjacency_), edges_(other.edges_) {}
    ~Graph() = default;
    Graph& operator=(const Graph& other) {
        if (this != &other) {
            Graph copy(other);
            adjacency_.swap(copy.adjacency_);
            edges_.swap(copy.edges_);
            invalidate();
        }
        return *this;
    }
    bool empty() const noexcept { return adjacency_.empty(); }
    size_type vertex_count() const noexcept { return adjacency_.size(); }
    size_type edge_count() const noexcept { return edges_.size(); }
    void clear() noexcept {
        adjacency_.clear();
        edges_.clear();
        invalidate();
    }
    bool has_vertex(const T& value) const { return adjacency_.find(value) != adjacency_.end(); }
    bool has_edge(const T& first, const T& second) const {
        return edges_.find(canonical(first, second)) != edges_.end();
    }
    const_reference at(const T& value) const { return requireVertex(value)->first; }
    size_type degree(const T& value) const { return requireVertex(value)->second.size(); }
    size_type edge_degree(const T& first, const T& second) const {
        if (!has_edge(first, second)) {
            throw std::out_of_range("Edge does not exist");
        }
        return degree(first) + degree(second) - 2;
    }
    void add_vertex(const T& value) {
        if (!adjacency_.try_emplace(value).second) {
            throw std::invalid_argument("Vertex already exists");
        }
        invalidate();
    }
    void add_edge(const T& first, const T& second) {
        auto source = requireVertex(first);
        auto target = requireVertex(second);
        if (equivalent(first, second) || has_edge(first, second)) {
            throw std::invalid_argument("Loops and duplicate edges are forbidden");
        }
        const auto edge = canonical(source->first, target->first);
        insertEdge(source->second, target->second, edge);
        invalidate();
    }
    void remove_edge(const T& first, const T& second) {
        if (!has_edge(first, second)) {
            throw std::out_of_range("Edge does not exist");
        }
        removeExistingEdge(canonical(first, second));
        invalidate();
    }
    void remove_vertex(const T& value) {
        auto position = requireVertex(value);
        while (!position->second.empty()) {
            const auto edge = *position->second.begin();
            removeExistingEdge(edge);
        }
        adjacency_.erase(position);
        invalidate();
    }
    void erase(const_iterator position) {
        validateErase(position);
        remove_vertex(*position);
    }
    void erase(const_edge_iterator position) {
        validateErase(position);
        const auto edge = *position;
        remove_edge(edge.first, edge.second);
    }
    bool operator==(const Graph& other) const { return adjacency_ == other.adjacency_; }
    bool operator!=(const Graph& other) const { return !(*this == other); }
    bool operator<(const Graph& other) const { return adjacency_ < other.adjacency_; }
    bool operator>(const Graph& other) const { return other < *this; }
    bool operator<=(const Graph& other) const { return !(other < *this); }
    bool operator>=(const Graph& other) const { return !(*this < other); }

private:
    void insertEdge(EdgeSet& source, EdgeSet& target, const edge_type& edge) {
        const auto global = edges_.insert(edge).first;
        try {
            const auto local = source.insert(edge).first;
            try {
                target.insert(edge);
            } catch (...) {
                source.erase(local);
                throw;
            }
        } catch (...) {
            edges_.erase(global);
            throw;
        }
    }

public:
    iterator begin() {
        return iterator(this, adjacency_.begin(), adjacency_.begin(), adjacency_.end());
    }
    const_iterator begin() const {
        return const_iterator(this, adjacency_.begin(), adjacency_.begin(), adjacency_.end());
    }
    const_iterator cbegin() const { return begin(); }
    iterator end() {
        return iterator(this, adjacency_.end(), adjacency_.begin(), adjacency_.end());
    }
    const_iterator end() const {
        return const_iterator(this, adjacency_.end(), adjacency_.begin(), adjacency_.end());
    }
    const_iterator cend() const { return end(); }
    reverse_iterator rbegin() { return reverse_iterator(end()); }
    const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
    const_reverse_iterator crbegin() const { return rbegin(); }
    reverse_iterator rend() { return reverse_iterator(begin()); }
    const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }
    const_reverse_iterator crend() const { return rend(); }

    edge_iterator edge_begin() {
        return edge_iterator(this, edges_.begin(), edges_.begin(), edges_.end());
    }
    const_edge_iterator edge_begin() const {
        return const_edge_iterator(this, edges_.begin(), edges_.begin(), edges_.end());
    }
    const_edge_iterator edge_cbegin() const { return edge_begin(); }
    edge_iterator edge_end() {
        return edge_iterator(this, edges_.end(), edges_.begin(), edges_.end());
    }
    const_edge_iterator edge_end() const {
        return const_edge_iterator(this, edges_.end(), edges_.begin(), edges_.end());
    }
    const_edge_iterator edge_cend() const { return edge_end(); }
    reverse_edge_iterator edge_rbegin() { return reverse_edge_iterator(edge_end()); }
    const_reverse_edge_iterator edge_rbegin() const { return const_reverse_edge_iterator(edge_end()); }
    const_reverse_edge_iterator edge_crbegin() const { return edge_rbegin(); }
    reverse_edge_iterator edge_rend() { return reverse_edge_iterator(edge_begin()); }
    const_reverse_edge_iterator edge_rend() const { return const_reverse_edge_iterator(edge_begin()); }
    const_reverse_edge_iterator edge_crend() const { return edge_rend(); }

    incident_edge_iterator incident_edge_begin(const T& value) {
        return localIterator<Kind::Incident, false>(value, false);
    }
    const_incident_edge_iterator incident_edge_begin(const T& value) const {
        return localIterator<Kind::Incident, true>(value, false);
    }
    const_incident_edge_iterator incident_edge_cbegin(const T& value) const { return incident_edge_begin(value); }
    incident_edge_iterator incident_edge_end(const T& value) {
        return localIterator<Kind::Incident, false>(value, true);
    }
    const_incident_edge_iterator incident_edge_end(const T& value) const {
        return localIterator<Kind::Incident, true>(value, true);
    }
    const_incident_edge_iterator incident_edge_cend(const T& value) const { return incident_edge_end(value); }
    reverse_incident_edge_iterator incident_edge_rbegin(const T& value) {
        return reverse_incident_edge_iterator(incident_edge_end(value));
    }
    const_reverse_incident_edge_iterator incident_edge_rbegin(const T& value) const {
        return const_reverse_incident_edge_iterator(incident_edge_end(value));
    }
    const_reverse_incident_edge_iterator incident_edge_crbegin(const T& value) const { return incident_edge_rbegin(value); }
    reverse_incident_edge_iterator incident_edge_rend(const T& value) {
        return reverse_incident_edge_iterator(incident_edge_begin(value));
    }
    const_reverse_incident_edge_iterator incident_edge_rend(const T& value) const {
        return const_reverse_incident_edge_iterator(incident_edge_begin(value));
    }
    const_reverse_incident_edge_iterator incident_edge_crend(const T& value) const { return incident_edge_rend(value); }

    adjacent_vertex_iterator adjacent_vertex_begin(const T& value) {
        return localIterator<Kind::Adjacent, false>(value, false);
    }
    const_adjacent_vertex_iterator adjacent_vertex_begin(const T& value) const {
        return localIterator<Kind::Adjacent, true>(value, false);
    }
    const_adjacent_vertex_iterator adjacent_vertex_cbegin(const T& value) const { return adjacent_vertex_begin(value); }
    adjacent_vertex_iterator adjacent_vertex_end(const T& value) {
        return localIterator<Kind::Adjacent, false>(value, true);
    }
    const_adjacent_vertex_iterator adjacent_vertex_end(const T& value) const {
        return localIterator<Kind::Adjacent, true>(value, true);
    }
    const_adjacent_vertex_iterator adjacent_vertex_cend(const T& value) const { return adjacent_vertex_end(value); }
    reverse_adjacent_vertex_iterator adjacent_vertex_rbegin(const T& value) {
        return reverse_adjacent_vertex_iterator(adjacent_vertex_end(value));
    }
    const_reverse_adjacent_vertex_iterator adjacent_vertex_rbegin(const T& value) const {
        return const_reverse_adjacent_vertex_iterator(adjacent_vertex_end(value));
    }
    const_reverse_adjacent_vertex_iterator adjacent_vertex_crbegin(const T& value) const { return adjacent_vertex_rbegin(value); }
    reverse_adjacent_vertex_iterator adjacent_vertex_rend(const T& value) {
        return reverse_adjacent_vertex_iterator(adjacent_vertex_begin(value));
    }
    const_reverse_adjacent_vertex_iterator adjacent_vertex_rend(const T& value) const {
        return const_reverse_adjacent_vertex_iterator(adjacent_vertex_begin(value));
    }
    const_reverse_adjacent_vertex_iterator adjacent_vertex_crend(const T& value) const { return adjacent_vertex_rend(value); }

    friend std::ostream& operator<<(std::ostream& output, const Graph& graph) {
        output << "Vertices:";
        std::for_each(graph.cbegin(), graph.cend(), [&](const T& vertex) { output << ' ' << vertex; });
        output << "\nEdges:";
        std::for_each(graph.edge_cbegin(), graph.edge_cend(), [&](const edge_type& edge) {
            output << " (" << edge.first << ", " << edge.second << ')';
        });
        return output;
    }
};
