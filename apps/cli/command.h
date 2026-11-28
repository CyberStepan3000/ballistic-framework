#ifndef BALLISTIC_APPS_CLI_COMMAND_H_
#define BALLISTIC_APPS_CLI_COMMAND_H_

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ballistic::cli {

using Arguments = std::vector<std::string>;
using Row = std::vector<std::string>;

struct Table {
  Row columns;
  std::vector<Row> rows;
};

struct CommandResult {
  int exit_code = 0;
  std::vector<std::pair<std::string, std::string>> fields;
  std::optional<Table> history;
};

std::string Number(double value);
CommandResult Calculate(std::string_view command, const Arguments& args);
CommandResult RunKepler(const Arguments& args);
CommandResult RunAnomaly(const Arguments& args);

}  // namespace ballistic::cli
#endif  // BALLISTIC_APPS_CLI_COMMAND_H_
