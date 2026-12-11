#define BOOST_TEST_MODULE extract_test
#include <boost/test/unit_test.hpp>

#include <chrono>
#include <optional>
#include <ostream>
#include <vector>

import usos_rpc.commands.extract;
import usos_rpc.exceptions;

namespace usos_rpc::commands {
    std::ostream& operator<<(std::ostream& os, const Command& cmd) {
        switch (cmd) {
            case Command::VERSION:
                return os << "Command::VERSION";
            case Command::CONFIG:
                return os << "Command::CONFIG";
            case Command::HELP:
                return os << "Command::HELP";
            case Command::INSTALL:
                return os << "Command::INSTALL";
            case Command::UNINSTALL:
                return os << "Command::UNINSTALL";
            case Command::BACKGROUND:
                return os << "Command::BACKGROUND";
            case Command::APP:
                return os << "Command::APP";
            case Command::RELOAD:
                return os << "Command::RELOAD";
            case Command::SKIPS:
                return os << "Command::SKIPS";
            case Command::SKIP_ONCE:
                return os << "Command::SKIP_ONCE";
            case Command::SKIP_ALL:
                return os << "Command::SKIP_ALL";
            case Command::SKIP_DAY:
                return os << "Command::SKIP_DAY";
            case Command::RESTORE_ONCE:
                return os << "Command::RESTORE_ONCE";
            case Command::RESTORE_ALL:
                return os << "Command::RESTORE_ALL";
            case Command::RESTORE_DAY:
                return os << "Command::RESTORE_DAY";
            default:
                return os << "Command(" << static_cast<int>(cmd) << ")";
        }
    }
}

BOOST_AUTO_TEST_SUITE(extract_tests)

BOOST_AUTO_TEST_CASE(test_default_app_command) {
    const char* argv[] = { "usos-rpc" };
    auto [command, time] = usos_rpc::commands::parse_command_line_arguments(1, argv);
    BOOST_TEST(command == usos_rpc::commands::Command::APP);
    BOOST_TEST(!time.has_value());
}

BOOST_AUTO_TEST_CASE(test_informational_commands) {
    using enum usos_rpc::commands::Command;

    // Help
    {
        const char* argv[] = { "usos-rpc", "--help" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == HELP);
    }
    {
        const char* argv[] = { "usos-rpc", "-h" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == HELP);
    }
    {
        const char* argv[] = { "usos-rpc", "help" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == HELP);
    }
    {
        const char* argv[] = { "usos-rpc", "?" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == HELP);
    }

    // Version
    {
        const char* argv[] = { "usos-rpc", "--version" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == VERSION);
    }
    {
        const char* argv[] = { "usos-rpc", "-v" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == VERSION);
    }
    {
        const char* argv[] = { "usos-rpc", "version" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == VERSION);
    }

    // Config
    {
        const char* argv[] = { "usos-rpc", "--config" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == CONFIG);
    }
    {
        const char* argv[] = { "usos-rpc", "-c" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == CONFIG);
    }
    {
        const char* argv[] = { "usos-rpc", "config" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == CONFIG);
    }

    // Reload
    {
        const char* argv[] = { "usos-rpc", "--reload" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RELOAD);
    }
    {
        const char* argv[] = { "usos-rpc", "-r" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RELOAD);
    }
    {
        const char* argv[] = { "usos-rpc", "reload" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RELOAD);
    }

    // Skips
    {
        const char* argv[] = { "usos-rpc", "--skips" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIPS);
    }
    {
        const char* argv[] = { "usos-rpc", "-s" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIPS);
    }
    {
        const char* argv[] = { "usos-rpc", "skips" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIPS);
    }
}

BOOST_AUTO_TEST_CASE(test_skip_and_restore_commands) {
    using enum usos_rpc::commands::Command;

    // skip-once
    {
        const char* argv[] = { "usos-rpc", "--skip-once" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_ONCE);
    }
    {
        const char* argv[] = { "usos-rpc", "-so" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_ONCE);
    }
    {
        const char* argv[] = { "usos-rpc", "so" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_ONCE);
    }

    // skip-all
    {
        const char* argv[] = { "usos-rpc", "--skip-all" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_ALL);
    }
    {
        const char* argv[] = { "usos-rpc", "-sa" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_ALL);
    }
    {
        const char* argv[] = { "usos-rpc", "sa" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_ALL);
    }

    // skip-day
    {
        const char* argv[] = { "usos-rpc", "--skip-day" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_DAY);
    }
    {
        const char* argv[] = { "usos-rpc", "-sd" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_DAY);
    }
    {
        const char* argv[] = { "usos-rpc", "sd" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == SKIP_DAY);
    }

    // restore-once
    {
        const char* argv[] = { "usos-rpc", "--restore-once" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_ONCE);
    }
    {
        const char* argv[] = { "usos-rpc", "-ro" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_ONCE);
    }
    {
        const char* argv[] = { "usos-rpc", "ro" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_ONCE);
    }

    // restore-all
    {
        const char* argv[] = { "usos-rpc", "--restore-all" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_ALL);
    }
    {
        const char* argv[] = { "usos-rpc", "-ra" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_ALL);
    }
    {
        const char* argv[] = { "usos-rpc", "ra" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_ALL);
    }

    // restore-day
    {
        const char* argv[] = { "usos-rpc", "--restore-day" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_DAY);
    }
    {
        const char* argv[] = { "usos-rpc", "-rd" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_DAY);
    }
    {
        const char* argv[] = { "usos-rpc", "rd" };
        auto [cmd, _] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == RESTORE_DAY);
    }
}

BOOST_AUTO_TEST_CASE(test_datetime_parsing) {
    using enum usos_rpc::commands::Command;

    // Full ISO datetime with command
    {
        const char* argv[] = { "usos-rpc", "skip-once", "2026-10-15T14:30:00" };
        auto [cmd, maybe_time] = usos_rpc::commands::parse_command_line_arguments(3, argv);
        BOOST_TEST(cmd == SKIP_ONCE);
        BOOST_REQUIRE(maybe_time.has_value());

        auto local_tp = std::chrono::current_zone()->to_local(*maybe_time);
        auto local_days = std::chrono::floor<std::chrono::days>(local_tp);
        std::chrono::year_month_day ymd { local_days };
        BOOST_TEST(int(ymd.year()) == 2'026);
        BOOST_TEST(unsigned(ymd.month()) == 10);
        BOOST_TEST(unsigned(ymd.day()) == 15);

        auto time_of_day = local_tp - local_days;
        auto hms = std::chrono::hh_mm_ss(time_of_day);
        BOOST_TEST(hms.hours().count() == 14);
        BOOST_TEST(hms.minutes().count() == 30);
        BOOST_TEST(hms.seconds().count() == 0);
    }

    // Separate date and time args with command
    {
        const char* argv[] = { "usos-rpc", "so", "2026-10-15", "14:30:00" };
        auto [cmd, maybe_time] = usos_rpc::commands::parse_command_line_arguments(4, argv);
        BOOST_TEST(cmd == SKIP_ONCE);
        BOOST_REQUIRE(maybe_time.has_value());

        auto local_tp = std::chrono::current_zone()->to_local(*maybe_time);
        auto local_days = std::chrono::floor<std::chrono::days>(local_tp);
        std::chrono::year_month_day ymd { local_days };
        BOOST_TEST(int(ymd.year()) == 2'026);
        BOOST_TEST(unsigned(ymd.month()) == 10);
        BOOST_TEST(unsigned(ymd.day()) == 15);
    }

    // Datetime only (no command -> defaults to APP)
    {
        const char* argv[] = { "usos-rpc", "2026-10-15T09:00:00" };
        auto [cmd, maybe_time] = usos_rpc::commands::parse_command_line_arguments(2, argv);
        BOOST_TEST(cmd == APP);
        BOOST_REQUIRE(maybe_time.has_value());
    }
}

BOOST_AUTO_TEST_CASE(test_error_handling) {
    // Too many arguments (args > 3, so argc >= 5)
    {
        const char* argv[] = { "usos-rpc", "so", "2026-10-15", "14:30:00", "extra" };
        BOOST_CHECK_THROW((void) usos_rpc::commands::parse_command_line_arguments(5, argv), usos_rpc::Exception);
    }

    // Invalid command / date format
    {
        const char* argv[] = { "usos-rpc", "not-a-valid-command-or-date" };
        BOOST_CHECK_THROW((void) usos_rpc::commands::parse_command_line_arguments(2, argv), usos_rpc::Exception);
    }
}

BOOST_AUTO_TEST_SUITE_END()
