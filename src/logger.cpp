#include "logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

void Logger::log(LogLevel level, const std::string& message) {
    const auto now = std::chrono::system_clock::now();
    const std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#ifdef _WIN32
    localtime_s(&tm_buf, &now_c);
#else
    localtime_r(&now_c, &tm_buf);
#endif

    const char* level_str = "INFO";
    std::ostream* out = &std::cout;
    if (level == LogLevel::WARN) {
        level_str = "WARN";
        out = &std::cerr;
    } else if (level == LogLevel::ERROR) {
        level_str = "ERROR";
        out = &std::cerr;
    }

    std::ostringstream oss;
    oss << "[" << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S") << "] "
        << "[" << level_str << "] "
        << message << "\n";
    (*out) << oss.str();
}