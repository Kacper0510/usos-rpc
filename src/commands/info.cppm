/// @file
/// @brief Informational commands' definitions.

module;

#include <algorithm>
#include <format>

#include "battery/embed.hpp"

export module usos_rpc.commands.info;

import usos_rpc.files;
import usos_rpc.logging;
import usos_rpc.utilities;
import usos_rpc.build_info;

namespace usos_rpc::commands {

    /// @brief Prints the version of the program.
    export void version() {
        lprint(
            "USOS Discord Rich Presence {}\n{}\nhttps://{}\n\nBuilt with: {}\nDependencies:\n",
            FULL_VERSION,
            COPYRIGHT,
            GITHUB_URL,
            COMPILER
        );
        std::for_each(DEPENDENCIES.begin(), DEPENDENCIES.end(), [](const auto& dep) {
            lprint(" - {}\n", dep);
        });
    }

    /// @brief Prints the help message.
    export void help() {  // clang-format off
        const char* more_help = "";
        #ifdef _WIN32
            more_help = b::embed<"resources/windows.ansi">().data();
        #else
            if (using_systemd()) {
                more_help = b::embed<"resources/systemd.ansi">().data();
            }
        #endif
        auto exe_name = get_executable_path().filename().string();
        auto args = std::make_format_args(VERSION, exe_name, more_help, GITHUB_URL);
        auto content = std::vformat(b::embed<"resources/help.ansi">().data(), args);
        lprint("{}", content);
    }  // clang-format on

    /// @brief Prints the auto-selected config directory.
    export void config() {
        lprint("{}\n", get_config_directory()->string());
    }

}
