#define BOOST_TEST_MODULE event_test
#include <boost/test/unit_test.hpp>

#include <chrono>
#include <format>
#include <optional>
#include <ostream>
#include <string>

import usos_rpc.icalendar.event;
import usos_rpc.exceptions;

namespace usos_rpc::icalendar {
    std::ostream& operator<<(std::ostream& os, const Event& event) {
        return os << "Event(" << event.uid() << ")";
    }
}

BOOST_AUTO_TEST_SUITE(event_tests)

BOOST_AUTO_TEST_CASE(test_summary_parsing) {
    // Standard format: "Type - Subject"
    usos_rpc::icalendar::Event e1(
        "W - Advanced Algorithms",
        "20261015T100000",
        "20261015T120000",
        "uid-1",
        "",
        std::nullopt
    );
    BOOST_TEST(e1.subject() == "Advanced Algorithms");
    BOOST_REQUIRE(e1.type().has_value());
    BOOST_TEST(*e1.type() == "W");

    // Single part: "Subject" without type
    usos_rpc::icalendar::Event e2(
        "General Assembly",
        "20261015T100000",
        "20261015T120000",
        "uid-2",
        "",
        std::nullopt
    );
    BOOST_TEST(e2.subject() == "General Assembly");
    BOOST_TEST(!e2.type().has_value());

    // Multiple hyphens: fallback to full summary as subject
    usos_rpc::icalendar::Event e3(
        "A - B - C",
        "20261015T100000",
        "20261015T120000",
        "uid-3",
        "",
        std::nullopt
    );
    BOOST_TEST(e3.subject() == "A - B - C");
    BOOST_TEST(!e3.type().has_value());
}

BOOST_AUTO_TEST_CASE(test_timestamp_parsing) {
    // Valid timestamps
    usos_rpc::icalendar::Event event(
        "L - Physics Lab",
        "20261015T083000",
        "20261015T100000",
        "uid-ts",
        "",
        std::nullopt
    );

    auto start_days = std::chrono::floor<std::chrono::days>(event.start());
    std::chrono::year_month_day start_ymd { start_days };
    BOOST_TEST(int(start_ymd.year()) == 2026);
    BOOST_TEST(unsigned(start_ymd.month()) == 10);
    BOOST_TEST(unsigned(start_ymd.day()) == 15);

    auto start_time = event.start() - start_days;
    auto start_hms = std::chrono::hh_mm_ss(start_time);
    BOOST_TEST(start_hms.hours().count() == 8);
    BOOST_TEST(start_hms.minutes().count() == 30);
    BOOST_TEST(start_hms.seconds().count() == 0);

    // Zoned timepoints
    const auto* tz = std::chrono::locate_zone("Europe/Warsaw");
    auto zoned_start = event.start(tz);
    auto zoned_end = event.end(tz);
    BOOST_TEST(zoned_end.get_sys_time() > zoned_start.get_sys_time());

    // Invalid timestamp format throws Exception
    BOOST_CHECK_THROW(
        usos_rpc::icalendar::Event(
            "L - Physics Lab",
            "not-a-timestamp",
            "20261015T100000",
            "uid-invalid",
            "",
            std::nullopt
        ),
        usos_rpc::Exception
    );
}

BOOST_AUTO_TEST_CASE(test_location_parsing) {
    // Full location: 3 lines in description + location address
    std::string desc_full = "Room: 105\nBuilding B\nhttps://usos.test/event/105";
    usos_rpc::icalendar::Event e_full(
        "C - Chemistry",
        "20261015T100000",
        "20261015T120000",
        "uid-full",
        desc_full,
        "ul. Uniwersytecka 1"
    );

    BOOST_TEST(e_full.has_full_location());
    BOOST_REQUIRE(e_full.room() != nullptr);
    BOOST_TEST(*e_full.room() == "105");
    BOOST_REQUIRE(e_full.building() != nullptr);
    BOOST_TEST(*e_full.building() == "Building B");
    BOOST_REQUIRE(e_full.address() != nullptr);
    BOOST_TEST(*e_full.address() == "ul. Uniwersytecka 1");
    BOOST_REQUIRE(e_full.url().has_value());
    BOOST_TEST(*e_full.url() == "https://usos.test/event/105");

    // Room without "Room: " prefix
    std::string desc_no_prefix = "Auditorium Maximum\nCentral Building\nhttps://usos.test/event/aud";
    usos_rpc::icalendar::Event e_no_prefix(
        "C - Chemistry",
        "20261015T100000",
        "20261015T120000",
        "uid-no-prefix",
        desc_no_prefix,
        "ul. Uniwersytecka 1"
    );
    BOOST_REQUIRE(e_no_prefix.room() != nullptr);
    BOOST_TEST(*e_no_prefix.room() == "Auditorium Maximum");

    // Partial location: description does not have 3 lines
    usos_rpc::icalendar::Event e_partial(
        "C - Chemistry",
        "20261015T100000",
        "20261015T120000",
        "uid-partial",
        "Short description",
        "ul. Uniwersytecka 1"
    );
    BOOST_TEST(!e_partial.has_full_location());
    BOOST_REQUIRE(e_partial.address() != nullptr);
    BOOST_TEST(*e_partial.address() == "ul. Uniwersytecka 1");
    BOOST_TEST(e_partial.room() == nullptr);
    BOOST_TEST(e_partial.building() == nullptr);
    BOOST_TEST(!e_partial.url().has_value());

    // No location at all
    usos_rpc::icalendar::Event e_none(
        "C - Chemistry",
        "20261015T100000",
        "20261015T120000",
        "uid-none",
        "",
        std::nullopt
    );
    BOOST_TEST(!e_none.has_full_location());
    BOOST_TEST(e_none.address() == nullptr);
    BOOST_TEST(e_none.room() == nullptr);
    BOOST_TEST(e_none.building() == nullptr);
    BOOST_TEST(!e_none.url().has_value());
}

BOOST_AUTO_TEST_CASE(test_comparison_and_equality) {
    // Equality only checks UID
    usos_rpc::icalendar::Event e1(
        "W - Math", "20261015T100000", "20261015T120000", "same-uid", "", std::nullopt
    );
    usos_rpc::icalendar::Event e2(
        "L - Physics", "20261015T140000", "20261015T160000", "same-uid", "", std::nullopt
    );
    BOOST_TEST((e1 == e2));

    // Ordering: ordered by start time, end time, then UID
    usos_rpc::icalendar::Event earlier(
        "W - Math", "20261015T080000", "20261015T100000", "uid-early", "", std::nullopt
    );
    usos_rpc::icalendar::Event later(
        "W - Math", "20261015T100000", "20261015T120000", "uid-late", "", std::nullopt
    );
    BOOST_TEST((earlier < later));
}

BOOST_AUTO_TEST_CASE(test_formatting) {
    usos_rpc::icalendar::Event event(
        "W - Operating Systems",
        "20261015T100000",
        "20261015T120000",
        "uid-os",
        "",
        std::nullopt
    );
    auto formatted = std::format("{}", event);
    BOOST_TEST(!formatted.empty());
    BOOST_TEST(formatted.find("Operating Systems") != std::string::npos);
    BOOST_TEST(formatted.find("W") != std::string::npos);
    BOOST_TEST(formatted.find("10:00") != std::string::npos);
    BOOST_TEST(formatted.find("12:00") != std::string::npos);
}

BOOST_AUTO_TEST_SUITE_END()
