#define BOOST_TEST_MODULE build_info_test
#include <boost/test/unit_test.hpp>

#include <string_view>

import usos_rpc.build_info;

BOOST_AUTO_TEST_SUITE(build_info_tests)

BOOST_AUTO_TEST_CASE(test_version_not_empty) {
    BOOST_TEST(usos_rpc::VERSION != nullptr);
    BOOST_TEST(!std::string_view(usos_rpc::VERSION).empty());
}

BOOST_AUTO_TEST_CASE(test_full_version_starts_with_version) {
    BOOST_TEST(usos_rpc::FULL_VERSION != nullptr);
    std::string_view full_version(usos_rpc::FULL_VERSION);
    std::string_view version(usos_rpc::VERSION);
    BOOST_TEST(full_version.starts_with(version));
}

BOOST_AUTO_TEST_CASE(test_dependencies_contain_curl_and_boost) {
    BOOST_TEST(!usos_rpc::DEPENDENCIES.empty());
    bool found_curl = false;
    bool found_boost = false;
    for (const auto& dep : usos_rpc::DEPENDENCIES) {
        if (dep.starts_with("libcurl")) {
            found_curl = true;
        }
        if (dep.starts_with("Boost")) {
            found_boost = true;
        }
    }
    BOOST_TEST(found_curl);
    BOOST_TEST(found_boost);
}

BOOST_AUTO_TEST_SUITE_END()
