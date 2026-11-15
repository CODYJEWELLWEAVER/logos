import logos;
import std;

int main()
{
  auto log_path = std::filesystem::path("example.log");
  auto &logger = logos::Logger::get_instance(log_path);

  logger.set_severity(logos::Severity::DEBUG);

  logger.debug("debug message");
  logger.info("info message");
  logger.warning("warning message");
  logger.error("error message");
}
