// Run the same working-sector checks on two private copies of MakeFAT32's disk.
#include "VMwareProbe.hpp"

static auto ReadFixture(const fs::path &disk)
{
  auto bytes=FileRead(disk);
  Check(bytes.size()==68699136 && HasBytes(bytes,2048*512+71,"FATPROBE   "),
        "Expected MakeFAT32's writable fixture");
  return bytes;
}

static void Prepare(const fs::path &stock,const fs::path &native,const fs::path &dir)
{
  auto start=StockStartup();
  start+="\nDocClear(,1);\n";
  for (auto *file:{"DriveInitProbe.HC","AtaSectorState.HC","AtaWriteGroups.HC","Fat32InfoProbe.HC",
                   "FatSectorCacheNativeProbe.HC","FatSectorRestore.HC"})
    start+="\n"+Source(file);
  start+="\nProbeSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  fs::create_directories(dir);
  Check(!fs::exists(dir/"TempleOS-FAT") && !fs::exists(dir/"UnholyOS-FAT") &&
        !fs::exists(dir/"native.iso"),"Choose a fresh directory for the FAT tests");
  PrepareStockDVD(stock,dir/"reference.iso",start);
  fs::copy_file(native,dir/"native.iso");
}

static void Compare(const fs::path &dir,const fs::path &disk)
{
  const auto original=ReadFixture(disk);
  constexpr std::array<std::string_view,6> checks{
    "Drive init F F 7 DONE","ATA sectors FFFF DONE","ATA groups F DONE","FAT32 FSInfo 7 DONE",
    "FAT sector native 25","Restore FSInfo 7 DONE"};
  for (auto *name:{"TempleOS-FAT","UnholyOS-FAT"}) {
    const auto vm=dir/name;
    std::ifstream in(vm/"serial.log");
    Check(bool(in),"Missing Workstation serial log");
    std::string line;
    size_t next=0;
    while (std::getline(in,line)) {
      if (line.ends_with('\r'))
        line.pop_back();
      if (line.starts_with("Except:") || line.starts_with("Fault:"))
        throw std::runtime_error(std::string(name)+" raised "+line);
      if (next<checks.size() && line==checks[next])
        ++next;
    }
    if (next<checks.size())
      throw std::runtime_error(std::string(name)+" did not report "+std::string(checks[next]));
    const auto flat=vm/"UnholyOS-flat.vmdk";
    Check(!fs::equivalent(disk,flat),"The VM needs a private disk");
    const auto bytes=FileRead(flat);
    const auto diff=std::mismatch(original.begin(),original.end(),bytes.begin(),bytes.end());
    if (diff.first!=original.end() || diff.second!=bytes.end())
      throw std::runtime_error(std::string(name)+" changed sector "+
                               std::to_string((diff.first-original.begin())/512));
    std::cout<<name<<" passed all six probes and restored "<<bytes.size()<<" disk bytes\n";
  }
}

int main(int argc,char **argv)
try {
  if (argc==6 && std::string_view(argv[1])=="prepare") {
    ReadFixture(argv[5]);
    Prepare(argv[2],argv[3],argv[4]);
  } else if (argc==4 && std::string_view(argv[1])=="compare")
    Compare(argv[2],argv[3]);
  else
    throw std::runtime_error("TestVMwareFAT prepare stock.iso native.iso vm-dir disk.img | compare vm-dir disk.img");
} catch (const std::exception &err) {
  std::cerr<<err.what()<<'\n';
  return 1;
}
