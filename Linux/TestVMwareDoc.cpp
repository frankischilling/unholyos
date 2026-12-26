#include "VMwareProbe.hpp"
#include "ReferenceStorage.hpp"

static std::string Startup()
{
  auto start=StockStartup();
  start+="\nDocClear(,1);\n";
  start+=Source("DirectoryPathErrorProbe.HC");
  start+="\n"+Source("DocEmptyMacroProbe.HC");
  start+="\n"+ReferenceStorageSource("doc-load-state");
  start+="\n"+Source("FileErrorStateProbe.HC");
  start+="\n"+Source("RamDiskLifetime.HC");
  // The stock DVD omits this optional utility. Compile Terry A. Davis's
  // original source before exercising the same calls on both systems.
  start+="\n"+Source("DocLinkSources/Adam/Opt/Utils/FileBMP.HC");
  start+="\n"+Source("MediaReadErrors.HC");
  start+="\n"+ReferenceStorageSource("dictionary-errors");
  start+="\n"+ReferenceStorageSource("kernel-choices");
  start+="\n"+Source("GrInitTablesProbe.HC");
  start+="\n"+Source("GrInitTime.HC");
  start+="\nProbeSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  return start;
}

static uint64_t CheckResults(const fs::path &path,bool native)
{
  std::ifstream input(path);
  Check(bool(input),"Missing Workstation serial log");
  std::string line;
  struct CResult { std::string_view prefix,expected; };
  const CResult results[]{
      {"Directory path errors ","FF DONE"},{"Empty document macros ","1FF DONE"},
      {"Doc load state ","3F DONE"},{"File error state ","3FF DONE"},
      {"RAM disk lifetime ","F DONE"},{"Media read errors ","FFFF DONE"},
      {"Dictionary errors ","7 DONE"},{"Kernel choices ","FFFF DONE"},
      {"Graphics tables ","3FF DONE"},{"Graphics timing ",native ? "1 1 DONE" : "0 1 DONE"}};
  std::array<uint64_t,9> ticks{};
  size_t runs=0;
  size_t next=0;
  bool native_setup=false;
  while (std::getline(input,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    if (line=="UnholyOS: native graphics setup 0x0000000000000001")
      native_setup=true;
    if (line.starts_with("Table clocks ")) {
      std::istringstream sample(line.substr(13));
      size_t index;
      std::string extra;
      Check(runs<ticks.size() && (sample>>index>>ticks[runs]) && index==runs &&
            ticks[runs] && !(sample>>extra),"Unexpected table timing sample");
      runs++;
    }
    for (const auto &result:results)
      if (line.starts_with(result.prefix)) {
        if (next==std::size(results) || result.prefix!=results[next].prefix ||
            std::string_view(line).substr(result.prefix.size())!=result.expected)
          throw std::runtime_error("Unexpected probe output in "+path.string()+"\n"+line);
        next++;
        break;
      }
  }
  Check(input.eof() && next==std::size(results),"Incomplete VMware probe output");
  Check(native_setup==native,"Unexpected graphics startup path");
  Check(runs==ticks.size(),"Incomplete graphics timing run");
  std::sort(ticks.begin(),ticks.end());
  return ticks[ticks.size()/2];
}

int main(int argc,char **argv)
try {
  if (argc==4 && std::string_view(argv[1])=="prepare")
    PrepareStockDVD(argv[2],argv[3],Startup());
  else if (argc==4 && std::string_view(argv[1])=="compare") {
    auto reference=CheckResults(argv[2],false);
    auto native=CheckResults(argv[3],true);
    std::cout<<"GrSetUpTables median ticks, TempleOS "<<reference<<", UnholyOS "<<native<<'\n';
    std::cout<<"Both guests matched all document, storage and graphics checks\n";
  } else
    throw std::runtime_error("TestVMwareDoc prepare stock.iso new.iso | compare stock.log native.log");
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
