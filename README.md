# orin logger
 
A small, fast, header-only logger for C++11 and later. It prints colored, leveled messages to stdout on Linux and Windows.
 
## Install
 
Copy `logger.hpp` into your project and include it. There is nothing to build or link.
 
## Usage
 
```cpp
#include "logger.hpp"
 
int main() {
    orin::logger log(orin::info); // minimum level to print
 
    log.debug("Not shown, below the minimum level");
    log.info("Server started");
    log.warn("Config not found, using defaults");
    log.error("Connection lost");
    log.fatal("Out of memory");
}
```
 
Output:
 
```
[INFO]: Server started
[WARNING]: Config not found, using defaults
[ERROR]: Connection lost
[FATAL]: Out of memory
```
 
Messages are plain C strings and are printed as they are, so `%` has no special meaning. For a `std::string`, pass `str.c_str()`.
 
## Levels
 
| Level | Method | Color |
|---|---|---|
| `orin::debug` | `debug()` | Gray |
| `orin::info` | `info()` | White |
| `orin::warning` | `warn()` | Yellow |
| `orin::error` | `error()` | Red |
| `orin::fatal` | `fatal()` | Bold red |
 
Use `orin::all` as the minimum level to print everything.
 
`fatal()` only logs the message. It does not exit the program.
 
## Timestamps
 
Define `ORIN_TIME_IMPLEMENTATION` before including the header:
 
```cpp
#define ORIN_TIME_IMPLEMENTATION
#include "logger.hpp"
```
 
```
[09:12:13] [INFO]: Server started
```
 
Times are in UTC. Use the same setting in every file that includes the header; the simplest way is a compiler flag, `-DORIN_TIME_IMPLEMENTATION`.
 
## Notes
 
- **Threads:** a logger can be shared between threads, and lines do not mix.
- **Colors on Linux:** color codes are always written, even when output goes to a file or pipe.
- **Colors on Windows:** ANSI colors are used where supported, with a fallback for older consoles. Colors are turned off when output is redirected.
- **Buffering:** output goes through the standard `stdout` buffer and is not flushed after each message. Call `std::fflush(stdout)` if you need it written immediately.
 
