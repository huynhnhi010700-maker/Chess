#pragma once
// Mini test framework: khong can tai them thu vien nao (GoogleTest, Catch2...).
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace tf {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failuresInCurrentTest() {
    static int n = 0;
    return n;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

inline void reportFailure(const char* file, int line, const std::string& message) {
    ++failuresInCurrentTest();
    std::cerr << "    FAIL " << file << ":" << line << "  " << message << "\n";
}

template <typename A, typename B>
void checkEq(const A& a, const B& b, const char* ea, const char* eb, const char* file, int line) {
    if (!(a == b)) {
        std::ostringstream os;
        os << ea << " == " << eb << "  (got " << a << " vs " << b << ")";
        reportFailure(file, line, os.str());
    }
}

}  // namespace tf

#define TEST(name)                                                    \
    static void test_##name();                                        \
    static tf::Registrar registrar_##name(#name, test_##name);        \
    static void test_##name()

#define CHECK(cond)                                                   \
    do { if (!(cond)) tf::reportFailure(__FILE__, __LINE__, #cond); } while (0)

#define CHECK_FALSE(cond) CHECK(!(cond))

#define CHECK_EQ(a, b) tf::checkEq((a), (b), #a, #b, __FILE__, __LINE__)
