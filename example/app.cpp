import std;
import logos;

int main() {
  auto logger = logos::Logger();

  logger.set_severity(logos::Severity::DEBUG);

  logger.debug("debug message");
  logger.info("info message");
  logger.warning("warning message");
  logger.error("error message");
}
