export module logos:Sink;

import :Color;
import :Severity;
import std;

namespace logos
{

class TerminalSink
{
public:
  TerminalSink() = default;
  ~TerminalSink() = default;

  void write(std::string_view msg) { std::clog.write(msg.data(), msg.size()); }
  void write_new_line_char() { std::clog.put('\n'); }
  void flush() { std::clog.flush(); }

  void set_fg_color(const ANSIForegroundColor color)
  {
    const std::string color_code = begin_esc_ + color.code + end_esc_;
    this->write(color_code);
  }

  void reset_fg_color() { set_fg_color(DefaultColor); }
  void set_debug_color() { set_fg_color(DebugColor); }
  void set_info_color() { set_fg_color(InfoColor); }
  void set_warning_color() { set_fg_color(WarningColor); }
  void set_error_color() { set_fg_color(ErrorColor); }

  void set_fg_color_from_severity(const Severity level)
  {
    switch (level)
    {
    case Severity::DEBUG:
      set_debug_color();
      break;
    case Severity::INFO:
      set_info_color();
      break;
    case Severity::WARNING:
      set_warning_color();
      break;
    case Severity::ERROR:
      set_error_color();
      break;
    }
  }

private:
  static constexpr std::string begin_esc_ = std::string("\033[");
  static constexpr std::string end_esc_ = std::string("m");
};

class FileSink
{
public:
  explicit FileSink(std::string_view file_path)
      : ofstream_(std::ofstream(file_path.data(), open_flags)) {};

  explicit FileSink(std::filesystem::path file_path)
      : ofstream_(std::ofstream(file_path, open_flags)) {};

  bool is_ok() { return ofstream_.is_open() && !ofstream_.fail(); }

  void write(std::string_view msg) { ofstream_.write(msg.data(), msg.size()); }
  void write_new_line_char() { ofstream_.put('\n'); }
  void flush() { ofstream_.flush(); }

private:
  std::ofstream ofstream_;
  static constexpr auto open_flags = std::ios_base::out | std::ios_base::trunc;
};

} // namespace logos
