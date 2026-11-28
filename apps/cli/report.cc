#include "report.h"

#include <array>
#include <charconv>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <system_error>

namespace ballistic::cli {
namespace fs = std::filesystem;

std::string Number(double value) {
  std::array<char, 64> buffer;
  const auto [end, error] = std::to_chars(
      buffer.data(), buffer.data() + buffer.size(), value,
      std::chars_format::general, std::numeric_limits<double>::max_digits10);
  if (error != std::errc{}) throw std::runtime_error("Cannot format a number.");
  return std::string(buffer.data(), end);
}

Format ParseFormat(std::string_view name) {
  if (name == "txt") return Format::kTxt;
  if (name == "csv") return Format::kCsv;
  if (name == "tsv") return Format::kTsv;
  if (name == "dat") return Format::kDat;
  throw std::invalid_argument("Expected format txt, csv, tsv or dat.");
}

namespace {
void WriteRow(std::ostream& out, const Row& cells, Format format) {
  const char sep = format == Format::kCsv   ? ','
                   : format == Format::kTsv ? '\t'
                                            : ' ';
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (i) out << sep;
    // Columns contain only numeric values, identifiers and fixed status names.
    if (cells[i].empty() && (format == Format::kDat || format == Format::kTxt))
      out << '-';
    else
      out << cells[i];
  }
  out << '\n';
}
}  // namespace

void WriteReport(std::ostream& out, const CommandResult& result, Format format,
                 bool history_only) {
  if (history_only) {
    const auto& history = result.history.value();
    WriteRow(out, history.columns, format);
    for (const auto& row : history.rows) WriteRow(out, row, format);
  } else if (format == Format::kTxt) {
    // Preserve the original grouping of the Kepler status and counters.
    for (std::size_t i = 0; i < result.fields.size(); ++i) {
      const auto& [key, value] = result.fields[i];
      if (i > 0) {
        const bool same_line = result.fields[i - 1].first == "method" ||
                               key.ends_with("_evaluations");
        out << (same_line ? ' ' : '\n');
      }
      out << key << '=' << value;
    }
    out << '\n';
  } else {
    Row names, values;
    for (const auto& [key, value] : result.fields) {
      names.push_back(key);
      values.push_back(value);
    }
    WriteRow(out, names, format);
    WriteRow(out, values, format);
  }
  if (!out) throw std::runtime_error("Could not write report.");
}

void SaveReport(const fs::path& path, const CommandResult& result,
                Format format, bool history_only, bool overwrite) {
  if (path.filename().empty())
    throw std::invalid_argument("Expected a file path.");
  // Stage in the destination directory so updating an existing report is a
  // rename on the same filesystem. Never truncate it while formatting data.
  fs::path staging;
  for (unsigned i = 0;; ++i) {
    staging = path;
    staging += ".tmp-" + std::to_string(i);
    if (fs::create_directory(staging)) break;
  }
  const fs::path temporary = staging / "report";
  try {
    std::ofstream file(temporary, std::ios::binary);
    file.exceptions(std::ios::badbit | std::ios::failbit);
    WriteReport(file, result, format, history_only);
    file.close();
    if (overwrite) {
      fs::rename(temporary, path);
    } else {
      fs::copy_file(temporary, path, fs::copy_options::none);
    }
  } catch (...) {
    std::error_code ignored;
    fs::remove(temporary, ignored);
    fs::remove(staging, ignored);
    throw;
  }
  fs::remove(temporary);
  fs::remove(staging);
}
}  // namespace ballistic::cli
