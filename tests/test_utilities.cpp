#define BOOST_TEST_MODULE utilities_test
#include <boost/test/unit_test.hpp>

#include <chrono>
#include <string>
#include <vector>

import usos_rpc.utilities;

BOOST_AUTO_TEST_SUITE(utilities_tests)

BOOST_AUTO_TEST_CASE(test_split) {
    // Basic split with single-character delimiter
    auto res1 = usos_rpc::split("apple,banana,cherry", ",");
    std::vector<std::string> expected1 = { "apple", "banana", "cherry" };
    BOOST_CHECK_EQUAL_COLLECTIONS(res1.begin(), res1.end(), expected1.begin(), expected1.end());

    // Multi-character delimiter
    auto res2 = usos_rpc::split("one::two::three", "::");
    std::vector<std::string> expected2 = { "one", "two", "three" };
    BOOST_CHECK_EQUAL_COLLECTIONS(res2.begin(), res2.end(), expected2.begin(), expected2.end());

    // Delimiter at start, middle, and end
    auto res3 = usos_rpc::split(",a,,b,", ",");
    std::vector<std::string> expected3 = { "", "a", "", "b", "" };
    BOOST_CHECK_EQUAL_COLLECTIONS(res3.begin(), res3.end(), expected3.begin(), expected3.end());

    // Delimiter not found in string
    auto res4 = usos_rpc::split("single_word", ",");
    std::vector<std::string> expected4 = { "single_word" };
    BOOST_CHECK_EQUAL_COLLECTIONS(res4.begin(), res4.end(), expected4.begin(), expected4.end());

    // Empty input string
    auto res5 = usos_rpc::split("", ",");
    std::vector<std::string> expected5 = { "" };
    BOOST_CHECK_EQUAL_COLLECTIONS(res5.begin(), res5.end(), expected5.begin(), expected5.end());
}

BOOST_AUTO_TEST_CASE(test_strip) {
    // Whitespace on both ends
    BOOST_TEST(usos_rpc::strip("  hello world  ") == "hello world");

    // Various whitespace characters (tabs, newlines, carriage returns)
    BOOST_TEST(usos_rpc::strip("\t\r\n test \n\r\t") == "test");

    // No whitespace at all
    BOOST_TEST(usos_rpc::strip("clean") == "clean");

    // Only whitespace
    BOOST_TEST(usos_rpc::strip("   \t\n  ") == "");

    // Empty string
    BOOST_TEST(usos_rpc::strip("") == "");

    // Leading whitespace only
    BOOST_TEST(usos_rpc::strip("   leading") == "leading");

    // Trailing whitespace only
    BOOST_TEST(usos_rpc::strip("trailing   ") == "trailing");
}

BOOST_AUTO_TEST_CASE(test_join) {
    // Range of strings
    std::vector<std::string> words = { "alpha", "beta", "gamma" };
    BOOST_TEST(usos_rpc::join(words, ',') == "alpha,beta,gamma");
    BOOST_TEST(usos_rpc::join(words, ' ') == "alpha beta gamma");

    // Single element range
    std::vector<std::string> single = { "lonely" };
    BOOST_TEST(usos_rpc::join(single, ':') == "lonely");

    // Empty range
    std::vector<std::string> empty;
    BOOST_TEST(usos_rpc::join(empty, ',') == "");

    // Numeric range
    std::vector<int> numbers = { 1, 2, 3, 4 };
    BOOST_TEST(usos_rpc::join(numbers, '-') == "1-2-3-4");
}

BOOST_AUTO_TEST_CASE(test_min_duration) {
    using namespace std::chrono_literals;

    // Identical duration types
    BOOST_TEST((usos_rpc::min_duration(10s, 20s) == 10s));
    BOOST_TEST((usos_rpc::min_duration(30s, 15s) == 15s));
    BOOST_TEST((usos_rpc::min_duration(10s, 10s) == 10s));

    // Mixed duration types (seconds and minutes)
    BOOST_TEST((usos_rpc::min_duration(50s, 1min) == 50s));
    BOOST_TEST((usos_rpc::min_duration(2h, 90min) == 90min));
    BOOST_TEST((usos_rpc::min_duration(1500ms, 1s) == 1000ms));
}

BOOST_AUTO_TEST_CASE(test_const_string_length) {
    static_assert(usos_rpc::const_string_length("hello") == 5);
    static_assert(usos_rpc::const_string_length("") == 0);
    static_assert(usos_rpc::const_string_length("1234567890") == 10);
    BOOST_TEST(usos_rpc::const_string_length("test") == 4);
}

BOOST_AUTO_TEST_SUITE_END()
