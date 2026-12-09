/// @file
/// @brief Map structure for matching images to events.

module;

#include <chrono>  // IWYU pragma: keep - necessary for MSVC
#include <map>
#include <optional>
#include <ranges>
#include <string>
#include <tuple>
#include <utility>

#include "toml++/toml.hpp"  // IWYU pragma: keep - clangd fails to detect usage properly

export module usos_rpc.config.images;

import usos_rpc.icalendar.event;
import usos_rpc.exceptions;

namespace usos_rpc::config {

    /// @brief Internal structure for matching events to image keys.
    struct EventMatch {
        std::optional<std::string> _subject;
        std::optional<std::string> _type;

        /// @brief Checks if an event matches the subject and type of this EventMatch.
        /// std::nullopt values are treated as wildcards, matching any value.
        /// @param event event to check
        /// @return true if the event matches, false otherwise
        [[nodiscard]]
        bool matches(const icalendar::Event& event) const {
            bool subject_matches = !_subject.has_value() || event.subject() == _subject.value();
            bool type_matches =
                !_type.has_value() || (event.type().has_value() && event.type().value() == _type.value());
            return subject_matches && type_matches;
        }

        bool operator==(const EventMatch& other) const {
            return std::tie(_subject, _type) == std::tie(other._subject, other._type);
        }

        auto operator<=>(const EventMatch& other) const {
            return std::tie(other._subject, other._type) <=> std::tie(_subject, _type);
        }
    };

    /// @brief Map structure for matching images to events.
    export class ImageKeyMap {
        /// @brief Map of event matchers to image keys.
        /// The map is sorted in descending order of specificity.
        std::map<EventMatch, std::string> _map;

    public:
        ImageKeyMap() = default;

        /// @brief Constructs an ImageKeyMap with a single image key for all events.
        /// @param singular_key image key to use for all events
        explicit ImageKeyMap(const std::string& singular_key): _map() {
            _map[EventMatch { std::nullopt, std::nullopt }] = singular_key;
        }

        /// @brief Constructs an ImageKeyMap from a TOML table.
        /// @param image_table TOML table containing image keys
        explicit ImageKeyMap(const toml::table* image_table): _map() {
            for (const auto& [k1, v1] : *image_table) {
                auto k1_str = k1.str();
                if (!v1.is_table()) {
                    throw Exception(
                        ExceptionType::CONFIG,
                        "Wrong type of 'images' subtable: {}! Please change it to a table.",
                        k1_str
                    );
                }
                for (const auto& [k2, v2] : *v1.as_table()) {
                    auto k2_str = k2.str();
                    if (!v2.is_string()) {
                        throw Exception(
                            ExceptionType::CONFIG,
                            "Wrong type of 'images' value: {} - {}! Please change it to a string.",
                            k1_str,
                            k2_str
                        );
                    }
                    auto value = v2.value<std::string>().value();
                    if (value.empty()) {
                        throw Exception(
                            ExceptionType::CONFIG,
                            "Empty 'images' value: {} - {}! Please change it to a non-empty string.",
                            k1_str,
                            k2_str
                        );
                    }
                    std::optional<std::string> subject;
                    if (!k1_str.empty() && k1_str != "_") {
                        subject.emplace(k1_str);
                    }
                    std::optional<std::string> type;
                    if (!k2_str.empty() && k2_str != "_") {
                        type.emplace(k2_str);
                    }
                    _map[EventMatch { std::move(subject), std::move(type) }] = std::move(value);
                }
            }
        }

        /// @brief Matches an event to the most specific image keys in the map.
        /// @param event event to match
        /// @return tuple of optional large and small image keys, or std::nullopt if no match is found
        [[nodiscard]]
        std::tuple<std::optional<const std::string*>, std::optional<const std::string*>> match_image_keys(
            const icalendar::Event& event
        ) const {
            if (_map.empty()) {
                return { std::nullopt, std::nullopt };
            }
            auto filtered = std::views::filter(_map, [&event](const auto& pair) {
                return pair.first.matches(event);
            });
            auto it = filtered.begin();
            if (it == filtered.end()) {
                return { std::nullopt, std::nullopt };
            }
            const std::string* large_key = &it->second;
            it++;
            std::optional<const std::string*> small_key;
            if (it != filtered.end()) {
                small_key = &it->second;
            }
            return { large_key, small_key };
        }
    };

}
