/// @file
/// @brief Entry point of the program.

#include <exception>
#include <string>
#include <vector>

import usos_rpc.commands.app;
import usos_rpc.commands.extract;
import usos_rpc.commands.info;
import usos_rpc.exceptions;
import usos_rpc.logging;
import usos_rpc.init;
import usos_rpc.utilities;

#ifdef _WIN32  // clang-format off
    import usos_rpc.commands.windows;
#else
    import usos_rpc.commands.systemd;
#endif  // clang-format on

/// @brief De facto true main function. Chooses appropriate action based on given command, if any.
/// @param args reversed command line argument list
void choose_command(std::vector<std::string>& args) {  // clang-format off
    using namespace usos_rpc;

    if (commands::check_command(args, "version")) {
        commands::version();
        return;
    } else if (commands::check_command(args, "config")) {
        commands::config();
        return;
    } else if (commands::check_command(args, "help", "?")) {
        commands::help();
        return;
    }

    initialize_config();
    initialize_logging();

    #ifdef _WIN32  
        if (commands::check_command(args, "install")) {
            commands::install();
            return;
        } else if (commands::check_command(args, "uninstall")) {
            commands::uninstall();
            return;
        } else if (commands::check_command(args, "background")) {
            WindowsConsole::hide_permanently();
        }
    #else
        if (using_systemd()) {
            if (commands::check_command(args, "install")) {
                commands::install();
                return;
            } else if (commands::check_command(args, "uninstall")) {
                commands::uninstall();
                return;
            }
        }
    #endif

    commands::run_app();
}  // clang-format on

/// @brief Entry point of the program.
/// @param argc number of command line arguments
/// @param argv command line arguments
/// @return process return code
int main(const int argc, const char* argv[]) {
    try {
        usos_rpc::WindowsConsole::enable_features();
        auto args = usos_rpc::commands::create_arguments_vector(argc, argv);
        choose_command(args);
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
    return 0;
}
