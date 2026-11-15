import logos;
import std;

int main()
{
  const auto log_path = std::filesystem::path("example.log");
  const auto log_config = logos::Config{ .log_file_path = log_path };
  auto &logger = logos::Logger::get_instance(log_config);

  logger.set_severity(logos::Severity::DEBUG);

  logger.debug("debug message");
  logger.info("info message");
  logger.warning("warning message");
  logger.error("error message");
}
