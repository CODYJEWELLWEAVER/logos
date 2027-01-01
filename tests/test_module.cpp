#include <cassert>
#include <filesystem>
#include <format>
#include <fstream>
#include <source_location>
#include <sstream>
#include <string>

import logos;

struct ModCountingArg
{
  int *calls;
  int value;
};

template <> struct std::formatter<ModCountingArg>
{
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const ModCountingArg &arg, std::format_context &ctx) const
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
  logger.debug("module plain debug");
  logger.info("module formatted: {}", 123);
  logger.warning(std::string("module braces {ok}"));
  logger.error("module error {} {}", "a", "b");
}

} // namespace

int main()
{
  const auto log_path
      = std::filesystem::temp_directory_path() / "logos_test_module.log";
  std::filesystem::remove(log_path);

  auto &logger = logos::Logger::configure(logos::Config{
      .log_file_path = log_path,
      .file_mode = logos::FileMode::Truncate,
      .severity = logos::Severity::DEBUG,
      .color = logos::ColorMode::Never,
      .enable_terminal = false,
  });
  assert(logger.is_file_open());

  const logos::Logger &const_ref = logos::Logger::instance();
  log_via_const_ref(const_ref);

  const auto loc = std::source_location::current();
  const_ref.log(logos::Severity::INFO, "module explicit loc", loc);

  int calls = 0;
  logger.set_severity_error();
  const_ref.warning("suppressed {}", ModCountingArg{ &calls, 1 });
  assert(calls == 0);
  const_ref.error("emitted {}", ModCountingArg{ &calls, 2 });
  assert(calls == 1);

  const std::string content = read_file(log_path);
  assert(content.find("module plain debug") != std::string::npos);
  assert(content.find("module formatted: 123") != std::string::npos);
  assert(content.find("module braces {ok}") != std::string::npos);
  assert(content.find("module error a b") != std::string::npos);
  assert(content.find("module explicit loc") != std::string::npos);
  assert(content.find("suppressed") == std::string::npos);
  assert(content.find("emitted 2") != std::string::npos);
  assert(content.find("test_module.cpp:") != std::string::npos);

  std::filesystem::remove(log_path);
}
