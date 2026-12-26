#include "VMwareProbe.hpp"

static std::string Startup()
{
  auto start=StockStartup();
  start+="\nDocClear(,1);\n";
  start+=Source("DirectoryPathErrorProbe.HC");
  start+="\n"+Source("DocEmptyMacroProbe.HC");
  start+="\n#include \"/Adam/Opt/Utils/LinkChk\"\n";
  start+=Source("DocLoadStateProbe.HC");
  start+="\n"+Source("FileErrorStateProbe.HC");
  start+="\n"+Source("RamDiskLifetime.HC");
  // The stock DVD omits this optional utility. Compile Terry A. Davis's
  // original source before exercising the same calls on both systems.
  start+="\n"+Source("DocLinkSources/Adam/Opt/Utils/FileBMP.HC");
  start+="\n"+Source("MediaReadErrors.HC");
  // Keep the original definitions and call sequence. The fixture selects
  // a scratch RAM drive before calling the native ACDictGen entry point.
  auto dictionary=Source("ACDictGen.HC");
  constexpr std::string_view cd="Cd(__DIR__);";
  auto at=dictionary.rfind(cd);
  Check(at!=dictionary.npos,"Missing dictionary generator startup");
  dictionary.replace(at,cd.size(),"U0 ACDictGen() {");
  start+="\n"+dictionary+"\n}\n"+Source("DictionaryErrors.HC");
  start+="\nProbeSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  return start;
}

static void CheckResults(const fs::path &path)
{
  std::ifstream input(path);
  Check(bool(input),"Missing Workstation serial log");
  std::string line;
  struct CResult { std::string_view prefix,expected; };
  constexpr CResult results[]{
      {"Directory path errors ","FF DONE"},{"Empty document macros ","1FF DONE"},
      {"Doc load state ","3F DONE"},{"File error state ","3FF DONE"},
      {"RAM disk lifetime ","F DONE"},{"Media read errors ","FFFF DONE"},
      {"Dictionary errors ","7 DONE"}};
  size_t next=0;
  while (std::getline(input,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    for (const auto &result:results)
      if (line.starts_with(result.prefix)) {
        if (next==std::size(results) || result.prefix!=results[next].prefix ||
            std::string_view(line).substr(result.prefix.size())!=result.expected)
          throw std::runtime_error("Unexpected probe output in "+path.string()+"\n"+line);
        next++;
        break;
      }
  }
  Check(input.eof() && next==std::size(results),"Incomplete document and file probe output");
}

int main(int argc,char **argv)
try {
  if (argc==4 && std::string_view(argv[1])=="prepare")
    PrepareStockDVD(argv[2],argv[3],Startup());
  else if (argc==4 && std::string_view(argv[1])=="compare") {
    CheckResults(argv[2]);
    CheckResults(argv[3]);
    std::cout<<"Both guests matched all document and file checks\n";
  } else
    throw std::runtime_error("TestVMwareDoc prepare stock.iso new.iso | compare stock.log native.log");
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
