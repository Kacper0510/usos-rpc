/// @file
/// @brief Commands revolving around interprocess communication with a main instance.

module;

export module usos_rpc.commands.ipc;

import usos_rpc.exceptions;
import usos_rpc.logging;
import usos_rpc.reload;

namespace usos_rpc::commands {

    /// @brief Sends config reload command to main instance.
    export void reload() {
        if (check_first_instance()) {
            eprint(TextStyle::FATAL_ERROR, "No main instance found. Please run the program first.\n");
            return;
        }
        signal_reload();
        lprint(TextStyle::SUCCESS, "Reload command sent to main instance.\n");
    }

}
