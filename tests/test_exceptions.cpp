#define BOOST_TEST_MODULE exceptions_test
#include <boost/test/unit_test.hpp>

#include <exception>
#include <format>
#include <ostream>
#include <string>

import usos_rpc.exceptions;

namespace usos_rpc {
    std::ostream& operator<<(std::ostream& os, ExceptionType type) {
        return os << std::format("{}", type);
    }
}

BOOST_AUTO_TEST_SUITE(exceptions_tests)

BOOST_AUTO_TEST_CASE(test_exception_type_formatting) {
    using enum usos_rpc::ExceptionType;

    BOOST_TEST(std::format("{}", IO) == "filesystem");
    BOOST_TEST(std::format("{}", CURL) == "networking");
    BOOST_TEST(std::format("{}", ICALENDAR) == "iCalendar parsing");
    BOOST_TEST(std::format("{}", ARGUMENTS) == "wrong arguments");
    BOOST_TEST(std::format("{}", DISCORD) == "Discord");
    BOOST_TEST(std::format("{}", CONFIG) == "wrong config");
    BOOST_TEST(std::format("{}", REGISTRY) == "registry");
    BOOST_TEST(std::format("{}", SYSTEMD) == "systemd command");
    BOOST_TEST(std::format("{}", IPC) == "IPC");
}

BOOST_AUTO_TEST_CASE(test_exception_constructors_and_what) {
    // C-string constructor
    usos_rpc::Exception e1(usos_rpc::ExceptionType::IO, "File not found");
    BOOST_TEST(std::string(e1.what()) == "File not found");

    // std::string constructor
    std::string msg = "Network timeout";
    usos_rpc::Exception e2(usos_rpc::ExceptionType::CURL, msg);
    BOOST_TEST(std::string(e2.what()) == "Network timeout");

    // std::format constructor
    usos_rpc::Exception e3(
        usos_rpc::ExceptionType::CONFIG, "Invalid value {} in section '{}'", 42, "server"
    );
    BOOST_TEST(std::string(e3.what()) == "Invalid value 42 in section 'server'");
}

BOOST_AUTO_TEST_CASE(test_exception_formatting) {
    usos_rpc::Exception e(usos_rpc::ExceptionType::CONFIG, "Missing required key");
    auto formatted = std::format("{}", e);
    BOOST_TEST(formatted == "wrong config: Missing required key");
}

BOOST_AUTO_TEST_CASE(test_polymorphic_catch) {
    bool caught = false;
    try {
        throw usos_rpc::Exception(usos_rpc::ExceptionType::ARGUMENTS, "Bad argument");
    } catch (const std::exception& e) {
        caught = true;
        BOOST_TEST(std::string(e.what()) == "Bad argument");
    }
    BOOST_TEST(caught);
}

BOOST_AUTO_TEST_SUITE_END()
