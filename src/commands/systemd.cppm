/// @file
/// @brief Linux service manipulation commands via systemd.

module;

#include <cstdlib>
#include <filesystem>
#include <format>

#include "battery/embed.hpp"

export module usos_rpc.commands.systemd;

import usos_rpc.exceptions;
import usos_rpc.files;
import usos_rpc.logging;

#ifndef _WIN32
namespace usos_rpc::commands {

    /// @brief Creates or updates systemd service.
    /// @throws usos_rpc::Exception when system commands or file operations fail
    export void install() {
        auto service_path = get_base_directory() / "systemd" / "user";
        std::filesystem::create_directories(service_path);
        service_path /= "usos-rpc.service";
        auto exe_path = get_executable_path().string();
        auto args = std::make_format_args(exe_path);
        auto contents = std::vformat(b::embed<"resources/usos-rpc.service">().data(), args);
        write_file(service_path.string(), contents);

        auto status = std::system("systemctl --user daemon-reload");
        if (status != 0) {
            throw Exception(ExceptionType::SYSTEMD, "Failed to reload user services!");
        }
        status = std::system("systemctl --user enable usos-rpc.service");
        if (status != 0) {
            throw Exception(ExceptionType::SYSTEMD, "Failed to enable service!");
        }
        lprint(TextStyle::SUCCESS, "Service enabled successfully!\n");
    }

    /// @brief Deletes systemd service.
    /// @throws usos_rpc::Exception when system commands or file operations fail
    export void uninstall() {
        auto status = std::system("systemctl --user disable usos-rpc.service");
        if (status != 0) {
            throw Exception(ExceptionType::SYSTEMD, "Failed to disable service!");
        }
        auto service_path = get_base_directory() / "systemd" / "user" / "usos-rpc.service";
        std::filesystem::remove(service_path);
        lprint(TextStyle::SUCCESS, "Service disabled successfully!\n");
    }

}
#endif
