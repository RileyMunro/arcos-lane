#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

namespace Logger {

inline void init() {
    auto console = spdlog::stdout_color_mt("farmgame");
    spdlog::set_default_logger(console);
    spdlog::set_level(spdlog::level::debug);
    spdlog::set_pattern("[%T.%e] [%^%-5l%$] %v");
}

} // namespace Logger
