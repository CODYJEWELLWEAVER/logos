export module logos;

import std;

import :Sink;
export import :Severity;

namespace logos {

export class Logger {
public:
  Logger(Severity severity = Severity::INFO)
      : term_sink_(TerminalSink()), severity_(severity) {};

  ~Logger() = default;

  Severity get_severity() { return severity_; };
  void set_severity(const Severity severity) { severity_ = severity; };
  void set_severity_debug() { severity_ = Severity::DEBUG; }
  void set_severity_info() { severity_ = Severity::INFO; }
  void set_severity_warning() { severity_ = Severity::WARNING; }
  void set_severity_error() { severity_ = Severity::ERROR; }

  void debug(std::string_view message) {
    log_message_(message, Severity::DEBUG);
  }
  void info(std::string_view message) { log_message_(message, Severity::INFO); }
  void warning(std::string_view message) {
    log_message_(message, Severity::WARNING);
  }
  void error(std::string_view message) {
    log_message_(message, Severity::ERROR);
  }

private:
  TerminalSink term_sink_;
  Severity severity_;
  std::string timestamp_format_{"%F : %T"};
  static constexpr std::size_t timestamp_size_ =
      std::size("yyyy-mm-dd : hh:mm:ss");

  constexpr const char *get_severity_string(Severity level) {
    using enum Severity;
    switch (level) {
    case DEBUG:
      return "DEBUG";
    case INFO:
      return "INFO";
    case WARNING:
      return "WARNING";
    case ERROR:
      return "ERROR";
    }
  }

  constexpr void log_message_(std::string_view message, Severity level) {
    if (std::to_underlying(severity_) <= std::to_underlying(level)) {
      if (const auto timestamp_opt = get_timestamp();
          timestamp_opt.has_value()) {
        const std::string_view timestamp = timestamp_opt.value();
        term_sink_.write(timestamp);
        term_sink_.write(" - ");
      }

      term_sink_.set_fg_color_from_severity(level);
      term_sink_.write(get_severity_string(level));
      term_sink_.reset_fg_color();

      term_sink_.write(" - ");
      term_sink_.write(message);
      term_sink_.write_new_line_char();

      term_sink_.flush();
    }
  }

  std::optional<std::string> get_timestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    const auto local_time = std::localtime(&time);

    char buffer[timestamp_size_] = {};
    const std::size_t n_written = std::strftime(
        buffer, timestamp_size_, timestamp_format_.c_str(), local_time);

    if (n_written != 0) {
      return std::string(buffer);
    } else {
      return std::nullopt;
    }
  }
};

} // namespace logos
