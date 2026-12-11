#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

/* Orbis/POSIX implementation of the runtime logger. */
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <mutex>
#include <pthread.h>

#include "rt.h"

namespace rt {
int g_verbose = 0;
namespace {
FILE* g_log;
std::mutex g_log_lock;
std::mutex g_activity_lock;
std::deque<std::string> g_activity;
timespec g_start{};
void (*g_fatal_hook)(const char*);

double elapsed() {
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    return double(now.tv_sec - g_start.tv_sec) +
           double(now.tv_nsec - g_start.tv_nsec) / 1.0e9;
}
void vlog(const char* prefix, const char* fmt, va_list args) {
    char buffer[4096];
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    const double seconds = elapsed();
    const unsigned long thread_id = static_cast<unsigned long>(
        reinterpret_cast<uintptr_t>(pthread_self()));
    std::lock_guard<std::mutex> lock(g_log_lock);
    fprintf(stderr, "[%9.4f %5lu] %s%s\n", seconds, thread_id, prefix, buffer);
    if (g_log) {
        fprintf(g_log, "[%9.4f %5lu] %s%s\n", seconds, thread_id, prefix, buffer);
        fflush(g_log);
    }
}
} // namespace

void log_init(const std::string& path) {
    std::lock_guard<std::mutex> lock(g_log_lock);
    if (g_log) fclose(g_log);
    g_log = fopen(path.c_str(), "a");
    clock_gettime(CLOCK_MONOTONIC, &g_start);
}

double uptime() { return elapsed(); }

void log(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog("", fmt, args);
    va_end(args);
}

void activity(const char* fmt, ...) {
    char buffer[512];
    const int prefix = snprintf(buffer, sizeof(buffer), "%7.2f  ", uptime());
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer + prefix, sizeof(buffer) - static_cast<size_t>(prefix), fmt, args);
    va_end(args);
    std::lock_guard<std::mutex> lock(g_activity_lock);
    g_activity.emplace_back(buffer);
    if (g_activity.size() > 64) g_activity.pop_front();
}

std::vector<std::string> recent_activity(size_t count) {
    std::lock_guard<std::mutex> lock(g_activity_lock);
    const size_t size = g_activity.size() < count ? g_activity.size() : count;
    return std::vector<std::string>(g_activity.end() - static_cast<ptrdiff_t>(size),
                                    g_activity.end());
}

void set_fatal_hook(void (*hook)(const char*)) { g_fatal_hook = hook; }

[[noreturn]] void fatal(const char* fmt, ...) {
    char buffer[4096];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    log("FATAL: %s", buffer);
    fflush(stderr);
    if (g_fatal_hook) g_fatal_hook(buffer);
    exit(3);
}

} // namespace rt
