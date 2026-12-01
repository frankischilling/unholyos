#include <algorithm>
#include <array>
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
  // Approximate seconds for the slowest targets in the hosted QEMU suite.
  constexpr std::pair<std::string_view,unsigned> weights[]{
      {"test-boot-startup-512", 150},
      {"test-terminal-file-menu", 130},
      {"test-boot-case-512", 120},
      {"test-stock-once", 115},
      {"test-mount-whole", 105},
      {"test-demo-tic-tac-toe", 90},
      {"test-boot-database-persistent", 80},
      {"test-compiler-failures", 75},
      {"test-sprite-drawing", 75},
      {"test-boot-storage", 70},
      {"test-dictionary-generator", 65},
      {"test-sprite-bitmap", 60},
      {"test-sprite-mesh-editor", 60},
      {"test-doc-find", 60},
      {"test-boot-database", 55},
      {"test-dictionary-recovery", 55},
      {"test-dictionary-install", 50},
      {"test-mount-partition", 50},
      {"test-boot-graphics", 45},
      {"test-debugger", 45},
      {"test-user-terminal", 40},
  };
  for (const auto &[name,seconds]:weights)
    if (target==name)
      return seconds;
  return 22;
}

int main() try
{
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

  std::stable_sort(tests.begin(),tests.end(),[](const auto &a,const auto &b) {
    return Weight(a)>Weight(b);
  });
  struct Shard
  {
    unsigned seconds=0;
    std::string targets;
  };
  // Two compiler workflows can fill a 20-runner pool.
  std::array<Shard,10> shards;
  for (const auto &target:tests) {
    auto &shard=*std::ranges::min_element(shards,{},&Shard::seconds);
    if (!shard.targets.empty())
      shard.targets+=' ';
    shard.targets+=target;
    shard.seconds+=Weight(target);
  }

  std::cout<<'[';
  for (size_t i=0;i<shards.size() && !shards[i].targets.empty();i++) {
    if (i)
      std::cout<<',';
    std::cout<<"{\"shard\":"<<i+1<<",\"targets\":\""
             <<shards[i].targets<<"\"}";
  }
  std::cout<<"]\n";
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
