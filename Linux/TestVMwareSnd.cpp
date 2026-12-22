#include "BootMedia.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <sstream>
#include <string>

namespace fs=std::filesystem;

static void Check(bool ok,const char *message)
{
  if (!ok)
    throw std::runtime_error(message);
}

static std::string Source(const char *name)
{
  auto bytes=FileRead(fs::path("Linux/Fixtures")/name);
  return {bytes.begin(),bytes.end()};
}

// Keep the stock kernel, compiler and Adam. Run the probes after RegInit,
// before any interactive registration or installation questions.
static std::string Startup()
{
  auto start=Source("DocLinkSources/StartOS.HC");
  auto header=Source("SndWaveRef.HC");
  const auto cut=start.find("if (!ins_reg.registered)");
  const auto include=header.find("#include \"B:/SndMath.HC\"");
  Check(cut!=start.npos && include!=header.npos,"Missing stock startup or sound declaration");
  start.resize(cut);
  start+=R"(
Option(OPTf_WARN_PAREN,OFF);
Option(OPTf_WARN_DUP_TYPES,OFF);
LBts(&sys_run_level,RLf_HOME);
U0 SndSerial(U8 *s)
{
  OutU8(0x3FB,3);
  while (*s) {
    while (!(InU8(0x3FD)&32)) {}
    OutU8(0x3F8,*s++);
  }
}
)";
  start+=header.substr(0,include);
  start+=Source("DocLinkSources/Adam/Snd/SndMath.HC");
  start+="\n"+Source("SndRoundingProbe.HC");
  start+="\n"+Source("SndMixTime.HC");
  start+="\nSndSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  return start;
}

static void Write64(Bytes &disc,size_t pos,uint64_t value)
{
  for (int i=0;i<8;i++)
    disc.at(pos+i)=value>>(i*8);
}

// TempleOS V5.03 RedSea DVD. The reference StartOS.HC.Z is the last
// file. Append a plain StartOS.HC to the copy and redirect its entry.
static void Prepare(const fs::path &input,const fs::path &output)
{
  Check(!fs::exists(output),"Choose a new output file for the sound test DVD");
  auto disc=FileRead(input);
  constexpr size_t base=88*512,root=98*512,bitmap=base+512;
  Check(disc.size()==17350656 && disc[base+3]==0x88 && ReadLE(disc,base+8,8)==88 &&
        ReadLE(disc,base+16,8)==disc.size()/512-88 && ReadLE(disc,base+24,8)==98 &&
        ReadLE(disc,base+32,8)==9 && ReadLE(disc,root+48,8)==1536,
        "Expected the TempleOS V5.03 DVD layout");
  size_t entry=root;
  while (entry<root+1536 && !HasBytes(disc,entry+2,"StartOS.HC.Z"))
    entry+=64;
  auto original=Source("StartOS.HC.Z");
  Check(entry<root+1536 && ReadLE(disc,entry,2)==0xC00 &&
        ReadLE(disc,entry+40,8)==33883 && ReadLE(disc,entry+48,8)==original.size() &&
        HasBytes(disc,33883*512,original),"Unexpected stock StartOS.HC.Z");
  const size_t first=disc.size()/512;
  const auto start=Startup();
  disc.insert(disc.end(),start.begin(),start.end());
  disc.resize(CeilDiv(disc.size(),2048)*2048);
  const size_t end=disc.size()/512;
  Check(end-97<=9*4096,"Sound probes exceed the DVD bitmap");
  for (size_t i=first-97;i<first-97+CeilDiv(start.size(),512);i++)
    disc[bitmap+i/8]|=1u<<(i%8);
  Write64(disc,base+16,end-88);
  disc[entry+1]=8;
  disc[entry+12]=disc[entry+13]=0;
  Write64(disc,entry+40,first);
  Write64(disc,entry+48,start.size());
  std::ofstream out(output,std::ios::binary);
  out.write(reinterpret_cast<const char *>(disc.data()),disc.size());
  out.close();
  Check(bool(out),"Cannot write the sound test DVD");
}

struct CMix
{
  std::string key,result;
  std::array<uint64_t,7> ticks{};
};

struct CProbe
{
  std::vector<std::string> levels;
  std::array<CMix,4> mixes;
};

static CProbe ReadProbe(const fs::path &path)
{
  std::ifstream in(path);
  CProbe probe;
  std::string line;
  size_t runs=0,results=0;
  bool done=false;
  constexpr const char *keys[]={"16 1 1","24 2 2","32 2 4","24 2 3"};
  while (std::getline(in,line)) {
    if (line.ends_with('\r')) line.pop_back();
    if (line.starts_with("Level ") || line.starts_with("Ramp ") ||
        line.starts_with("Boundary ") || line.starts_with("Noise ") || line.starts_with("Round ")) {
      size_t i=probe.levels.size();
      const auto prefix=i<3 ? "Level " : i<13 ? "Ramp " : i<17 ? "Boundary " :
                        i==17 ? "Noise " : "Round ";
      Check(line.starts_with(prefix),"Missing or out-of-order rounding sample");
      probe.levels.push_back(line);
    }
    if (!line.starts_with("Mix ")) continue;
    if (line=="Mix DONE") {
      Check(!done && results==4,"Incomplete or repeated mixer run");
      done=true;
    } else if (line.starts_with("Mix result ")) {
      Check(runs==28 && results<4 && line.substr(11)==probe.mixes[results].result,
            "Mix result differs from the timed runs");
      results++;
    } else {
      Check(runs<28,"Extra mixer runs in serial log");
      auto &mix=probe.mixes[runs/7];
      std::istringstream row(line.substr(4));
      std::string bits,channels,wave,hash,phase,extra;
      auto &ticks=mix.ticks[runs%7];
      Check((row>>bits>>channels>>wave>>ticks>>hash>>phase) && ticks && !(row>>extra) &&
            hash.size()==16 && phase.size()==16,"Malformed mixer timing");
      mix.key=bits+" "+channels+" "+wave;
      Check(mix.key==keys[runs/7],"Unexpected mixer format or order");
      if (!(runs%7)) mix.result=hash+" "+phase;
      Check(mix.result==hash+" "+phase,"Inconsistent PCM or phase across repetitions");
      runs++;
    }
  }
  Check(probe.levels.size()==19 && probe.levels.back()=="Round 1 1 DONE" &&
        results==4 && done,"Missing mixer results or changed x87 state");
  for (auto &mix:probe.mixes)
    std::sort(mix.ticks.begin(),mix.ticks.end());
  return probe;
}

static void Compare(const fs::path &reference,const fs::path &native)
{
  auto stock=ReadProbe(reference),test=ReadProbe(native);
  Check(stock.levels==test.levels,"Sample or rounding boundary differs from TempleOS");
  std::cout<<"bits channels waveform  TempleOS ticks  UnholyOS ticks  PCM hash and phase\n";
  for (size_t i=0;i<stock.mixes.size();i++) {
    const auto &a=stock.mixes[i],&b=test.mixes[i];
    Check(a.result==b.result,"PCM hash or final phase differs from TempleOS");
    std::cout<<a.key<<"  "<<a.ticks[3]<<"  "<<b.ticks[3]<<"  "<<a.result<<'\n';
  }
}

int main(int argc,char **argv)
try {
  if (argc==4 && std::string_view(argv[1])=="prepare")
    Prepare(argv[2],argv[3]);
  else if (argc==4 && std::string_view(argv[1])=="compare")
    Compare(argv[2],argv[3]);
  else
    throw std::runtime_error("TestVMwareSnd prepare stock.iso new.iso | compare stock.log native.log");
  return 0;
} catch (const std::exception &e) {
  std::cerr<<e.what()<<'\n';
  return 1;
}
