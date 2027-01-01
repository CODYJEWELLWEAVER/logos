#include "sink.hpp"

#include <iostream>

#ifdef _WIN32
#include <cstdio>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace logos::detail
{

namespace
{

bool stderr_is_tty() noexcept
{
#ifdef _WIN32
  return _isatty(_fileno(stderr)) != 0;
#else
  return isatty(STDERR_FILENO) != 0;
#endif
}

std::ios_base::openmode to_openmode(FileMode mode) noexcept
{
  switch (mode)
  {
  case FileMode::Truncate:
    return std::ios_base::out | std::ios_base::trunc;
  case FileMode::Append:
    return std::ios_base::out | std::ios_base::app;
  }
  return std::ios_base::out | std::ios_base::trunc;
}

} // namespace

TerminalSink::TerminalSink(ColorMode mode) { set_color_mode(mode); }

void TerminalSink::set_color_mode(ColorMode mode)
{
  switch (mode)
  {
  case ColorMode::Auto:
    color_enabled_ = stderr_is_tty();
    break;
  case ColorMode::Always:
    color_enabled_ = true;
    break;
  case ColorMode::Never:
    color_enabled_ = false;
    break;
  }
}

void TerminalSink::write(std::string_view msg)
{
  std::clog.write(msg.data(), static_cast<std::streamsize>(msg.size()));
}

void TerminalSink::flush() { std::clog.flush(); }

FileSink::FileSink(const std::filesystem::path &file_path, FileMode mode)
    : ofstream_(file_path, to_openmode(mode))
{
}

bool FileSink::is_ok() const
{
  return ofstream_.is_open() && !ofstream_.fail();
}

void FileSink::write(std::string_view msg)
{
  ofstream_.write(msg.data(), static_cast<std::streamsize>(msg.size()));
}

void FileSink::flush() { ofstream_.flush(); }

} // namespace logos::detail
