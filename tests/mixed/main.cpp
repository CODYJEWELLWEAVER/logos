#include "helper.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

import logos;

namespace
{

std::string read_file(const std::filesystem::path &path)
{
  std::ifstream in(path);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

} // namespace

int main()
{
  const auto log_path
      = std::filesystem::temp_directory_path() / "logos_test_mixed.log";
  std::filesystem::remove(log_path);

  helper_configure(log_path);

  // Module TU and header TU see the exact same singleton instance and type.
  const logos::Logger &mod_logger = logos::Logger::instance();
  assert(&mod_logger == helper_instance_ptr());

  helper_log(mod_logger, "cross-tu");
  mod_logger.warning("module plain");
  mod_logger.error("module formatted: {}", 42);

  const std::string content = read_file(log_path);
  assert(content.find("helper.cpp:") != std::string::npos);
  assert(content.find("helper plain: cross-tu") != std::string::npos);
  assert(content.find("helper static") != std::string::npos);
  assert(content.find("main.cpp:") != std::string::npos);
  assert(content.find("module plain") != std::string::npos);
  assert(content.find("module formatted: 42") != std::string::npos);

  std::filesystem::remove(log_path);
}
