#include "Test.hpp"
#include "Menu.hpp"
#include <sstream>
#include <string>

void commands() {
    std::istringstream input(
        "\nhelp\nsort selection asc 5 -2 1\nsort bucket desc 1 5 -2\n"
        "students selection asc\nstudents bucket desc\n"
        "vertex 1\nvertex 2\nvertex 3\nedge 2 1\nedge 2 3\n"
        "has_vertex 1\nhas_edge 1 2\ndegree 2\nedge_degree 1 2\n"
        "adjacent 2\nincident 2\nshow\nreverse\ncounts\ncopy\n"
        "erase_edge 2 1\nremove_edge 2 3\nerase_vertex 1\nremove_vertex 2\nclear\ncounts\nexit\n");
    std::ostringstream output;
    runMenu(input, output);
    const auto text = output.str();
    CHECK(text.find("-2\n1\n5\n") != std::string::npos);
    CHECK(text.find("5\n1\n-2\n") != std::string::npos);
    CHECK(text.find("2 Max 6.5\n1 Anna 8.4\n3 Kate 9.8") != std::string::npos);
    CHECK(text.find("3 Kate 9.8\n1 Anna 8.4\n2 Max 6.5") != std::string::npos);
    CHECK(text.find("Vertices: 1 2 3\nEdges: (1, 2) (2, 3)") != std::string::npos);
    CHECK(text.find("1 -- 2\n2 -- 3") != std::string::npos);
    CHECK(text.find("3 vertices, 2 edges") != std::string::npos);
    CHECK(text.find("Copy equal: 1") != std::string::npos);
    CHECK(text.find("0 vertices, 0 edges") != std::string::npos);
    CHECK(text.find("Error:") == std::string::npos);
}

void invalidInput() {
    std::istringstream input("unknown\nvertex\nvertex 1 extra\nvertex 1\nvertex 1\n"
        "edge 1 2\nsort other asc 1\nsort selection bad 1\nsort bucket asc a\n"
        "sort selection asc 99999999999999999\nstudents bucket asc extra\nexit extra\ncounts\n");
    std::ostringstream output;
    runMenu(input, output);
    const auto text = output.str();
    CHECK(text.find("Unknown command") != std::string::npos);
    CHECK(text.find("Missing or invalid argument") != std::string::npos);
    CHECK(text.find("Unexpected argument") != std::string::npos);
    CHECK(text.find("Vertex already exists") != std::string::npos);
    CHECK(text.find("Vertex does not exist") != std::string::npos);
    CHECK(text.find("Unknown sorting algorithm") != std::string::npos);
    CHECK(text.find("Expected asc or desc") != std::string::npos);
    CHECK(text.find("1 vertices, 0 edges") != std::string::npos);
}

int main() {
    test::run("Console commands", commands);
    test::run("Invalid input and EOF", invalidInput);
    return test::finish();
}
