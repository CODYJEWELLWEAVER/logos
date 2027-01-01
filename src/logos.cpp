#include <logos/logos.hpp>

#include "sink.hpp"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <format>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace logos
{

namespace
{

constexpr std::string_view separator{ " - " };

constexpr std::string_view severity_tag(Severity level) noexcept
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
  return "?";
}

std::string_view pretty_filename(std::string_view file_path) noexcept
{
  const std::size_t pos = file_path.find_last_of("/\\");
  if (pos == std::string_view::npos)
  {
    return file_path;
  }
  return file_path.substr(pos + 1);
}

std::string get_timestamp()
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
  catch (const std::runtime_error &)
  {
    return {};
  }
}

} // namespace

struct Logger::Impl
{
  std::atomic<bool> thread_safe{ true };
  std::atomic<Severity> severity{ Severity::INFO };
  bool enable_terminal{ true };
  bool flush_on_write{ true };
  detail::TerminalSink term_sink{};
  std::optional<detail::FileSink> file_sink{};
  mutable std::mutex mutex{};

  explicit Impl(const Config &config) { apply(config); }

  void apply(const Config &config)
  {
    thread_safe.store(config.thread_safe, std::memory_order_relaxed);
    severity.store(config.severity, std::memory_order_relaxed);
    enable_terminal = config.enable_terminal;
    flush_on_write = config.flush_on_write;
    term_sink.set_color_mode(config.color);

    if (config.log_file_path.has_value())
    {
      file_sink.emplace(*config.log_file_path, config.file_mode);
    }
    else
    {
      file_sink.reset();
    }
  }

  [[nodiscard]] std::unique_lock<std::mutex> acquire_lock() const
  {
    std::unique_lock<std::mutex> lock{ mutex, std::defer_lock };
    if (thread_safe.load(std::memory_order_relaxed))
    {
      lock.lock();
    }
    return lock;
  }
};

Logger::Logger(const Config &config) : impl_(std::make_unique<Impl>(config)) {}

Logger::~Logger() = default;

Logger &Logger::instance()
{
  static Logger instance_{ Config{} };
  return instance_;
}

Logger &Logger::configure(Config config)
{
  Logger &logger = instance();
  const std::lock_guard<std::mutex> lock{ logger.impl_->mutex };
  logger.impl_->apply(config);
  return logger;
}

Severity Logger::get_severity() const
{
  const auto lock = impl_->acquire_lock();
  return impl_->severity.load(std::memory_order_relaxed);
}

bool Logger::is_file_open() const
{
  const auto lock = impl_->acquire_lock();
  return impl_->file_sink.has_value() && impl_->file_sink->is_ok();
}

void Logger::set_severity(Severity severity)
{
  const auto lock = impl_->acquire_lock();
  impl_->severity.store(severity, std::memory_order_relaxed);
}

bool Logger::should_log_(Severity level) const noexcept
{
  return impl_->severity.load(std::memory_order_relaxed) <= level;
}

void Logger::log_vformat_(Severity level, std::string_view fmt,
                          std::format_args args,
                          const std::source_location &src_location) const
{
  const std::string formatted = std::vformat(fmt, args);
  log(level, formatted, src_location);
}

void Logger::log(Severity level, std::string_view message,
                 std::source_location src_location) const
{
  const auto lock = impl_->acquire_lock();

  if (impl_->severity.load(std::memory_order_relaxed) > level)
  {
    return;
  }

  const std::string_view tag = severity_tag(level);
  const std::string timestamp = get_timestamp();
  const std::string_view file_name = pretty_filename(src_location.file_name());

  std::string body;
  if (!timestamp.empty())
  {
    body = std::format("{}{}{}{}:{}{}{}\n", separator, timestamp, separator,
                       file_name, src_location.line(), separator, message);
  }
  else
  {
    body = std::format("{}{}:{}{}{}\n", separator, file_name,
                       src_location.line(), separator, message);
  }

  const bool file_active
      = impl_->file_sink.has_value() && impl_->file_sink->is_ok();

  if (impl_->enable_terminal && impl_->term_sink.uses_color())
  {
    const std::string colored = std::format(
        "\033[{}m{}\033[{}m{}", detail::TerminalSink::color_code(level), tag,
        detail::TerminalSink::default_color_code, body);
    impl_->term_sink.write(colored);
    if (impl_->flush_on_write)
    {
      impl_->term_sink.flush();
    }

    if (file_active)
    {
      const std::string plain = std::format("{}{}", tag, body);
      impl_->file_sink->write(plain);
      if (impl_->flush_on_write)
      {
        impl_->file_sink->flush();
      }
    }
  }
  else if (impl_->enable_terminal || file_active)
  {
    const std::string plain = std::format("{}{}", tag, body);
    if (impl_->enable_terminal)
    {
      impl_->term_sink.write(plain);
      if (impl_->flush_on_write)
      {
        impl_->term_sink.flush();
      }
    }
    if (file_active)
    {
      impl_->file_sink->write(plain);
      if (impl_->flush_on_write)
      {
        impl_->file_sink->flush();
      }
    }
  }
}

} // namespace logos
