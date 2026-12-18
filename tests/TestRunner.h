#pragma once

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Minimal test harness so the unit tests build and run with no external
// framework: plain C++17 plus CTest.

class TestSuite {
public:
    static TestSuite& instance() {
        static TestSuite suite;
        return suite;
    }

    void add(const std::string& name, std::function<void()> test) {
        tests.push_back({name, std::move(test)});
    }

    int run() {
        int failures = 0;
        for (const auto& t : tests) {
            try {
                t.test();
                std::cout << "[ PASS ] " << t.name << "\n";
            } catch (const std::exception& e) {
                ++failures;
                std::cout << "[ FAIL ] " << t.name << ": " << e.what() << "\n";
            }
        }
        std::cout << (tests.size() - failures) << " / "
                  << tests.size() << " tests passed\n";
        return failures == 0 ? 0 : 1;
    }

private:
    struct Case {
        std::string name;
        std::function<void()> test;
    };
    std::vector<Case> tests;
};

#define TEST(name)                                                     \
    static void unit_test_##name();                                    \
    static const bool registered_##name =                              \
        (TestSuite::instance().add(#name, unit_test_##name), true);    \
    static void unit_test_##name()

#define EXPECT_TRUE(condition)                                         \
    do {                                                              \
        if (!(condition))                                             \
            throw std::runtime_error(std::string(__FILE__) + ":" +    \
                                     std::to_string(__LINE__) +       \
                                     " expected true: " #condition);  \
    } while (false)

#define EXPECT_FALSE(condition) EXPECT_TRUE(!(condition))

#define EXPECT_EQ(actual, expected)                                   \
    do {                                                              \
        const long long a_ = static_cast<long long>(actual);          \
        const long long b_ = static_cast<long long>(expected);        \
        if (a_ != b_)                                                \
            throw std::runtime_error(std::string(__FILE__) + ":" +    \
                                     std::to_string(__LINE__) +       \
                                     " expected " + std::to_string(b_) \
                                     + ", got " + std::to_string(a_));\
    } while (false)
