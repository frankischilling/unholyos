#include "VMwareOnce.hpp"
#include <charconv>

static std::string HeapBoot()
{
  auto script=ProbeSerialSource()+R"(
U0 HeapResult(U8 *name)
{
  U8 *s;
  DocClear(,1);
  ExeFile(name);
  if (s=DocSave(DocPut)) {
    ProbeSerial(s);
    ProbeSerial("\n");
    Free(s);
  }
}

while (!Bt(&sys_run_level,RLf_ADAM_SERVER)) Yield;
Sleep(100);
WinMax;
AutoComplete(0);
ProbeSerial("\nBegin heap checks\n");
)";
  for (const char *name:{"HeapDebugProbe.HC","PagePoolProbe.HC","TaskPageProbe.HC","HeapWorkersProbe.HC"}) {
    const auto path=std::string("B:/")+name;
    script+=StockFile((std::string("Linux/Fixtures/")+name).c_str(),path.c_str());
    script+="HeapResult(\""+path+"\");\n";
  }
  return script+"ProbeSerial(\"End heap checks\\n\");\n";
}

static bool HeapReport(std::istream &in,bool debug,unsigned workers,int64_t *stock_drift=nullptr)
{
  const std::string expected[]{
    "Begin heap checks",
    debug ? "Heap headers 1 48 40 7FFF DONE" : "Heap headers 0 16 16 7FFF DONE",
    "Page pool FF 3F F 3F DONE",
    "Task pages FF DONE",
    "Heap workers "+std::to_string(workers)+" F DONE",
    "Heap counter drift ",
    "End heap checks"
  };
  size_t matched=0;
  for (std::string line;std::getline(in,line);) {
    if (!line.empty() && line.back()=='\r')
      line.pop_back();
    if (line.empty() || line=="\005")
      continue;
    if (!matched && line!=expected[0])
      continue;
    if (matched==std::size(expected) || in.eof())
      return false;
    if (matched==std::size(expected)-2 && line.starts_with(expected[matched])) {
      const auto *end=line.data()+line.size();
      int64_t drift=0;
      const auto result=std::from_chars(line.data()+expected[matched].size(),end,drift);
      if (result.ec!=std::errc{} || result.ptr!=end || drift%8 ||
          (drift && (!stock_drift || workers==1)))
        return false;
      if (stock_drift)
        *stock_drift=drift;
    } else if (line!=expected[matched])
      return false;
    ++matched;
  }
  return !in.bad() && matched==std::size(expected);
}

static void TestReport()
{
  const std::string begin="Firmware\r\nBegin heap checks\n";
  const std::string headers="Heap headers 1 48 40 7FFF DONE\n\005\n";
  const std::string pool="Page pool FF 3F F 3F DONE\n";
  const std::string end="Task pages FF DONE\nHeap workers 4 F DONE\nHeap counter drift 0\nEnd heap checks\n";
  const auto full=begin+headers+pool+end;
  auto read=[](const std::string &log,bool debug=true) {
    std::istringstream in(log);
    return HeapReport(in,debug,4);
  };
  auto slipped=full;
  slipped.replace(slipped.find("drift 0"),7,"drift 80");
  Check(!read(slipped) && read(full) && !read(full,false) && !read(full.substr(0,full.size()-1)) &&
        !read(begin+headers+end) && !read(begin+headers+pool+pool+end) &&
        !read(begin+headers+"Page pool FE 3F F 3F DONE\n"+end),
        "Incorrect heap serial result");
}

int main(int argc,char **argv)
try {
  const std::string_view mode=argc>1 ? argv[1] : "";
  if (mode=="prepare" && argc==5) {
    const fs::path dir=argv[4];
    Check(fs::create_directories(dir),"Choose a new directory for the heap test");
    const auto script=HeapBoot();
    WriteDVD(dir/"stock.iso",OnceDVD(argv[2],script,true));
    WriteDVD(dir/"rewrite.iso",OnceDVD(argv[3],script,false));
  } else if (mode=="report" && argc==5) {
    TestReport();
    std::ifstream stock(argv[2]),rewrite(argv[3]);
#ifdef UNHOLYOS_HEAP_DEBUG
    constexpr bool debug=true;
#else
    constexpr bool debug=false;
#endif
    const auto cpus=std::stoul(argv[4]);
    Check(cpus && std::to_string(cpus)==argv[4],"Invalid VMware processor count");
    const unsigned workers=std::min(4ul,cpus);
    int64_t drift=0;
    Check(HeapReport(stock,false,workers,&drift),"Invalid TempleOS heap result");
    Check(HeapReport(rewrite,debug,workers),"Invalid UnholyOS heap result");
    std::cout<<"Heap headers, page pools and tasks passed with "<<workers
             <<(workers==1 ? " worker" : " workers")
             <<(debug ? " (UnholyOS heap debugging enabled)\n" : "\n");
    std::cout<<"Heap counter drift in bytes, TempleOS "<<drift<<", UnholyOS 0\n";
  } else if (mode=="test" && argc==2)
    TestReport();
  else
    throw std::runtime_error("Expected prepare, report or test");
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
