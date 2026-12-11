// Copyright 2023 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "logging.h"

#include <chrono>
#include <cinttypes>
#include <cstdarg>
#include <ctime>
#include <cstring>
#include <sstream>
#include <string>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#ifdef __linux__
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace {

constexpr int kMaxThreadIdLength = 7;  // 7 digits for the thread id is what Google uses everywhere.

gfxstream_logger_t sLogger = nullptr;
bool sEnableVerbose = false;
bool sEnableColors = false;

const char* GetSeverityString(char severity) {
    switch (severity) {
        case 'F':
            return "FATAL       ";
        case 'E':
            return "ERROR       ";
        case 'W':
            return "WARNING     ";
        case 'I':
            return "INFO        ";
        case 'D':
            return "DEBUG  ";
        case 'V':
            return "VERBOSE";
        default:
            return "UNKNOWN     ";
    }
}

bool UseColor() {
#ifndef _WIN32
    return isatty(fileno(stdout));
#else
    HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hStdout == INVALID_HANDLE_VALUE) {
        return false;
    }

    DWORD dwMode;
    if (!GetConsoleMode(hStdout, &dwMode)) {
        return false;
    }

    if (dwMode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) {
        return true;
    }

    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    if (!SetConsoleMode(hStdout, dwMode)) {
        return false;
    }

    return true;
#endif
}

const char* GetColor(char severity) {
    if (!(sEnableColors || UseColor())) {
        return "";
    }

    switch (severity) {
        case 'I':
            return "\033[0;39m";
        case 'W':
            return "\033[33m";
        case 'E':
            return "\033[31m";
        case 'F':
            return "\033[1;31m";
        default:
            return "";
    }
}

// Returns the current thread id as a string of at most kMaxThreadIdLength characters.
// We try to avoid using std::this_thread::get_id() because on Linux at least it returns a long
// number (e.g. 139853607339840) which isn't the same as the thread id from the OS itself.
// The current logic is inspired by:
// https://github.com/abseil/abseil-cpp/blob/52d41a9ec23e39db7e2cbce5c9449506cf2d3a5c/absl/base/internal/sysinfo.cc#L367-L381
std::string getThreadID() {
    std::ostringstream ss;
#if defined(_WIN32)
    ss << GetCurrentThreadId();
#elif defined(__linux__)
    ss << syscall(__NR_gettid);
#else
    ss << std::this_thread::get_id();
#endif
    std::string result = ss.str();
    // Truncate on the left if necessary
    return result.length() > kMaxThreadIdLength
               ? result.substr(result.length() - kMaxThreadIdLength)
               : result;
}

// Caches the thread id in thread local storage to increase performance
// Inspired by:
// https://github.com/abseil/abseil-cpp/blob/52d41a9ec23e39db7e2cbce5c9449506cf2d3a5c/absl/base/internal/sysinfo.cc#L494-L504
const char* getCachedThreadID() {
    static thread_local std::string thread_id = getThreadID();
    return thread_id.c_str();
}

// Borrowed from
// https://cs.android.com/android/platform/superproject/+/master:system/libbase/logging.cpp;l=84-98;drc=18c2bd4f3607cb300bb96e543df91dfdda6a9655
// Note: we use this over std::filesystem::path to keep it as fast as possible.
const char* GetFileBasename(const char* file) {
#if defined(_WIN32)
    const char* last_backslash = strrchr(file, '\\');
    if (last_backslash != nullptr) {
        return last_backslash + 1;
    }
#endif
    const char* last_slash = strrchr(file, '/');
    if (last_slash != nullptr) {
        return last_slash + 1;
    }
    return file;
}

}  // namespace

gfxstream_logger_t get_gfx_stream_logger() { return sLogger; };
void set_gfxstream_logger(gfxstream_logger_t f) { sLogger = f; }

void set_gfxstream_enable_verbose_logs() { sEnableVerbose = true; }

void set_gfxstream_enable_log_colors() { sEnableColors = true; }

void OutputLog(FILE* stream, char severity, const char* file, unsigned int line,
               int64_t timestamp_us, const char* format, ...) {
    if (sLogger) {
        char formatted_message[2048];
        va_list args;
        va_start(args, format);
        int ret = vsnprintf(formatted_message, sizeof(formatted_message), format, args);
        va_end(args);
        if (timestamp_us == 0) {
            timestamp_us = std::chrono::duration_cast<std::chrono::microseconds>(
                               std::chrono::system_clock::now().time_since_epoch())
                               .count();
        }

        sLogger(severity, file, line, timestamp_us, formatted_message);
        return;
    }

    if (severity == 'V' && !sEnableVerbose) {
        return;
    }
    const auto now = std::chrono::system_clock::now();
    const auto milliseconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() %
        1000;
    const std::time_t timestamp_s = std::chrono::system_clock::to_time_t(now);

    // Break down the timestamp into the individual time parts
    std::tm ts_parts = {};
#if defined(_WIN32)
    localtime_s(&ts_parts, &timestamp_s);
#else
    localtime_r(&timestamp_s, &ts_parts);
#endif

    char prefix[1024];
    snprintf(prefix, sizeof(prefix), "%02d:%02d:%02d.%03lld %s |", ts_parts.tm_hour,
             ts_parts.tm_min, ts_parts.tm_sec, static_cast<long long>(milliseconds),
             GetSeverityString(severity));

    // Actual log message
    va_list args;
    va_start(args, format);
    char formatted_message[2048];
    int ret = vsnprintf(formatted_message, sizeof(formatted_message), format, args);
    formatted_message[sizeof(formatted_message) - 1] = 0;

    FILE* output = stdout;
    const bool useColor = sEnableColors || UseColor();
    if (useColor) {
        fprintf(output, "%s%s %s\n\033[0;39m", GetColor(severity), prefix, formatted_message);
    } else {
        fprintf(output, "%s %s\n", prefix, formatted_message);
    }
    va_end(args);
}
