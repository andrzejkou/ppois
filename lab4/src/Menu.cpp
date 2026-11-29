#include "Menu.hpp"
#include "graph.hpp"
#include "sorts.hpp"
#include "student.hpp"

#include <algorithm>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void help(std::ostream& output) {
    output << "Commands:\n"
           << "sort selection|bucket asc|desc <integers...>\n"
           << "students selection|bucket asc|desc (demo, by average mark)\n"
           << "vertex <value> | edge <u> <v> | remove_vertex <value> | remove_edge <u> <v>\n"
           << "has_vertex <value> | has_edge <u> <v> | degree <value> | edge_degree <u> <v>\n"
           << "adjacent <value> | incident <value> | show | reverse | counts | clear\n"
           << "erase_vertex <value> | erase_edge <u> <v> | copy | help | exit\n";
}

template <typename T>
T read(std::istream& input) {
    T value{};
    if (!(input >> value)) {
        throw std::invalid_argument("Missing or invalid argument");
    }
    return value;
}

void requireEnd(std::istream& input) {
    std::string extra;
    if (input >> extra) {
        throw std::invalid_argument("Unexpected argument");
    }
}

bool descending(std::istream& input) {
    const auto direction = read<std::string>(input);
    if (direction != "asc" && direction != "desc") {
        throw std::invalid_argument("Expected asc or desc");
    }
    return direction == "desc";
}

template <typename Container, typename Key>
void sortValues(Container& values, const std::string& algorithm, bool reverse, Key key) {
    auto order = [&](const auto& first, const auto& second) {
        return reverse ? key(first) > key(second) : key(first) < key(second);
    };
    if (algorithm == "selection") {
        selectionSort(values, order);
    } else if (algorithm == "bucket") {
        bucketSort(values, key, order);
    } else {
        throw std::invalid_argument("Unknown sorting algorithm");
    }
}

template <typename Iterator>
void printRange(Iterator first, Iterator last, std::ostream& output) {
    std::for_each(first, last, [&](const auto& value) { output << value << '\n'; });
}

template <typename Iterator>
void printEdges(Iterator first, Iterator last, std::ostream& output) {
    std::for_each(first, last, [&](const auto& edge) {
        output << edge.first << " -- " << edge.second << '\n';
    });
}

void sortNumbers(std::istream& input, std::ostream& output) {
    const auto algorithm = read<std::string>(input);
    const bool reverse = descending(input);
    std::vector<int> values;
    std::string token;
    while (input >> token) {
        std::istringstream number(token);
        const auto value = read<int>(number);
        requireEnd(number);
        values.push_back(value);
    }
    sortValues(values, algorithm, reverse, [](int number) { return number; });
    printRange(values.begin(), values.end(), output);
}

void sortStudents(std::istream& input, std::ostream& output) {
    const auto algorithm = read<std::string>(input);
    const bool reverse = descending(input);
    requireEnd(input);
    Student students[] = {{1, "Anna", 8.4}, {2, "Max", 6.5}, {3, "Kate", 9.8}};
    sortValues(students, algorithm, reverse, [](const Student& student) { return student.averageMark(); });
    printRange(std::begin(students), std::end(students), output);
}

using IntGraph = Graph<int>;

void eraseVertex(IntGraph& graph, int value) {
    auto position = std::find(graph.begin(), graph.end(), value);
    graph.erase(position);
}

void eraseEdge(IntGraph& graph, int first, int second) {
    if (second < first) {
        std::swap(first, second);
    }
    auto position = std::find(graph.edge_begin(), graph.edge_end(), std::make_pair(first, second));
    graph.erase(position);
}

bool oneVertex(const std::string& command, IntGraph& graph, std::istream& input, std::ostream& output) {
    if (command != "vertex" && command != "remove_vertex" && command != "has_vertex" &&
        command != "degree" && command != "adjacent" && command != "incident" && command != "erase_vertex") {
        return false;
    }
    const auto value = read<int>(input);
    requireEnd(input);
    if (command == "vertex") { graph.add_vertex(value); }
    else if (command == "remove_vertex") { graph.remove_vertex(value); }
    else if (command == "has_vertex") { output << graph.has_vertex(value) << '\n'; }
    else if (command == "degree") { output << graph.degree(value) << '\n'; }
    else if (command == "adjacent") { printRange(graph.adjacent_vertex_begin(value), graph.adjacent_vertex_end(value), output); }
    else if (command == "incident") { printEdges(graph.incident_edge_begin(value), graph.incident_edge_end(value), output); }
    else { eraseVertex(graph, value); }
    return true;
}

bool twoVertices(const std::string& command, IntGraph& graph, std::istream& input, std::ostream& output) {
    if (command != "edge" && command != "remove_edge" && command != "has_edge" &&
        command != "edge_degree" && command != "erase_edge") {
        return false;
    }
    const auto first = read<int>(input);
    const auto second = read<int>(input);
    requireEnd(input);
    if (command == "edge") { graph.add_edge(first, second); }
    else if (command == "remove_edge") { graph.remove_edge(first, second); }
    else if (command == "has_edge") { output << graph.has_edge(first, second) << '\n'; }
    else if (command == "edge_degree") { output << graph.edge_degree(first, second) << '\n'; }
    else { eraseEdge(graph, first, second); }
    return true;
}

void noArguments(const std::string& command, IntGraph& graph, std::ostream& output) {
    if (command == "show") { output << graph << '\n'; }
    else if (command == "reverse") {
        printRange(graph.rbegin(), graph.rend(), output);
        printEdges(graph.edge_rbegin(), graph.edge_rend(), output);
    }
    else if (command == "counts") { output << graph.vertex_count() << " vertices, " << graph.edge_count() << " edges\n"; }
    else if (command == "clear") { graph.clear(); }
    else if (command == "copy") {
        IntGraph copied(graph);
        IntGraph assigned;
        assigned = copied;
        output << "Copy equal: " << (assigned == graph) << '\n';
    }
    else if (command == "help") { help(output); }
    else { throw std::invalid_argument("Unknown command"); }
}

bool dispatch(const std::string& command, IntGraph& graph, std::istream& input, std::ostream& output) {
    if (command == "exit") {
        requireEnd(input);
        return false;
    }
    if (command == "sort") { sortNumbers(input, output); }
    else if (command == "students") { sortStudents(input, output); }
    else if (!oneVertex(command, graph, input, output) && !twoVertices(command, graph, input, output)) {
        requireEnd(input);
        noArguments(command, graph, output);
    }
    return true;
}

} // namespace

void runMenu(std::istream& input, std::ostream& output) {
    IntGraph graph;
    help(output);
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream arguments(line);
        std::string command;
        if (!(arguments >> command)) {
            continue;
        }
        try {
            if (!dispatch(command, graph, arguments, output)) {
                return;
            }
        } catch (const std::exception& error) {
            output << "Error: " << error.what() << '\n';
        }
    }
}
