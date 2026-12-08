/// @file
/// @brief Helper class for reading, writing and updating skipped events list.

module;

#include <chrono>
#include <filesystem>
#include <set>
#include <string>

#include "toml++/toml.hpp"  // IWYU pragma: keep - clangd fails to detect usage properly

export module usos_rpc.config.skips;

import usos_rpc.exceptions;
import usos_rpc.files;
import usos_rpc.icalendar.calendar;
import usos_rpc.icalendar.event;

namespace usos_rpc::config {

    constexpr const char* FILE_WARNING = "# WARNING: This file is auto-generated. Any manual changes may be lost!\n\n";

    /// @brief Represents a list of skipped events.
    export class Skips {
        /// @brief Set of skipped event UIDs.
        std::set<std::string> _event_uids;

    public:
        /// @brief Reads skipped events list from skips.toml file.
        /// @throws usos_rpc::Exception when reading or parsing the file fails
        void read() {
            auto path = *get_config_directory() / "skips.toml";
            if (!std::filesystem::exists(path)) {
                return;
            }
            try {
                auto contents = read_file(path.string());
                auto table = toml::parse(contents);
                auto array = table.get("skips");
                if (!array || !array->is_array()) {
                    throw Exception(
                        ExceptionType::CONFIG, "'skips' property is not an array! Please fix the skips.toml file."
                    );
                }
                array->as_array()->for_each([&](const toml::node& node) {
                    if (!node.is_string()) {
                        throw Exception(
                            ExceptionType::CONFIG,
                            "One of the 'skips' array elements is not a string! Please fix the skips.toml file."
                        );
                    }
                    _event_uids.insert(node.value<std::string>().value());
                });
            } catch (const toml::parse_error& e) {
                throw Exception(
                    ExceptionType::CONFIG,
                    "{} at line {}, column {}, in {}",
                    e.description(),
                    e.source().begin.line,
                    e.source().begin.column,
                    path.string()
                );
            }
        }

        /// @brief Writes skipped events list to skips.toml file.
        /// @throws usos_rpc::Exception when writing the file fails
        void write() const {
            auto path = *get_config_directory() / "skips.toml";
            toml::array array;
            array.insert(array.cend(), _event_uids.cbegin(), _event_uids.cend());
            auto contents = toml::table { { "skips", array } };
            write_file(path.string(), FILE_WARNING, contents, "\n");
        }

        /// @brief Skips the current or next event.
        /// @param calendar calendar to check for events
        /// @param at current time point
        /// @return pointer (iterator) to the skipped event or nullopt if none were found
        std::optional<icalendar::Calendar::event_pointer> skip_once(
            const icalendar::Calendar& calendar, const std::chrono::system_clock::time_point& at
        ) {
            auto maybe_event = calendar.next_event(at);
            if (!maybe_event.has_value()) {
                return std::nullopt;
            }
            auto event = maybe_event.value();
            _event_uids.insert(event->uid());
            return event;
        }

        /// @brief Skips all events with similar properties in the calendar.
        /// @param calendar calendar to check for events
        /// @param at current time point
        /// @return set of skipped events
        icalendar::Calendar::event_pointer_set skip_all(
            const icalendar::Calendar& calendar, const std::chrono::system_clock::time_point& at
        ) {
            auto maybe_event = calendar.next_event(at);
            if (!maybe_event.has_value()) {
                return {};
            }
            auto event = maybe_event.value();
            auto similar = calendar.similar_events(event);
            for (const auto& similar_event : similar) {
                _event_uids.insert(similar_event->uid());
            }
            return similar;
        }

        /// @brief Skips all events on some day.
        /// @param calendar calendar to check for events
        /// @param at current time point
        /// @return set of skipped events
        icalendar::Calendar::event_pointer_set skip_day(
            const icalendar::Calendar& calendar, const std::chrono::system_clock::time_point& at
        ) {
            auto zoned_time = std::chrono::zoned_time { calendar.time_zone(), at };
            auto local_day = std::chrono::floor<std::chrono::days>(zoned_time.get_local_time());
            auto events_on_day = calendar.events_on_day(local_day);
            for (const auto& event : events_on_day) {
                _event_uids.insert(event->uid());
            }
            return events_on_day;
        }

        /// @brief Restores the current or next event.
        /// @param calendar calendar to check for events
        /// @param at current time point
        /// @return pointer (iterator) to the restored event or nullopt if none were found
        std::optional<icalendar::Calendar::event_pointer> restore_once(
            const icalendar::Calendar& calendar, const std::chrono::system_clock::time_point& at
        ) {
            auto maybe_event = calendar.next_event(at);
            if (!maybe_event.has_value()) {
                return std::nullopt;
            }
            auto event = maybe_event.value();
            _event_uids.erase(event->uid());
            return event;
        }

        /// @brief Restores all events with similar properties in the calendar.
        /// @param calendar calendar to check for events
        /// @param at current time point
        /// @return set of restored events
        icalendar::Calendar::event_pointer_set restore_all(
            const icalendar::Calendar& calendar, const std::chrono::system_clock::time_point& at
        ) {
            auto maybe_event = calendar.next_event(at);
            if (!maybe_event.has_value()) {
                return {};
            }
            auto event = maybe_event.value();
            auto similar = calendar.similar_events(event);
            for (const auto& similar_event : similar) {
                _event_uids.erase(similar_event->uid());
            }
            return similar;
        }

        /// @brief Restores all events on some day.
        /// @param calendar calendar to check for events
        /// @param at current time point
        /// @return set of restored events
        icalendar::Calendar::event_pointer_set restore_day(
            const icalendar::Calendar& calendar, const std::chrono::system_clock::time_point& at
        ) {
            auto zoned_time = std::chrono::zoned_time { calendar.time_zone(), at };
            auto local_day = std::chrono::floor<std::chrono::days>(zoned_time.get_local_time());
            auto events_on_day = calendar.events_on_day(local_day);
            for (const auto& event : events_on_day) {
                _event_uids.erase(event->uid());
            }
            return events_on_day;
        }

        /// @brief Returns the set of skipped event UIDs.
        /// @return set of skipped event UIDs
        [[nodiscard]]
        const std::set<std::string>& event_uids() const {
            return _event_uids;
        }

        /// @brief Returns the set of skipped event pointers (iterators) in the given calendar.
        /// @param calendar calendar to check for events
        /// @return set of skipped event pointers (iterators)
        [[nodiscard]]
        icalendar::Calendar::event_pointer_set as_event_set(const icalendar::Calendar& calendar) const {
            icalendar::Calendar::event_pointer_set result;
            for (auto it = calendar.events().begin(); it != calendar.events().end(); it++) {
                if (_event_uids.contains(it->uid())) {
                    result.insert(result.end(), it);
                }
            }
            return result;
        }

        // std::ranges support methods

        [[nodiscard]]
        auto begin() const noexcept {
            return _event_uids.begin();
        }

        [[nodiscard]]
        auto end() const noexcept {
            return _event_uids.end();
        }

        [[nodiscard]]
        bool empty() const noexcept {
            return _event_uids.empty();
        }

        [[nodiscard]]
        std::size_t size() const noexcept {
            return _event_uids.size();
        }

        [[nodiscard]]
        bool contains(const std::string& uid) const {
            return _event_uids.contains(uid);
        }
    };

}
