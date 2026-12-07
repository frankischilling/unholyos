#include <algorithm>
#include <charconv>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

static unsigned Weight(std::string_view target)
{
  // Approximate work on the hosted runners. Leave a lane for the serial
  // startup and guest-built DVD checks, which occupy one Make job.
  constexpr std::pair<std::string_view,unsigned> weights[]{
      {"test-boot-startup-512", 900},
      {"test-boot-case-512", 125},
      {"test-sprite-code", 115},
      {"test-mount-whole", 100},
      {"test-boot-graphics", 85},
      {"test-terminal-file-menu", 85},
      {"test-compiler-failures-module", 80},
      {"test-compiler-failures-adam", 80},
      {"test-compiler-failures-desktop", 75},
      {"test-boot-storage", 70},
      {"test-doc-graphics", 70},
      {"test-stock-once", 65},
      {"test-demo-tic-tac-toe", 65},
      {"test-boot-database-persistent", 65},
      {"test-sprite-drawing", 65},
      {"test-dictionary-generator", 65},
      {"test-doc-find", 60},
      {"test-boot-database", 55},
      {"test-dictionary-recovery", 55},
      {"test-file-manager", 55},
      {"test-pole-zeros-1", 55},
      {"test-dictionary-install", 50},
      {"test-mount-partition", 50},
      {"test-sprite-bitmap", 50},
      {"test-sprite-mesh-editor", 50},
      {"test-boot-music", 50},
      {"test-boot-startup-3072", 45},
      {"test-boot-startup-4608", 45},
      {"test-debugger", 45},
      {"test-doc-widget-controls", 45},
      {"test-doc-widget-content", 45},
      {"test-user-terminal", 40},
      {"test-pole-zeros-4", 40},
      {"test-multiproc-4", 38},
      {"test-compiler-failures-opcodes", 35},
      {"test-boot-ram-dvd", 35},
      {"test-boot-ram-hd", 35},
      {"test-multiproc-2", 30},
      {"test-god-bible", 27},
  };
  for (const auto &[name,seconds]:weights)
    if (target==name)
      return seconds;
  return 22;
}

static unsigned PositiveNumber(std::string_view value)
{
  unsigned number=0;
  auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),number);
  if (error!=std::errc{} || end!=value.data()+value.size() || !number)
    throw std::runtime_error("Invalid shard number: "+std::string(value));
  return number;
}

int main(int argc,char **argv) try
{
  if (argc!=3)
    throw std::runtime_error("Usage: TestPlan <shard number> <shard count>");
  const unsigned shard_number=PositiveNumber(argv[1]);
  const unsigned shard_count=PositiveNumber(argv[2]);
  if (shard_number>shard_count)
    throw std::runtime_error("Shard number exceeds shard count");

  std::vector<std::string> tests;
  std::set<std::string> seen;
  for (std::string line;std::getline(std::cin,line);) {
    if (!line.starts_with("test:"))
      continue;
    std::istringstream dependencies(line.substr(5));
    for (std::string target;dependencies>>target;) {
      constexpr std::string_view allowed="abcdefghijklmnopqrstuvwxyz0123456789-";
      if (!target.starts_with("test-") ||
          target.find_first_not_of(allowed)!=std::string::npos)
        throw std::runtime_error("Unexpected prerequisite of make test: "+target);
      if (seen.insert(target).second)
        tests.push_back(target);
    }
  }
  if (tests.empty())
    throw std::runtime_error("GNU Make database did not list any tests");

  if (shard_count>tests.size())
    throw std::runtime_error("Shard count exceeds the number of tests");

  std::stable_sort(tests.begin(),tests.end(),[](const auto &a,const auto &b) {
    return Weight(a)>Weight(b);
  });
  struct Shard
  {
    unsigned seconds=0;
    std::string targets;
  };
  std::vector<Shard> shards(shard_count);
  for (const auto &target:tests) {
    auto &shard=*std::ranges::min_element(shards,{},&Shard::seconds);
    if (!shard.targets.empty())
      shard.targets+=' ';
    shard.targets+=target;
    shard.seconds+=Weight(target);
  }

  std::cout<<shards[shard_number-1].targets<<'\n';
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
