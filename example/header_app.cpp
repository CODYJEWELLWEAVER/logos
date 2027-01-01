#include <logos/logos.hpp>

#include <filesystem>

namespace
{

void log_from_subsystem(const logos::Logger &logger)
{
  logger.debug("debug message");
  logger.info("info message from {}", "header");
  logger.warning("warning count: {}", 2);
  logger.error("error message");
}

} // namespace

int main()
{
  const auto log_path = std::filesystem::path("example_header.log");
  logos::Logger::configure(logos::Config{
      .log_file_path = log_path,
      .severity = logos::Severity::DEBUG,
  });

  const logos::Logger &logger = logos::Logger::instance();
  log_from_subsystem(logger);
}
