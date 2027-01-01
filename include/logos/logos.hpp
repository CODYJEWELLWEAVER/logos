#pragma once

#include <concepts>
#include <format>
#include <memory>
#include <source_location>
#include <string_view>
#include <type_traits>

#include <logos/config.hpp>
#include <logos/severity.hpp>

namespace logos
{

namespace detail
{

template <typename... Args> struct FormatString
{
  std::format_string<Args...> str;
  std::source_location location;

  template <typename T>
    requires std::convertible_to<const T &, std::string_view>
  consteval FormatString(const T &fmt, std::source_location loc
                                       = std::source_location::current())
      : str(fmt), location(loc)
  {
  }
};

template <typename... Args>
concept FormatArgs
    = sizeof...(Args) > 0
      && !(sizeof...(Args) == 1
           && (std::same_as<std::remove_cvref_t<Args>, std::source_location>
               && ...));

} // namespace detail

class Logger
{
public:
  // Returns the singleton logger (lazily initialized with default Config{}).
  [[nodiscard]] static Logger &instance();

  // Initializes or reconfigures the singleton logger and returns it.
  static Logger &configure(Config config);

  Logger(const Logger &) = delete;
  Logger &operator=(const Logger &) = delete;
  Logger(Logger &&) = delete;
  Logger &operator=(Logger &&) = delete;

  [[nodiscard]] Severity get_severity() const;
  [[nodiscard]] bool is_file_open() const;

  void set_severity(Severity severity);
  void set_severity_debug() { set_severity(Severity::DEBUG); }
  void set_severity_info() { set_severity(Severity::INFO); }
  void set_severity_warning() { set_severity(Severity::WARNING); }
  void set_severity_error() { set_severity(Severity::ERROR); }

  void log(Severity level, std::string_view message,
           std::source_location src_location
           = std::source_location::current()) const;

  template <typename... Args>
    requires detail::FormatArgs<Args...>
  void log(Severity level,
           detail::FormatString<std::type_identity_t<Args>...> fmt,
           Args &&...args) const
  {
    if (!should_log_(level))
    {
      return;
    }
    log_vformat_(level, fmt.str.get(), std::make_format_args(args...),
                 fmt.location);
  }

  void debug(std::string_view message, std::source_location src_location
                                       = std::source_location::current()) const
  {
    log(Severity::DEBUG, message, src_location);
  }

  template <typename... Args>
    requires detail::FormatArgs<Args...>
  void debug(detail::FormatString<std::type_identity_t<Args>...> fmt,
             Args &&...args) const
  {
    if (!should_log_(Severity::DEBUG))
    {
      return;
    }
    log_vformat_(Severity::DEBUG, fmt.str.get(), std::make_format_args(args...),
                 fmt.location);
  }

  void info(std::string_view message, std::source_location src_location
                                      = std::source_location::current()) const
  {
    log(Severity::INFO, message, src_location);
  }

  template <typename... Args>
    requires detail::FormatArgs<Args...>
  void info(detail::FormatString<std::type_identity_t<Args>...> fmt,
            Args &&...args) const
  {
    if (!should_log_(Severity::INFO))
    {
      return;
    }
    log_vformat_(Severity::INFO, fmt.str.get(), std::make_format_args(args...),
                 fmt.location);
  }

  void warning(std::string_view message,
               std::source_location src_location
               = std::source_location::current()) const
  {
    log(Severity::WARNING, message, src_location);
  }

  template <typename... Args>
    requires detail::FormatArgs<Args...>
  void warning(detail::FormatString<std::type_identity_t<Args>...> fmt,
               Args &&...args) const
  {
    if (!should_log_(Severity::WARNING))
    {
      return;
    }
    log_vformat_(Severity::WARNING, fmt.str.get(),
                 std::make_format_args(args...), fmt.location);
  }

  void error(std::string_view message, std::source_location src_location
                                       = std::source_location::current()) const
  {
    log(Severity::ERROR, message, src_location);
  }

  template <typename... Args>
    requires detail::FormatArgs<Args...>
  void error(detail::FormatString<std::type_identity_t<Args>...> fmt,
             Args &&...args) const
  {
    if (!should_log_(Severity::ERROR))
    {
      return;
    }
    log_vformat_(Severity::ERROR, fmt.str.get(), std::make_format_args(args...),
                 fmt.location);
  }

private:
  explicit Logger(const Config &config);
  ~Logger();

  [[nodiscard]] bool should_log_(Severity level) const noexcept;
  void log_vformat_(Severity level, std::string_view fmt, std::format_args args,
                    const std::source_location &src_location) const;

  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace logos
