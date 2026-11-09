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
  void constexpr set_severity(const Severity severity) {
    severity_ = severity;
  };
  constexpr void set_severity_debug() { severity_ = Severity::DEBUG; }
  constexpr void set_sevirity_info() { severity_ = Severity::INFO; }
  constexpr void set_severity_warning() { severity_ = Severity::WARNING; }
  constexpr void set_severity_error() { severity_ = Severity::ERROR; }

  constexpr void debug(const char *message) {
    log_message_(message, Severity::DEBUG);
  }
  constexpr void info(const char *message) {
    log_message_(message, Severity::INFO);
  }
  constexpr void warning(const char *message) {
    log_message_(message, Severity::WARNING);
  }
  constexpr void error(const char *message) {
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

  constexpr void log_message_(const char *message, Severity level) {
    if (std::to_underlying(severity_) <= std::to_underlying(level)) {
      const std::string timestamp = get_timestamp();
      term_sink_.write(timestamp);
      term_sink_.write(" - ");

      term_sink_.set_fg_color_from_severity(level);
      term_sink_.write(get_severity_string(level));
      term_sink_.reset_fg_color();

      term_sink_.write(" - ");
      term_sink_.write(message);
      term_sink_.write_new_line();

      term_sink_.flush();
    }
  }

  std::string get_timestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    const auto local_time = std::localtime(&time);

    char buffer[timestamp_size_] = {};
    const std::size_t n_written = std::strftime(
        buffer, timestamp_size_, timestamp_format_.c_str(), local_time);

    if (n_written != 0) {
      return std::string(buffer);
    } else {
      return std::string("");
    }
  }
};

} // namespace logos
