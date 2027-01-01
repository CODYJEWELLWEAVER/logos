#include "helper.hpp"

void helper_configure(const std::filesystem::path &path)
{
  logos::Logger::configure(logos::Config{
      .log_file_path = path,
      .file_mode = logos::FileMode::Truncate,
      .severity = logos::Severity::DEBUG,
      .color = logos::ColorMode::Never,
      .enable_terminal = false,
  });
}

void helper_log(const logos::Logger &logger, std::string_view tag)
{
  logger.info("helper plain: {}", tag);
  logger.debug("helper static");
}

const logos::Logger *helper_instance_ptr()
{
  return &logos::Logger::instance();
}
