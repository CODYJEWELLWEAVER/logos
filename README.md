# logos

A small, thread-conscious logger for modern C++ (C++26), built as a standard library module — no headers, just `import logos;`.

It writes severity-colored, timestamped messages to the terminal (`std::clog`) and can optionally mirror every line to a log file. Source location (file and line) is captured automatically via `std::source_location`.

## Features

- Standard C++ modules (`import std`) — no include-path setup
- Terminal sink with per-severity ANSI colors, optional file sink
- Severity threshold filtering: `DEBUG` < `INFO` < `WARNING` < `ERROR`
- Automatic source location (`file.cpp:line`) on every message
- Local-time timestamps with millisecond precision (`std::chrono`)
- Optional thread-safe mode (mutex-guarded logging)
- Singleton access via `Logger::get_instance()`

## Requirements

- **Compiler:** clang with `import std` support (development used clang 23)
- **CMake:** 3.30 or newer (the project uses the experimental `CMAKE_CXX_IMPORT_STD` feature)
- **Standard:** C++26 (`CMAKE_CXX_STANDARD_REQUIRED` is set)

> The `CMakeLists.txt` pins the compiler to `clang++` at configure time. If configuring fails on the import-std feature ID, update the `CMAKE_EXPERIMENTAL_CXX_IMPORT_STD` UUID for your CMake version.

## Building

```sh
cmake -S . -B build
cmake --build build
./build/example
```

This builds the `logos` static library and the `example` target.

## Usage

```cpp
import logos;
import std;

int main()
{
  auto &logger = logos::Logger::get_instance(logos::Config{
      .log_file_path = std::filesystem::path("app.log"),
      .thread_safe = true});

  logger.set_severity(logos::Severity::DEBUG);
  logger.debug("debug message");
  logger.info("info message");
  logger.warning("warning message");
  logger.error("error message");
}
```

Output (colors stripped here):

```
D - 2026-11-15 : 08:40:19.122 - app.cpp:12 - debug message
I - 2026-11-15 : 08:40:19.122 - app.cpp:13 - info message
W - 2026-11-15 : 08:40:19.122 - app.cpp:14 - warning message
E - 2026-11-15 : 08:40:19.122 - app.cpp:15 - error message
```

The severity letter (`D`/`I`/`W`/`E`) is color-coded in the terminal: blue (DEBUG), green (INFO), yellow (WARNING), red (ERROR). File lines carry the same content without escape codes.

## Configuration

All configuration happens through the `logos::Config` aggregate, passed to the first `Logger::get_instance()` call:

| Field            | Type                                | Default                          | Meaning                                                         |
| ---------------- | ----------------------------------- | -------------------------------- | --------------------------------------------------------------- |
| `log_file_path`  | `std::optional<std::filesystem::path>` | `std::nullopt` (no file)      | If set, every message is also written to this file              |
| `log_file_flags` | `std::ios_base::openmode`           | `std::ios_base::out \| std::ios_base::trunc` | Open flags for the log file — **the default truncates the file on every run**; use `std::ios_base::app` to append |
| `severity`       | `logos::Severity`                   | `Severity::INFO`                 | Minimum level that will be logged                               |
| `thread_safe`    | `bool`                              | `false`                          | Guard all logging with a mutex                                  |

Fields can be overridden individually thanks to designated initializers:

```cpp
logos::Config{.log_file_path = path}                           // defaults otherwise
logos::Config{.log_file_path = path, .thread_safe = true}
```

## API overview

- `static Logger &Logger::get_instance(Config config = {})` — returns the singleton. **Only the first call's config takes effect**; later calls ignore their argument (pass no arguments to just retrieve the logger).
- `get_severity()` / `set_severity(Severity)` and the shorthands `set_severity_debug/info/warning/error()` — adjust the threshold at runtime.
- `debug/info/warning/error(std::string_view message, std::source_location = current())` — log a message. The source-location default argument captures the **caller's** location unless one is supplied explicitly — useful when logging from a wrapper function.
- A message is logged when `severity <= level`, i.e. the configured severity is the *minimum* level emitted; `INFO` (the default) suppresses `DEBUG` messages.

## Caveats and limitations

- **Windows:** `Severity::ERROR` can collide with the `ERROR` macro defined in `winuser.h` (pulled in by most Windows headers). Because macros expand at the token level, even fully qualified uses such as `Severity::ERROR` will break once that header is included. Avoid including Windows headers in translation units that use `logos::Severity::ERROR`, or `#undef ERROR` around them.
- **ANSI codes are always emitted** to the terminal, even when stdout/stderr is redirected to a pipe or file (tracked as a TODO in the source).
- If the log file cannot be opened, logging silently falls back to terminal-only output for the lifetime of the process.
- With `thread_safe = false`, no internal locking occurs. Two threads logging concurrently can also interleave *within* a single line, since the terminal sink issues several small writes per message (severity letter, color reset, message body).
- The default file mode (`out | trunc`) erases the previous log at startup; pass `.log_file_flags = std::ios_base::app` to keep a running log across runs.

## License

[MIT](LICENSE) — © 2026 Cody Jewell Weaver
