export module logos:Severity;

import std;

namespace logos
{

export enum class Severity
{
  DEBUG,
  INFO,
  WARNING,
  ERROR
};

constexpr auto operator<=>(const Severity l0, const Severity l1)
{
  return std::to_underlying(l0) <=> std::to_underlying(l1);
}

} // namespace logos
