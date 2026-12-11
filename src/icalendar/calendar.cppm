/// @file
/// @brief iCalendar file structure representation.

module;

#include <algorithm>
#include <array>
#include <chrono>
#include <format>
#include <optional>
#include <ranges>
#include <set>
#include <string>

export module usos_rpc.icalendar.calendar;

import usos_rpc.icalendar.event;
import usos_rpc.logging;
import usos_rpc.utilities;

namespace usos_rpc::icalendar {

    /// @brief Represents a calendar/timetable containing events, parsed from iCalendar format.
    export class Calendar {
        /// @brief Calendar name.
        std::string _name;
        /// @brief Product identifier of the software that generated this calendar file.
        std::string _product_id;
        /// @brief Calendar time zone, applied to all event timestamps.
        const std::chrono::time_zone* _time_zone;
        /// @brief List of events.
        std::set<Event> _events;

    public:
        using event_pointer = std::set<Event>::const_iterator;

        /// @brief Compares two event pointers by dereferencing them and comparing the events.
        struct EventPointerCompare {
            bool operator()(
                const icalendar::Calendar::event_pointer& lhs, const icalendar::Calendar::event_pointer& rhs
            ) const noexcept {
                return *lhs < *rhs;
            }
        };

        using event_pointer_set = std::set<event_pointer, EventPointerCompare>;

        Calendar() = default;  // To simplify Config class.

        /// @brief Constructor based on VCALENDAR format.
        /// @param events list of events
        Calendar(
            const std::string& calname,
            const std::string& prodid,
            const std::string& timezone,
            const std::set<Event>& events
        ):
        _name(calname),
        _product_id(prodid),
        _events(events) {
            _time_zone = std::chrono::locate_zone(timezone);
        }

        /// @brief Returns an iterator to the current/upcoming event, or nullopt if none were found.
        /// Skips events with UIDs contained in the given range.
        /// @tparam R range of event UIDs to skip
        /// @param now current time point
        /// @param skipped_event_uids range of event UIDs to skip
        /// @return pointer (iterator) to the next event or nullopt
        template <typename R>
        requires std::ranges::input_range<const R>
            && std::equality_comparable_with<std::ranges::range_reference_t<R>, std::string>
        std::optional<event_pointer> next_event(
            const std::chrono::system_clock::time_point& now, const R& skipped_event_uids
        ) const {
            auto it = std::ranges::find_if(_events, [&](const Event& event) {
                return event.end(_time_zone).get_sys_time() >= now
                    && !std::ranges::contains(skipped_event_uids, event.uid());
            });
            if (it != _events.end()) {
                return it;
            }
            return std::nullopt;
        }

        /// @brief Returns an iterator to the current/upcoming event, or nullopt if none were found.
        /// @param now current time point
        /// @return pointer (iterator) to the next event or nullopt
        std::optional<event_pointer> next_event(const std::chrono::system_clock::time_point& now) const {
            return next_event(now, std::array<std::string, 0> {});
        }

        /// @brief Returns a set of events with the same subject and type as the given event.
        /// @param event event to find similar events to
        /// @return set of similar events
        event_pointer_set similar_events(const icalendar::Calendar::event_pointer& event) const {
            event_pointer_set result;
            for (auto it = _events.begin(); it != _events.end(); it++) {
                if (event->subject() == it->subject() && event->type() == it->type()) {
                    result.insert(result.end(), it);
                }
            }
            return result;
        }

        /// @brief Returns a set of events on the specified day.
        /// @param day local day to find events on
        /// @return set of events on the specified day
        event_pointer_set events_on_day(const std::chrono::local_days& day) const {
            event_pointer_set result;
            for (auto it = _events.begin(); it != _events.end(); it++) {
                if (std::chrono::floor<std::chrono::days>(it->start()) == day) {
                    result.insert(result.end(), it);
                }
            }
            return result;
        }

        /// @brief Returns the calendar name.
        /// @return calendar name
        [[nodiscard]]
        const std::string& name() const {
            return _name;
        }

        /// @brief Returns the product identifier of the software that generated this calendar file.
        /// @return product identifier
        [[nodiscard]]
        const std::string& product_id() const {
            return _product_id;
        }

        /// @brief Returns the calendar time zone.
        /// @return time zone
        [[nodiscard]]
        const std::chrono::time_zone* time_zone() const {
            return _time_zone;
        }

        /// @brief Returns the set of events.
        /// @return list of events
        [[nodiscard]]
        const std::set<Event>& events() const {
            return _events;
        }

        friend struct std::formatter<Calendar>;
    };

}

namespace std {

    template <>
    struct formatter<usos_rpc::icalendar::Calendar> {
        constexpr auto parse(format_parse_context& ctx) {
            auto it = ctx.begin();
            if (it != ctx.end() && *it != '}') {
                throw format_error("Invalid format specifier for Calendar");
            }
            return it;
        }

        template <typename FormatContext>
        auto format(const usos_rpc::icalendar::Calendar& event, FormatContext& ctx) const {
            string joined_events = usos_rpc::join(event._events, '\n');
            return std::format_to(
                ctx.out(),
                "{}\nProduct ID: {}\nTime zone: {}\nEvents:\n\n{}",
                usos_rpc::styled(event._name, usos_rpc::TextStyle::OTHER),
                event._product_id,
                event._time_zone->name(),
                joined_events
            );
        }
    };

}
