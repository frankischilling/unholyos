#include "VMwareOnce.hpp"

#include <charconv>
#include <chrono>
#include <thread>

static void Prepare(const fs::path &stock,const fs::path &rewrite,const fs::path &dir)
{
  auto script=ProbeSerialSource()+R"(
while (!Bt(&sys_run_level,RLf_ADAM_SERVER)) Yield;
Sleep(100);
)"+Source("RamDiskReboot.HC");
  Check(fs::create_directories(dir),"Choose a new directory for the RAM disk test");
  WriteDVD(dir/"stock.iso",OnceDVD(stock,script,true));
  WriteDVD(dir/"rewrite.iso",OnceDVD(rewrite,script,false));
}

using VolumeIDs=std::array<uint64_t,3>;

// A complete line carries the validity mask, address and two volume IDs.
// Ignore a partial line while Workstation is still appending to the log.
static bool ReadReboot(std::istream &in,VolumeIDs &first)
{
  constexpr std::string_view prefix="RAM reboot ";
  unsigned count=0;
  for (std::string line;std::getline(in,line) && !in.eof();) {
    if (!line.starts_with(prefix)) continue;
    if (line.back()=='\r') line.pop_back();
    std::string_view record(line);
    record.remove_prefix(prefix.size());
    Check(count<2 && record.starts_with(count?"3 ":"0 "),
          "Expected empty buffers followed by two valid RAM disks");
    record.remove_prefix(2);
    VolumeIDs values;
    for (auto &value:values) {
      const auto n=record.find(' ');
      auto word=record.substr(0,n);
      auto end=word.data()+word.size();
      auto [p,error]=std::from_chars(word.data(),end,value,16);
      Check(error==std::errc{} && p==end && value,"Invalid RAM disk record");
      record.remove_prefix(word.size()+(n!=record.npos));
    }
    Check(record.empty() && !(values[0]&0xFFFFFF) && values[1]!=values[2],
          "Bad RAM disk address or volume IDs");
    if (!count++) first=values;
    else Check(values==first,"The RAM disk address or volume IDs changed across Reboot");
  }
  return count==2;
}

static void Wait(const fs::path &log)
{
  using namespace std::chrono_literals;
  const auto deadline=std::chrono::steady_clock::now()+90s;
  VolumeIDs values;
  do {
    std::ifstream in(log);
    if (ReadReboot(in,values)) {
      std::cout<<log<<" retained both RedSea volumes and Warm.DD at 0x"
               <<std::hex<<values[0]<<'\n';
      return;
    }
    std::this_thread::sleep_for(100ms);
  } while (std::chrono::steady_clock::now()<deadline);
  throw std::runtime_error("Timed out waiting for two RAM disk records in "+log.string());
}

static void Test()
{
  const std::string start="RAM reboot 0 29000000 AB C0\n";
  const std::string end="RAM reboot 3 29000000 AB C0\r\n";
  VolumeIDs values;
  std::istringstream valid("startup\n"+start+"restarting\n"+end);
  Check(ReadReboot(valid,values) && values==VolumeIDs{0x29000000,0xAB,0xC0},
        "Missing RAM disk records");
  std::istringstream partial(start+end.substr(0,end.size()-1));
  Check(!ReadReboot(partial,values),"Accepted a partial record");
  for (std::string bad:{end,start+start,start+end+end,start+"RAM reboot error\n",
                        start+"RAM reboot 3 28000000 AB C0\n",start+"RAM reboot 1 29000000 AB C0\n",
                        start+"RAM reboot 3 29000000 AB C1\n",start+"RAM reboot 3 29000000 AB\n"}) {
    std::istringstream in(bad);
    try {
      ReadReboot(in,values);
    } catch (const std::runtime_error &) {
      continue;
    }
    throw std::runtime_error("Accepted an invalid RAM disk log");
  }
}

int main(int argc,char **argv)
try {
  const std::string_view cmd=argc>1?argv[1]:"";
  if (cmd=="prepare" && argc==5) Prepare(argv[2],argv[3],argv[4]);
  else if (cmd=="wait" && argc==3) Wait(argv[2]);
  else if (cmd=="test" && argc==2) Test();
  else throw std::runtime_error("Expected prepare stock.iso rewrite.iso dir, wait log, or test");
} catch (const std::exception &e) {
  std::cerr<<"TestVMwareRam: "<<e.what()<<'\n';
  return 1;
}
