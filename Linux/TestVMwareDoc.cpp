#include "VMwareProbe.hpp"
#include "ReferenceStorage.hpp"
#include "../Kernel/Compress.UHPP"
#include <charconv>
#include <chrono>
#include <thread>

// The DVD probes run before MakeHome. UserCmdLine expects UserStartUp
// to open its terminal and set DISPLAYf_SHOW before it returns.
static std::string JobFrames()
{
  auto home=Source("DocLinkSources/HomeSys.HC");
  const auto end=home.find("U0 StartUpTasks()");
  Check(end!=home.npos && home.find("U0 UserStartUp()")<end &&
        home.find("U0 SrvStartUp()")<end,"Missing terminal startup hooks");
  return home.substr(0,end)+Source("JobFrames.HC");
}

static std::string Startup()
{
  auto start=StockStartup();
  constexpr std::string_view adam="#include \"/Adam/MakeAdam\"";
  auto pos=start.find(adam);
  Check(pos!=start.npos,"Missing stock MakeAdam include");
  start.insert(pos+adam.size(),"\nvm_adam_ticks=GetTSC-vm_adam_ticks;;\n");
  start.insert(pos,"I64 vm_adam_ticks=GetTSC;;\n");
  start+=R"(
U8 *vm_adam_line=MStrPrint("TempleOS: MakeAdam ticks 0x%X\n",vm_adam_ticks);
ProbeSerial(vm_adam_line);
Free(vm_adam_line);
)";
  start+="\nDocClear(,1);\n";
  start+=Source("SpawnLocalQueue.HC");
  start+="\nMapFileLoad(\"::/Kernel/Kernel\");\n"+Source("SpawnCallers.HC");
  start+="\n"+Source("TaskLinkProbe.HC");
  start+="\n"+Source("ControlFrames.HC");
  start+="\n"+Source("TSSAlloc.HC");
  start+="\n"+Source("FocusExit.HC");
  start+="\n"+Source("AdamOrder.HC");
  start+="\n"+Source("TaskTypes.HC");
  start+="\n"+Source("DocExecContext.HC");
  start+="\n"+Source("CommandFrames.HC");
  start+="\n"+Source("CommandTargets.HC");
  start+="\n"+Source("ExeHeapFrames.HC");
  start+="\n"+Source("CmpHeapFrames.HC");
  start+="\n"+Source("OptionQueue.HC");
  start+="\n"+Source("FixHeapFrames.HC");
  start+="\n"+Source("StreamCallers.HC");
  start+="\n"+Source("InitCallers.HC");
  start+="\n"+Source("EmbeddedCallers.HC");
  start+="\n"+Source("LexThrowProbe.HC");
  start+="\n"+Source("AsmFrames.HC");
  start+="\n"+Source("AsmRelocations.HC");
  start+="\n"+Source("DocOutputFrames.HC");
  start+="\n"+Source("SpriteWriteFrames.HC");
  start+="\n"+Source("KeyOutputFrames.HC");
  start+="\n"+Source("TrainingFrames.HC");
  start+="\n"+Source("PromptInput.HC");
  start+="\n"+Source("WidgetLinks.HC");
  start+="\n"+Source("DefineLinks.HC");
  start+="\n"+Source("HashFrames.HC");
  start+="\n"+Source("TryFrames.HC");
  start+="\n"+Source("StreamFrames.HC");
  start+="\n"+Source("PrintFrames.HC");
  start+="\n"+Source("PrintPaths.HC");
  start+="\n"+Source("PrintPathTime.HC");
  start+="\n"+Source("DefineHeap.HC");
  start+="\n"+Source("ScanCallers.HC");
  start+="\n"+Source("StreamDocProbe.HC");
  start+="\n"+Source("DirectoryPathErrorProbe.HC");
  start+="\n"+Source("DocEmptyMacroProbe.HC");
  start+="\n"+Source("DocEntryFrames.HC");
  start+="\n"+Source("DocActions.HC");
  start+="\n"+ReferenceStorageSource("doc-load-state");
  start+="\n"+Source("FileErrorStateProbe.HC");
  start+="\n"+Source("ResidentFallback.HC");
  start+="\n"+Source("ResidentFrames.HC");
  start+="\n"+Source("CacheFrames.HC");
  start+="\n"+Source("RamDiskLifetime.HC");
  start+="\n"+Source("RamDiskReset.HC");
  start+="\n"+Source("FormatFrames.HC");
  start+="\n"+Source("ImageMountErrors.HC");
  start+="\n"+Source("MountFrames.HC");
  start+="\n"+Source("HexCallers.HC");
  start+="\n"+Source("DriveMaps.HC");
  start+="\n"+Source("DiskFrames.HC");
  start+="\n"+Source("DriveAliases.HC");
  start+="\n"+Source("ImageTransfers.HC");
  start+="\n"+Source("ImageReadEdges.HC");
  start+="\n"+Source("ImageReset.HC");
  start+="\n"+Source("ImageErrors.HC");
  start+="\n"+Source("ImageTransferTime.HC");
  start+="\n"+Source("DiskLockTime.HC");
  start+="\n"+Source("SegEntryProbe.HC");
  start+="\n"+Source("SegFields.HC");
  start+="\n"+Source("SegTime.HC");
  start+="\n"+Source("UAsmFrames.HC");
  start+="\n"+Source("UAsmSourceProbe.HC");
  start+="\n"+Source("UAsmAddressProbe.HC");
  start+="\n"+Source("OpticalImageProbe.HC");
  start+="\n"+Source("Fat32RAM.HC");
  start+="\n"+Source("StreamOpenErrors.HC");
  start+="\n"+Source("StreamBuffer.HC");
  start+="\n"+Source("StreamCalls.HC");
  start+="\n"+Source("StreamRecovery.HC");
  start+="\n"+Source("OpenCalls.HC");
  start+="\n"+Source("FatDriveCalls.HC");
  start+="\n"+Source("InitCalls.HC");
  start+="\n"+Source("DriveDelete.HC");
  start+="\n"+Source("DriveCommands.HC");
  start+="\n"+Source("DirectoryLookup.HC");
  start+="\n"+Source("LookupFrames.HC");
  start+="\n"+Source("WriteFrames.HC");
  start+="\n"+Source("DirectoryListing.HC");
  start+="\n"+Source("DirectoryCleanup.HC");
  start+="\n"+Source("PathFrames.HC");
  start+="\n"+Source("ColorFrames.HC");
  start+="\n"+Source("PathLookup.HC");
  start+="\n"+Source("WholeFileFull.HC");
  start+="\n"+Source("WholeCalls.HC");
  start+="\n"+Source("CopyCalls.HC");
  start+="\n"+Source("DeleteCalls.HC");
  start+="\n"+Source("CopyFailureProbe.HC");
  start+="\n"+Source("WholeReads.HC");
  start+="\n"+Source("DirectoryWalk.HC");
  start+="\n"+Source("MakeDirectories.HC");
  start+="\n"+Source("DocFileFrames.HC");
  start+="\n"+Source("DocFileCalls.HC");
  start+="\n"+Source("DocFindStorage.HC");
  start+="\n"+Source("DocSkipRun.HC");
  start+="\n"+Source("SpanWindows.HC");
  start+="\n"+Source("SpanDither.HC");
  start+="\n"+Source("BlotPacked.HC");
  start+="\n"+Source("LineStates.HC");
  start+="\n"+Source("RawSectorState.HC");
  start+="\n"+Source("FatPrivate.HC");
  start+="\n"+Source("RAMWriteRetry.HC");
  start+="\n"+Source("Fat32Time.HC");
  start+="\n"+Source("ACScanErrors.HC");
  start+="\n"+Source("ACWordFrames.HC");
  start+="\n"+Source("ACScanTime.HC");
  start+="\n"+Source("ACLargeScan.HC");
  start+="\n"+Source("ACQueueProbe.HC");
  // The stock DVD omits this optional utility. Compile Terry A. Davis's
  // original source before exercising the same calls on both systems.
  start+="\n"+Source("DocLinkSources/Adam/Opt/Utils/FileBMP.HC");
  start+="\n"+Source("FrameDates.HC");
  start+="\n"+StockFile("Linux/Fixtures/FrameDates.HC","B:/FrameDates.HC");
  start+=StockFile("Home/Supplemental/Sup1Utils/FileBMP.HC","B:/FileBMP.HC.Z");
  start+="\n"+Source("SupplementalFrames.HC");
  start+="\n"+Source("MediaReadErrors.HC");
  start+="\n"+ReferenceStorageSource("dictionary-errors");
  start+="\n"+Source("PCIReportErrors.HC");
  start+="\n"+Source("FileReadCallers.HC");
  start+="\n"+Source("LoadFrames.HC");
  // Declaring PrsStmt changes its name in the BINFILE diagnostic above.
  start+="\n"+Source("StmtHeapFrames.HC");
  start+="\n#include \"::/Adam/Opt/Boot/MakeBoot\"\nCd(\"T:/\");;\n";
  start+="\n"+Source("PrivateImages.HC");
  start+="\n"+Source("ISOCommands.HC");
  start+="\n"+Source("ISOLayout.HC");
  start+="\n"+Source("ISOCopyFrames.HC");
  start+="\n"+Source("FormatProgress.HC");
  start+="\n"+Source("BootRead.HC");
  start+="\n"+Source("BootWrite.HC");
  start+="\n"+ReferenceStorageSource("kernel-choices");
  start+="\n"+Source("KCfgSizes.HC");
  start+="\n"+Source("KCfgCasts.HC");
  start+="\n"+Source("KCfgLayouts.HC");
  start+="\n"+Source("KCfgNumbers.HC");
  start+="\n"+Source("KeyMapTargets.HC");
  start+="\n"+Source("DVDWindow.HC");
  start+="\n"+Source("DVDReaderProbe.HC");
  start+="\n"+Source("DVDTransferErrors.HC");
  start+="\n"+Source("DVDHeapProbe.HC");
  start+="\n"+Source("ATAPoll.HC");
  start+="\n"+Source("ATAMountSlots.HC");
  start+="\n"+Source("DriveReplacement.HC");
  start+="\n"+Source("OpticalSetup.HC");
  start+="\n"+Source("OpticalBlocks.HC");
  start+="\n"+ReferenceStorageSource("utility-files");
  // This suite stops StartOS before MakeHome. Load the four original
  // shortcuts on both DVDs before testing Find and its callers.
  start+="\n"+Source("DocLinkSources/HomeWrappers.HC");
  start+="\n"+Source("FlagCallers.HC");
  start+="\n"+Source("DocTreeErrors.HC");
  start+="\n"+Source("DirectoryCallers.HC");
  start+="\n"+Source("DirTreeFrames.HC");
  start+="\n"+Source("DirCommandFrames.HC");
  start+="\n"+Source("FileMgrChain.HC");
  start+="\n"+Source("DiskCallers.HC");
  start+="\n"+Source("GrLayoutProbe.HC");
  start+="\n"+Source("GrInitTablesProbe.HC");
  start+="\n"+Source("GrInitReentry.HC");
  start+="\n"+Source("GrInitMenus.HC");
  start+="\n"+Source("DCFrames.HC");
  start+="\n"+Source("DrawCtrlFrames.HC");
  start+="\n"+Source("MenuDrawCalls.HC");
  start+="\n"+Source("InputFrames.HC");
  start+="\n"+Source("ODEFrames.HC");
  start+="\n"+Source("ScreenFrames.HC");
  start+="\n"+Source("HeapReuse.HC");
  start+="\n"+Source("HeapFrames.HC");
  start+="\n"+JobFrames();
  start+="\n"+Source("PopupFrames.HC");
  start+="\n"+Source("WidgetMenus.HC");
  start+="\n"+Source("WidgetFields.HC");
  start+="\n"+Source("WidgetSettings.HC");
  start+="\n"+Source("WidgetSprites.HC");
  start+="\n"+Source("SpriteDocFrames.HC");
  start+="\n"+Source("SpriteResourceFrames.HC");
  start+="\n"+Source("DitherFrames.HC");
  start+="\n"+Source("TaskExitProbe.HC");
  start+="\n"+Source("StaffFrames.HC");
  start+="\n"+Source("SoundTaskFrames.HC");
  start+="\n"+Source("PlaybackFrames.HC");
  start+="\n"+Source("HomeFrames.HC");
  start+="\n"+Source("RegistryFrames.HC");
  start+="\n"+Source("MacroInputFrames.HC");
  start+="\n"+Source("MacroTime.HC");
  start+="\n"+Source("HelpFrames.HC");
  start+="\n"+Source("SortFrames.HC");
  start+="\n"+Source("SortTime.HC");
  start+="\n"+Source("ScanFlagFrames.HC");
  start+="\n"+Source("ControlBytes.HC");
  start+="\n"+Source("HeaderLayout.HC");
  start+="\n"+Source("NativeR9Probe.HC");
  // UtilityFiles already loaded StrUtils. Home normally loads Profiler.
  start+="\n#include \"::/Adam/Opt/Utils/Profiler\"\n";
  start+="\n"+Source("GlobalStorage.HC");
  start+="\n"+Source("CompilerOperands.HC");
  start+="\n"+Source("CompilerBuiltins.HC");
  start+="\n"+Source("LexNumbers.HC");
  start+="\n"+Source("LexHeap.HC");
  start+="\n"+Source("DocTermFrames.HC");
  start+="\n"+Source("EditorFrames.HC");
  start+="\n"+Source("LinkNameFrames.HC");
  start+="\n"+Source("DocEntryLockProbe.HC");
  start+="\n"+Source("WinCastFrames.HC");
  start+="\n"+Source("InitPointers.HC");
  start+="\n"+Source("GrInitTime.HC");
  start+="\n"+Source("GodDictSetup.HC");
  start+="\n"+Source("MapFileErrors.HC");
  start+="\n"+Source("DocLineOutput.HC");
  start+="\n"+Source("DocInputSwitch.HC");
  start+="\n"+Source("DocFileErrors.HC");
  // The stock DVD has the dictionary data. Copy the supplemental source
  // to the scratch RAM disk, including its original bitmap spelling.
  start+="\ndict_file=\"B:/GodDict.HC.Z\";\n";
  start+=StockFile("Home/Supplemental/Sup1Words/GodDict.HC","B:/GodDict.HC.Z");
  const auto launcher=FileRead("Home/Snippets/RunGodDict.HC");
  start+=std::string(launcher.begin(),launcher.end());
  start+="\n"+Source("GodDictProbe.HC");
  start+="\nDirMk(\"B:/Mem\");\n";
  for (const char *name:{"Mem2Meg","UncachedAlloc","UncachedAlias","PageTableEntries"}) {
    const std::string file=std::string(name)+".HC";
    start+=StockFile(("Home/Supplemental/Sup1CodeScraps/Mem/"+file).c_str(),
                     ("B:/Mem/"+file+".Z").c_str());
  }
  start+="\n"+Source("SupplementalMemory.HC");
  start+="\n"+StockFile("Home/Supplemental/Sup1Blog/Paintings1.HC","B:/Paintings1.HC");
  start+="\n"+StockFile("Home/Supplemental/Sup1Blog/Paintings2.HC","B:/Paintings2.HC");
  start+="\n"+Source("PaintingsProbe.HC");
  start+="\n"+StockFile("Home/Supplemental/Sup1CodeScraps/Circuit.HC","B:/Circuit.HC.Z");
  start+=StockFile("Linux/Fixtures/CircuitLayout.HC","B:/CircuitLayout.HC");
  start+="\n"+Source("SupplementalCircuit.HC");
  start+="\n"+StockFile("Home/Supplemental/Sup1CodeScraps/Rezip.HC","B:/Rezip.HC");
  start+="\n"+Source("RezipProbe.HC");
  start+="\nProbeSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  return start;
}

// When a virtual time stamp counter stalls, adjacent reads can differ
// by one even across a complete probe. The compiler sums 96 intervals.
// All the timed batches do far more work than this conservative floor.
struct CClockCheck
{
  std::string issue;

  void Observe(std::string_view name,int64_t ticks)
  {
    if (issue.empty() && ticks<256)
      issue=std::string(name)+" returned "+std::to_string(ticks)+(ticks==1?" tick":" ticks");
  }
};

struct CSamples
{
  std::string_view prefix,label;
  std::array<int64_t,9> ticks{};
  size_t count=0;

  bool Read(std::string_view line,CClockCheck &clock)
  {
    if (!line.starts_with(prefix))
      return false;
    line.remove_prefix(prefix.size());
    auto *end=line.data()+line.size();
    size_t index;
    auto [p,ec]=std::from_chars(line.data(),end,index);
    Check(count<ticks.size() && ec==std::errc{} && p!=end && *p==' ' && index==count,
          "Unexpected timing index");
    int64_t elapsed;
    auto [last,error]=std::from_chars(p+1,end,elapsed);
    Check(error==std::errc{} && last==end,"Invalid timing sample");
    ticks[count++]=elapsed;
    clock.Observe(prefix.substr(0,prefix.size()-1),elapsed);
    return true;
  }

  int64_t Median() const
  {
    Check(count==ticks.size(),"Incomplete timing run");
    auto sorted=ticks;
    std::sort(sorted.begin(),sorted.end());
    return sorted[sorted.size()/2];
  }
};

struct CTimings
{
  bool started=false;
  uint64_t adam=0;
  CClockCheck clock;
  std::array<CSamples,38> samples{{
    {"Print path clocks 0 ","8,192 literal path appends"},
    {"Print path clocks 1 ","8,192 formatted path appends"},
    {"Print path clocks 2 ","256 absolute file names"},
    {"Table clocks ","GrSetUpTables"},
    {"RAM clocks 4096 ","16 FAT32 RAM cycles, 4 KiB"},
    {"RAM clocks 65536 ","16 FAT32 RAM cycles, 64 KiB"},
    {"Macro clocks ","32 conversions of 128 key messages,"},
    {"File clocks ","32 reads of Now,"},
    {"Open clocks RedSea ","32 RedSea replacements and reopens,"},
    {"Open clocks FAT32 ","32 FAT32 replacements and reopens,"},
    {"Image clocks 0 ","256 nested image pairs, cache off,"},
    {"Image clocks 1 ","256 nested image pairs, outer cache on,"},
    {"Lock clocks 0 ","16,384 repeated BlkDevLock calls,"},
    {"Lock clocks 1 ","16,384 repeated DrvLock calls,"},
    {"Lock clocks 2 ","16,384 forwarded BlkDevLock calls,"},
    {"Lock clocks 3 ","16,384 forwarded DrvLock calls,"},
    {"Lock clocks 4 ","16,384 unowned drive and device unlock pairs,"},
    {"Segment clocks 0 ","64 Size lookups,"},
    {"Segment clocks 1 ","64 FF lookups,"},
    {"Segment clocks 2 ","64 formatted Size pointers,"},
    {"Segment clocks 3 ","64 formatted FF pointers,"},
    {"AC clocks ","65,536 AutoComplete words"},
    {"Heap clocks ","100,000 heap pairs"},
    {"Sort clocks 0 ","8,192 QSortI64 values"},
    {"Sort clocks 1 ","8,192 eight-byte QSort records"},
    {"Sort clocks 2 ","8,192 four-byte QSort records"},
    {"Sort clocks 3 ","8,192 seven-byte QSort records"},
    {"Sort clocks 4 ","8,192 QSortI64 values with assembly comparator"},
    {"Sort clocks 5 ","8,192 eight-byte QSort records with assembly comparator"},
    {"Sort clocks 6 ","8,192 sixteen-byte QSort records"},
    {"Compiler clocks ","96 HolyC functions"},
    {"Lex clocks ","4,096 numeric tokens"},
    {"Line clocks ","512 DocPutLine calls"},
    {"Editor clocks 0 ","512 numeric field updates"},
    {"Editor clocks 1 ","256 list field updates"},
    {"Editor clocks 2 ","8 editor open and cancel cycles"},
    {"Editor clocks 3 ","16,384 dependent x87 multiply and add pairs"},
    {"Editor clocks 4 ","4,096 numeric field scans"}
  }};

  void Read(std::string_view line,std::string_view startup)
  {
    if (line.starts_with(startup)) {
      line.remove_prefix(startup.size());
      auto *end=line.data()+line.size();
      auto [p,ec]=std::from_chars(line.data(),end,adam,16);
      Check(!started && ec==std::errc{} && p==end,"Invalid MakeAdam timing");
      started=true;
      clock.Observe("MakeAdam",static_cast<int64_t>(adam));
    } else
      for (auto &sample:samples)
        if (sample.Read(line,clock))
          break;
  }

  void Finish() const
  {
    Check(started,"Missing MakeAdam timing");
    for (const auto &sample:samples)
      if (sample.count!=sample.ticks.size())
        throw std::runtime_error("Incomplete samples for "+std::string(sample.prefix));
  }
};

static bool PrintTimes(const CTimings &reference,const CTimings &native)
{
  if (!reference.clock.issue.empty() || !native.clock.issue.empty()) {
    if (!reference.clock.issue.empty())
      std::cerr<<"TempleOS "<<reference.clock.issue<<'\n';
    if (!native.clock.issue.empty())
      std::cerr<<"UnholyOS "<<native.clock.issue<<'\n';
    std::cerr<<"Skipped timing comparison. Run one guest at a time in a new directory.\n";
    return false;
  }
  std::cout<<"MakeAdam ticks, TempleOS "<<reference.adam<<", UnholyOS "<<native.adam<<'\n';
  for (size_t i=0;i<reference.samples.size();i++) {
    const auto &a=reference.samples[i],&b=native.samples[i];
    std::cout<<a.label<<" median ticks, TempleOS "<<a.Median()<<", UnholyOS "<<b.Median()<<'\n';
  }
  return true;
}

// Workstation can flush the serial file between two writes on the
// same line. Wait for the line ending before asking vmrun to stop.
static bool Finished(std::istream &in)
{
  for (std::string line;std::getline(in,line);) {
    if (in.eof()) return false;
    if (line.ends_with('\r')) line.pop_back();
    if (line.starts_with("Legacy archives ") && line.ends_with(" DONE"))
      return true;
  }
  return false;
}

static void WaitForDoc(const fs::path &path)
{
  using namespace std::chrono_literals;
  const auto deadline=std::chrono::steady_clock::now()+3min;
  uintmax_t previous=0;
  do {
    std::error_code error;
    auto size=fs::file_size(path,error);
    if (!error && size!=previous) {
      std::ifstream file(path);
      if (file) {
        if (Finished(file)) return;
        if (file.eof()) previous=size;
      }
    }
    std::this_thread::sleep_for(200ms);
  } while (std::chrono::steady_clock::now()<deadline);
  throw std::runtime_error("Missing final archive result in "+path.string());
}

static void TestTimings()
{
  std::istringstream partial("legacy\nLegacy archives 7FF DONE");
  std::istringstream complete("legacy\nLegacy archives 7FF DONE\r\n");
  std::istringstream failed("Legacy archives 77F DONE\n");
  Check(!Finished(partial) && Finished(complete) && Finished(failed),
        "Wrong serial completion marker");
  constexpr auto startup="MakeAdam 0x";
  auto reject=[](auto test) {
    try {
      test();
    } catch (const std::runtime_error &) {
      return;
    }
    throw std::runtime_error("Accepted a malformed timing record");
  };
  CTimings time;
  reject([&]{ time.Finish(); });
  reject([&]{ time.Read("MakeAdam 0xF020zz",startup); });
  time.Read("MakeAdam 0xF020",startup);
  reject([&]{ time.Read("MakeAdam 0xF020",startup); });
  reject([&]{ time.Finish(); });
  reject([&]{ time.Read("Heap clocks 1 1200",startup); });
  reject([&]{ time.Read("Heap clocks 0 1200x",startup); });
  reject([&]{ time.Read("Sort clocks 0 1 1200",startup); });
  reject([&]{ time.Read("Sort clocks 0 0 1200x",startup); });
  for (auto &sample:time.samples) {
    for (int i=0;i<9;i++)
      time.Read(std::string(sample.prefix)+std::to_string(i)+" "+std::to_string(6000-i),startup);
    Check(sample.Median()==5996,"Wrong timing median");
  }
  time.Finish();
  Check(time.adam==0xF020 && time.clock.issue.empty(),"Rejected a complete timing run");
  reject([&]{ time.Read("Heap clocks 9 1200",startup); });
  reject([&]{ time.Read("Sort clocks 3 9 1200",startup); });
  reject([&]{ time.Read("Sort clocks 4 9 1200",startup); });
  reject([&]{ time.Read("Sort clocks 6 9 1200",startup); });
  for (const char *line:{"MakeAdam 0x56","Heap clocks 0 1","Line clocks 0 0",
                         "Compiler clocks 0 96","RAM clocks 4096 0 -5","Sort clocks 2 0 1"}) {
    CTimings stalled;
    stalled.Read(line,startup);
    Check(!stalled.clock.issue.empty(),"Accepted a stalled counter");
  }
  CTimings mixed;
  for (int i=0;i<9;i++)
    mixed.Read("Heap clocks "+std::to_string(i)+(i==7?" 1":" 6000"),startup);
  Check(!mixed.clock.issue.empty(),"Median hid a stalled interval");
  std::cout<<"Checked sample order, medians and stalled Workstation counters\n";
}

static bool StreamException(std::string_view line)
{
  // The fourth address is the statement generated by ExeCmdLine.
  for (std::string_view field:{"Except:StrPrint:&StrPrintJoin+0x",":&StreamPrint+0x",
                               ":&StreamContextCall+0x",":",":&ExeCmdLine+0x",
                               ":PrsStreamBlk+0x"}) {
    if (!line.starts_with(field))
      return false;
    line.remove_prefix(field.size());
    uint64_t value;
    const auto [end,ec]=std::from_chars(line.data(),line.data()+line.size(),value,16);
    if (ec!=std::errc{} || !value)
      return false;
    line.remove_prefix(end-line.data());
  }
  return line.empty();
}

static CTimings CheckResults(const fs::path &path,bool native)
{
  std::ifstream input(path);
  Check(bool(input),"Missing Workstation serial log");
  std::string line;
  struct CResult { std::string_view prefix,expected; };
  const CResult results[]{
      {"Local spawn ","FF DONE"},{"Spawn callers ","7 1 DONE"},
      {"Task links ","FF DONE"},{"Control callers ","7FF DONE"},
      {"Control divide ","F DONE"},{"TSS allocation ","F F FF 0 DONE"},
      {"Exit hook ","F DONE"},{"Focus exit ","FF DONE"},
      {"Adam definitions ","FF DONE"},
      {"Adam picker ","FF DONE"},
      {"Task types ","1FF FF 10 18 1F DONE"},{"Doc execution ","7FFFF DONE"},
      {"Command frames ","1FFF DONE"},{"Command targets ","FF FF FF FF F F F F F F DONE"},
      {"Command heap frames ","7F 7F DONE"},
      {"Cmp heap frames ","1FF 1FF 1F 1F 1F 1F DONE"},{"Option queue ","FFF 7F 3F DONE"},
      {"Fix heap frames ","7F DONE"},
      {"Stream callers ","7FFFFF DONE"},
      {"Initializer callers ","7FFFFFFFFF DONE"},
      {"Embedded callers ","3FFFFFFFF DONE"},{"Lex throw ","1FFF 7 DONE"},
      {"Assembler frames ","7FFFFFFF DONE"},
      {"Relocation callers ","3FF 1FF DONE"},
      {"Doc output frames ","7FFFFFFFFFFFFFFF FF FF FFFFFF DONE"},
      {"Sprite writer ","1FF DONE"},
      {"Key device frames ","FFFFFFFFFFF FFFF 3F DONE"},{"Training frames ","7F 0 DONE"},
      {"Prompt input ","3FFF FF 7FFF 3FF DONE"},
      {"Widget links ","FFFFFF DONE"},
      {"Define links ","2FF 0 3F DONE"},
      {"Hash frames ","1FFF DONE"},
      {"Try frames ","3 FFF FFF FF DONE"},
      {"Stream context ","3FFFFFFFFFF DONE"},
      {"Startup stream jobs ","6 DONE"},
      {"Print frames ","96 96 96 19 8 DONE"},
      {"Print paths ","FFFF DONE"},
      {"Define heap ","FF DONE"},
      {"Scan callers ","3FFFFFFFFFF 3FFFFFFFFFF 3FFFFFFFFFF 1F DONE"},
      {"StreamDoc ","42 1 DONE"},
      {"Directory path errors ","FF DONE"},{"Empty document macros ","1FF DONE"},
      {"Entry frames ","FF FF DONE"},{"Doc actions ","7FF 7FF 7FF 7FF DONE"},
      {"Doc load state ","3F DONE"},{"File error state ","3FF DONE"},
      {"Resident spellings ","FF DONE"},
      {"Resident frames ","FFFFF DONE"},
      {"Cache frames ","7F DONE"},
      {"RAM disk lifetime ","F DONE"},{"RAM disk resets ","FFFF FFFF DONE"},
      {"Format frames ","7F 7F DONE"},
      {"Image mount errors ","FFFF DONE"},
      {"Mount frames ","3FFF DONE"},{"Hex callers ","FFFFF DONE"},
      {"Drive maps ","1FFFFF DONE"},{"Disk frames ","FFF FFF DONE"},
      {"Drive aliases ","3FFF DONE"},{"Image transfers ","FFFFFFFFFFFF DONE"},
      {"Image read edges ","FFFFFF DONE"},{"Image reset ","1FFF DONE"},
      {"Image errors ","7FFFFF FFFF DONE"},{"Image timing ","1 DONE"},
      {"Lock timing ","1 DONE"},
      {"Segment calls ","3FF DONE"},{"Segment fields ","3FF DONE"},{"Segment timing ","1 DONE"},
      {"UAsm frames ","7F DONE"},
      {"Ui source ","3FF DONE"},
      {"Ui address ","1F 9288BAEDEFD321B1 A2EF67AC86E3DDF5 713BD8913DFF1DC1 DONE"},
      {"Optical image ","3FFFFF DONE"},
      {"FAT32 RAM ","FFFF FFFF DONE"},{"Open failures ","1FFF 1FFF 3F 3F DONE"},
      {"Stream buffer ","FFFFFFFF FFFFFFFF DONE"},
      {"Stream calls ","FFFFF FFFFF FFFFF FFFFF 3FFF DONE"},
      {"Stream recovery ","1FFFFFFFFFFF 1FFFFFFFFFFF 1FFFFFFFFFFF DONE"},
      {"Open calls ","FFFFFFFFFFFF DDFFBFDDFFBF DDFFBFDDFFBF 1D03901D0390 FF7F DONE"},
      {"FAT calls ","FFFC33CF FFFC33CF FFFFFFFF FFFFFFFF DONE"},
      {"Init calls ","FFFFFFFFFF FFFFFFFFFF FFFFFFFFFF FFFFFFFFFF DONE"},
      {"Drive delete ","3FFFF 3FFFF 3FFFF 3FFFF DONE"},
      {"Drive commands ","3FFFFFFFFFFF FF FFFFFFFF F DONE"},
      {"Directory lookup ","FFFFFFFFFFF FFFFFFFFFFF FFFFFFFFFFF FFFFFFFFFFF"},
      {"Lookup calls ","FFFFFFFFFFF FFFFFFFFFFF 3F 3F DONE"},
      {"Lookup frames ","3FFFF 3FFFF FF DONE"},
      {"Write frames ","1F 1F"},{"Directory frames ","1FF 1FF DONE"},
      {"Directory listing ","7FFFF 7FFFF 7FFFF 7FFFF DONE"},
      {"Directory cleanup ","7F 7F DONE"},
      {"Path frames ","7FFFFF DONE"},
      {"Color frames ","FF DONE"},
      {"Path lookup ","7FFF 7FFF 7FFF FFF FFF DONE"},
      {"Whole file full ","FFFFFFFF FFFFFFFF DONE"},
      {"Whole calls ","7FFFFFFF 7FFFFFFF 7FFFFFFF 7FFFFFFF 7FFFFFFF 7FFFFFFF DONE"},
      {"Tree calls ","FFFFFFFFFFFFFFFF FFFFFFFFFFFFFFFF FFF DONE"},
      {"Delete calls ","FFFFFFFFFFFF FFFFFFFFFFFF DONE"},
      {"Copy failure ","1FF DONE"},
      {"Whole reads ","3FFFFFFFFFFF 3FFFFFFFFFFF 3FFFFFFFFFFF 3FFFFFFFFFFF"},
      {"Read frames ","3FFFFFFFFFFF 3FFFFFFFFFFF 3F 3F DONE"},
      {"Directory walk ","7FFFFFFFFFFFF 7FFFFFFFFFFFF 7FFFFFFFFFFFF 7FFFFFFFFFFFF"},
      {"Walk frames ","7FFFFFFFFFFFF 7FFFFFFFFFFFF DONE"},
      {"Directory writes ","FFFFFFFFF FFFFFFFFF FFFFFFFFF FFFFFFFFF"},
      {"Make frames ","FFFFFFFFF FFFFFFFFF FFFFFFFFF FFFFFFFFF"},
      {"Short writes ","FF FF"},
      {"Large counts ","7 7 DONE"},
      {"File link frames ","FF DONE"},
      {"Doc file calls ","3FFFFFFFF 3FFFFFFFF 3FFFFFFFF DONE"},
      {"Find storage ","FFF FFF FFF DONE"},
      {"Doc skip run ","3F DONE"},
      {"Window spans ","FFFFF FFFFF FFFFF FFFFF 3FF DONE"},
      {"Span dither ","FFFF DONE"},
      {"Packed bitmaps ","FFFF 1F DONE"},
      {"Line state ","FFFFFFFFFFFFFFF DONE"},
      {"Raw sectors ","7FF 1FFF FFF FFF DONE"},
      {"Private FAT ","3FFFF FF DONE"},
      {"RAM write retries ","FFF FFF FFF DONE"},{"FAT32 timing ","DONE"},
      {"AC scan errors ","FFFF F DONE"},{"AC word frames ","1FFFF DONE"},
      {"AC timing ","DONE"},
      {"AC large 0 ","65537 A6A3667174FB61B4 DONE"},
      {"AC large 1 ","65537 EEB10E464D4F8F5C DONE"},
      {"AC queue ","3F DONE"},{"Frame dates ","3FFFFFFF DONE"},
      {"Supplemental frames ","3FFFFFFF DONE"},{"Media read errors ","FFFF DONE"},
      {"Dictionary errors ","7 DONE"},{"PCI reports ","3FF DONE"},
      {"Read callers ","FFFF DONE"},
      {"Loader frames ","7F 7F 7 7 7 DONE"},
      {"Statement heap frames ","FF DONE"},
      {"Private images ","FFFFFFFFF FFFFFFFFF 2FF DONE"},
      {"ISO commands ","FFFFFF 1FFFF 1FFFF F DONE"},
      {"ISO layout ","1FFFFFFFF 1FFFFFFFF F 1 1FF DONE"},
      {"ISO copy ","1F 148 DONE"},
      {"ISO sectors ","3F 3F DONE"},
      {"Format progress ","FFFFFF DONE"},
      {"Boot readers ","7F 7F 3 3 DONE"},
      {"Boot writes ","3FF 3FF DONE"},{"Kernel choices ","FFFF DONE"},
      {"Boot calculations ","FFF DONE"},{"Boot casts ","FFFF DONE"},
      {"Boot layouts ","1FFF DONE"},
      {"Boot numbers ","FF DONE"},{"Key targets ","3F FF 84 DONE"},
      {"DVD window ","FFFFF DONE"},{"DVD reader ","F F 3 DONE"},
      {"DVD transfers ","3FFFF 1FFF DONE"},{"DVD heap ","3FFF DONE"},
      {"ATA polling ","FFF DONE"},
      {"ATA slots ","FF 1F 3F 1 DONE"},
      {"Drive replacement ","3F 1F F 1F DONE"},
      {"Optical setup ","F 3F 3F 3F 3F 1F DONE"},
      {"Optical blocks ","FFFFFFFF FF DONE"},
      {"Utility files ","3FFFFFFFF 1FFF DONE"},
      {"Flag callers ","3FFFFFFFFFFFFF 3FFFFFFFFFFFFF 3FFFFFFFFFFFFF 7FFFFFFF DONE"},
      {"Drive callers ","FFFFFF FFFFFF FFFFFF DONE"},
      {"Flag names ","FFFF DONE"},
      {"Tree file errors ","FFFFFFFF DONE"},
      {"Directory callers ","7FF 7FF DONE"},
      {"Tree frames ","7FF DONE"},
      {"Directory releases ","17733 DONE"},
      {"File manager chain ","F DONE"},
      {"Disk callers ","F F 1 0 35 81C74348EDAA081B DONE"},
      {"Layout text ","4F601E2BD9098385 E28A2741A13B68F5"},
      {"Layout pan ","1DEBE63AD54F378E 206EF33A5E523F"},
      {"Layout live ","95FB2A3140610582"},
      {"Layout zoom ","3AD174853FD39018 3B18B04AD5378731"},
      {"Layout map ","8E489928DF5AEDE1 DB451EFCEBF54876 DONE"},
      {"Graphics tables ","3FF DONE"},{"Graphics reentry ","7F DONE"},
      {"Sprite menus ","FF FF 3 DONE"},
      {"DC frames ","3FF DONE"},{"DC copy frames ","3F DONE"},
      {"Draw controls ","7FF DONE"},{"Menu draw ","1FFF DONE"},
      {"Input frames ","3FF 3FFF DONE"},{"ODE frames ","1FFFF DONE"},
      {"Screen frames ","7F DONE"},{"Heap reuse ","7F FF DONE"},
      {"Heap frames ","7FFF DONE"},{"Job frames ","FFFFFFFFFFFFFFF DONE"},
      {"Popup frames ","3FFF 7F DONE"},
      {"Widget menus ","1FFFFF DONE"},
      {"Widget fields ","7FFFFF DONE"},
      {"Widget settings ","FFFFFF DONE"},
      {"Widget sprites ","7FFF DONE"},
      {"Sprite document ","FF DONE"},
      {"Edit sprites ","FFFF DONE"},
      {"Dither frames ","1FFF DONE"},
      {"Exit frames ","1FF DONE"},
      {"Staff frames ","FF DONE"},
      {"Sound frames ","F F 3F 3F DONE"},
      {"Playback frames ","FF DONE"},
      {"Home frames ","33F 3FF DONE"},
      {"Registry frames ","1FFFFF DONE"},
      {"Macro input frames ","1F DONE"},
      {"Help frames ","7F DONE"},
      {"Sort frames ","7FFFFFFF 3 1FFFF 1FFFF DONE"},
      {"Sort timing ","DONE"},
      {"Scan flag frames ","3FF DONE"},
      {"Control bytes ","FF DONE"},
      {"Header layout ","FFF DONE"},
      {"Native R9 ","FF DONE"},
      {"Global storage ","FFFF DONE"},
      {"JIT code ","9011 9445DB69E7815839 C0F3BBB07739FE41 DONE"},
      {"JIT values ","90903FD1C5E55503 1 DONE"},
      {"Intrinsic types 0 ","FFFFFFFFFFFFFFF FFFFFFFFFFFFFFF"},
      {"Intrinsic aliases 0 ","60 FFFFFFFFFFFFFFF"},
      {"Intrinsic bytes 0 ","1439 5F5B1BCFF8EA2EFD 92EA9052FE15FA39 DONE"},
      {"Intrinsic types 1 ","FFFFFFFFFFFFFFF FFFFFFFFFFFFFFF"},
      {"Intrinsic aliases 1 ","60 FFFFFFFFFFFFFFF"},
      {"Intrinsic bytes 1 ","1218 66F3222DC8ED1514 4F50E5F1F77D9879 DONE"},
      {"Lex numbers ","2361128BD1424001 1 3F FF FFF DONE"},
      {"Lex heap ","7F 3FF DONE"},{"Terminal frames ","FF FF DONE"},
      {"Form scan ","FFF DONE"},
      {"Editor frames ","FF FF FF 3FFF 7F 3F 3F 3F 3F 1F FF F 7FFF 7 FFFFF 44 F DONE"},
      {"Link calls ","7FF DONE"},{"Entry locks ","7 DONE"},
      {"Win capture ","1FFF 1 DONE"},
      {"Init pointers ","F F DONE"},
      {"Graphics timing ",native ? "1 1 DONE" : "0 1 DONE"},
      {"Map writer ","195 94CCB0AF9D9C8EA1 767244 DONE"},
      {"Line output ","3F 4608 4608 589824 DONE"},
      {"Input switch ","7F DONE"},
      {"Doc file errors ","1FF 7F F FFFF DONE"},
      {"        Dictionary aliases ","F DONE"},{"        Dictionary words ","BAD8B1C4DED5BE8B DONE"},
      {"Supplemental memory ","FF F DONE"},{"Equal paintings ","3F DONE"},
      {"Paintings ","FF DONE"},
      {"Circuit layout ","FFF 1 DONE"},
      {"Legacy archives ","7FF DONE"}};
  CTimings timings;
  unsigned cached=0,uncached=0,bad_volume=0,bad_extent=0,short_images=0;
  unsigned dvd_reads=0,dvd_writes=0,stream_callers=0;
  size_t next=0;
  const std::string_view startup=native ? "UnholyOS: MakeAdam ticks 0x" :
                                          "TempleOS: MakeAdam ticks 0x";

  bool native_setup=false,private_maps=false,private_stack=false,index_edits=false;
  while (std::getline(input,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    timings.Read(line,startup);
    if (line=="UnholyOS: native graphics setup 0x0000000000000001")
      native_setup=true;
    if (line=="Private source maps 3F 3F 1 DONE")
      private_maps=true;
    if (line=="Source index edits 3FFF FFF DONE")
      index_edits=true;
    if (line.starts_with("Except:Compress:FileReadGuestCpp+0x") &&
        line.find(":ACScanFilesCpp+0x")!=line.npos &&
        line.find(":ACScanFilesHC+0x000A:CallHolyC1+0x0010:")!=line.npos)
      private_stack=true;

    if (StreamException(line))
      stream_callers++;
    if (line.starts_with("Except:BlkDev:&DVDImageRead+0x") &&
        line.find(":&DVDTransferError+0x004A:")!=line.npos) dvd_reads++;
    if (line.starts_with("Except:BlkDev:&DVDImageWrite+0x") &&
        line.find(":&DVDTransferError+0x0038:")!=line.npos) dvd_writes++;
    if (line.find("Cached Cycles:")!=line.npos) cached++;
    if (line.find("Uncached Cycles:")!=line.npos) uncached++;
    if (line.starts_with("Except:Drv:") && line.find(":&ShortImage+")!=line.npos &&
        line.find(":&MountFile+")!=line.npos) short_images++;
    if (line.starts_with("BlkDevInit &BlkDevAdd &MountFile &ImageMountErrors ")) {
      if (line.ends_with("Not RedSea")) bad_volume++;
      if (line.ends_with("Not Contiguous.  Move file to filename.ISO.C.")) bad_extent++;
    }
    for (const auto &result:results)
      if (line.starts_with(result.prefix)) {
        if (next==std::size(results))
          throw std::runtime_error("Extra probe output in "+path.string()+"\n"+line);
        const auto &want=results[next];
        if (result.prefix!=want.prefix ||
            std::string_view(line).substr(result.prefix.size())!=want.expected)
          throw std::runtime_error("Unexpected probe output in "+path.string()+
                                   "\nExpected "+std::string(want.prefix)+std::string(want.expected)+
                                   "\nObserved "+line);
        next++;
        break;
      }
  }
  Check(input.eof() && next==std::size(results),"Incomplete VMware probe output");
  Check(stream_callers==6,"Wrong StreamPrint exception callers");
  Check(dvd_reads==1 && dvd_writes==1,"Wrong DVD image caller in exception log");
  Check(short_images==3 && bad_volume==2 && bad_extent==1,"Wrong image mount diagnostics");
  Check(native_setup==native,"Unexpected graphics startup path");
  Check(private_maps==native,"Private kernel and compiler lines did not resolve");
  Check(index_edits==native,"Edited source index returned the wrong file or line");
  Check(private_stack==native,"FileRead exception named the wrong stack frames");
  Check(cached==4 && uncached==4,"Incomplete supplemental memory timings");
  timings.Finish();
  return timings;
}

// Leave room for the optical test image in the stock nine-sector bitmap.
static std::string PackedStartup()
{
  const auto start=Startup();
  std::string packed(start.size()+ARC_WRITE_OVERHEAD,'\0'),check(start.size(),'\0');
  CArcEncodeCtrl encode{};
  CArcDecodeCtrl decode{};
  auto *dst=reinterpret_cast<uint8_t *>(packed.data());
  const auto n=ArcCompressBuf(reinterpret_cast<const uint8_t *>(start.data()),start.size(),
                              dst,packed.size(),encode);
  Check(n && ArcExpandBuf(dst,n,reinterpret_cast<uint8_t *>(check.data()),check.size(),&decode)
        && check==start,"StartOS.HC.Z did not round-trip");
  packed.resize(n);
  return packed;
}

int main(int argc,char **argv)
try {
  const std::string_view mode=argc>=2?argv[1]:"";
  if (mode=="test" && argc==2)
    TestTimings();
  else if (mode=="job-frames" && argc==2)
    std::cout<<JobFrames();
  else if (mode=="wait" && argc==3)
    WaitForDoc(argv[2]);
  else if (mode=="pair" && argc==6) {
    const fs::path dir=argv[5];
    auto image=FileRead(argv[3]);
    Check(!image.empty(),"Missing optical test image");
    Check(fs::create_directories(dir),"Choose a new VMWARE_DIR for a paired run");
    PrepareStockDVD(argv[2],dir/"stock.iso",PackedStartup(),image,true);
    fs::copy_file(argv[4],dir/"rewrite.iso");
  } else if (mode=="prepare" && argc==5) {
    auto image=FileRead(argv[4]);
    Check(!image.empty(),"Missing optical test image");
    PrepareStockDVD(argv[2],argv[3],PackedStartup(),image,true);
  } else if (argc==4 && (mode=="compare" || mode=="times")) {
    auto reference=CheckResults(argv[2],false);
    auto native=CheckResults(argv[3],true);
    bool timed=PrintTimes(reference,native);
    std::cout<<"Both guests matched the document, storage, graphics, memory, compiler and dictionary checks\n";
    if (!timed && mode=="times")
      return 1;
  } else
    throw std::runtime_error("TestVMwareDoc prepare stock.iso new.iso image.iso | "
                             "pair stock.iso image.iso native.iso dir | wait serial.log | "
                             "compare or times stock.log native.log | job-frames | test");
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
