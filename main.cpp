#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct LogEntry
{
  std::string timestamp;
  std::string level;
  std::string module;
  std::string message;
};

class LogParser
{
public:
  std::optional<LogEntry> parseLine(const std::string &line) const
  {
    static const std::regex pattern(
        R"(\[(.*?)\]\s+\[(INFO|WARNING|ERROR)\]\s+\[(.*?)\]\s+(.*))");

    std::smatch match;
    if (!std::regex_match(line, match, pattern))
    {
      return std::nullopt;
    }

    return LogEntry{
        match[1].str(),
        match[2].str(),
        match[3].str(),
        match[4].str()};
  }
};

class LogAnalyzer
{
private:
  std::vector<LogEntry> entries;
  std::map<std::string, int> severityCounts;
  std::map<std::string, int> moduleCounts;
  std::map<std::string, int> messageCounts;

public:
  void addEntry(const LogEntry &entry)
  {
    entries.push_back(entry);
    severityCounts[entry.level]++;
    moduleCounts[entry.module]++;
    messageCounts[entry.message]++;
  }

  void printSummary() const
  {
    std::cout << "\n===== VEHICLE LOG ANALYSIS SUMMARY =====\n";
    std::cout << "Parsed entries: " << entries.size() << "\n\n";

    std::cout << "Severity counts:\n";
    for (const auto &[level, count] : severityCounts)
    {
      std::cout << "  " << std::setw(8) << std::left << level << ": " << count << "\n";
    }

    std::cout << "\nModule counts:\n";
    for (const auto &[module, count] : moduleCounts)
    {
      std::cout << "  " << std::setw(10) << std::left << module << ": " << count << "\n";
    }

    std::cout << "\nTop recurring issues:\n";
    auto sortedMessages = getSortedMessages();
    const std::size_t topN = std::min<std::size_t>(5, sortedMessages.size());

    for (std::size_t i = 0; i < topN; ++i)
    {
      std::cout << "  [" << sortedMessages[i].second << "x] "
                << sortedMessages[i].first << "\n";
    }
  }

  bool saveReport(const std::string &filename) const
  {
    std::ofstream outFile(filename);
    if (!outFile.is_open())
    {
      std::cerr << "Error: Could not create report file: " << filename << "\n";
      return false;
    }

    outFile << "===== VEHICLE LOG ANALYSIS REPORT =====\n";
    outFile << "Parsed entries: " << entries.size() << "\n\n";

    outFile << "Severity counts:\n";
    for (const auto &[level, count] : severityCounts)
    {
      outFile << "  " << level << ": " << count << "\n";
    }

    outFile << "\nModule counts:\n";
    for (const auto &[module, count] : moduleCounts)
    {
      outFile << "  " << module << ": " << count << "\n";
    }

    outFile << "\nTop recurring issues:\n";
    auto sortedMessages = getSortedMessages();
    const std::size_t topN = std::min<std::size_t>(5, sortedMessages.size());

    for (std::size_t i = 0; i < topN; ++i)
    {
      outFile << "  [" << sortedMessages[i].second << "x] "
              << sortedMessages[i].first << "\n";
    }

    return true;
  }

private:
  std::vector<std::pair<std::string, int>> getSortedMessages() const
  {
    std::vector<std::pair<std::string, int>> sorted(
        messageCounts.begin(), messageCounts.end());

    std::sort(
        sorted.begin(),
        sorted.end(),
        [](const auto &a, const auto &b)
        {
          if (a.second != b.second)
          {
            return a.second > b.second;
          }
          return a.first < b.first;
        });

    return sorted;
  }
};

int main()
{
  const std::string logFolder = "logs";
  const std::string reportFile = "log_report.txt";

  if (!fs::exists(logFolder) || !fs::is_directory(logFolder))
  {
    std::cerr << "Error: Folder '" << logFolder << "' not found.\n";
    return 1;
  }

  LogParser parser;
  LogAnalyzer analyzer;

  int processedFiles = 0;
  int skippedLines = 0;

  for (const auto &entry : fs::directory_iterator(logFolder))
  {
    if (!entry.is_regular_file() || entry.path().extension() != ".log")
    {
      continue;
    }

    std::ifstream inFile(entry.path());
    if (!inFile.is_open())
    {
      std::cerr << "Warning: Could not open file: " << entry.path() << "\n";
      continue;
    }

    processedFiles++;
    std::string line;

    while (std::getline(inFile, line))
    {
      auto parsed = parser.parseLine(line);
      if (parsed.has_value())
      {
        analyzer.addEntry(parsed.value());
      }
      else if (!line.empty())
      {
        skippedLines++;
      }
    }
  }

  std::cout << "Processed log files: " << processedFiles << "\n";
  std::cout << "Skipped malformed lines: " << skippedLines << "\n";

  analyzer.printSummary();

  if (analyzer.saveReport(reportFile))
  {
    std::cout << "\nReport saved to: " << reportFile << "\n";
  }
  else
  {
    std::cerr << "\nFailed to save report.\n";
    return 1;
  }

  return 0;
}