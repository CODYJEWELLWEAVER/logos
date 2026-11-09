export module logos:Color;

import std;

namespace logos {

export struct ANSIForegroundColor {
  constexpr explicit ANSIForegroundColor(std::string_view c) : code(c) {};
  const std::string_view code;
};

export const auto DebugColor = ANSIForegroundColor{"34"};
export const auto InfoColor = ANSIForegroundColor{"32"};
export const auto WarningColor = ANSIForegroundColor{"33"};
export const auto ErrorColor = ANSIForegroundColor{"31"};
export const auto DefaultColor = ANSIForegroundColor{"39"};

} // namespace logos
