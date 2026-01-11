#include "Log.h"

#include <cstdarg>
#include <cstdio>
#include <mutex>

namespace {
std::mutex g_logMutex;

const char* LevelToString(LogLevel level) {
  switch (level) {
    case LogLevel::Info: return "INFO";
    case LogLevel::Warn: return "WARN";
    case LogLevel::Error: return "ERROR";
    default: return "LOG";
  }
}
}

void LogMessage(LogLevel level, const char* fmt, ...) {
  std::lock_guard<std::mutex> lock(g_logMutex);
  std::fprintf(stderr, "[%s] ", LevelToString(level));
  va_list args;
  va_start(args, fmt);
  std::vfprintf(stderr, fmt, args);
  va_end(args);
  std::fprintf(stderr, "\n");
}