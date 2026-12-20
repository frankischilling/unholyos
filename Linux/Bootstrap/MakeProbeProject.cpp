#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

// PrsUnaryTerm rejects &fun for imported functions. For the module run,
// read those pointers from DU64 import sites. The JIT uses the original
// source, and both paths call the same entry points.
int main(int argc,char **argv)
{
  if (argc==3 && std::string(argv[1])=="--sources") {
    constexpr char inputs[]=
#define PROBE_SOURCE(name,text) text "\0"
#include "../Fixtures/ProbeSources.inc"
#undef PROBE_SOURCE
    ;
    std::ofstream output(argv[2],std::ios::binary);
    output.write(inputs,sizeof(inputs)-1);
    output.close();
    return output ? 0 : 1;
  }
  if (argc<4)
    return 1;
  std::ifstream input(argv[1],std::ios::binary);
  std::string source((std::istreambuf_iterator<char>(input)),{});
  if (!input || source.empty())
    return 1;
  std::string slots,decls;
  for (int i=3;i<argc;i++) {
    const std::string binding=argv[i];
    const auto split=binding.find('=');
    const auto name=binding.substr(0,split),slot="ProbePtr_"+name;
    const auto symbol=split==std::string::npos ? name : binding.substr(split+1);
    const auto token="&"+name;
    size_t pos=0,count=0;
    while ((pos=source.find(token,pos))!=std::string::npos) {
      const char after=source[pos+token.size()];
      if (after==';' || after==',' || after==')' || after==' ' || after=='=') {
        source.replace(pos,token.size(),slot);
        pos+=slot.size();
        count++;
      } else
        pos+=token.size();
    }
    if (!count) {
      std::cerr<<argv[1]<<" has no address use of "<<name<<'\n';
      return 1;
    }
    slots+="  IMPORT "+symbol+";\n_"+slot+": DU64 "+symbol+";\n";
    decls+="_extern _"+slot+" U64 "+slot+";\n";
  }
  std::ofstream project(argv[2],std::ios::binary);
  project<<"asm {\n"<<slots<<"}\n#include \"::/Linux/ProbeHeaders.HH\"\n"
         <<decls<<source;
  project.close();
  return project ? 0 : 1;
}
