#ifndef ORIN_LOGGER_HPP
#define ORIN_LOGGER_HPP

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <ctime>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
        #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
    #endif
#endif

#if defined(_MSC_VER)
    #define ORIN_NOINLINE __declspec(noinline)
#else
    #define ORIN_NOINLINE __attribute__((noinline))
#endif

namespace orin {

    enum level {
        all = -1,
        debug = 0,
        info = 1,
        warning = 2,
        error = 3,
        fatal = 4
    };

    class logger {
    private:
        // Text around the timestamp. Padded to 16 bytes so each piece is
        // copied with one fixed-size 16-byte move, then advanced by its length.
        struct piece {
            char text[16];
            unsigned char len;
        };

        const level minLevel;

#ifdef _WIN32
        enum output { plain, ansi, legacy };
        HANDLE console;
        output mode;
#endif

        static void lockOut() {
#ifdef _WIN32
            _lock_file(stdout);
#else
            flockfile(stdout);
#endif
        }

        static void unlockOut() {
#ifdef _WIN32
            _unlock_file(stdout);
#else
            funlockfile(stdout);
#endif
        }

        static char* put(char* p, const char* text, std::size_t len) {
            std::memcpy(p, text, 16);
            return p + len;
        }

#ifdef ORIN_TIME_IMPLEMENTATION
        // Writes "HH:MM:SS" (UTC). Reformatted at most once per second per thread.
        static char* putTime(char* p) {
            static thread_local std::time_t last = -1;
            static thread_local char text[8];

            const std::time_t now = std::time(nullptr);
            if (now != last) {
                last = now;
                const unsigned s = static_cast<unsigned>(now % 86400);
                const unsigned part[3] = { s / 3600, s / 60 % 60, s % 60 };
                for (int i = 0; i < 3; ++i) {
                    text[i * 3]     = static_cast<char>('0' + part[i] / 10);
                    text[i * 3 + 1] = static_cast<char>('0' + part[i] % 10);
                    if (i < 2) text[i * 3 + 2] = ':';
                }
            }
            std::memcpy(p, text, 8);
            return p + 8;
        }
#endif

        // Kept out of line so every call site stays a compare and a call.
        ORIN_NOINLINE void write(const char* message, std::size_t size, level lvl) const {
            static constexpr piece open[5] = {
                { "\033[90m[",   6 },
                { "\033[97m[",   6 },
                { "\033[93m[",   6 },
                { "\033[91m[",   6 },
                { "\033[91;1m[", 8 }
            };
#ifdef ORIN_TIME_IMPLEMENTATION
            static constexpr piece label[5] = {
                { "] [DEBUG]: ",   11 },
                { "] [INFO]: ",    10 },
                { "] [WARNING]: ", 13 },
                { "] [ERROR]: ",   11 },
                { "] [FATAL]: ",   11 }
            };
#else
            static constexpr piece label[5] = {
                { "DEBUG]: ",   8 },
                { "INFO]: ",    7 },
                { "WARNING]: ", 10 },
                { "ERROR]: ",   8 },
                { "FATAL]: ",   8 }
            };
#endif
            static constexpr char close[] = "\033[0m\n";

            const char* tail = close;
            std::size_t tailSize = 5;

            char buffer[1024];
            char* p = buffer;

#ifdef _WIN32
            if (mode != ansi) {
                *p++ = '[';
                tail = close + 4;   // newline only
                tailSize = 1;
            } else
#endif
            p = put(p, open[lvl].text, open[lvl].len);

#ifdef ORIN_TIME_IMPLEMENTATION
            p = putTime(p);
#endif
            p = put(p, label[lvl].text, label[lvl].len);

#ifdef _WIN32
            if (mode == legacy) {
                static constexpr WORD colors[5] = { 8, 15, 14, 12, 12 };
                lockOut();
                std::fflush(stdout);
                SetConsoleTextAttribute(console, colors[lvl]);
            }
#endif

            if (size <= sizeof(buffer) - 64) {
                std::memcpy(p, message, size);
                p += size;
                std::memcpy(p, tail, tailSize);
                p += tailSize;
                std::fwrite(buffer, 1, static_cast<std::size_t>(p - buffer), stdout);
            } else {
                // Too long for the buffer: no truncation and no allocation, and
                // the lock keeps the line in one piece across threads.
                lockOut();
                std::fwrite(buffer, 1, static_cast<std::size_t>(p - buffer), stdout);
                std::fwrite(message, 1, size, stdout);
                std::fwrite(tail, 1, tailSize, stdout);
                unlockOut();
            }

#ifdef _WIN32
            if (mode == legacy) {
                std::fflush(stdout);
                SetConsoleTextAttribute(console, 7);
                unlockOut();
            }
#endif
        }

        // Inlined: a filtered message costs one compare, and strlen of a
        // string literal is computed at compile time.
        void log(const char* message, level lvl) const {
            if (lvl < minLevel) return;
            if (!message) message = "(null)";
            write(message, std::strlen(message), lvl);
        }

    public:
        logger(level minLevel) : minLevel(minLevel) {
#ifdef _WIN32
            // Prefer ANSI colors (no extra system calls per line), fall back to
            // console attributes on old Windows, and use no color when redirected.
            console = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD flags = 0;
            if (!GetConsoleMode(console, &flags))
                mode = plain;
            else if (SetConsoleMode(console, flags | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
                mode = ansi;
            else
                mode = legacy;
#endif
        }

        void debug(const char* message) const { log(message, level::debug); }
        void info(const char* message) const { log(message, level::info); }
        void warn(const char* message) const { log(message, level::warning); }
        void error(const char* message) const { log(message, level::error); }
        void fatal(const char* message) const { log(message, level::fatal); }
    };

}

#undef ORIN_NOINLINE

#endif
