export module logos:Color;

import std;

namespace logos
{

export struct ANSIForegroundColor
{
  constexpr explicit ANSIForegroundColor(std::string_view c) : code(c) {}
  std::string_view code;
};

export const ANSIForegroundColor DebugColor{"34"};
export const ANSIForegroundColor InfoColor{"32"};
export const ANSIForegroundColor WarningColor{"33"};
export const ANSIForegroundColor ErrorColor{"31"};
export const ANSIForegroundColor DefaultColor{"39"};

} // namespace logos
