# logos

A small, thread-conscious singleton logger for modern C++ (C++26), usable either via standard headers (`#include <logos/logos.hpp>`) or as a C++ module (`import logos;`) — including both in the same project.

It writes severity-colored, timestamped messages to the terminal (`std::clog`) and can optionally mirror every line to a log file. Source location (file and line) is captured automatically via `std::source_location`.

## Features

- Dual consumption: header/static library (`logos::logos`) and C++26 module (`logos::module`), ABI-compatible across translation units
- Const-friendly logging: pass `const logos::Logger &` to subsystems without exposing configuration or severity setters
- Overloaded plain-string (`std::string_view`) and compile-time-checked `std::format`-style logging, with lazy formatting when filtered by severity
- Terminal sink with TTY-aware ANSI colors (`ColorMode::Auto`), optional file sink (`FileMode::Truncate` / `FileMode::Append`)
- Severity threshold filtering: `DEBUG` < `INFO` < `WARNING` < `ERROR`
- Automatic source location (`file.cpp:line`) on every message
- Local-time timestamps with millisecond precision (`std::chrono`)
- Thread-safe by default (mutex-guarded logging, configurable via `Config::thread_safe`)

## Requirements

- **Compilers:** GCC or Clang with C++26 and `<format>` / `<chrono>` timezone support (CI verifies `g++-15` and `clang++-20`)
- **CMake:** 3.30 or newer
- **Build tool:** Ninja for module builds (`logos::module`); any generator works for header-only builds (`logos::logos` with `-DLOGOS_BUILD_MODULE=OFF`)
- **Standard:** C++26 (`cxx_std_26`)

## Building and testing

Configure, build, and test using the CMake presets (`cmake --list-presets`):

```sh
cmake --preset gcc && cmake --build --preset gcc && ctest --preset gcc
cmake --preset clang && cmake --build --preset clang && ctest --preset clang
./build/gcc/example_header
./build/gcc/example_module
```

### CMake integration (`add_subdirectory` / `FetchContent`)

- Link **`logos::logos`** for header-only consumption (`#include <logos/logos.hpp>`). This target has no `CXX_MODULES` file set and triggers zero module scanning on your targets.
- Link **`logos::module`** for `import logos;` (it publicly links `logos::logos`, so both `#include <logos/logos.hpp>` and `import logos;` work in the same project and share the exact same singleton).
- Pass `-DLOGOS_BUILD_MODULE=OFF` if you want to skip building `logos::module` altogether (for example with non-Ninja generators).

> **Mixed `#include` + `import` in the same `.cpp` file:** If a translation unit both pulls in `<logos/logos.hpp>` indirectly via another header and also writes `import logos;`, place your `#include` directives **before** `import logos;`.

## Usage

### Header

```cpp
#include <logos/logos.hpp>
#include <filesystem>

void log_status(const logos::Logger &logger)
{
  logger.debug("debug message");
  logger.info("listening on {}:{}", "127.0.0.1", 8080);
}

int main()
{
  logos::Logger::configure(logos::Config{
      .log_file_path = std::filesystem::path("app.log"),
      .severity = logos::Severity::DEBUG,
  });

  const logos::Logger &logger = logos::Logger::instance();
  log_status(logger);
  logger.warning("warning message");
  logger.error("error code: {}", 42);
}
```

### C++ Module

```cpp
#include <filesystem>

import logos;

int main()
{
  auto &logger = logos::Logger::configure(logos::Config{
      .log_file_path = std::filesystem::path("app.log"),
      .severity = logos::Severity::DEBUG,
  });

  logger.info("hello from {}", "module");
}
```

Output (colors stripped when redirected):

```
D - 2026-11-15 : 08:40:19.122 - app.cpp:6 - debug message
I - 2026-11-15 : 08:40:19.122 - app.cpp:7 - listening on 127.0.0.1:8080
W - 2026-11-15 : 08:40:19.122 - app.cpp:19 - warning message
E - 2026-11-15 : 08:40:19.122 - app.cpp:20 - error code: 42
```

The severity letter (`D`/`I`/`W`/`E`) is color-coded in interactive terminals: blue (DEBUG), green (INFO), yellow (WARNING), red (ERROR). File lines carry the same content without escape codes.

## Configuration

All configuration happens through `logos::Config`, passed to `Logger::configure()`:

| Field             | Type                                   | Default              | Meaning                                                                                   |
| ----------------- | -------------------------------------- | -------------------- | ----------------------------------------------------------------------------------------- |
| `log_file_path`   | `std::optional<std::filesystem::path>` | `std::nullopt`       | If set, every message is also written to this file                                        |
| `file_mode`       | `logos::FileMode`                      | `FileMode::Truncate` | `Truncate` erases the log file on `configure()`; `Append` appends to an existing file     |
| `severity`        | `logos::Severity`                      | `Severity::INFO`     | Minimum level that will be logged                                                         |
| `color`           | `logos::ColorMode`                     | `ColorMode::Auto`    | `Auto` emits ANSI colors only when `stderr` is a TTY; `Always` / `Never` override         |
| `enable_terminal` | `bool`                                 | `true`               | Write log lines to `std::clog`                                                            |
| `flush_on_write`  | `bool`                                 | `true`               | Flush active sinks after each log message                                                 |
| `thread_safe`     | `bool`                                 | `true`               | Guard logging and severity changes with a mutex                                           |

## API overview

- `[[nodiscard]] static Logger &Logger::instance()` — returns the singleton (lazily initialized with default `Config{}` if `configure()` has not been called yet).
- `static Logger &Logger::configure(Config config)` — initializes or reconfigures the singleton safely under lock and returns it.
- `get_severity() const` / `is_file_open() const` — query current state (also usable through `const Logger &`).
- `set_severity(Severity)` and `set_severity_debug/info/warning/error()` — adjust the threshold at runtime (non-`const` only).
- `log(Severity, ...)` and `debug/info/warning/error(...)` (`const`) — overloaded for:
  - Plain / runtime strings: `(std::string_view message, std::source_location = current()) const`
  - Compile-time format strings: `(FormatString<Args...> fmt, Args &&...args) const` (skipped lazily without formatting when `severity > level`)

## Caveats and limitations

- **Windows:** `Severity::ERROR` can collide with the `ERROR` macro defined in `winuser.h` (pulled in by most Windows headers). Avoid including Windows headers in translation units that use `logos::Severity::ERROR`, or `#undef ERROR` around them.
- If the log file cannot be opened, logging falls back to terminal-only output and `is_file_open()` returns `false`.
- With `thread_safe = false`, no internal locking occurs; callers must ensure external synchronization if multiple threads log or reconfigure concurrently.

## License

[MIT](LICENSE) — © 2026 Cody Jewell Weaver
