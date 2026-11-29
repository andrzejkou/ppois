#include "Test.hpp"
#include "sorts.hpp"
#include "student.hpp"
#include <algorithm>
#include <array>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <vector>

void integerSorts() {
    const std::vector<std::vector<int>> inputs = {{}, {1}, {4, 4, 4}, {1, 2, 3}, {3, 2, 1}, {4, -2, 8, 0, 4, -2}};
    for (const auto& input : inputs) {
        auto expected = input;
        std::sort(expected.begin(), expected.end());
        auto actual = input;
        selectionSort(actual);
        CHECK(actual == expected);
        actual = input;
        bucketSort(actual);
        CHECK(actual == expected);
        actual = input;
        bucketSort(actual, [](int value) { return value; }, std::less<>{});
        CHECK(actual == expected);
        std::reverse(expected.begin(), expected.end());
        actual = input;
        selectionSort(actual, std::greater<>{});
        CHECK(actual == expected);
        actual = input;
        bucketSort(actual, std::greater<>{});
        CHECK(actual == expected);
        actual = input;
        bucketSort(actual, [](int value) { return value; }, std::greater<>{});
        CHECK(actual == expected);
    }
}

void arraysAndStrings() {
    int selection[] = {6, 1, -1, 3};
    selectionSort(selection);
    CHECK(std::is_sorted(std::begin(selection), std::end(selection)));
    double numeric[] = {1.2, -4.5, 8.5, 1.2};
    bucketSort(numeric, [](double value) { return value; }, std::less<>{});
    CHECK(std::is_sorted(std::begin(numeric), std::end(numeric)));
    std::string words[] = {"z", "alpha", "beta", "alpha"};
    bucketSort(words);
    CHECK(std::is_sorted(std::begin(words), std::end(words)));
    selectionSort(words, std::greater<>{});
    CHECK(std::is_sorted(std::begin(words), std::end(words), std::greater<>{}));
    std::vector<std::string> list = {"gamma", "a", "long", "b"};
    auto length = [](const auto& first, const auto& second) { return first.size() < second.size(); };
    bucketSort(list, length);
    CHECK(std::is_sorted(list.begin(), list.end(), length));
    CHECK(list.size() == 4);
    selectionSort(list.begin(), list.end(), std::less<>{});
    CHECK(std::is_sorted(list.begin(), list.end()));
}

void students() {
    Student first(1, "Anna", 8.2), second(2, "Max", 6), third(3, "Kate", 9);
    CHECK(first.id() == 1 && first.name() == "Anna" && first.averageMark() == 8.2);
    CHECK(first < second && !(second < first));
    CHECK(first == first && !(first == second));
    CHECK(!(first == Student(1, "Other", 8.2)));
    CHECK(!(first == Student(1, "Anna", 7)));
    std::ostringstream output;
    output << first;
    CHECK(output.str() == "1 Anna 8.2");
    auto key = [](const Student& student) { return student.averageMark(); };
    auto less = [&](const Student& left, const Student& right) { return key(left) < key(right); };
    auto greater = [&](const Student& left, const Student& right) { return key(left) > key(right); };
    Student raw[] = {third, first, second};
    selectionSort(raw, less);
    CHECK(raw[0] == second && raw[1] == first && raw[2] == third);
    bucketSort(raw, key, greater);
    CHECK(raw[0] == third && raw[1] == first && raw[2] == second);
    std::vector<Student> values = {third, second, first};
    selectionSort(values);
    CHECK(values == std::vector<Student>({first, second, third}));
    bucketSort(values, less);
    CHECK(values == std::vector<Student>({second, first, third}));
    bucketSort(values, key, greater);
    CHECK(values == std::vector<Student>({third, first, second}));
    CHECK_THROWS(std::invalid_argument, Student(0, "A", 5));
    CHECK_THROWS(std::invalid_argument, Student(1, "", 5));
    CHECK_THROWS(std::invalid_argument, Student(1, "A", -1));
    CHECK_THROWS(std::invalid_argument, Student(1, "A", 11));
    CHECK_THROWS(std::invalid_argument, Student(1, "A", std::numeric_limits<double>::infinity()));
}

void numericErrors() {
    std::vector<double> bad = {0, std::numeric_limits<double>::quiet_NaN()};
    CHECK_THROWS(std::invalid_argument, bucketSort(bad, [](double value) { return value; }, std::less<>{}));
    const long double max = std::numeric_limits<long double>::max();
    std::vector<long double> extreme = {max, 0, -max};
    bucketSort(extreme, [](long double value) { return value; }, std::less<>{});
    CHECK(std::is_sorted(extreme.begin(), extreme.end()));
    std::vector<int> incompatible = {-3, 1, 2, 0};
    auto byAbs = [](int first, int second) { return std::abs(first) < std::abs(second); };
    const auto original = incompatible;
    CHECK_THROWS(std::invalid_argument, bucketSort(incompatible, [](int value) { return value; }, byAbs));
    CHECK(incompatible == original);
}

void randomCases() {
    std::mt19937 generator(42);
    std::uniform_int_distribution<int> distribution(-100, 100);
    for (int size = 0; size < 80; ++size) {
        std::vector<int> values(static_cast<std::size_t>(size));
        for (auto& value : values) { value = distribution(generator); }
        auto expected = values;
        std::sort(expected.begin(), expected.end());
        auto selection = values;
        auto numeric = values;
        selectionSort(selection);
        bucketSort(numeric, [](int value) { return value; }, std::less<>{});
        bucketSort(values);
        CHECK(selection == expected && numeric == expected && values == expected);
    }
}

int main() {
    test::run("Integer boundary cases", integerSorts);
    test::run("Arrays and strings", arraysAndStrings);
    test::run("Student model and sorting", students);
    test::run("Numeric keys and exceptions", numericErrors);
    test::run("Random comparison with std::sort", randomCases);
    return test::finish();
}
