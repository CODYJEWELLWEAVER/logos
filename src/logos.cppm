export module logos;

import std;

import :Sink;
export import :Severity;

namespace logos
{

export struct Config
{
  Config(std::optional<std::filesystem::path> log_file_path = std::nullopt,
         std::ios_base::openmode log_file_flags
         = std::ios_base::app | std::ios_base::trunc,
         Severity severity = Severity::INFO, bool thread_safe = false)
      : log_file_path(log_file_path), severity(severity),
        thread_safe(thread_safe), log_file_flags(log_file_flags) {};

  std::optional<std::filesystem::path> log_file_path;
  Severity severity;
  bool thread_safe;
  std::ios_base::openmode log_file_flags;
};

// TODO:: remove ANSI codes if redirected
export class Logger
{
public:
  /*
   * Only creates the logger instance once. Can be called again with no supplied
   * arguments to retrieve the logger in new contexts.
   */
  static Logger &get_instance(Config config = Config())
  {
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock_guard{ mutex };

    static Logger instance_ = Logger(config);
    return instance_;
  }

  Severity get_severity()
  {
    const auto lock = acquire_unique_lock_();

    return severity_;
  };
  void set_severity(Severity severity)
  {
    const auto lock = acquire_unique_lock_();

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
  Logger(const Config config)
      : thread_safe_(config.thread_safe), term_sink_(TerminalSink()),
        file_sink_(std::nullopt), severity_(config.severity)
  {
    if (config.log_file_path.has_value())
    {

      file_sink_ = std::optional{ FileSink(config.log_file_path.value(),
                                           config.log_file_flags) };
    }
    else
    {
      file_sink_ = std::nullopt;
    }
  };

  ~Logger() = default;

  const bool thread_safe_;
  TerminalSink term_sink_;

  std::optional<FileSink> file_sink_;
  Severity severity_;

  [[no_unique_address]] std::mutex mutex_;

  [[nodiscard]] std::unique_lock<std::mutex> acquire_unique_lock_()
  {
    std::unique_lock<std::mutex> lock{ mutex_, std::defer_lock };
    if (thread_safe_)
    {
      lock.lock();
    }
    return lock;
  }

  static constexpr std::string_view separator_{ " - " };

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
      const std::string source_info = std::format("{}:{}", file_name, line_num);

      std::string message_with_stats;
      if (!timestamp.empty())
      {
        message_with_stats
            = std::format("{}{}{}{}{}{}\n", separator_, timestamp, separator_,
                          source_info, separator_, message);
      }
      else
      {
        message_with_stats = std::format("{}{}{}{}\n", separator_, source_info,
                                         separator_, message);
      }

      term_sink_.write(message_with_stats);
      term_sink_.flush();

      if (file_sink_.has_value() && file_sink_.value().is_ok())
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
    try
    {
      const std::chrono::zoned_time now{
        std::chrono::current_zone(),
        std::chrono::floor<std::chrono::milliseconds>(
            std::chrono::system_clock::now())
      };
      return std::format("{:%F : %T}", now);
    }
    catch (const std::runtime_error &ex)
    {
      return {};
    }
  }
};

} // namespace logos
