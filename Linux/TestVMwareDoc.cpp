#include "VMwareProbe.hpp"

static std::string Startup()
{
  auto start=StockStartup();
  start+="\nDocClear(,1);\n";
  start+=Source("DirectoryPathErrorProbe.HC");
  start+="\n"+Source("DocEmptyMacroProbe.HC");
  start+="\nProbeSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  return start;
}

static void CheckResults(const fs::path &path)
{
  std::ifstream input(path);
  Check(bool(input),"Missing Workstation serial log");
  std::string line;
  bool directory=false,macro=false;
  while (std::getline(input,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    if (line.starts_with("Directory path errors ")) {
      Check(!directory && line=="Directory path errors FF DONE","Directory path error mismatch");
      directory=true;
    }
    if (line.starts_with("Empty document macros ")) {
      Check(directory && !macro && line=="Empty document macros 1FF DONE","Document macro mismatch");
      macro=true;
    }
  }
  Check(input.eof() && directory && macro,"Incomplete directory and macro probe output");
}

int main(int argc,char **argv)
try {
  if (argc==4 && std::string_view(argv[1])=="prepare")
    PrepareStockDVD(argv[2],argv[3],Startup());
  else if (argc==4 && std::string_view(argv[1])=="compare") {
    CheckResults(argv[2]);
    CheckResults(argv[3]);
    std::cout<<"Both guests matched all directory path and empty macro checks\n";
  } else
    throw std::runtime_error("TestVMwareDoc prepare stock.iso new.iso | compare stock.log native.log");
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
