/// @file
/// @brief Command line arguments extraction helper.

module;

#include <algorithm>
#include <array>
#include <chrono>
#include <format>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

export module usos_rpc.commands.extract;

import usos_rpc.exceptions;
import usos_rpc.utilities;

namespace usos_rpc::commands {

    /// @brief Represents a command line subcommand/argument.
    export enum class Command {
        /// @brief Prints the version info of the program.
        VERSION,
        /// @brief Prints the auto-selected config directory.
        CONFIG,
        /// @brief Prints the help message.
        HELP,
        /// @brief Installs the program as a background service.
        /// On Windows, this means creating a registry entry.
        /// On Linux, this means creating a systemd user service.
        INSTALL,
        /// @brief Uninstalls the program as a background service.
        UNINSTALL,
        /// @brief Hides the console window and runs the program in the background.
        /// Only available on Windows.
        BACKGROUND,
        /// @brief Runs the program in the foreground, without any subcommands.
        APP,
        /// @brief Sends a config reload command to the main instance.
        RELOAD,
        /// @brief Shows a list of skipped events.
        SKIPS,
        /// @brief Skips the current or next event.
        SKIP_ONCE,
        /// @brief Skips all events with similar properties in the calendar.
        SKIP_ALL,
        /// @brief Skips all events on some day.
        SKIP_DAY,
        /// @brief Restores the current or next event.
        RESTORE_ONCE,
        /// @brief Restores all events with similar properties in the calendar.
        RESTORE_ALL,
        /// @brief Restores all events on some day.
        RESTORE_DAY,
    };

    /// @brief Contains all available commands.
    constexpr auto COMMANDS = std::to_array(
        {
            Command::VERSION,
            Command::CONFIG,
            Command::HELP,
            Command::INSTALL,
            Command::UNINSTALL,
            Command::BACKGROUND,
            Command::APP,
            Command::RELOAD,
            Command::SKIPS,
            Command::SKIP_ONCE,
            Command::SKIP_ALL,
            Command::SKIP_DAY,
            Command::RESTORE_ONCE,
            Command::RESTORE_ALL,
            Command::RESTORE_DAY,
        }
    );

    /// @brief Returns the name and aliases of a command.
    /// @param command command to get the name and aliases of
    /// @return tuple of command name, whether it has a short form, and optional alias
    [[nodiscard]]
    constexpr std::tuple<std::string_view, bool, std::optional<std::string_view>> get_name_and_aliases(
        Command command
    ) {
        using enum Command;
        switch (command) {
            case VERSION:
                return { "version", true, std::nullopt };
            case CONFIG:
                return { "config", true, std::nullopt };
            case HELP:
                return { "help", true, "?" };
            case INSTALL:
                return { "install", true, std::nullopt };
            case UNINSTALL:
                return { "uninstall", true, std::nullopt };
            case BACKGROUND:
                return { "background", true, std::nullopt };
            case APP:
                return { "", true, std::nullopt };
            case RELOAD:
                return { "reload", true, std::nullopt };
            case SKIPS:
                return { "skips", true, std::nullopt };
            case SKIP_ONCE:
                return { "skip-once", false, "so" };
            case SKIP_ALL:
                return { "skip-all", false, "sa" };
            case SKIP_DAY:
                return { "skip-day", false, "sd" };
            case RESTORE_ONCE:
                return { "restore-once", false, "ro" };
            case RESTORE_ALL:
                return { "restore-all", false, "ra" };
            case RESTORE_DAY:
                return { "restore-day", false, "rd" };
        }
    }

    /// @brief List of date and time formats to test when parsing from command line arguments.
    const auto DATETIME_FORMATS = std::to_array<const char*>({
        "%Y-%m-%dT%H:%M:%S",
        "%Y-%m-%d %H:%M:%S",
        "%Y-%m-%dT%H:%M",
        "%Y-%m-%d %H:%M",
        "%Y.%m.%dT%H:%M:%S",
        "%Y.%m.%d %H:%M:%S",
        "%Y.%m.%dT%H:%M",
        "%Y.%m.%d %H:%M",
    });

    /// @brief List of date-only formats to test when parsing from command line arguments.
    const auto DATE_ONLY_FORMATS = std::to_array<const char*>({
        "%Y-%m-%d",
        "%Y.%m.%d",
    });

    /// @brief List of time-only formats to test when parsing from command line arguments.
    const auto TIME_ONLY_FORMATS = std::to_array<const char*>({
        "%H:%M:%S",
        "%H:%M",
    });

    /// @brief Tries to parse an input string using a set of format specifiers.
    /// @tparam T target parsed type
    /// @tparam N number of formats
    /// @param input input string to parse
    /// @param formats array of format specifiers
    /// @return parsed value or std::nullopt if none matched
    template <typename T, std::size_t N>
    [[nodiscard]]
    std::optional<T> try_parse_format(std::string_view input, const std::array<const char*, N>& formats) {
        for (const auto& format : formats) {
            std::istringstream stream { std::string(input) };
            T val;
            if (stream >> std::chrono::parse(format, val)) {
                // Necessary for MSVC as it is non-conforming to the standards...
                if (stream.eof() || ((stream >> std::ws) && stream.eof())) {
                    return val;
                }
            }
        }
        return std::nullopt;
    }

    /// @brief Obtains the current local date and time of day.
    /// @return pair of current local days and duration since local midnight
    [[nodiscard]]
    std::pair<std::chrono::local_days, std::chrono::seconds> current_local_date_and_time() {
        const auto now = std::chrono::system_clock::now();
        const auto local_now = std::chrono::floor<std::chrono::seconds>(std::chrono::current_zone()->to_local(now));
        const auto local_days = std::chrono::floor<std::chrono::days>(local_now);
        const auto time_of_day = local_now - local_days;
        return { local_days, time_of_day };
    }

    /// @brief Parses a string representing a full, date-only, or time-only local datetime.
    /// Missing time or date defaults to the current local values.
    /// @param date_str input date string
    /// @return parsed local time point or std::nullopt if format was unrecognized
    [[nodiscard]]
    std::optional<std::chrono::local_seconds> parse_local_datetime(std::string_view date_str) {
        if (auto dt = try_parse_format<std::chrono::local_seconds>(date_str, DATETIME_FORMATS)) {
            return dt;
        }

        const auto [current_days, current_time] = current_local_date_and_time();
        if (auto ymd = try_parse_format<std::chrono::year_month_day>(date_str, DATE_ONLY_FORMATS)) {
            if (ymd->ok()) {
                return std::chrono::local_days { *ymd } + current_time;
            }
        }

        if (auto time = try_parse_format<std::chrono::seconds>(date_str, TIME_ONLY_FORMATS)) {
            return current_days + *time;
        }
        return std::nullopt;
    }

    /// @brief Parses a datetime from command line arguments.
    /// @param args command line arguments
    /// @param at index where to start parsing
    /// @return parsed time point or std::nullopt if no date was provided
    /// @throws usos_rpc::Exception when the date format is invalid
    [[nodiscard]]
    std::optional<std::chrono::system_clock::time_point> parse_datetime(
        std::vector<std::string>& args, std::size_t at
    ) {
        if (args.size() <= at) {
            return std::nullopt;
        }
        auto subrange = std::ranges::subrange(args.begin() + at, args.end());
        auto date_str = join(subrange, ' ');

        if (auto local_tp = parse_local_datetime(date_str)) {
            return std::chrono::current_zone()->to_sys(*local_tp, std::chrono::choose::earliest);
        }
        throw Exception(ExceptionType::ARGUMENTS, "Invalid command or date format: {}", date_str);
    }

    /// @brief Parses command line arguments into a command and an optional time point.
    /// @param argc number of command line arguments
    /// @param argv command line arguments
    /// @return pair of command and optional time point
    /// @throws usos_rpc::Exception when the arguments are invalid
    export [[nodiscard]]
    std::pair<Command, std::optional<std::chrono::system_clock::time_point>> parse_command_line_arguments(
        const int argc, const char* argv[]
    ) {
        std::vector<std::string> args(argv + 1, argv + argc);
        if (args.empty()) {
            return { Command::APP, std::nullopt };
        } else if (args.size() > 3) {
            throw Exception(ExceptionType::ARGUMENTS, "Too many arguments!");
        }

        auto command_str = args[0];
        auto command = std::ranges::find_if(COMMANDS, [&command_str](Command cmd) {
            auto [name, has_short, alias] = get_name_and_aliases(cmd);
            if (command_str == name || command_str == std::format("--{}", name)) {
                return true;
            }
            if (has_short) {
                auto short_name = name.substr(0, 1);
                if (command_str == short_name || command_str == std::format("-{}", short_name)) {
                    return true;
                }
            }
            if (alias.has_value()) {
                auto alias_v = alias.value();
                if (command_str == alias_v || command_str == std::format("-{}", alias_v)) {
                    return true;
                }
            }
            return false;
        });

        if (command == COMMANDS.end()) {
            return { Command::APP, parse_datetime(args, 0) };
        }
        return { *command, parse_datetime(args, 1) };
    }

}
