// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#pragma once
// Running the game: the port binary next to the launcher, in the player's data folder.

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class GameProcess {
public:
    ~GameProcess();
    // Starts `program args...` in `folder`; false (with `error`) if it could not start.
    // Its output (stdout and stderr) goes to `log` when given.
    bool start(const std::filesystem::path& program, const std::vector<std::string>& args, const std::filesystem::path& folder, std::string& error,
               const std::filesystem::path& log = {});
    bool running() const { return state_->running; }
    // Asks the game to quit, as closing its window does: it saves and ends by itself. `now`: ended at once, for one that
    // doesn't answer. Either way its exit code is then 0, unless it crashes. False: nothing to ask, or not on this system (Android)
    bool stop(bool now = false);
    int exit_code() const { return state_->exit_code; }  // (ended by a signal: minus the signal, e.g. -11 for SIGSEGV)
    // Runs `program args...` and returns its standard output (for --list-features).
    static std::string output_of(const std::filesystem::path& program, const std::vector<std::string>& args);

private:
    std::thread waiter_;
    // (shared with the thread that waits for the game's end, which can come after this is gone)
    struct State {
        std::atomic<bool> running{false};
        std::atomic<int> exit_code{0};
        std::atomic<bool> asked{false};  // (to stop)
        std::mutex process_lock;
        std::intptr_t process = 0;  // (the game's id, on Windows its handle, while it can still be asked; under process_lock)
    };
    std::shared_ptr<State> state_ = std::make_shared<State>();
};
