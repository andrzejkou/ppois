#pragma once
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace test {
inline int checks = 0;
inline int failures = 0;
inline int cases = 0;
inline void check(bool condition, const char* expression, const char* file, int line) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << file << ':' << line << ": failed: " << expression << '\n';
    }
}
template <typename Exception, typename Function>
void throws(Function&& function, const char* expression, const char* file, int line) {
    bool caught = false;
    try { function(); }
    catch (const Exception&) { caught = true; }
    catch (...) {}
    check(caught, expression, file, line);
}
template <typename Function>
void run(const char* name, Function&& function) {
    ++cases;
    const int before = failures;
    try { function(); }
    catch (const std::exception& error) {
        ++failures;
        std::cerr << name << ": unexpected exception: " << error.what() << '\n';
    }
    catch (...) { ++failures; }
    std::cout << (before == failures ? "PASS " : "FAIL ") << name << '\n';
}
inline int finish() {
    std::cout << cases << " cases, " << checks << " checks, " << failures << " failures\n";
    return failures == 0 ? 0 : 1;
}
}
#define CHECK(...) ::test::check(static_cast<bool>((__VA_ARGS__)), #__VA_ARGS__, __FILE__, __LINE__)
#define CHECK_THROWS(type, ...) ::test::throws<type>([&] { (void)(__VA_ARGS__); }, #__VA_ARGS__, __FILE__, __LINE__)
