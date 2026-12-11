#define BOOST_TEST_MODULE images_test
#include <boost/test/unit_test.hpp>

#include <optional>
#include <string>
#include <tuple>

#include "toml++/toml.hpp"

import usos_rpc.config.images;
import usos_rpc.exceptions;
import usos_rpc.icalendar.event;

namespace {
    usos_rpc::icalendar::Event make_event(const std::string& summary) {
        return usos_rpc::icalendar::Event(
            summary, "20261015T100000", "20261015T120000", "uid-test", "", std::nullopt
        );
    }
}

BOOST_AUTO_TEST_SUITE(images_tests)

BOOST_AUTO_TEST_CASE(test_default_image_key_map) {
    usos_rpc::config::ImageKeyMap key_map;
    auto event = make_event("W - Mathematics");
    auto [large, small] = key_map.match_image_keys(event);
    BOOST_TEST(!large.has_value());
    BOOST_TEST(!small.has_value());
}

BOOST_AUTO_TEST_CASE(test_singular_key_map) {
    usos_rpc::config::ImageKeyMap key_map("default_icon");

    auto event1 = make_event("W - Mathematics");
    auto [large1, small1] = key_map.match_image_keys(event1);
    BOOST_REQUIRE(large1.has_value());
    BOOST_TEST(*large1.value() == "default_icon");
    BOOST_TEST(!small1.has_value());

    auto event2 = make_event("Physics");
    auto [large2, small2] = key_map.match_image_keys(event2);
    BOOST_REQUIRE(large2.has_value());
    BOOST_TEST(*large2.value() == "default_icon");
    BOOST_TEST(!small2.has_value());
}

BOOST_AUTO_TEST_CASE(test_toml_table_matching_priority) {
    auto toml_source = R"(
        [images]
        "Mathematics"."W" = "math_lecture"
        "Mathematics"."_" = "math_general"
        "_"."W" = "general_lecture"
        "_"."_" = "app_icon"
    )";
    auto table = toml::parse(toml_source);
    auto images_table = table.get_as<toml::table>("images");
    BOOST_REQUIRE(images_table != nullptr);

    usos_rpc::config::ImageKeyMap key_map(images_table);

    // Exact match for both subject and type:
    // Matches "math_lecture" first (most specific), then "math_general"
    auto event1 = make_event("W - Mathematics");
    auto [large1, small1] = key_map.match_image_keys(event1);
    BOOST_REQUIRE(large1.has_value());
    BOOST_TEST(*large1.value() == "math_lecture");
    BOOST_REQUIRE(small1.has_value());
    BOOST_TEST(*small1.value() == "math_general");

    // Match subject with wildcard type:
    // "Mathematics" with type "L" -> matches "math_general" first, then "app_icon"
    auto event2 = make_event("L - Mathematics");
    auto [large2, small2] = key_map.match_image_keys(event2);
    BOOST_REQUIRE(large2.has_value());
    BOOST_TEST(*large2.value() == "math_general");
    BOOST_REQUIRE(small2.has_value());
    BOOST_TEST(*small2.value() == "app_icon");

    // Wildcard subject with specific type:
    // "Physics" with type "W" -> matches "general_lecture" first, then "app_icon"
    auto event3 = make_event("W - Physics");
    auto [large3, small3] = key_map.match_image_keys(event3);
    BOOST_REQUIRE(large3.has_value());
    BOOST_TEST(*large3.value() == "general_lecture");
    BOOST_REQUIRE(small3.has_value());
    BOOST_TEST(*small3.value() == "app_icon");

    // Neither matches specifically:
    // "Chemistry" with type "L" -> matches only "app_icon"
    auto event4 = make_event("L - Chemistry");
    auto [large4, small4] = key_map.match_image_keys(event4);
    BOOST_REQUIRE(large4.has_value());
    BOOST_TEST(*large4.value() == "app_icon");
    BOOST_TEST(!small4.has_value());
}

BOOST_AUTO_TEST_CASE(test_toml_table_invalid_formats) {
    // Non-table sub-entry
    auto toml_invalid_subtable = R"(
        [images]
        "Mathematics" = "not_a_table"
    )";
    auto table1 = toml::parse(toml_invalid_subtable);
    BOOST_CHECK_THROW(
        usos_rpc::config::ImageKeyMap(table1.get_as<toml::table>("images")),
        usos_rpc::Exception
    );

    // Non-string leaf value
    auto toml_non_string = R"(
        [images]
        "Mathematics"."W" = 12345
    )";
    auto table2 = toml::parse(toml_non_string);
    BOOST_CHECK_THROW(
        usos_rpc::config::ImageKeyMap(table2.get_as<toml::table>("images")),
        usos_rpc::Exception
    );

    // Empty string leaf value
    auto toml_empty_string = R"(
        [images]
        "Mathematics"."W" = ""
    )";
    auto table3 = toml::parse(toml_empty_string);
    BOOST_CHECK_THROW(
        usos_rpc::config::ImageKeyMap(table3.get_as<toml::table>("images")),
        usos_rpc::Exception
    );
}

BOOST_AUTO_TEST_SUITE_END()
