/// @file
/// @brief Commands revolving around interprocess communication with a main instance.

module;

#include <chrono>
#include <functional>
#include <optional>
#include <ranges>
#include <set>
#include <tuple>

export module usos_rpc.commands.ipc;

import usos_rpc.config.config;
import usos_rpc.config.skips;
import usos_rpc.exceptions;
import usos_rpc.icalendar.calendar;
import usos_rpc.logging;
import usos_rpc.reload;

namespace usos_rpc::commands {

    /// @brief Sends config reload command to main instance.
    /// @throws usos_rpc::Exception when some underlying operation fails
    export void reload(bool fail_if_no_instance = true) {
        if (check_first_instance()) {
            if (fail_if_no_instance) {
                eprint(TextStyle::FATAL_ERROR, "No main instance found. Please run the program first.\n");
            }
            return;
        }
        signal_reload();
        lprint(TextStyle::SUCCESS, "Reload command sent to the main instance.\n");
    }

    /// @brief Filters out past events from a set of event pointers.
    /// @tparam R type of the input range
    /// @param events set of event pointers to filter
    /// @param now current time point
    /// @param time_zone calendar time zone
    /// @return set of event pointers that are not in the past
    template <typename R>
    requires std::ranges::input_range<const R>
        && std::equality_comparable_with<std::ranges::range_reference_t<R>, icalendar::Calendar::event_pointer>
    [[nodiscard]]
    icalendar::Calendar::event_pointer_set filter_out_past(
        const R& events, const std::chrono::system_clock::time_point& now, const std::chrono::time_zone* time_zone
    ) {
        auto filtered = std::views::filter(events, [&](const icalendar::Calendar::event_pointer& event) {
            return event->end(time_zone).get_sys_time() >= now;
        });
        return std::ranges::to<icalendar::Calendar::event_pointer_set>(filtered);
    }

    /// @brief Initializes config and current time point for IPC commands.
    /// @param maybe_now optional time to simulate as current time
    /// @return tuple of config and current time point
    /// @throws usos_rpc::Exception when some underlying operation fails
    std::tuple<config::Config, std::chrono::system_clock::time_point> init_data(
        std::optional<std::chrono::system_clock::time_point> maybe_now
    ) {
        auto config = config::read_config();
        config.refresh_calendar();
        auto now = maybe_now.value_or(std::chrono::system_clock::now());
        return { config, now };
    }

    /// @brief Performs an generic operation on skipped events and prints the results.
    /// @param maybe_now optional time to simulate as current time
    /// @param name name of the operation (e.g., "skip" or "restore")
    /// @param name_adjective adjective form of the operation name (e.g., "Skipped" or "Restored")
    /// @param operation function/method that performs the operation on skipped events
    /// @throws usos_rpc::Exception when some underlying operation fails
    void set_operation(
        std::optional<std::chrono::system_clock::time_point> maybe_now,
        const char* name,
        const char* name_adjective,
        std::function<icalendar::Calendar::event_pointer_set(
            config::Skips&, const icalendar::Calendar&, const std::chrono::system_clock::time_point&
        )> operation,
        bool filter_past = true
    ) {
        auto [config, now] = init_data(maybe_now);
        auto skipped_events = operation(config.skipped_events(), config.calendar(), now);
        if (skipped_events.empty()) {
            lprint(TextStyle::WARNING, "No events to {}.\n", name);
            return;
        }
        config.skipped_events().write();
        auto filtered =
            filter_past ? filter_out_past(skipped_events, now, config.calendar().time_zone()) : skipped_events;
        lprint(TextStyle::SUCCESS, "{} events:\n\n", name_adjective);
        for (const auto& event : filtered) {
            lprint("{}\n", *event);
        }
        reload(false);
    }

    /// @brief Prints the list of skipped events.
    /// @param maybe_now optional time to simulate as current time
    /// @throws usos_rpc::Exception when some underlying operation fails
    export void skips(std::optional<std::chrono::system_clock::time_point> maybe_now) {
        auto [config, now] = init_data(maybe_now);
        auto filtered = filter_out_past(
            config.skipped_events().as_event_set(config.calendar()), now, config.calendar().time_zone()
        );
        if (filtered.empty()) {
            lprint(TextStyle::WARNING, "No skipped events were found.\n");
            return;
        }
        lprint("Skipped events:\n\n");
        for (const auto& event : filtered) {
            lprint("{}\n", *event);
        }
    }

    /// @brief Skips the current or next event.
    /// @param maybe_now optional time to simulate as current time
    /// @throws usos_rpc::Exception when some underlying operation fails
    export void skip_once(std::optional<std::chrono::system_clock::time_point> maybe_now) {
        auto [config, now] = init_data(maybe_now);
        auto maybe_event = config.skipped_events().skip_once(config.calendar(), now);
        if (!maybe_event.has_value()) {
            lprint(TextStyle::WARNING, "No events to skip.\n");
            return;
        }
        auto event = maybe_event.value();
        config.skipped_events().write();
        lprint(TextStyle::SUCCESS, "Skipped event:\n\n{}", *event);
        reload(false);
    }

    /// @brief Skips all events with similar properties in the calendar.
    /// @param maybe_now optional time to simulate as current time
    /// @throws usos_rpc::Exception when some underlying operation fails
    export void skip_all(std::optional<std::chrono::system_clock::time_point> maybe_now) {
        set_operation(maybe_now, "skip", "Skipped", &config::Skips::skip_all);
    }

    /// @brief Skips all events on some day.
    /// @param maybe_now optional time to simulate as current time
    /// @throws usos_rpc::Exception when some underlying operation fails
    export void skip_day(std::optional<std::chrono::system_clock::time_point> maybe_now) {
        set_operation(maybe_now, "skip", "Skipped", &config::Skips::skip_day, false);
    }

    /// @brief Restores the current or next event.
    /// @param maybe_now optional time to simulate as current time
    /// @throws usos_rpc::Exception when some underlying operation fails
    export void restore_once(std::optional<std::chrono::system_clock::time_point> maybe_now) {
        auto [config, now] = init_data(maybe_now);
        auto maybe_event = config.skipped_events().restore_once(config.calendar(), now);
        if (!maybe_event.has_value()) {
            lprint(TextStyle::WARNING, "No events to restore.\n");
            return;
        }
        auto event = maybe_event.value();
        config.skipped_events().write();
        lprint(TextStyle::SUCCESS, "Restored event:\n\n{}", *event);
        reload(false);
    }

    /// @brief Restores all events with similar properties in the calendar.
    /// @param maybe_now optional time to simulate as current time
    /// @throws usos_rpc::Exception when some underlying operation fails
    export void restore_all(std::optional<std::chrono::system_clock::time_point> maybe_now) {
        set_operation(maybe_now, "restore", "Restored", &config::Skips::restore_all);
    }

    /// @brief Restores all events on some day.
    /// @param maybe_now optional time to simulate as current time
    /// @throws usos_rpc::Exception when some underlying operation fails
    export void restore_day(std::optional<std::chrono::system_clock::time_point> maybe_now) {
        set_operation(maybe_now, "restore", "Restored", &config::Skips::restore_day, false);
    }

}
