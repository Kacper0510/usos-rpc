/// @file
/// @brief Configuration file structure definition.

module;

#include <chrono>
#include <cstdint>
#include <format>
#include <optional>
#include <regex>
#include <string>
#include <unordered_map>
#include <utility>

#include "discord_rpc.h"
#include "toml++/toml.hpp"  // IWYU pragma: keep - clangd fails to detect usage properly

export module usos_rpc.config.config;

import usos_rpc.config.images;
import usos_rpc.config.skips;
import usos_rpc.exceptions;
import usos_rpc.files;
import usos_rpc.icalendar.calendar;
import usos_rpc.icalendar.event;
import usos_rpc.icalendar.parser;
import usos_rpc.requests;
import usos_rpc.utilities;

/// @brief Regular expression for a valid Discord identifier (uint64_t).
const std::regex DISCORD_ID(R"(\d{1,20})");
/// @brief Regular expression for removing DTSTAMP occurences.
const std::regex DTSTAMP(R"(\nDTSTAMP(?:;[^:]*)?:\d{8}T\d{6}Z?\r?\n)");

/// @brief Map of known substitution patterns for formatting status and location strings.
const std::unordered_map<std::string, std::regex> KNOWN_SUBSTITUTIONS = {
    { "uid", std::regex(R"(\{uid\})") },         { "subject", std::regex(R"(\{subject\})") },
    { "type", std::regex(R"(\{type\})") },       { "url", std::regex(R"(\{url\})") },
    { "room", std::regex(R"(\{room\})") },       { "building", std::regex(R"(\{building\})") },
    { "address", std::regex(R"(\{address\})") }, { "location", std::regex(R"(\{location\})") },
    { "start", std::regex(R"(\{start\})") },     { "end", std::regex(R"(\{end\})") },
};

/// @brief Value to use when a property is missing or unknown in the config file.
constexpr const char* UNKNOWN_VALUE = "???";

namespace usos_rpc::config {

    /// @brief Represents config.toml structure. For more info, open the default file in resources directory.
    export class Config {
        /// @brief iCalendar file path or http/webcal link.
        std::string _calendar_location;
        /// @brief Discord Rich Presence application identifier.
        /// @see https://discord.com/developers/applications
        std::string _discord_app_id;
        /// @brief Calendar data refresh rate when idle (no upcoming events in the nearest future).
        std::int64_t _idle_refresh_rate = 30;

        /// @brief Map specifying large and small image keys for events.
        ImageKeyMap _image_key_map;
        /// @brief Custom location format.
        std::string _location_format = "{room} - {building}";
        /// @brief Custom status format.
        std::string _status_format = "{subject} - {type}\n{location}";
        /// @brief Custom event type aliases.
        std::map<std::string, std::string> _type_aliases;

        /// @brief iCalendar file hash.
        std::size_t _calendar_hash;
        /// @brief Parsed calendar structure.
        icalendar::Calendar _calendar;

        /// @brief Skipped events list.
        Skips _skipped_events;

        /// @brief Formatted Discord status lines (upper and lower).
        std::pair<std::string, std::optional<std::string>> _formatted_status;
        /// @brief Cached Discord Rich Presence object to avoid dangling pointers.
        DiscordRichPresence _current_presence;

    public:
        /// @brief Constructs an object based on parsed TOML data.
        /// @param parsed_file TOML data for config.toml
        /// @throws usos_rpc::Exception when the necessary properties are invalid or not found
        explicit Config(const toml::table& parsed_file): _calendar_hash() {
            auto cal = parsed_file.get_as<std::string>("calendar");
            if (!cal || (_calendar_location = cal->get()).size() == 0) {
                throw Exception(ExceptionType::CONFIG, "Empty 'calendar' property! Please fix the config file.");
            }

            auto raw_app_id = parsed_file.get("discord_app_id");
            if (!raw_app_id) {
                throw Exception(ExceptionType::CONFIG, "Empty 'discord_app_id' property! Please fix the config file.");
            } else if (raw_app_id->is<std::int64_t>()) {
                auto app_id = raw_app_id->value<std::int64_t>().value();
                if (app_id <= 0) {
                    throw Exception(
                        ExceptionType::CONFIG, "Invalid 'discord_app_id' property! Please fix the config file."
                    );
                }
                _discord_app_id = std::to_string(app_id);
            } else if (raw_app_id->is<std::string>()) {
                _discord_app_id = raw_app_id->value<std::string>().value();
                if (_discord_app_id.size() == 0 || !std::regex_match(_discord_app_id, DISCORD_ID)) {
                    throw Exception(
                        ExceptionType::CONFIG, "Invalid 'discord_app_id' property! Please fix the config file."
                    );
                }
            } else {
                throw Exception(
                    ExceptionType::CONFIG,
                    "Wrong type of 'discord_app_id' property! Please change it to a string or an integer."
                );
            }

            auto refresh = parsed_file.get("idle_refresh_rate");
            if (refresh && !refresh->is<std::int64_t>()) {
                throw Exception(
                    ExceptionType::CONFIG, "Wrong type of 'idle_refresh_rate' property! Please change it to an integer."
                );
            } else if (refresh && refresh->value<std::int64_t>().value() <= 0) {
                throw Exception(
                    ExceptionType::CONFIG,
                    "Invalid 'idle_refresh_rate' property! Please change it to a positive integer."
                );
            } else if (refresh) {
                _idle_refresh_rate = refresh->value<std::int64_t>().value();
            }

            auto images = parsed_file.get("images");
            if (!images) {
                _image_key_map = ImageKeyMap();
            } else if (images->is<std::string>()) {
                _image_key_map = ImageKeyMap(images->value<std::string>().value());
            } else if (images->is<toml::table>()) {
                _image_key_map = ImageKeyMap(images->as_table());
            } else {
                throw Exception(
                    ExceptionType::CONFIG, "Wrong type of 'images' property! Please change it to a string or a table."
                );
            }

            auto location_format = parsed_file.get("location_format");
            if (location_format && !location_format->is<std::string>()) {
                throw Exception(
                    ExceptionType::CONFIG, "Wrong type of 'location_format' property! Please change it to a string."
                );
            } else if (location_format) {
                auto loc_fmt = location_format->value<std::string>().value();
                if (loc_fmt.size() != 0) {
                    _location_format = loc_fmt;
                }
            }

            auto status_format = parsed_file.get("status_format");
            if (status_format && !status_format->is<std::string>()) {
                throw Exception(
                    ExceptionType::CONFIG, "Wrong type of 'status_format' property! Please change it to a string."
                );
            } else if (status_format) {
                auto stat_fmt = status_format->value<std::string>().value();
                if (stat_fmt.size() != 0) {
                    _status_format = stat_fmt;
                }
            }

            auto type_aliases = parsed_file.get("type_aliases");
            if (type_aliases && !type_aliases->is<toml::table>()) {
                throw Exception(
                    ExceptionType::CONFIG, "Wrong type of 'type_aliases' property! Please change it to a table."
                );
            } else if (type_aliases) {
                for (const auto& [k, v] : *type_aliases->as_table()) {
                    auto k_str = k.str();
                    if (!v.is_string()) {
                        throw Exception(
                            ExceptionType::CONFIG,
                            "Wrong type of 'type_aliases' value: {}! Please change it to a string.",
                            k_str
                        );
                    }
                    auto value = v.value<std::string>().value();
                    _type_aliases[std::string(k_str)] = std::move(value);
                }
            }
        }

        /// @brief Refreshes cached calendar structure based on the given link if its hash has changed.
        /// @return true if refresh was necessary, false if nothing has changed
        /// @throws usos_rpc::Exception when reading or parsing calendar data fails
        bool refresh_calendar() {
            auto cal_raw = fetch_content(_calendar_location);
            // Remove DTSTAMP properties because they always change and mess up hashing.
            auto cal = std::regex_replace(cal_raw, DTSTAMP, "\n");

            auto new_hash = std::hash<std::string> {}(cal);
            if (new_hash != _calendar_hash) {
                _calendar = icalendar::parse(cal);
                _calendar_hash = new_hash;
                return true;
            }
            return false;
        }

        /// @brief Creates/updates Discord Rich Presence representation based on the given event.
        /// The returned pointer is valid until the next call to this function,
        /// but no longer than the lifetime of this Config object.
        /// @param event current event
        /// @return Rich Presence object
        [[nodiscard]]
        const DiscordRichPresence* create_presence_object(const usos_rpc::icalendar::Event& event) {
            generate_formatted_status(event);
            auto [large_key, small_key] = _image_key_map.match_image_keys(event);
            _current_presence = {
                .state = _formatted_status.second.transform(&std::string::c_str).value_or(nullptr),  // Lower line
                .details = _formatted_status.first.c_str(),  // Upper line
                .startTimestamp = event.start(_calendar.time_zone()).get_sys_time().time_since_epoch().count(),
                .endTimestamp = event.end(_calendar.time_zone()).get_sys_time().time_since_epoch().count(),
                .largeImageKey = large_key.transform(&std::string::c_str).value_or(nullptr),
                .largeImageText = nullptr,
                .smallImageKey = small_key.transform(&std::string::c_str).value_or(nullptr),
                .smallImageText = nullptr,
                .partyId = nullptr,
                .partySize = 0,
                .partyMax = 0,
                .partyPrivacy = 0,
                .matchSecret = nullptr,
                .joinSecret = nullptr,
                .spectateSecret = nullptr,
                .instance = 0,
            };
            return &_current_presence;
        }

        /// @brief Returns parsed calendar structure, cached in this object.
        [[nodiscard]]
        const icalendar::Calendar& calendar() const {
            return _calendar;
        }

        /// @brief Returns chosen idle calendar refresh rate.
        [[nodiscard]]
        std::chrono::minutes idle_refresh_rate() const {
            return std::chrono::minutes(_idle_refresh_rate);
        }

        /// @brief Returns chosen calendar path/link.
        [[nodiscard]]
        const std::string& calendar_location() const {
            return _calendar_location;
        }

        /// @brief Returns chosen Discord app identifier.
        [[nodiscard]]
        const std::string& discord_app_id() const {
            return _discord_app_id;
        }

        /// @brief Returns chosen image key map.
        [[nodiscard]]
        const ImageKeyMap& image_key_map() const {
            return _image_key_map;
        }

        /// @brief Returns chosen location format.
        [[nodiscard]]
        const std::string& location_format() const {
            return _location_format;
        }

        /// @brief Returns chosen status format.
        [[nodiscard]]
        const std::string& status_format() const {
            return _status_format;
        }

        /// @brief Returns chosen event type aliases.
        [[nodiscard]]
        const std::map<std::string, std::string>& type_aliases() const {
            return _type_aliases;
        }

        /// @brief Returns skipped events list.
        [[nodiscard]]
        const Skips& skipped_events() const {
            return _skipped_events;
        }

        /// @brief Returns skipped events list.
        [[nodiscard]]
        Skips& skipped_events() {
            return _skipped_events;
        }

    private:
        /// @brief Generates formatted status lines based on the given event and config settings.
        /// @param event current event
        void generate_formatted_status(const icalendar::Event& event) {
            std::string location = _location_format;
            if (event.has_full_location()) {
                location = std::regex_replace(location, KNOWN_SUBSTITUTIONS.at("room"), *event.room());
                location = std::regex_replace(location, KNOWN_SUBSTITUTIONS.at("building"), *event.building());
                location = std::regex_replace(location, KNOWN_SUBSTITUTIONS.at("address"), *event.address());
            } else if (event.address() != nullptr) {
                location = *event.address();
            } else {
                location = UNKNOWN_VALUE;
            }

            // clang-format off
            std::string type = event.type().transform([&](const std::string& t) {
                auto it = _type_aliases.find(t);
                return it != _type_aliases.end() ? it->second : t;
            }).or_else([&] -> std::optional<std::string> {
                if (_type_aliases.contains("")) {
                    return _type_aliases.at("");
                } else if (_type_aliases.contains("_")) {
                    return _type_aliases.at("_");
                }
                return std::nullopt;
            }).value_or(UNKNOWN_VALUE);
            // clang-format on

            auto start_hour = std::format("{:%H:%M}", event.start(_calendar.time_zone()).get_sys_time());
            auto end_hour = std::format("{:%H:%M}", event.end(_calendar.time_zone()).get_sys_time());

            std::string status = _status_format;
            status = std::regex_replace(status, KNOWN_SUBSTITUTIONS.at("uid"), event.uid());
            status = std::regex_replace(status, KNOWN_SUBSTITUTIONS.at("subject"), event.subject());
            status = std::regex_replace(status, KNOWN_SUBSTITUTIONS.at("type"), type);
            status = std::regex_replace(status, KNOWN_SUBSTITUTIONS.at("url"), event.url().value_or(UNKNOWN_VALUE));
            status = std::regex_replace(status, KNOWN_SUBSTITUTIONS.at("location"), location);
            status = std::regex_replace(status, KNOWN_SUBSTITUTIONS.at("start"), start_hour);
            status = std::regex_replace(status, KNOWN_SUBSTITUTIONS.at("end"), end_hour);

            auto lines = split(status, "\n");
            auto upper_line = strip(lines[0]);
            std::optional<std::string> lower_line;
            if (lines.size() > 1) {
                lower_line = strip(lines[1]);
            }
            _formatted_status = { upper_line, lower_line };
        }
    };

    /// @brief Reads and parses config.toml and skips.toml files into a Config object.
    /// @return parsed Config instance
    /// @throws usos_rpc::Exception when reading or parsing the file fails
    export Config read_config() {
        auto path = *get_config_directory() / "config.toml";
        auto contents = read_file(path.string());
        try {
            auto table = toml::parse(contents);
            Config config(table);
            try {
                config.skipped_events().read();
            } catch (const Exception&) {}  // Ignore exceptions if we fail - not a critical error.
            return config;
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
}
