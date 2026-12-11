#define BOOST_TEST_MODULE parser_test
#include <boost/test/unit_test.hpp>

#include <chrono>
#include <string>

import usos_rpc.icalendar.parser;
import usos_rpc.icalendar.calendar;
import usos_rpc.icalendar.event;
import usos_rpc.exceptions;

BOOST_AUTO_TEST_SUITE(parser_tests)

BOOST_AUTO_TEST_CASE(test_parse_valid_single_event) {
    std::string ics =
        "BEGIN:VCALENDAR\n"
        "PRODID:-//USOS//USOSweb Calendar//PL\n"
        "X-WR-CALNAME:Plan zajęć\n"
        "X-WR-TIMEZONE:Europe/Warsaw\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:W - Programowanie w C++\n"
        "DTSTART:20261015T101500\n"
        "DTEND:20261015T120000\n"
        "UID:event-123@usos\n"
        "DESCRIPTION:Sala: 101\\nBudynek A\\nhttps://usos.test/123\n"
        "LOCATION:ul. Akademicka 1\n"
        "END:VEVENT\n"
        "END:VCALENDAR\n";

    auto cal = usos_rpc::icalendar::parse(ics);

    BOOST_TEST(cal.name() == "Plan zajęć");
    BOOST_TEST(cal.product_id() == "-//USOS//USOSweb Calendar//PL");
    BOOST_REQUIRE(cal.time_zone() != nullptr);
    BOOST_TEST(cal.time_zone()->name() == "Europe/Warsaw");
    BOOST_REQUIRE(cal.events().size() == 1);

    const auto& event = *cal.events().begin();
    BOOST_TEST(event.uid() == "event-123@usos");
    BOOST_TEST(event.subject() == "Programowanie w C++");
    BOOST_REQUIRE(event.type().has_value());
    BOOST_TEST(*event.type() == "W");
    BOOST_TEST(event.has_full_location());
    BOOST_REQUIRE(event.room() != nullptr);
    BOOST_TEST(*event.room() == "101");
    BOOST_REQUIRE(event.building() != nullptr);
    BOOST_TEST(*event.building() == "Budynek A");
    BOOST_REQUIRE(event.address() != nullptr);
    BOOST_TEST(*event.address() == "ul. Akademicka 1");
    BOOST_REQUIRE(event.url().has_value());
    BOOST_TEST(*event.url() == "https://usos.test/123");
}

BOOST_AUTO_TEST_CASE(test_parse_multiple_events_sorted) {
    std::string ics =
        "BEGIN:VCALENDAR\n"
        "PRODID:-//USOS//Calendar//EN\n"
        "X-WR-CALNAME:Schedule\n"
        "X-WR-TIMEZONE:Europe/Warsaw\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:L - Physics\n"
        "DTSTART:20261015T120000\n"
        "DTEND:20261015T140000\n"
        "UID:event-later\n"
        "DESCRIPTION:Desc\n"
        "END:VEVENT\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:W - Math\n"
        "DTSTART:20261015T080000\n"
        "DTEND:20261015T100000\n"
        "UID:event-earlier\n"
        "DESCRIPTION:Desc\n"
        "END:VEVENT\n"
        "END:VCALENDAR\n";

    auto cal = usos_rpc::icalendar::parse(ics);
    BOOST_REQUIRE(cal.events().size() == 2);

    auto it = cal.events().begin();
    BOOST_TEST(it->uid() == "event-earlier");
    it++;
    BOOST_TEST(it->uid() == "event-later");
}

BOOST_AUTO_TEST_CASE(test_line_unfolding) {
    std::string ics =
        "BEGIN:VCALENDAR\n"
        "PRODID:-//USOS//Calendar//EN\n"
        "X-WR-CALNAME:Schedule\n"
        "X-WR-TIMEZONE:Europe/Warsaw\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:W - Advanced \n"
        " Topics in C++\n"
        "DTSTART:20261015T100000\n"
        "DTEND:20261015T120000\n"
        "UID:event-unfold\n"
        "DESCRIPTION:Room: 101\\nBuilding \n"
        " Main\\nhttps://usos.test/unfold\n"
        "LOCATION:Campus\n"
        "END:VEVENT\n"
        "END:VCALENDAR\n";

    auto cal = usos_rpc::icalendar::parse(ics);
    BOOST_REQUIRE(cal.events().size() == 1);

    const auto& event = *cal.events().begin();
    BOOST_TEST(event.subject() == "Advanced Topics in C++");
    BOOST_REQUIRE(event.building() != nullptr);
    BOOST_TEST(*event.building() == "Building Main");
}

BOOST_AUTO_TEST_CASE(test_escape_sequences) {
    std::string ics =
        "BEGIN:VCALENDAR\n"
        "PRODID:-//USOS//Calendar//EN\n"
        "X-WR-CALNAME:Schedule\n"
        "X-WR-TIMEZONE:Europe/Warsaw\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:Special Seminar\n"
        "DTSTART:20261015T100000\n"
        "DTEND:20261015T120000\n"
        "UID:event-escape\n"
        "DESCRIPTION:Desc\n"
        "LOCATION:Room 101\\, Campus A\n"
        "END:VEVENT\n"
        "END:VCALENDAR\n";

    auto cal = usos_rpc::icalendar::parse(ics);
    const auto& event = *cal.events().begin();
    BOOST_REQUIRE(event.address() != nullptr);
    BOOST_TEST(*event.address() == "Room 101, Campus A");
}

BOOST_AUTO_TEST_CASE(test_date_time_value_prefix) {
    std::string ics =
        "BEGIN:VCALENDAR\n"
        "PRODID:-//USOS//Calendar//EN\n"
        "X-WR-CALNAME:Schedule\n"
        "X-WR-TIMEZONE:Europe/Warsaw\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:W - Algorithms\n"
        "DTSTART;VALUE=DATE-TIME:20261015T100000\n"
        "DTEND;VALUE=DATE-TIME:20261015T120000\n"
        "UID:event-dt-prefix\n"
        "DESCRIPTION:Desc\n"
        "END:VEVENT\n"
        "END:VCALENDAR\n";

    auto cal = usos_rpc::icalendar::parse(ics);
    BOOST_REQUIRE(cal.events().size() == 1);
    const auto& event = *cal.events().begin();
    BOOST_TEST(event.uid() == "event-dt-prefix");
}

BOOST_AUTO_TEST_CASE(test_partial_event_failure) {
    // One valid event and one broken event (malformed timestamp)
    std::string ics =
        "BEGIN:VCALENDAR\n"
        "PRODID:-//USOS//Calendar//EN\n"
        "X-WR-CALNAME:Schedule\n"
        "X-WR-TIMEZONE:Europe/Warsaw\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:W - Broken Event\n"
        "DTSTART:INVALID-DATE\n"
        "DTEND:INVALID-DATE\n"
        "UID:event-broken\n"
        "DESCRIPTION:Desc\n"
        "END:VEVENT\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:W - Valid Event\n"
        "DTSTART:20261015T100000\n"
        "DTEND:20261015T120000\n"
        "UID:event-valid\n"
        "DESCRIPTION:Desc\n"
        "END:VEVENT\n"
        "END:VCALENDAR\n";

    auto cal = usos_rpc::icalendar::parse(ics);
    BOOST_REQUIRE(cal.events().size() == 1);
    BOOST_TEST(cal.events().begin()->uid() == "event-valid");
}

BOOST_AUTO_TEST_CASE(test_invalid_calendar_inputs) {
    // Missing BEGIN:VCALENDAR
    BOOST_CHECK_THROW(
        usos_rpc::icalendar::parse("END:VCALENDAR"),
        usos_rpc::Exception
    );

    // Empty text
    BOOST_CHECK_THROW(
        usos_rpc::icalendar::parse(""),
        usos_rpc::Exception
    );

    // Missing required calendar property (PRODID)
    std::string missing_prodid =
        "BEGIN:VCALENDAR\n"
        "X-WR-CALNAME:Schedule\n"
        "X-WR-TIMEZONE:Europe/Warsaw\n"
        "END:VCALENDAR\n";
    BOOST_CHECK_THROW(
        usos_rpc::icalendar::parse(missing_prodid),
        usos_rpc::Exception
    );

    // All events failing to parse
    std::string all_broken =
        "BEGIN:VCALENDAR\n"
        "PRODID:-//USOS//Calendar//EN\n"
        "X-WR-CALNAME:Schedule\n"
        "X-WR-TIMEZONE:Europe/Warsaw\n"
        "BEGIN:VEVENT\n"
        "SUMMARY:Broken\n"
        "DTSTART:INVALID\n"
        "DTEND:INVALID\n"
        "UID:event-broken\n"
        "DESCRIPTION:Desc\n"
        "END:VEVENT\n"
        "END:VCALENDAR\n";
    BOOST_CHECK_THROW(
        usos_rpc::icalendar::parse(all_broken),
        usos_rpc::Exception
    );
}

BOOST_AUTO_TEST_SUITE_END()
