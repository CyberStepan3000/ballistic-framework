#ifndef BALLISTIC_APPS_CLI_REPORT_H_
#define BALLISTIC_APPS_CLI_REPORT_H_

#include <filesystem>
#include <iosfwd>
#include <string_view>

#include "command.h"

namespace ballistic::cli {

enum class Format { kTxt, kCsv, kTsv, kDat };

Format ParseFormat(std::string_view name);
void WriteReport(std::ostream& out, const CommandResult& result, Format format,
                 bool history_only = false);
void SaveReport(const std::filesystem::path& path, const CommandResult& result,
                Format format, bool history_only, bool overwrite);

}  // namespace ballistic::cli
#endif  // BALLISTIC_APPS_CLI_REPORT_H_
