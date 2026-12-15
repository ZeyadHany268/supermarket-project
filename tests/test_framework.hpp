// A very small test harness: registration, assertions, a summary and an exit
// code ctest can read. No external dependencies, same as the rest of the tree.
#pragma once

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace testing {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failureCount() {
    static int count = 0;
    return count;
}

inline std::string& currentTest() {
    static std::string name;
    return name;
}

inline void fail(const char* file, int line, const std::string& message) {
    ++failureCount();
    std::cout << "  FAIL [" << currentTest() << "] " << file << ":" << line << ": " << message << "\n";
}

struct Registrar {
    Registrar(std::string name, std::function<void()> body) {
        registry().push_back({std::move(name), std::move(body)});
    }
};

inline int runAll(const char* suiteName) {
    // Flush every line: a crash still shows how far the run got.
    std::cout << std::unitbuf;
    std::cout << "== " << suiteName << ": " << registry().size() << " test(s)\n";
    int executed = 0;
    for (const TestCase& test : registry()) {
        currentTest() = test.name;
        const int before = failureCount();
        try {
            test.body();
        } catch (const std::exception& error) {
            fail(__FILE__, __LINE__, std::string("uncaught exception: ") + error.what());
        } catch (...) {
            fail(__FILE__, __LINE__, "uncaught exception of unknown type");
        }
        ++executed;
        if (failureCount() == before) std::cout << "  ok   [" << test.name << "]\n";
    }
    std::cout << "== " << suiteName << ": " << executed << " run, " << failureCount() << " failure(s)\n";
    return failureCount() == 0 ? 0 : 1;
}

}  // namespace testing

#define TEST(name)                                                       \
    static void test_body_##name();                                      \
    static ::testing::Registrar registrar_##name(#name, test_body_##name); \
    static void test_body_##name()

#define CHECK(condition)                                                            \
    do {                                                                            \
        if (!(condition)) ::testing::fail(__FILE__, __LINE__, "CHECK failed: " #condition); \
    } while (false)

#define CHECK_MSG(condition, message)                                       \
    do {                                                                    \
        if (!(condition)) {                                                 \
            std::ostringstream stream_;                                     \
            stream_ << "CHECK failed: " #condition " (" << (message) << ")";  \
            ::testing::fail(__FILE__, __LINE__, stream_.str());             \
        }                                                                   \
    } while (false)

#define CHECK_EQ(actual, expected)                                                          \
    do {                                                                                    \
        const auto& actual_ = (actual);                                                     \
        const auto& expected_ = (expected);                                                 \
        if (!(actual_ == expected_)) {                                                      \
            std::ostringstream stream_;                                                     \
            stream_ << "CHECK_EQ failed: " #actual " == " #expected " (got " << actual_     \
                    << ", expected " << expected_ << ")";                                   \
            ::testing::fail(__FILE__, __LINE__, stream_.str());                             \
        }                                                                                   \
    } while (false)
