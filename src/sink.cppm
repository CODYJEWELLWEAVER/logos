export module logos:Sink;

import :Color;
import :Severity;
import std;

namespace logos {

class TerminalSink {
public:
  TerminalSink() = default;
  ~TerminalSink() = default;

  void write(std::string_view msg) { std::clog << msg; }
  void write_new_line() { std::clog << std::endl; }
  void flush() { std::clog.flush(); }

  constexpr void set_fg_color(const ANSIForegroundColor color) {
    const std::string color_code = get_color_control_code(color);
    std::clog << color_code;
  }

  constexpr void reset_fg_color() { set_fg_color(DefaultColor); }
  constexpr void set_debug_color() { set_fg_color(DebugColor); }
  constexpr void set_info_color() { set_fg_color(InfoColor); }
  constexpr void set_warning_color() { set_fg_color(WarningColor); }
  constexpr void set_error_color() { set_fg_color(ErrorColor); }

  constexpr void set_fg_color_from_severity(const Severity level) {
    switch (level) {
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
  constexpr std::string
  get_color_control_code(const ANSIForegroundColor color) {
    const std::size_t buff_size = 9;
    char control_code_buffer[buff_size] = {};
    std::int64_t n_written = std::snprintf(control_code_buffer, buff_size - 1,
                                           "\033[%sm", color.code);

    if (n_written >= 0 && n_written < (std::int64_t)buff_size) {
      return std::string{control_code_buffer};
    } else {
      return std::string("");
    }
  }
};

} // namespace logos
