#include "VMwareProbe.hpp"

static std::string Startup()
{
  auto start=StockStartup();
  auto header=Source("SndWaveRef.HC");
  const auto include=header.find("#include \"B:/SndMath.HC\"");
  Check(include!=header.npos,"Missing sound declaration");
  start+=header.substr(0,include);
  start+=Source("DocLinkSources/Adam/Snd/SndMath.HC");
  start+="\n"+Source("SndRoundingProbe.HC");
  start+="\n"+Source("SndMixTime.HC");
  start+="\nProbeSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  return start;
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
    PrepareStockDVD(argv[2],argv[3],Startup());
  else if (argc==4 && std::string_view(argv[1])=="compare")
    Compare(argv[2],argv[3]);
  else
    throw std::runtime_error("TestVMwareSnd prepare stock.iso new.iso | compare stock.log native.log");
  return 0;
} catch (const std::exception &e) {
  std::cerr<<e.what()<<'\n';
  return 1;
}
