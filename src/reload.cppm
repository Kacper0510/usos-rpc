/// @file
/// @brief Interprocess communication for hot reload feature.

module;

#include <filesystem>
#include <memory>

#include "boost/interprocess/sync/file_lock.hpp"
#include "boost/interprocess/sync/named_semaphore.hpp"

export module usos_rpc.reload;

import usos_rpc.exceptions;
import usos_rpc.files;

namespace bip = boost::interprocess;

namespace usos_rpc {

    /// @brief Name of the lock file used for single instance check.
    constexpr const char* SINGLE_INSTANCE_LOCK_NAME = "service.lock";
    /// @brief Name of the semaphore used for signalling hot reload.
    constexpr const char* RELOAD_SEMAPHORE_NAME = "USOS_RPC_RELOAD_SEMAPHORE";

    /// @brief File lock used for single instance check.
    std::unique_ptr<bip::file_lock> lock;
    /// @brief Semaphore used for signalling hot reload.
    std::unique_ptr<bip::named_semaphore> semaphore;

    /// @brief Checks if this is the first instance of the application.
    /// @return true if this is the first instance, false otherwise
    /// @throws usos_rpc::Exception if lock file does not exist or cannot be locked
    export bool check_first_instance() {
        if (!lock) {
            auto lock_path = *get_config_directory() / SINGLE_INSTANCE_LOCK_NAME;
            if (!std::filesystem::exists(lock_path)) {
                throw Exception(ExceptionType::IO, "Lock file does not exist: {}", lock_path.string());
            }
            lock = std::make_unique<bip::file_lock>(lock_path.c_str());
        }
        try {
            return lock->try_lock();
        } catch (const bip::interprocess_exception& e) {
            throw Exception(ExceptionType::IPC, "Failed to check file lock: {}", e.what());
        }
    }

    /// @brief Initializes the reload semaphore for interprocess communication.
    /// Removes any existing semaphore with the same name before creating a new one.
    /// @throws usos_rpc::Exception if semaphore creation fails
    export void initialize_reload_semaphore() {
        if (semaphore) {
            return;
        }
        try {
            bip::named_semaphore::remove(RELOAD_SEMAPHORE_NAME);
            semaphore = std::make_unique<bip::named_semaphore>(bip::create_only, RELOAD_SEMAPHORE_NAME, 0);
        } catch (const bip::interprocess_exception& e) {
            throw Exception(ExceptionType::IPC, "Failed to create reload semaphore: {}", e.what());
        }
    }

    /// @brief Signals the reload semaphore to notify other instance.
    /// @throws usos_rpc::Exception if semaphore signalling fails
    export void signal_reload() {
        try {
            bip::named_semaphore sem_client(bip::open_only, RELOAD_SEMAPHORE_NAME);
            sem_client.post();
        } catch (const bip::interprocess_exception& e) {
            throw Exception(ExceptionType::IPC, "Failed to signal reload: {}", e.what());
        }
    }

    /// @brief Checks if the reload signal has been received.
    /// If the semaphore is not initialized or something fails, returns false.
    /// @return true if the reload signal has been received, false otherwise
    export bool check_reload_signal() {
        if (!semaphore) {
            return false;    
        }
        try {
            bool received = false;
            while (semaphore->try_wait()) {
                received = true;
            }
            return received;
        } catch (const bip::interprocess_exception& e) {
            return false;
        }
    }

    /// @brief Cleans up IPC resources (semaphore and lock).
    /// This function should be called before application exit to ensure proper cleanup.
    export void clean_up_ipc_resources() {
        if (semaphore) {
            bip::named_semaphore::remove(RELOAD_SEMAPHORE_NAME);
            semaphore.reset();
        }
        if (lock) {
            lock->unlock();
            lock.reset();
        }
    }

}
