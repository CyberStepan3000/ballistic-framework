#ifndef BALLISTIC_APPS_CLI_PARSE_NUMBER_H_
#define BALLISTIC_APPS_CLI_PARSE_NUMBER_H_

#include <charconv>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace ballistic::cli {

template <typename T>
T ParseNumber(std::string_view argument, std::string_view text) {
  T number{};
  const char* end = text.data() + text.size();
  const auto parsed = std::from_chars(text.data(), end, number);
  if (parsed.ec != std::errc{} || parsed.ptr != end) {
    throw std::invalid_argument("Invalid number for " + std::string(argument));
  }
  return number;
}

}  // namespace ballistic::cli

#endif  // BALLISTIC_APPS_CLI_PARSE_NUMBER_H_
