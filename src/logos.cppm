export module logos;

import std;

export import :Sink;
export import :Color;
export import :Severity;

namespace logos
{

// NOTE: default behaviour is to truncate the log file.
export struct Config
{
  std::optional<std::filesystem::path> log_file_path = std::nullopt;
  std::ios_base::openmode log_file_flags
      = std::ios_base::out | std::ios_base::trunc;
  Severity severity = Severity::INFO;
  bool thread_safe = false;
};

// TODO: remove ANSI codes if redirected
export class Logger
{
public:
  /*
   * Only creates the logger instance once. Can be called again with no supplied
   * arguments to retrieve the logger in new contexts.
   */
  static Logger &get_instance(Config config = Config{})
  {
    static Logger instance_ = Logger(config);
    return instance_;
  }

  Logger(const Logger &) = delete;
  Logger &operator=(const Logger &) = delete;

  Severity get_severity() const
  {
    const auto lock = acquire_unique_lock_();

    return severity_;
  }
  void set_severity(Severity severity)
  {
    const auto lock = acquire_unique_lock_();

    severity_ = severity;
  }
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
        file_sink_(config.log_file_path.has_value()
                       ? std::optional<FileSink>{ std::in_place,
                                                  *config.log_file_path,
                                                  config.log_file_flags }
                       : std::nullopt),
        severity_(config.severity) {}

  ~Logger() = default;

  const bool thread_safe_;
  TerminalSink term_sink_;

  std::optional<FileSink> file_sink_;
  Severity severity_;

  [[no_unique_address]] mutable std::mutex mutex_;

  [[nodiscard]] std::unique_lock<std::mutex> acquire_unique_lock_() const
  {
    std::unique_lock<std::mutex> lock{ mutex_, std::defer_lock };
    if (thread_safe_)
    {
      lock.lock();
    }
    return lock;
  }

  static constexpr std::string_view separator_{ " - " };

  static constexpr const char *get_severity_string_(Severity level)
  {
    switch (level)
    {
    case Severity::DEBUG:
      return "D";
    case Severity::INFO:
      return "I";
    case Severity::WARNING:
      return "W";
    case Severity::ERROR:
      return "E";
    }
  }

  static std::string get_pretty_filename_(std::string_view file_name)
  {
    std::filesystem::path pretty_file_name
        = std::filesystem::path(file_name).filename();
    return pretty_file_name.string();
  }

  void log_message_(std::string_view message, Severity level,
                    const std::source_location &src_location)
  {
    const auto lock = acquire_unique_lock_();

    if (severity_ <= level)
    {
      const std::string_view severity = get_severity_string_(level);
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
        const std::string file_formatted_message
            = std::format("{}{}", severity, message_with_stats);
        f_sink.write(file_formatted_message);
        f_sink.flush();
      }
    }
  }

  static std::string get_timestamp_()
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
