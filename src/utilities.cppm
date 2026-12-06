/// @file
/// @brief Things that should be in the standard library, but for some reason are not.

module;

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

export module usos_rpc.utilities;

namespace usos_rpc {

    /// @brief calculates C-string's length at compile time
    /// @tparam N length that will be returned
    /// @param str the C-string
    /// @return N - 1
    export template <std::size_t N>
    constexpr std::size_t const_string_length(const char (&str)[N]) {
        return N - 1;
    }

    /// @brief Splits a string into a vector of strings by a delimiter.
    /// @param input string to split
    /// @param delimiter where to split
    /// @return vector of strings
    export [[nodiscard]]
    std::vector<std::string> split(const std::string& input, const std::string& delimiter) {
        std::vector<std::string> result;
        std::size_t start = 0;
        std::size_t end = input.find(delimiter);
        while (end != std::string::npos) {
            result.push_back(input.substr(start, end - start));
            start = end + delimiter.size();
            end = input.find(delimiter, start);
        }
        result.push_back(input.substr(start, end));
        return result;
    }

    /// @brief Removes whitespace from the beginning and the end of a string.
    /// @param input string to process
    /// @return stripped/trimmed string
    export [[nodiscard]]
    std::string strip(const std::string& input) {
        std::size_t start = 0;
        std::size_t end = input.size();
        while (start < end && std::isspace(input[start])) {
            start++;
        }
        while (end > start && std::isspace(input[end - 1])) {
            end--;
        }
        return input.substr(start, end - start);
    }

    /// @brief Joins a range into a single string with a delimiter.
    /// @param input range of formattable objects to join
    /// @param delimiter character to insert between each element
    /// @return joined string
    export template <std::ranges::input_range R>
    requires std::formattable<std::ranges::range_reference_t<R>, char>
    [[nodiscard]]
    std::string join(R&& input, char delimiter) {
        std::string joined;
        bool first = true;
        for (auto&& e : input) {
            if (!first) {
                joined.push_back(delimiter);
            }
            first = false;
            std::format_to(std::back_inserter(joined), "{}", std::forward<decltype(e)>(e));
        }
        return joined;
    }

    /// @brief Returns the minimal value out of two chrono durations.
    /// @see https://stackoverflow.com/a/40790329/23240713
    /// @tparam T1 first duration type
    /// @tparam T2 second duration type
    /// @param duration1 first duration
    /// @param duration2 second duration
    /// @return the minimum
    export template <typename T1, typename T2>
    [[nodiscard]]
    auto min_duration(const T1& duration1, const T2& duration2) {
        using CommonType = typename std::common_type<T1, T2>::type;
        const auto d1 = std::chrono::duration_cast<CommonType>(duration1);
        const auto d2 = std::chrono::duration_cast<CommonType>(duration2);
        return std::min(d1, d2);
    }

    /// @brief Checks whether systemd is used as init system.
    /// @see https://superuser.com/a/1631444
    /// @return true if systemd is used as init system, false otherwise or on Windows
    export [[nodiscard]]
    bool using_systemd() {  // clang-format off
        #ifndef _WIN32
            return std::filesystem::exists("/run/systemd/system");
        #endif
        return false;
    }  // clang-format on
}
