/// @file
/// @brief Code to be run when no other commands have been specified.

module;

#include <chrono>
#include <csignal>
#include <string>
#include <thread>

#include "discord_rpc.h"

export module usos_rpc.commands.app;

import usos_rpc.config.config;
import usos_rpc.exceptions;
import usos_rpc.files;
import usos_rpc.logging;
import usos_rpc.reload;
import usos_rpc.utilities;
import usos_rpc.build_info;

namespace usos_rpc {

    /// @brief Callback for Discord RPC, invoked when connection to Discord instance is successful.
    /// @param user user logged in the currently running Discord instance
    void handle_discord_ready(const DiscordUser* user) {
        lprint(
            TextStyle::SUCCESS,
            "Connected to Discord: {} ({})\n",
            styled(user->username, TextStyle::OTHER),
            user->userId
        );
    }

    /// @brief Callback for Discord RPC, invoked when connection to Discord instance is lost.
    /// @param error_code Discord error code
    /// @param message Discord error message
    void handle_discord_disconnected(int error_code, const char* message) {
        throw Exception(ExceptionType::DISCORD, "Disconnected ({}) - {}", error_code, message);
    }

    /// @brief Callback for Discord RPC, invoked a Discord error occurs.
    /// @param error_code Discord error code
    /// @param message Discord error message
    void handle_discord_error(int error_code, const char* message) {
        throw Exception(ExceptionType::DISCORD, "{} ({})", message, error_code);
    }

    /// @brief Custom Discord event handlers. Some are deliberately set to null as those events should not happen.
    DiscordEventHandlers handlers = {
        .ready = handle_discord_ready,
        .disconnected = handle_discord_disconnected,
        .errored = handle_discord_error,
        .joinGame = nullptr,
        .spectateGame = nullptr,
        .joinRequest = nullptr,
    };

    /// @brief Service loop contents.
    /// @param next time of next update
    /// @param config configuration object
    /// @param maybe_now optional time to simulate as current time
    void update_presence(
        std::chrono::system_clock::time_point& next,
        usos_rpc::config::Config& config,
        std::optional<std::chrono::system_clock::time_point> maybe_now
    ) {
        constexpr std::chrono::seconds DESYNC_DELAY(3);  // Delay to make sure no desyncs happen.

        const auto now = maybe_now.value_or(std::chrono::system_clock::now());
        if (next <= now) {
            try {
                lprint("Refreshing calendar data...\n");
                bool changed = config.refresh_calendar();
                if (changed) {
                    lprint(TextStyle::SUCCESS, "Calendar data has been refreshed successfully:\n");
                    lprint("{}\n", config.calendar().name());
                } else {
                    lprint("Nothing has changed in the calendar since the last check.\n");
                }
            } catch (const Exception&) {
                eprint(TextStyle::WARNING, "Calendar refresh failed!\n");
            }

            lprint(
                TextStyle::OTHER,
                "Update interval reached at {:%Y-%m-%d %H:%M}\n",
                std::chrono::zoned_time { std::chrono::current_zone(), next }
            );

            auto maybe_event = config.calendar().next_event(now, config.skipped_events());
            if (maybe_event.has_value()) {
                auto event = maybe_event.value();
                if (event->start(config.calendar().time_zone()).get_sys_time() < now) {
                    Discord_UpdatePresence(config.create_presence_object(*event));
                    auto until_end = event->end(config.calendar().time_zone()).get_sys_time() - now;
                    next += min_duration(config.idle_refresh_rate(), until_end + DESYNC_DELAY);
                    lprint("Current event:\n{}", *event);
                } else {
                    Discord_ClearPresence();
                    auto until_start = event->start(config.calendar().time_zone()).get_sys_time() - now;
                    next += min_duration(config.idle_refresh_rate(), until_start + DESYNC_DELAY);
                    if (until_start < std::chrono::days(1)) {
                        lprint(
                            "Next event in {:%H:%M:%S}\n", std::chrono::duration_cast<std::chrono::seconds>(until_start)
                        );
                    } else {
                        auto plural = until_start >= std::chrono::days(2) ? "s" : "";
                        lprint("Next event in {:%j} day{}\n", until_start, plural);
                    }
                }
                lprint(TextStyle::SUCCESS, "Rich presence has been refreshed successfully!\n");
            } else {
                eprint(TextStyle::WARNING, "No upcoming events were found!\n");
                Discord_ClearPresence();
                next += config.idle_refresh_rate();
            }
        }

        try {
            Discord_RunCallbacks();
        } catch (const Exception&) {}  // These exceptions are purely informational.
    }
}

/// @brief Detects when Ctrl+C was pressed (SIGINT) or program should terminate (SIGTERM).
volatile std::sig_atomic_t ctrl_c_detected = 0;

/// @brief Passed to std::signal() as SIGINT and SIGTERM handler.
/// @param signal ignored
extern "C" void ctrl_c_signal_handler(int signal) {
    ctrl_c_detected = 1;
}

namespace usos_rpc::commands {

    /// @brief Runs the default action of the executable - "service mode".
    /// @param maybe_now optional time to simulate as current time
    export void run_app(std::optional<std::chrono::system_clock::time_point> maybe_now) {
        try {
            if (!check_first_instance()) {
                eprint(TextStyle::FATAL_ERROR, "Another instance is already running. Exiting...\n");
                return;
            }
            initialize_reload_semaphore();
        } catch (const Exception&) {}  // Ignore exceptions if we fail - just show them as warnings.

        lprint(TextStyle::OTHER, "USOS Discord Rich Presence {}\n", VERSION);

        bool reload = true;
        while (reload) {
            reload = false;

            lprint("Reading configuration file (in {})...\n", get_config_directory()->string());
            auto config = config::read_config();
            lprint(TextStyle::SUCCESS, "Configuration file has been read successfully!\n");

            std::signal(SIGINT, ctrl_c_signal_handler);
            std::signal(SIGTERM, ctrl_c_signal_handler);
            Discord_Initialize(config.discord_app_id().c_str(), &handlers, false, nullptr);

            // Delay between Discord updates/callbacks to lessen the CPU load.
            constexpr std::chrono::milliseconds CALLBACK_DELAY(250);

            try {
                auto next_update = maybe_now.value_or(std::chrono::system_clock::now());
                while (!ctrl_c_detected) {
                    std::this_thread::sleep_for(CALLBACK_DELAY);
                    if (check_reload_signal()) {
                        lprint(TextStyle::OTHER, "Reload signal received.\n");
                        reload = true;
                        break;
                    }
                    update_presence(next_update, config, maybe_now);
                }
            } catch (...) {
                Discord_Shutdown();
                throw;
            }
            Discord_Shutdown();
            lprint(TextStyle::SUCCESS, "Rich presence has been stopped successfully!\n");
        }
    }

}
