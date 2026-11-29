#include "Test.hpp"
#include "graph.hpp"
#include "student.hpp"
#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

using IntGraph = Graph<int>;
using Edge = IntGraph::edge_type;

IntGraph sample() {
    IntGraph graph;
    for (int value : {4, 2, 1, 3}) { graph.add_vertex(value); }
    graph.add_edge(2, 1);
    graph.add_edge(3, 2);
    graph.add_edge(1, 3);
    return graph;
}

template <typename Iterator>
void checkRange(Iterator first, Iterator last, const std::vector<typename Iterator::value_type>& expected) {
    using Category = typename std::iterator_traits<Iterator>::iterator_category;
    static_assert(std::is_same_v<Category, std::bidirectional_iterator_tag>);
    CHECK(std::vector<typename Iterator::value_type>(first, last) == expected);
    CHECK(std::distance(first, last) == static_cast<std::ptrdiff_t>(expected.size()));
    auto current = first;
    for (const auto& value : expected) {
        CHECK(*current == value);
        CHECK(*current.operator->() == value);
        auto previous = current++;
        CHECK(*previous == value);
    }
    CHECK(current == last);
    for (auto value = expected.rbegin(); value != expected.rend(); ++value) {
        auto previous = current--;
        CHECK(previous != current);
        CHECK(*current == *value);
    }
    CHECK(current == first);
}

void basicOperations() {
    IntGraph graph;
    CHECK(graph.empty() && graph.vertex_count() == 0 && graph.edge_count() == 0);
    CHECK(!graph.has_vertex(1) && !graph.has_edge(1, 2));
    graph = sample();
    CHECK(!graph.empty() && graph.vertex_count() == 4 && graph.edge_count() == 3);
    CHECK(graph.has_vertex(2) && graph.at(2) == 2);
    CHECK(graph.has_edge(2, 1) && graph.has_edge(1, 2) && !graph.has_edge(1, 4));
    CHECK(graph.degree(1) == 2 && graph.degree(4) == 0);
    CHECK(graph.edge_degree(1, 2) == 2);
    graph.add_edge(4, 1);
    CHECK(graph.edge_degree(1, 2) == 3 && graph.degree(4) == 1);
    graph.remove_edge(1, 4);
    CHECK(graph.edge_count() == 3 && graph.degree(4) == 0);
    graph.remove_vertex(2);
    CHECK(!graph.has_vertex(2) && graph.vertex_count() == 3 && graph.edge_count() == 1);
    CHECK(graph.degree(1) == 1 && graph.has_edge(3, 1));
    graph.remove_vertex(4);
    CHECK(graph.vertex_count() == 2 && graph.edge_count() == 1);
    graph.clear();
    CHECK(graph.empty() && graph.edge_count() == 0);
}

void copyAndComparison() {
    auto graph = sample();
    IntGraph copy(graph);
    CHECK(copy == graph && !(copy != graph));
    IntGraph assigned;
    assigned.add_vertex(99);
    assigned = graph;
    CHECK(assigned == graph && !assigned.has_vertex(99));
    const auto& self = assigned;
    assigned = self;
    CHECK(assigned == graph);
    copy.remove_vertex(2);
    CHECK(graph.has_vertex(2) && copy != graph && graph.edge_count() == 3);
    CHECK((copy < graph) != (graph < copy));
    CHECK((copy > graph) == (graph < copy));
    CHECK((copy <= graph) == (copy < graph));
    CHECK((copy >= graph) == (copy > graph));
    CHECK(graph <= assigned && graph >= assigned && !(graph < assigned) && !(graph > assigned));
    IntGraph other;
    for (int vertex : {3, 1, 4, 2}) { other.add_vertex(vertex); }
    other.add_edge(3, 1);
    other.add_edge(1, 2);
    other.add_edge(2, 3);
    CHECK(other == graph);
    other.remove_edge(2, 3);
    CHECK(other != graph);
    IntGraph empty;
    CHECK(empty < graph && graph > empty);
}

void verticesAndEdges() {
    auto graph = sample();
    const auto& fixed = graph;
    const std::vector<int> vertices = {1, 2, 3, 4};
    const std::vector<int> reverseVertices = {4, 3, 2, 1};
    const std::vector<Edge> edges = {{1, 2}, {1, 3}, {2, 3}};
    const std::vector<Edge> reverseEdges = {{2, 3}, {1, 3}, {1, 2}};
    checkRange(graph.begin(), graph.end(), vertices);
    checkRange(fixed.begin(), fixed.end(), vertices);
    checkRange(graph.cbegin(), graph.cend(), vertices);
    checkRange(graph.rbegin(), graph.rend(), reverseVertices);
    checkRange(fixed.rbegin(), fixed.rend(), reverseVertices);
    checkRange(graph.crbegin(), graph.crend(), reverseVertices);
    checkRange(graph.edge_begin(), graph.edge_end(), edges);
    checkRange(fixed.edge_begin(), fixed.edge_end(), edges);
    checkRange(graph.edge_cbegin(), graph.edge_cend(), edges);
    checkRange(graph.edge_rbegin(), graph.edge_rend(), reverseEdges);
    checkRange(fixed.edge_rbegin(), fixed.edge_rend(), reverseEdges);
    checkRange(graph.edge_crbegin(), graph.edge_crend(), reverseEdges);
    IntGraph::const_iterator vertex = graph.begin();
    IntGraph::const_edge_iterator edge = graph.edge_begin();
    CHECK(vertex == graph.begin() && graph.begin() == vertex);
    CHECK(edge == graph.edge_begin() && graph.edge_begin() == edge);
    static_assert(!std::is_same_v<IntGraph::iterator, IntGraph::const_iterator>);
    static_assert(std::is_const_v<std::remove_reference_t<decltype(*vertex)>>);
    IntGraph empty;
    CHECK(empty.begin() == empty.end() && empty.edge_begin() == empty.edge_end());
    CHECK(empty.rbegin() == empty.rend());
    CHECK(empty.edge_rbegin() == empty.edge_rend());
}

void localIterators() {
    auto graph = sample();
    const auto& fixed = graph;
    const std::vector<int> adjacent = {1, 3}, reverseAdjacent = {3, 1};
    const std::vector<Edge> incident = {{1, 2}, {2, 3}}, reverseIncident = {{2, 3}, {1, 2}};
    checkRange(graph.adjacent_vertex_begin(2), graph.adjacent_vertex_end(2), adjacent);
    checkRange(fixed.adjacent_vertex_begin(2), fixed.adjacent_vertex_end(2), adjacent);
    checkRange(graph.adjacent_vertex_cbegin(2), graph.adjacent_vertex_cend(2), adjacent);
    checkRange(graph.adjacent_vertex_rbegin(2), graph.adjacent_vertex_rend(2), reverseAdjacent);
    checkRange(fixed.adjacent_vertex_rbegin(2), fixed.adjacent_vertex_rend(2), reverseAdjacent);
    checkRange(graph.adjacent_vertex_crbegin(2), graph.adjacent_vertex_crend(2), reverseAdjacent);
    checkRange(graph.incident_edge_begin(2), graph.incident_edge_end(2), incident);
    checkRange(fixed.incident_edge_begin(2), fixed.incident_edge_end(2), incident);
    checkRange(graph.incident_edge_cbegin(2), graph.incident_edge_cend(2), incident);
    checkRange(graph.incident_edge_rbegin(2), graph.incident_edge_rend(2), reverseIncident);
    checkRange(fixed.incident_edge_rbegin(2), fixed.incident_edge_rend(2), reverseIncident);
    checkRange(graph.incident_edge_crbegin(2), graph.incident_edge_crend(2), reverseIncident);
    IntGraph::const_adjacent_vertex_iterator neighbor = graph.adjacent_vertex_begin(2);
    IntGraph::const_incident_edge_iterator edge = graph.incident_edge_begin(2);
    CHECK(neighbor == graph.adjacent_vertex_begin(2));
    CHECK(edge == graph.incident_edge_begin(2));
    CHECK(graph.incident_edge_begin(1) != graph.incident_edge_begin(2));
    CHECK(graph.adjacent_vertex_begin(1) != graph.adjacent_vertex_begin(2));
    CHECK(graph.adjacent_vertex_begin(4) == graph.adjacent_vertex_end(4));
    CHECK(graph.incident_edge_begin(4) == graph.incident_edge_end(4));
    CHECK(graph.adjacent_vertex_rbegin(4) == graph.adjacent_vertex_rend(4));
    CHECK(graph.incident_edge_rbegin(4) == graph.incident_edge_rend(4));
}

void errorsAndErase() {
    auto graph = sample();
    CHECK_THROWS(std::invalid_argument, graph.add_vertex(1));
    CHECK_THROWS(std::invalid_argument, graph.add_edge(1, 1));
    CHECK_THROWS(std::invalid_argument, graph.add_edge(2, 1));
    CHECK_THROWS(std::out_of_range, graph.add_edge(1, 99));
    CHECK_THROWS(std::out_of_range, graph.add_edge(99, 1));
    CHECK_THROWS(std::out_of_range, graph.at(99));
    CHECK_THROWS(std::out_of_range, graph.degree(99));
    CHECK_THROWS(std::out_of_range, graph.edge_degree(1, 4));
    CHECK_THROWS(std::out_of_range, graph.remove_edge(1, 4));
    CHECK_THROWS(std::out_of_range, graph.remove_vertex(99));
    CHECK_THROWS(std::out_of_range, graph.adjacent_vertex_begin(99));
    CHECK_THROWS(std::out_of_range, graph.incident_edge_end(99));
    CHECK_THROWS(std::out_of_range, graph.erase(graph.end()));
    CHECK_THROWS(std::out_of_range, graph.erase(graph.edge_end()));
    CHECK_THROWS(std::out_of_range, *graph.end());
    CHECK_THROWS(std::out_of_range, ++graph.end());
    CHECK_THROWS(std::out_of_range, --graph.begin());
    IntGraph another;
    CHECK(graph.begin() != another.begin());
    CHECK_THROWS(std::invalid_argument, graph.erase(another.begin()));
    CHECK_THROWS(std::invalid_argument, graph.erase(another.edge_begin()));
    IntGraph::iterator unbound, otherUnbound;
    CHECK(unbound == otherUnbound);
    CHECK_THROWS(std::invalid_argument, *unbound);
    const auto stale = graph.begin();
    const auto staleEdge = graph.edge_begin();
    graph.erase(graph.edge_begin());
    CHECK(!graph.has_edge(1, 2) && graph.edge_count() == 2);
    CHECK_THROWS(std::invalid_argument, *stale);
    CHECK_THROWS(std::invalid_argument, graph.erase(stale));
    CHECK_THROWS(std::invalid_argument, graph.erase(staleEdge));
    CHECK_THROWS(std::invalid_argument, stale == graph.begin());
    graph.erase(graph.cbegin());
    CHECK(!graph.has_vertex(1) && graph.edge_count() == 1);
    graph.erase(graph.edge_cbegin());
    CHECK(graph.edge_count() == 0);
    auto old = graph.begin();
    graph = another;
    CHECK_THROWS(std::invalid_argument, *old);
}

void otherTypesAndOutput() {
    Graph<std::string> graph;
    graph.add_vertex("C");
    graph.add_vertex("A");
    graph.add_vertex("B");
    graph.add_edge("C", "A");
    graph.add_edge("B", "A");
    CHECK(graph.at("A") == "A" && graph.degree("A") == 2);
    CHECK(graph.begin()->size() == 1);
    std::ostringstream output;
    output << graph;
    CHECK(output.str() == "Vertices: A B C\nEdges: (A, B) (A, C)");
    Graph<Student> students;
    Student first(1, "A", 8), second(2, "B", 9);
    students.add_vertex(first);
    students.add_vertex(second);
    students.add_edge(second, first);
    CHECK(students.edge_count() == 1 && students.begin()->id() == 1);
    CHECK(students.adjacent_vertex_begin(first)->id() == 2);
    CHECK(students.incident_edge_begin(second)->first == first);
    Graph<Student> copy(students);
    CHECK(copy == students);
    students.remove_vertex(first);
    CHECK(students.edge_count() == 0 && copy.edge_count() == 1);
}

int main() {
    test::run("Graph operations", basicOperations);
    test::run("Copy and comparison", copyAndComparison);
    test::run("Vertex and edge iterators", verticesAndEdges);
    test::run("Incident and adjacent iterators", localIterators);
    test::run("Exceptions, invalidation and erase", errorsAndErase);
    test::run("Generic vertex types and stream output", otherTypesAndOutput);
    return test::finish();
}
