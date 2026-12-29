#pragma once

#if defined(__linux__) && defined(__x86_64__)
#include <cstdint>
#include <signal.h>
#include <ucontext.h>
#include <unistd.h>

extern "C" char __executable_start;

namespace util {
// AUI's stack trace skips the faulting instruction. Record it before any
// unwinding, without calling the logger or running destructors on a broken stack.
inline void reportSegfault(int signal, siginfo_t* info, void* context) noexcept {
    const auto pc = static_cast<std::uintptr_t>(static_cast<ucontext_t*>(context)->uc_mcontext.gregs[REG_RIP]);
    const auto base = reinterpret_cast<std::uintptr_t>(&__executable_start);
    char line[] = "kuni SIGSEGV pc=0x0000000000000000 offset=0x0000000000000000 fault=0x0000000000000000\n";
    char* cursor = line;
    auto hex = [&](std::uintptr_t value) {
        while (*cursor != 'x') ++cursor;
        cursor += 17;
        auto end = cursor;
        for (int i = 0; i < 16; ++i) {
            *--end = "0123456789abcdef"[value & 15];
            value >>= 4;
        }
    };
    hex(pc);
    hex(pc - base);
    hex(reinterpret_cast<std::uintptr_t>(info->si_addr));
    const auto written = ::write(STDERR_FILENO, line, sizeof(line) - 1);
    (void)written;
    ::_exit(128 + signal);
}

inline bool installCrashReporter() {
#if defined(__clang__)
#if __has_feature(address_sanitizer)
    return true;
#endif
#endif
    struct sigaction action {};
    action.sa_sigaction = reportSegfault;
    action.sa_flags = SA_SIGINFO;
    sigemptyset(&action.sa_mask);
    return sigaction(SIGSEGV, &action, nullptr) == 0;
}
}
#endif
