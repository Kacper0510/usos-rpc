/// @file
/// @brief Entry point of the program.

#include <chrono>
#include <exception>
#include <optional>

import usos_rpc.commands.app;
import usos_rpc.commands.ipc;
import usos_rpc.commands.extract;
import usos_rpc.commands.info;
import usos_rpc.exceptions;
import usos_rpc.logging;
import usos_rpc.init;
import usos_rpc.reload;
import usos_rpc.utilities;

#ifdef _WIN32  // clang-format off
    import usos_rpc.commands.windows;
#else
    import usos_rpc.commands.systemd;
#endif  // clang-format on

/// @brief De facto true main function. Chooses appropriate action based on given command, if any.
/// @param args reversed command line argument list
void choose_command(
    usos_rpc::commands::Command command, std::optional<std::chrono::system_clock::time_point> maybe_now
) {  // clang-format off
    using namespace usos_rpc;
    using enum commands::Command;

    if (command == VERSION) {
        commands::version();
        return;
    } else if (command == CONFIG) {
        commands::config();
        return;
    } else if (command == HELP) {
        commands::help();
        return;
    } else if (command == RELOAD) {
        commands::reload();
        return;
    }

    initialize_config();
    initialize_logging();

    #ifdef _WIN32  
        if (command == INSTALL) {
            commands::install();
            return;
        } else if (command == UNINSTALL) {
            commands::uninstall();
            return;
        } else if (command == BACKGROUND) {
            WindowsConsole::hide_permanently();
        }
    #else
        if (command == INSTALL) {
            if (using_systemd()) {
                commands::install();
                return;
            } else {
                throw Exception(ExceptionType::SYSTEMD, "systemd is not available on this system!");
            }
        } else if (command == UNINSTALL) {
            if (using_systemd()) {
                commands::uninstall();
                return;
            } else {
                throw Exception(ExceptionType::SYSTEMD, "systemd is not available on this system!");
            }
        }
    #endif

    if (maybe_now.has_value()) {
        auto zoned = std::chrono::zoned_time { std::chrono::current_zone(), *maybe_now };
        lprint("Simulating provided time: {:%Y-%m-%d %H:%M}\n", zoned);
    }
    commands::run_app(maybe_now);
}  // clang-format on

/// @brief Entry point of the program.
/// @param argc number of command line arguments
/// @param argv command line arguments
/// @return process return code
int main(const int argc, const char* argv[]) {
    try {
        usos_rpc::WindowsConsole::enable_features();
        auto [command, maybe_now] = usos_rpc::commands::parse_command_line_arguments(argc, argv);
        choose_command(command, maybe_now);
    } catch (const usos_rpc::Exception& e) {
        usos_rpc::eprint(usos_rpc::TextStyle::FATAL_ERROR, "Fatal error - {}\n", e);
        return 1;
    } catch (const std::exception& e) {
        usos_rpc::eprint(usos_rpc::TextStyle::FATAL_ERROR, "Fatal error: {}\n", e.what());
        return 1;
    } catch (...) {
        usos_rpc::eprint(usos_rpc::TextStyle::FATAL_ERROR, "Unknown fatal error!\n");
        return 1;
    }
    usos_rpc::clean_up_ipc_resources();
    return 0;
}
