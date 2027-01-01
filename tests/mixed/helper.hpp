#pragma once

#include <logos/logos.hpp>

#include <filesystem>
#include <string_view>

void helper_configure(const std::filesystem::path &path);
void helper_log(const logos::Logger &logger, std::string_view tag);
const logos::Logger *helper_instance_ptr();
