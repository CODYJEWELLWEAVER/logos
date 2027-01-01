#pragma once

#include <filesystem>
#include <optional>

#include <logos/severity.hpp>

namespace logos
{

enum class FileMode
{
  Truncate,
  Append
};

enum class ColorMode
{
  Auto,
  Always,
  Never
};

// NOTE: default file_mode truncates the log file on configure.
struct Config
{
  std::optional<std::filesystem::path> log_file_path = std::nullopt;
  FileMode file_mode = FileMode::Truncate;
  Severity severity = Severity::INFO;
  ColorMode color = ColorMode::Auto;
  bool enable_terminal = true;
  bool flush_on_write = true;
  bool thread_safe = true;
};

} // namespace logos
