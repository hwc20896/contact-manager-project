#pragma once

#include <atomic>

static_assert(std::atomic<bool>::is_always_lock_free, "Atomic bool is not lock-free!");

/**
 * @brief A global variable to indicate whether the program should exit.
 */
inline std::atomic gShouldExit{false};

/**
 * @brief Signal handler for SIGINT.
 * @details In order to safely exit (store the data) when interrupted, this function will set a global variable to true.
 * @param signum The signal number. Will be discarded.
 */
extern "C"
inline void sigintHandler([[maybe_unused]] int signum) {
    gShouldExit.store(true, std::memory_order_relaxed);
}
