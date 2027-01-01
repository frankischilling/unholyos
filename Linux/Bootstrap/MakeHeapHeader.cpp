#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>

// Configure only the editable copy of KernelA.HH that guest Cmp includes.
int main(int argc,char **argv)
{
  if (argc!=3) {
    std::cerr<<"Usage: MakeHeapHeader input.HH output.HH\n";
    return 1;
  }
  std::ifstream in(argv[1],std::ios::binary);
  if (!in) {
    std::cerr<<"Cannot read "<<argv[1]<<'\n';
    return 1;
  }
  std::string text(std::istreambuf_iterator<char>{in},{});
  constexpr std::string_view line="\n#define _CFG_HEAP_DBG FALSE\n";
  auto at=text.find(line);
  if (in.bad() || at==text.npos || text.find(line,at+1)!=text.npos) {
    std::cerr<<"Expected one _CFG_HEAP_DBG definition in "<<argv[1]<<'\n';
    return 1;
  }
  text.replace(at,line.size(),"\n#define _CFG_HEAP_DBG TRUE\n");
  std::ofstream out(argv[2],std::ios::binary);
  out<<text;
  out.close();
  if (!out) {
    std::cerr<<"Cannot write "<<argv[2]<<'\n';
    return 1;
  }
}
