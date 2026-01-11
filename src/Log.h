#pragma once

enum class LogLevel {
  Info,
  Warn,
  Error
};

void LogMessage(LogLevel level, const char* fmt, ...);

#define LOG_INFO(...) LogMessage(LogLevel::Info, __VA_ARGS__)
#define LOG_WARN(...) LogMessage(LogLevel::Warn, __VA_ARGS__)
#define LOG_ERROR(...) LogMessage(LogLevel::Error, __VA_ARGS__)