#include <logos/logos.hpp>

#include <cassert>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <source_location>
#include <sstream>
#include <string>

struct CountingArg
{
  int *calls;
  int value;
};

template <> struct std::formatter<CountingArg>
{
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const CountingArg &arg, std::format_context &ctx) const
  {
    ++(*arg.calls);
    return std::format_to(ctx.out(), "{}", arg.value);
  }
};

namespace
{

std::string read_file(const std::filesystem::path &path)
{
  std::ifstream in(path);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

void log_via_const_ref(const logos::Logger &logger)
{
  logger.debug("plain debug");
  logger.info("formatted info: {} + {} = {}", 2, 3, 5);
  logger.warning(std::string("dynamic braces {should_not_fail}"));
  logger.log(logos::Severity::ERROR, "explicit log {}", "ok");
}

} // namespace

int main()
{
  const auto temp_dir = std::filesystem::temp_directory_path();
  const auto log_path = temp_dir / "logos_test_header.log";
  std::filesystem::remove(log_path);

  // Default singleton before configure()
  {
    const logos::Logger &def = logos::Logger::instance();
    assert(def.get_severity() == logos::Severity::INFO);
    assert(!def.is_file_open());
  }

  // Configure with file + DEBUG + terminal disabled
  auto &logger = logos::Logger::configure(logos::Config{
      .log_file_path = log_path,
      .file_mode = logos::FileMode::Truncate,
      .severity = logos::Severity::DEBUG,
      .color = logos::ColorMode::Never,
      .enable_terminal = false,
      .flush_on_write = true,
      .thread_safe = true,
  });
  assert(logger.is_file_open());
  assert(logger.get_severity() == logos::Severity::DEBUG);

  log_via_const_ref(logger);

  // Explicit source_location with plain-string overload
  const auto custom_loc = std::source_location::current();
  logger.info("custom location test", custom_loc);

  // Lazy format evaluation when suppressed by severity
  int format_calls = 0;
  logger.set_severity(logos::Severity::WARNING);
  assert(logger.get_severity() == logos::Severity::WARNING);

  logger.debug("suppressed {}", CountingArg{ &format_calls, 1 });
  logger.info("suppressed {}", CountingArg{ &format_calls, 2 });
  assert(format_calls == 0);

  logger.warning("emitted {}", CountingArg{ &format_calls, 3 });
  assert(format_calls == 1);

  {
    const std::string content = read_file(log_path);
    assert(content.find("D - ") != std::string::npos);
    assert(content.find("plain debug") != std::string::npos);
    assert(content.find("formatted info: 2 + 3 = 5") != std::string::npos);
    assert(content.find("dynamic braces {should_not_fail}")
           != std::string::npos);
    assert(content.find("explicit log ok") != std::string::npos);
    assert(content.find("custom location test") != std::string::npos);
    assert(content.find("suppressed") == std::string::npos);
    assert(content.find("emitted 3") != std::string::npos);
    assert(content.find("test_header.cpp:") != std::string::npos);
  }

  // Append mode preserves prior lines
  logos::Logger::configure(logos::Config{
      .log_file_path = log_path,
      .file_mode = logos::FileMode::Append,
      .severity = logos::Severity::INFO,
      .enable_terminal = false,
  });
  logger.info("appended line");
  {
    const std::string content = read_file(log_path);
    assert(content.find("plain debug") != std::string::npos);
    assert(content.find("appended line") != std::string::npos);
  }

  // Truncate mode replaces prior lines
  logos::Logger::configure(logos::Config{
      .log_file_path = log_path,
      .file_mode = logos::FileMode::Truncate,
      .severity = logos::Severity::INFO,
      .enable_terminal = false,
  });
  logger.error("fresh line");
  {
    const std::string content = read_file(log_path);
    assert(content.find("plain debug") == std::string::npos);
    assert(content.find("appended line") == std::string::npos);
    assert(content.find("fresh line") != std::string::npos);
  }

  // Terminal color modes verified by capturing std::clog
  {
    std::ostringstream captured;
    auto *old_buf = std::clog.rdbuf(captured.rdbuf());

    logos::Logger::configure(logos::Config{
        .severity = logos::Severity::INFO,
        .color = logos::ColorMode::Always,
        .enable_terminal = true,
    });
    assert(!logger.is_file_open());
    logger.info("colored line {}", 99);

    logos::Logger::configure(logos::Config{
        .severity = logos::Severity::INFO,
        .color = logos::ColorMode::Never,
        .enable_terminal = true,
    });
    logger.warning("plain terminal");

    std::clog.rdbuf(old_buf);

    const std::string out = captured.str();
    assert(out.find("\033[32mI\033[39m") != std::string::npos);
    assert(out.find("colored line 99") != std::string::npos);
    assert(out.find("W - ") != std::string::npos);
    assert(out.find("plain terminal") != std::string::npos);
    assert(out.find("\033[33m") == std::string::npos);
  }

  // Invalid file path does not crash and reports is_file_open() == false
  logos::Logger::configure(logos::Config{
      .log_file_path = temp_dir / "nonexistent_logos_dir_xyz" / "bad.log",
      .enable_terminal = false,
  });
  assert(!logger.is_file_open());
  logger.error("fallback when file fails");

  std::filesystem::remove(log_path);
}
