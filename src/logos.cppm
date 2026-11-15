export module logos;

import std;

import :Sink;
export import :Severity;

namespace logos
{

export class Logger
{
public:
  /*
   * Idempotent, only initializes the logger once. Can be called with no
   * parameters after the initial call.
   */
  static Logger &get_instance(std::optional<std::filesystem::path> log_path
                              = std::nullopt,
                              Severity severity = Severity::INFO,
                              bool thread_safe = false)
  {
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock_guard{ mutex };

    // TODO: investigate why system_encoded_string does not work
    static Logger instance_
        = log_path.has_value()
              ? Logger(log_path.value().string(), severity, thread_safe)
              : Logger(severity, thread_safe);
    return instance_;
  }

  Severity get_severity()
  {
    std::unique_lock<std::mutex> lock{ mutex_, std::defer_lock };
    if (thread_safe_)
      lock.lock();

    return severity_;
  };
  void set_severity(const Severity severity)
  {
    std::unique_lock<std::mutex> lock{ mutex_, std::defer_lock };
    if (thread_safe_)
      lock.lock();

    severity_ = severity;
  };
  void set_severity_debug() { set_severity(Severity::DEBUG); }
  void set_severity_info() { set_severity(Severity::INFO); }
  void set_severity_warning() { set_severity(Severity::WARNING); }
  void set_severity_error() { set_severity(Severity::ERROR); }

  void debug(std::string_view message, std::source_location src_location
                                       = std::source_location::current())
  {
    log_message_(message, Severity::DEBUG, src_location);
  }
  void info(std::string_view message,
            std::source_location src_location = std::source_location::current())
  {
    log_message_(message, Severity::INFO, src_location);
  }
  void warning(std::string_view message, std::source_location src_location
                                         = std::source_location::current())
  {
    log_message_(message, Severity::WARNING, src_location);
  }
  void error(std::string_view message, std::source_location src_location
                                       = std::source_location::current())
  {
    log_message_(message, Severity::ERROR, src_location);
  }

private:
  Logger(Severity severity = Severity::INFO, bool thread_safe = false)
      : thread_safe_(thread_safe), term_sink_(TerminalSink()),
        file_sink_(std::nullopt), severity_(severity) {};

  Logger(std::string_view file_path, Severity severity = Severity::INFO,
         bool thread_safe = false)
      : thread_safe_(thread_safe), term_sink_(TerminalSink()),
        file_sink_(std::optional{ FileSink(file_path) }), severity_(severity)
  {
    if (!file_sink_.value().is_ok())
    {
      this->error("Could not create file sink, logging to terminal only.");
    }
  };

  ~Logger() = default;

  const bool thread_safe_;
  TerminalSink term_sink_;
  std::optional<FileSink> file_sink_;
  Severity severity_;
  [[no_unique_address]] std::mutex mutex_;

  static constexpr std::string_view separator_{ " - " };
  static constexpr std::string timestamp_format_{ "%F : %T" };
  static constexpr std::size_t timestamp_size_
      = std::size("yyyy-mm-dd : hh:mm:ss");

  constexpr const char *get_severity_string_(Severity level)
  {
    using enum Severity;
    switch (level)
    {
    case DEBUG:
      return "D";
    case INFO:
      return "I";
    case WARNING:
      return "W";
    case ERROR:
      return "E";
    }
  }

  std::string get_pretty_filename_(std::string file_name)
  {
    std::filesystem::path pretty_file_name
        = std::filesystem::path(file_name).filename();
    return pretty_file_name.string();
  }

  void log_message_(std::string_view message, const Severity level,
                    const std::source_location &src_location)
  {
    std::unique_lock<std::mutex> lock{ mutex_, std::defer_lock };
    if (thread_safe_)
      lock.lock();

    if (severity_ <= level)
    {
      const std::string severity = get_severity_string_(level);
      term_sink_.set_fg_color_from_severity(level);
      term_sink_.write(severity);
      term_sink_.reset_fg_color();

      const std::string timestamp = get_timestamp_();
      const std::string file_name
          = get_pretty_filename_(src_location.file_name());
      const std::string line_num = std::to_string(src_location.line());
      const std::string col_num = std::to_string(src_location.column());
      const std::string message_with_stats
          = separator_ + timestamp + separator_ + file_name + separator_
            + line_num + ":" + col_num + separator_ + message + "\n";

      term_sink_.write(message_with_stats);
      term_sink_.flush();

      if (file_sink_.has_value())
      {
        FileSink &f_sink = file_sink_.value();
        std::string file_formatted_message = severity + message_with_stats;
        f_sink.write(file_formatted_message);
        f_sink.flush();
      }
    }
  }

  std::string get_timestamp_()
  {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    const auto local_time = std::localtime(&time);

    char buffer[timestamp_size_] = {};
    const std::size_t n_written = std::strftime(
        buffer, timestamp_size_, timestamp_format_.c_str(), local_time);

    if (n_written != 0)
    {
      return std::string(buffer);
    }
    else
    {
      return std::string("");
    }
  }
};

} // namespace logos
