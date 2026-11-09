export module logos:Color;

namespace logos {

export struct ANSIForegroundColor {
  const char *code;
};

export const auto DebugColor = ANSIForegroundColor{.code = "34"};
export const auto InfoColor = ANSIForegroundColor{.code = "32"};
export const auto WarningColor = ANSIForegroundColor{.code = "33"};
export const auto ErrorColor = ANSIForegroundColor{.code = "31"};
export const auto DefaultColor = ANSIForegroundColor{.code = "39"};

} // namespace logos
