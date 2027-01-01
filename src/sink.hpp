#pragma once

#include <filesystem>
#include <fstream>
#include <string_view>

#include <logos/config.hpp>
#include <logos/severity.hpp>

namespace logos::detail
{

class TerminalSink
{
public:
  explicit TerminalSink(ColorMode mode = ColorMode::Auto);

  void set_color_mode(ColorMode mode);
  [[nodiscard]] bool uses_color() const noexcept { return color_enabled_; }

  void write(std::string_view msg);
  void flush();

  static constexpr std::string_view default_color_code{ "39" };

  static constexpr std::string_view color_code(Severity level) noexcept
  {
    switch (level)
    {
    case Severity::DEBUG:
      return "34";
    case Severity::INFO:
      return "32";
    case Severity::WARNING:
      return "33";
    case Severity::ERROR:
      return "31";
    }
    return default_color_code;
  }

private:
  bool color_enabled_{ false };
};

class FileSink
{
public:
  explicit FileSink(const std::filesystem::path &file_path, FileMode mode);

  [[nodiscard]] bool is_ok() const;

  void write(std::string_view msg);
  void flush();

private:
  std::ofstream ofstream_;
};

} // namespace logos::detail
