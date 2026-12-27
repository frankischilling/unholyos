#include "VMwareProbe.hpp"
#include "ReferenceStorage.hpp"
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
  start+="\n"+Source("AdamOrder.HC");
  start+="\n"+Source("DirectoryPathErrorProbe.HC");
  start+="\n"+Source("DocEmptyMacroProbe.HC");
  start+="\n"+ReferenceStorageSource("doc-load-state");
  start+="\n"+Source("FileErrorStateProbe.HC");
  start+="\n"+Source("ResidentFallback.HC");
  start+="\n"+Source("RamDiskLifetime.HC");
  start+="\n"+Source("RamDiskReset.HC");
  start+="\n"+Source("ImageMountErrors.HC");
  start+="\n"+Source("DriveAliases.HC");
  start+="\n"+Source("ImageTransfers.HC");
  start+="\n"+Source("ImageTransferTime.HC");
  start+="\n"+Source("OpticalImageProbe.HC");
  start+="\n"+Source("Fat32RAM.HC");
  start+="\n"+Source("StreamOpenErrors.HC");
  start+="\n"+Source("StreamBuffer.HC");
  start+="\n"+Source("WholeFileFull.HC");
  start+="\n"+Source("RawSectorState.HC");
  start+="\n"+Source("RAMWriteRetry.HC");
  start+="\n"+Source("Fat32Time.HC");
  start+="\n"+Source("ACScanErrors.HC");
  start+="\n"+Source("ACScanTime.HC");
  start+="\n"+Source("ACLargeScan.HC");
  start+="\n"+Source("ACQueueProbe.HC");
  // The stock DVD omits this optional utility. Compile Terry A. Davis's
  // original source before exercising the same calls on both systems.
  start+="\n"+Source("DocLinkSources/Adam/Opt/Utils/FileBMP.HC");
  start+="\n"+Source("MediaReadErrors.HC");
  start+="\n"+ReferenceStorageSource("dictionary-errors");
  start+="\n"+Source("PCIReportErrors.HC");
  start+="\n"+Source("FileReadCallers.HC");
  start+="\n#include \"::/Adam/Opt/Boot/MakeBoot\"\nCd(\"T:/\");;\n";
  start+="\n"+Source("BootRead.HC");
  start+="\n"+Source("BootWrite.HC");
  start+="\n"+ReferenceStorageSource("kernel-choices");
  start+="\n"+Source("KCfgSizes.HC");
  start+="\n"+Source("KCfgCasts.HC");
  start+="\n"+Source("KCfgLayouts.HC");
  start+="\n"+Source("KCfgNumbers.HC");
  start+="\n"+Source("KeyMapTargets.HC");
  start+="\n"+Source("DVDWindow.HC");
  start+="\n"+Source("DVDTransferErrors.HC");
  start+="\n"+Source("ATAPoll.HC");
  start+="\n"+Source("ATAMountSlots.HC");
  start+="\n"+Source("DriveReplacement.HC");
  start+="\n"+Source("OpticalSetup.HC");
  start+="\n"+Source("OpticalBlocks.HC");
  start+="\n"+ReferenceStorageSource("utility-files");
  start+="\n"+Source("DocTreeErrors.HC");
  start+="\n"+Source("DirectoryCallers.HC");
  start+="\n"+Source("GrLayoutProbe.HC");
  start+="\n"+Source("GrInitTablesProbe.HC");
  start+="\n"+Source("GrInitReentry.HC");
  start+="\n"+Source("GrInitMenus.HC");
  start+="\n"+Source("HeapReuse.HC");
  start+="\n"+Source("HeaderLayout.HC");
  start+="\n"+Source("NativeR9Probe.HC");
  // UtilityFiles already loaded StrUtils. Home normally loads Profiler.
  start+="\n#include \"::/Adam/Opt/Utils/Profiler\"\n";
  start+="\n"+Source("GlobalStorage.HC");
  start+="\n"+Source("CompilerOperands.HC");
  start+="\n"+Source("LexNumbers.HC");
  start+="\n"+Source("GrInitTime.HC");
  start+="\n"+Source("GodDictSetup.HC");
  start+="\n"+Source("MapFileErrors.HC");
  start+="\n"+Source("DocLineOutput.HC");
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
  start+="\n"+StockFile("Home/Supplemental/Sup1CodeScraps/Rezip.HC","B:/Rezip.HC");
  start+="\n"+Source("RezipProbe.HC");
  start+="\nProbeSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  return start;
}

struct CSamples
{
  std::array<uint64_t,9> ticks{};
  size_t count=0;

  void Read(const std::string &line,std::string_view prefix)
  {
    if (!line.starts_with(prefix)) return;
    std::istringstream sample(line.substr(prefix.size()));
    size_t index;
    std::string extra;
    Check(count<ticks.size() && (sample>>index>>ticks[count]) && index==count &&
          ticks[count] && !(sample>>extra),"Unexpected timing sample");
    count++;
  }

  uint64_t Median()
  {
    Check(count==ticks.size(),"Incomplete timing run");
    std::sort(ticks.begin(),ticks.end());
    return ticks[ticks.size()/2];
  }
};

struct CTimings
{
  uint64_t adam,tables,small,large,words,heap,compiler,numbers,lines,redsea,fat;
  uint64_t uncached_image,cached_image;
};

static CTimings CheckResults(const fs::path &path,bool native)
{
  std::ifstream input(path);
  Check(bool(input),"Missing Workstation serial log");
  std::string line;
  struct CResult { std::string_view prefix,expected; };
  const CResult results[]{
      {"Local spawn ","FF DONE"},{"Spawn callers ","7 1 DONE"},{"Adam definitions ","FF DONE"},
      {"Directory path errors ","FF DONE"},{"Empty document macros ","1FF DONE"},
      {"Doc load state ","3F DONE"},{"File error state ","3FF DONE"},
      {"Resident spellings ","FF DONE"},
      {"RAM disk lifetime ","F DONE"},{"RAM disk resets ","FFFF FFFF DONE"},
      {"Image mount errors ","FFF DONE"},
      {"Drive aliases ","3FFF DONE"},{"Image transfers ","FFFFFFFFFFFF DONE"},
      {"Image timing ","1 DONE"},
      {"Optical image ","3FFFFF DONE"},
      {"FAT32 RAM ","FFFF FFFF DONE"},{"Open failures ","1FFF 1FFF 3F 3F DONE"},
      {"Stream buffer ","FFFFFFFF FFFFFFFF DONE"},
      {"Whole file full ","FFFFFFFF FFFFFFFF DONE"},
      {"Raw sectors ","7FF 1FFF FFF FFF DONE"},
      {"RAM write retries ","FFF FFF FFF DONE"},{"FAT32 timing ","DONE"},
      {"AC scan errors ","FFFF F DONE"},{"AC timing ","DONE"},
      {"AC large 0 ","65537 A6A3667174FB61B4 DONE"},
      {"AC large 1 ","65537 EEB10E464D4F8F5C DONE"},
      {"AC queue ","3F DONE"},{"Media read errors ","FFFF DONE"},
      {"Dictionary errors ","7 DONE"},{"PCI reports ","3FF DONE"},
      {"Read callers ","FFFF DONE"},{"Boot readers ","7F 7F 3 3 DONE"},
      {"Boot writes ","3FF 3FF DONE"},{"Kernel choices ","FFFF DONE"},
      {"Boot calculations ","FFF DONE"},{"Boot casts ","FFFF DONE"},
      {"Boot layouts ","1FFF DONE"},
      {"Boot numbers ","FF DONE"},{"Key targets ","3F FF 84 DONE"},
      {"DVD window ","FFFFF DONE"},{"DVD transfers ","3FFFF 1FFF DONE"},
      {"ATA polling ","FFF DONE"},
      {"ATA slots ","FF 1F 3F 1 DONE"},
      {"Drive replacement ","3F 1F F 1F DONE"},
      {"Optical setup ","F 3F 3F 3F 3F 1F DONE"},
      {"Optical blocks ","FFFFFFFF FF DONE"},
      {"Utility files ","3FFFFFFFF 1FFF DONE"},{"Tree file errors ","FFFFFFFF DONE"},
      {"Directory callers ","7FF 7FF DONE"},
      {"Layout text ","4F601E2BD9098385 E28A2741A13B68F5"},
      {"Layout pan ","1DEBE63AD54F378E 206EF33A5E523F"},
      {"Layout live ","95FB2A3140610582"},
      {"Layout zoom ","3AD174853FD39018 3B18B04AD5378731"},
      {"Layout map ","8E489928DF5AEDE1 DB451EFCEBF54876 DONE"},
      {"Graphics tables ","3FF DONE"},{"Graphics reentry ","7F DONE"},
      {"Sprite menus ","FF FF 3 DONE"},
      {"Heap reuse ","7F FF DONE"},
      {"Header layout ","FFF DONE"},
      {"Native R9 ","FF DONE"},
      {"Global storage ","FFFF DONE"},
      {"JIT code ","9011 9445DB69E7815839 C0F3BBB07739FE41 DONE"},
      {"JIT values ","90903FD1C5E55503 1 DONE"},
      {"Lex numbers ","2361128BD1424001 1 3F FF DONE"},
      {"Graphics timing ",native ? "1 1 DONE" : "0 1 DONE"},
      {"Map writer ","195 94CCB0AF9D9C8EA1 767244 DONE"},
      {"Line output ","3F 4608 4608 589824 DONE"},
      {"Doc file errors ","1FF 7F F FFFF DONE"},
      {"        Dictionary aliases ","F DONE"},{"        Dictionary words ","BAD8B1C4DED5BE8B DONE"},
      {"Supplemental memory ","FF F DONE"},{"Paintings ","FF DONE"},
      {"Legacy archives ","7FF DONE"}};
  CSamples tables,small,large,words,heap,compiler,numbers,lines,redsea,fat;
  CSamples uncached_image,cached_image;
  unsigned cached=0,uncached=0,bad_volume=0,bad_extent=0,short_images=0;
  unsigned dvd_reads=0,dvd_writes=0;
  size_t next=0;
  const std::string_view startup=native ? "UnholyOS: MakeAdam ticks 0x" :
                                          "TempleOS: MakeAdam ticks 0x";
  uint64_t adam=0;
  bool native_setup=false,private_maps=false,private_stack=false;
  while (std::getline(input,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    if (line.starts_with(startup)) {
      std::istringstream sample(line.substr(startup.size()));
      std::string extra;
      Check(!adam && (sample>>std::hex>>adam) && adam && !(sample>>extra),
            "Invalid MakeAdam timing");
    }
    if (line=="UnholyOS: native graphics setup 0x0000000000000001")
      native_setup=true;
    if (line=="Private source maps 3F 3F 1 DONE")
      private_maps=true;
    if (line.starts_with("Except:Compress:FileReadGuestCpp+0x") &&
        line.find(":ACScanFilesCpp+0x")!=line.npos &&
        line.find(":ACScanFilesHC+0x000A:CallHolyC1+0x0010:")!=line.npos)
      private_stack=true;
    tables.Read(line,"Table clocks ");
    small.Read(line,"RAM clocks 4096 ");
    large.Read(line,"RAM clocks 65536 ");
    redsea.Read(line,"Open clocks RedSea ");
    fat.Read(line,"Open clocks FAT32 ");
    uncached_image.Read(line,"Image clocks 0 ");
    cached_image.Read(line,"Image clocks 1 ");
    words.Read(line,"AC clocks ");
    heap.Read(line,"Heap clocks ");
    compiler.Read(line,"Compiler clocks ");
    numbers.Read(line,"Lex clocks ");
    lines.Read(line,"Line clocks ");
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
        if (next==std::size(results) || result.prefix!=results[next].prefix ||
            std::string_view(line).substr(result.prefix.size())!=result.expected)
          throw std::runtime_error("Unexpected probe output in "+path.string()+"\n"+line);
        next++;
        break;
      }
  }
  Check(input.eof() && next==std::size(results),"Incomplete VMware probe output");
  Check(dvd_reads==1 && dvd_writes==1,"Wrong DVD image caller in exception log");
  Check(short_images==3 && bad_volume==2 && bad_extent==1,"Wrong image mount diagnostics");
  Check(native_setup==native,"Unexpected graphics startup path");
  Check(private_maps==native,"Private kernel and compiler lines did not resolve");
  Check(private_stack==native,"FileRead exception named the wrong stack frames");
  Check(cached==4 && uncached==4,"Incomplete supplemental memory timings");
  Check(adam,"Missing MakeAdam timing");
  return {adam,tables.Median(),small.Median(),large.Median(),words.Median(),heap.Median(),
          compiler.Median(),numbers.Median(),lines.Median(),redsea.Median(),fat.Median(),
          uncached_image.Median(),cached_image.Median()};
}

int main(int argc,char **argv)
try {
  if (argc==5 && std::string_view(argv[1])=="prepare") {
    auto image=FileRead(argv[4]);
    Check(!image.empty(),"Missing optical test image");
    PrepareStockDVD(argv[2],argv[3],Startup(),image);
  } else if (argc==4 && std::string_view(argv[1])=="compare") {
    auto reference=CheckResults(argv[2],false);
    auto native=CheckResults(argv[3],true);
    std::cout<<"MakeAdam ticks, TempleOS "<<reference.adam<<", UnholyOS "<<native.adam<<'\n';
    std::cout<<"GrSetUpTables median ticks, TempleOS "<<reference.tables<<", UnholyOS "<<native.tables<<'\n';
    std::cout<<"16 FAT32 RAM cycles, 4 KiB median ticks, TempleOS "<<reference.small<<", UnholyOS "<<native.small<<'\n';
    std::cout<<"16 FAT32 RAM cycles, 64 KiB median ticks, TempleOS "<<reference.large<<", UnholyOS "<<native.large<<'\n';
    std::cout<<"32 RedSea replacements and reopens, median ticks, TempleOS "<<reference.redsea<<", UnholyOS "<<native.redsea<<'\n';
    std::cout<<"32 FAT32 replacements and reopens, median ticks, TempleOS "<<reference.fat<<", UnholyOS "<<native.fat<<'\n';
    std::cout<<"256 nested image pairs, cache off, median ticks, TempleOS "
             <<reference.uncached_image<<", UnholyOS "<<native.uncached_image<<'\n';
    std::cout<<"256 nested image pairs, outer cache on, median ticks, TempleOS "
             <<reference.cached_image<<", UnholyOS "<<native.cached_image<<'\n';
    std::cout<<"65,536 AutoComplete words median ticks, TempleOS "<<reference.words<<", UnholyOS "<<native.words<<'\n';
    std::cout<<"100,000 heap pairs median ticks, TempleOS "<<reference.heap<<", UnholyOS "<<native.heap<<'\n';
    std::cout<<"96 HolyC functions median ticks, TempleOS "<<reference.compiler<<", UnholyOS "<<native.compiler<<'\n';
    std::cout<<"4,096 numeric tokens median ticks, TempleOS "<<reference.numbers<<", UnholyOS "<<native.numbers<<'\n';
    std::cout<<"512 DocPutLine calls median ticks, TempleOS "<<reference.lines<<", UnholyOS "<<native.lines<<'\n';
    std::cout<<"Both guests matched the document, storage, graphics, memory, compiler and dictionary checks\n";
  } else
    throw std::runtime_error("TestVMwareDoc prepare stock.iso new.iso image.iso | compare stock.log native.log");
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
