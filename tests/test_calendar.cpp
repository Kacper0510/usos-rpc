#define BOOST_TEST_MODULE calendar_test
#include <boost/test/unit_test.hpp>

#include <chrono>
#include <format>
#include <set>
#include <string>
#include <vector>

import usos_rpc.icalendar.calendar;
import usos_rpc.icalendar.event;

namespace {
    std::chrono::system_clock::time_point make_sys_time(
        const std::chrono::time_zone* tz,
        int year, unsigned month, unsigned day, int hour, int minute
    ) {
        std::chrono::year_month_day ymd {
            std::chrono::year(year),
            std::chrono::month(month),
            std::chrono::day(day)
        };
        std::chrono::local_days ld { ymd };
        auto lt = ld + std::chrono::hours(hour) + std::chrono::minutes(minute);
        return tz->to_sys(lt);
    }
}

BOOST_AUTO_TEST_SUITE(calendar_tests)

BOOST_AUTO_TEST_CASE(test_calendar_getters) {
    std::set<usos_rpc::icalendar::Event> events;
    events.emplace(
        "W - Math", "20261015T100000", "20261015T120000", "uid-1", "", std::nullopt
    );

    usos_rpc::icalendar::Calendar cal("My Schedule", "-//USOS//App//EN", "Europe/Warsaw", events);

    BOOST_TEST(cal.name() == "My Schedule");
    BOOST_TEST(cal.product_id() == "-//USOS//App//EN");
    BOOST_REQUIRE(cal.time_zone() != nullptr);
    BOOST_TEST(cal.time_zone()->name() == "Europe/Warsaw");
    BOOST_TEST(cal.events().size() == 1);
}

BOOST_AUTO_TEST_CASE(test_next_event_basic) {
    const auto* tz = std::chrono::locate_zone("Europe/Warsaw");

    std::set<usos_rpc::icalendar::Event> events;
    // Event 1: 08:00 - 10:00
    events.emplace("W - Math", "20261015T080000", "20261015T100000", "uid-1", "", std::nullopt);
    // Event 2: 10:30 - 12:00
    events.emplace("L - Physics", "20261015T103000", "20261015T120000", "uid-2", "", std::nullopt);
    // Event 3: 13:00 - 15:00
    events.emplace("C - Chemistry", "20261015T130000", "20261015T150000", "uid-3", "", std::nullopt);

    usos_rpc::icalendar::Calendar cal("Schedule", "prod", "Europe/Warsaw", events);

    // Time before any event (07:00) -> returns Event 1
    auto t1 = make_sys_time(tz, 2026, 10, 15, 7, 0);
    auto next1 = cal.next_event(t1);
    BOOST_REQUIRE(next1.has_value());
    BOOST_TEST(next1.value()->uid() == "uid-1");

    // Time during Event 1 (09:00) -> returns Event 1 (end >= now)
    auto t2 = make_sys_time(tz, 2026, 10, 15, 9, 0);
    auto next2 = cal.next_event(t2);
    BOOST_REQUIRE(next2.has_value());
    BOOST_TEST(next2.value()->uid() == "uid-1");

    // Time between Event 1 and Event 2 (10:15) -> returns Event 2
    auto t3 = make_sys_time(tz, 2026, 10, 15, 10, 15);
    auto next3 = cal.next_event(t3);
    BOOST_REQUIRE(next3.has_value());
    BOOST_TEST(next3.value()->uid() == "uid-2");

    // Time after all events (16:00) -> returns nullopt
    auto t4 = make_sys_time(tz, 2026, 10, 15, 16, 0);
    auto next4 = cal.next_event(t4);
    BOOST_TEST(!next4.has_value());
}

BOOST_AUTO_TEST_CASE(test_next_event_with_skips) {
    const auto* tz = std::chrono::locate_zone("Europe/Warsaw");

    std::set<usos_rpc::icalendar::Event> events;
    events.emplace("W - Math", "20261015T080000", "20261015T100000", "uid-1", "", std::nullopt);
    events.emplace("L - Physics", "20261015T103000", "20261015T120000", "uid-2", "", std::nullopt);
    events.emplace("C - Chemistry", "20261015T130000", "20261015T150000", "uid-3", "", std::nullopt);

    usos_rpc::icalendar::Calendar cal("Schedule", "prod", "Europe/Warsaw", events);
    auto t = make_sys_time(tz, 2026, 10, 15, 7, 0);

    // Skip Event 1 -> returns Event 2
    std::vector<std::string> skips1 = { "uid-1" };
    auto next1 = cal.next_event(t, skips1);
    BOOST_REQUIRE(next1.has_value());
    BOOST_TEST(next1.value()->uid() == "uid-2");

    // Skip Event 1 and Event 2 -> returns Event 3
    std::vector<std::string> skips2 = { "uid-1", "uid-2" };
    auto next2 = cal.next_event(t, skips2);
    BOOST_REQUIRE(next2.has_value());
    BOOST_TEST(next2.value()->uid() == "uid-3");

    // Skip all events -> returns nullopt
    std::vector<std::string> skips3 = { "uid-1", "uid-2", "uid-3" };
    auto next3 = cal.next_event(t, skips3);
    BOOST_TEST(!next3.has_value());
}

BOOST_AUTO_TEST_CASE(test_similar_events) {
    std::set<usos_rpc::icalendar::Event> events;
    events.emplace("W - Math", "20261012T080000", "20261012T100000", "uid-mon", "", std::nullopt);
    events.emplace("W - Math", "20261014T080000", "20261014T100000", "uid-wed", "", std::nullopt);
    events.emplace("L - Math", "20261015T080000", "20261015T100000", "uid-lab", "", std::nullopt);
    events.emplace("W - Physics", "20261016T080000", "20261016T100000", "uid-phys", "", std::nullopt);

    usos_rpc::icalendar::Calendar cal("Schedule", "prod", "Europe/Warsaw", events);

    auto it = cal.events().begin();  // points to "W - Math" on Mon
    auto similar = cal.similar_events(it);

    // Should contain both "W - Math" events, but not the lab ("L") or Physics ("W - Physics")
    BOOST_TEST(similar.size() == 2);
    bool found_mon = false;
    bool found_wed = false;
    for (const auto& ev_ptr : similar) {
        if (ev_ptr->uid() == "uid-mon") found_mon = true;
        if (ev_ptr->uid() == "uid-wed") found_wed = true;
    }
    BOOST_TEST(found_mon);
    BOOST_TEST(found_wed);
}

BOOST_AUTO_TEST_CASE(test_events_on_day) {
    std::set<usos_rpc::icalendar::Event> events;
    events.emplace("W - Math", "20261015T080000", "20261015T100000", "uid-1", "", std::nullopt);
    events.emplace("L - Physics", "20261015T120000", "20261015T140000", "uid-2", "", std::nullopt);
    events.emplace("C - Chemistry", "20261016T100000", "20261016T120000", "uid-3", "", std::nullopt);

    usos_rpc::icalendar::Calendar cal("Schedule", "prod", "Europe/Warsaw", events);

    std::chrono::year_month_day target_ymd {
        std::chrono::year(2026),
        std::chrono::month(10),
        std::chrono::day(15)
    };
    std::chrono::local_days target_day { target_ymd };

    auto day_events = cal.events_on_day(target_day);
    BOOST_TEST(day_events.size() == 2);

    std::chrono::year_month_day other_ymd {
        std::chrono::year(2026),
        std::chrono::month(10),
        std::chrono::day(16)
    };
    auto other_day_events = cal.events_on_day(std::chrono::local_days { other_ymd });
    BOOST_TEST(other_day_events.size() == 1);
}

BOOST_AUTO_TEST_CASE(test_calendar_formatting) {
    std::set<usos_rpc::icalendar::Event> events;
    events.emplace("W - Math", "20261015T080000", "20261015T100000", "uid-1", "", std::nullopt);

    usos_rpc::icalendar::Calendar cal("Full Schedule", "usos-prod", "Europe/Warsaw", events);
    auto formatted = std::format("{}", cal);

    BOOST_TEST(formatted.find("Full Schedule") != std::string::npos);
    BOOST_TEST(formatted.find("usos-prod") != std::string::npos);
    BOOST_TEST(formatted.find("Europe/Warsaw") != std::string::npos);
    BOOST_TEST(formatted.find("Math") != std::string::npos);
}

BOOST_AUTO_TEST_SUITE_END()
