#include "../BootMedia.hpp"
#include "../../Kernel/NativeSourceMap.UHPP"
#include "../../Adam/DolDoc/DocLinkIndex.UHPP"
#include "MapLinks.hpp"
#include "NativeBodyName.hpp"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <tuple>

using namespace std::string_literals;

static void Check(bool ok,const std::string &reason)
{
  if (!ok)
    throw std::runtime_error(reason);
}

using Sources=std::map<std::string,size_t,std::less<>>;

static Sources ReadSources(const char *path)
{
  std::ifstream input(path);
  Sources sources;
  std::string line;
  while (std::getline(input,line)) {
    const auto split=line.find('\t');
    Check(split!=line.npos,"Malformed source list");
    const auto text=FileRead(line.substr(split+1));
    sources[line.substr(0,split)]=std::count(text.begin(),text.end(),'\n')+
                                (!text.empty() && text.back()!='\n');
  }
  Check(input.eof() && !sources.empty(),"Missing boot source list");
  return sources;
}

static size_t CheckRows(const Sources &sources,const CNativeSourceRows &map,
                        uint32_t extent,size_t end,std::string_view name)
{
  const auto *rows=reinterpret_cast<const CNativeSourceRow *>(&map+1);
  const auto *base=reinterpret_cast<const char *>(&map);
  const auto paths=sizeof(map)+map.count*sizeof(*rows);
  Check(!rows[0].offset && paths<=end,"Bad initial source row");
  size_t lines=0;
  for (size_t i=0;i<map.count;i++) {
    const auto &row=rows[i];
    const auto next=i+1<map.count ? rows[i+1].offset : extent;
    Check(row.offset<next && next<=extent,"Overlapping source rows");
    const auto *expected=row.line?&row:nullptr;
    Check(NativeSourceRowAt(map,row.offset)==expected &&
          NativeSourceRowAt(map,next-1)==expected,"Incorrect instruction lookup");
    if (!row.line) {
      Check(!row.file,"A source gap points to a file");
      continue;
    }
    Check(paths<=row.file && row.file<end &&
          std::memchr(base+row.file,0,end-row.file),"Invalid path in debug rows");
    const std::string file=base+row.file;
    auto at=sources.find(file);
    Check(at!=sources.end(),"Source missing from boot media list: "+file);
    if (name=="FloatOp")
      Check(file=="Compiler/CompilerB.UHPP","FloatOp lost its header location");
    if (name=="CallHolyC1")
      Check(file=="Kernel/KUtils.asm","CallHolyC1 lost its macro invocation");
    if (row.line>at->second)
      throw std::runtime_error("Line past end of "+file+", "+std::to_string(row.line)+
                               " in "+std::string(name)+"+"+std::to_string(row.offset));
    ++lines;
  }
  Check(lines,"Empty native function");
  return lines;
}

static auto ExpectedAssembly(bool kernel)
{
  std::map<std::string,std::string_view,std::less<>> expected;
  const auto group=[&](std::string_view path,std::initializer_list<const char *> names) {
    for (const char *name:names)
      expected.emplace(name,path);
  };
  if (kernel) {
    group("Kernel/KStart16.asm",{"CORE0_EFI_INIT"});
    group("Kernel/Mem/PageTables.asm",{"SYS_NO_BOOT_MEMORY"});
    group("Kernel/SerialDev/SerialBoot.asm",{"SYS_SERIAL_INIT","SYS_SERIAL_PUTS"});
    group("Kernel/KStart64.asm",{"KMain"});
    group("Kernel/KUtils.asm",{"memcpy","memset","CPUId","CallExtStr2"});
    group("Kernel/KHashA.asm",{"HashStrCpp","HashFindCpp",
        "HashSingleTableFindCpp","HashAddCpp","HashRemDelCpp"});
    group("Kernel/KMathA.asm",{"Pow10Bits","F64Log10Bits","F64Log2Bits"});
    group("Kernel/StrA.asm",{"StrNICmpCpp"});
    group("Kernel/Compress.asm",{"ArcEntryGetCpp"});
    group("Kernel/KInts.asm",{"IntSpurious"});
    group("Kernel/KMisc.asm",{"Freq2OnaTrunc","SleepUntilCpp"});
    group("Kernel/KDbg.asm",{"DbgCpp","PanicCpp"});
    group("Kernel/KExcept.asm",{"TestExcept","TakeExcept"});
    group("Kernel/Sched.asm",{"TASK_CONTEXT_RESTORE","END_RSI_TASK","TaskExit",
        "RESTORE_RSI_TASK",
        "RESTORE_SETH_TASK_IF_READY","HANDLE_SYSF_KEY_EVENT","BREAK_FOCUS_USER",
        "END_FOCUS_USER","RESTORE_FS_TASK"});
    group("Kernel/KTask.asm",{"Exit"});
    group("Kernel/MultiProc.asm",{"COREAP_START"});
    group("Kernel/PCIBIOS.asm",{"FarCall32"});
    group("Kernel/Mem/MemPhysical.asm",{"Scale2Mem"});
    group("Kernel/SerialDev/Mouse.asm",{"MsScalePos","MsUnscalePos","MsSnapPos","MsHardScale",
        "MsHardUnscale","MsHardEdge","MsHardSpeed"});
    group("Adam/ASnd.asm",{"SndPhaseAddOne","SndFullPhase","SndOneMinusPhase","SndMulDiv"});
    group("Adam/Snd/SndMusic.asm",{"MusicAdvanceBeat","MusicNoteTicks","MusicNoteEnd",
        "MusicAddCorrection"});
    group("Adam/Snd/SndEffects.asm",{"SoundEffectSweepOna"});
    group("Adam/Gr/GrSpritePlot.asm",{"SpriteAngleBlend"});
    group("Adam/Gr/GrAsm.asm",{"GrBlot3Outside","GrUpdateLine64","GrUpdateLine64FlushCache",
        "GrUpdateVGAWords","GrUpdateVGAFlushPlane","DCBlotColor4","IsPixCovered0Cpp",
        "_GR_ROP_EQU_U8_NO_CLIPPING","GrUpdateTextBGRow","GrUpdateTextFGRow",
        "GrUpdateTextModeCells","GrZoomPlane"});
    group("Adam/Gr/GrDC.asm",{"DCMat4x4Norm","DCLightNormal","DCFillBody","DCFillDepth"});
    group("Adam/Gr/GrBitMap.asm",{"GrProbabilityRay8","GrProbabilityDepthSpan"});
    group("Adam/Gr/GrMath.asm",{"GrLinePoints","GrArcPoints","GrArcStep","GrArcAngles",
        "GrArcStart","GrRegPolyStep","Mat4x4Dot","Mat4x4Product","Mat4x4Angles",
        "Mat4x4RotProduct","Mat4x4ScaleCpp","GrScaleNormal","GrScaleFixed",
        "GrPlaneNormal","GrSqrtI64","GrBezierCoords","GrBezierPoints"});
    group("Adam/Gr/GrTextBase.asm",{"TextLenClip"});
    group("Kernel/KExts.asm",{"ExePutS","MakeAdam","MenuParseCpp","CompilerImportMissing"});
    group("Kernel/KernelA.inc",{"HC_COMMAND_0","HC_COMMAND_1","HC_COMMAND_2",
        "HC_COMMAND_3","HC_COMMAND_4","HC_COMMAND_5","HC_COMMAND_6",
        "HC_PRINT_1","HC_PRINT_2","HC_JOIN_1","HC_INVOKE","HC_INVOKE_USER","HC_INVOKE_PRINT",
        "HC_INVOKE_HEAP","HC_INVOKE_GUARD","HC_INVOKE_LEAVE"});
    for (const char *prefix:{"HC_ENTRY_","HC_RETURN_","HC_RETURN_U8_"})
      for (int i=0;i<=12;i++)
        expected.emplace(prefix+std::to_string(i),"Kernel/KernelA.inc");
  } else {
    group("Adam/DolDoc/DocRecalc.asm",{"DocTagLen","DocEntryTry"});
    group("Adam/Gr/SpriteCode.asm",{"Code2SpritePartHC"});
    group("Compiler/CExcept.asm",{"LexBootDbg"});
    group("Compiler/CMain.asm",{"CmpJoinTry","ExePutSTry"});
    group("HomeSys.asm",{"HomeOnceJobHC"});
    group("Adam/ABlkDev/ADskA.asm",{"FileUtilityGuard"});
    group("Adam/God/MakeGod.asm",{"GodCallHolyC1","GodCallHolyC2"});
    group("Adam/Opt/Boot/BootRAM.asm",{"_HI_CALL","_HI_MEMCPY","HiCallCpp","HiMemCpyCpp"});
    group("Compiler/OptPass012.asm",{"OptSignedDivide"});
    group("Adam/Opt/Utils/TOS.asm",{"TOSOnce"});
    group("Adam/AMathODE.asm",{"ODEPower","ODEMassFind","ODESpringFind","ODESpringForce",
        "ODEDragFactor","ODERK4Finish","ODEStageTime","ODEKarpOut","ODEMaxError","ODEGrow",
        "ODEStateScale","ODEInterpolate"});
    group("Adam/Snd/SndMath.asm",{"SndWaveASin","SndWaveDescendingPhase","SndWavePhaseStep",
        "SndWaveTrianglePhase","SndWaveNoiseY","SndWaveSineY","SndWaveMixFrames",
        "SndWaveNoiseI64"});
    group("Adam/Gr/SpriteMain.asm",{"SpriteGrPrint","SpriteGrPrint3","SpriteGrLine3"});
    group("Adam/Gr/SpriteMesh.asm",{"MeshJobDone","MeshJobsPending","MeshGrPrint"});
    group("Adam/ABlkDev/FileMgr.asm",{"FMFilesFind","FMFlushMsgs"});
    group("Adam/DolDoc/DocDblBufOps.asm",{"DocPutCpp"});
  }
  return expected;
}

// The module index must keep the public map's exact start, limit,
// macro line and file even when Adam discards the individual export.
using AdapterRanges=std::set<std::tuple<uint32_t,uint32_t,uint32_t,std::string>>;

static void CheckBodies(const Sources &sources,const CNativeSourceRows &map,
                        uint32_t anchor,const std::vector<uint32_t> &exports,const AdapterRanges &ranges,
                        const char *path)
{
  const auto *footer=NativeSourceFooter(map);
  Check(footer && footer->anchor==anchor,"Missing native function directory");
  const auto *base=reinterpret_cast<const uint8_t *>(&map)+map.size-footer->size;
  const size_t size=footer->size-sizeof(*footer)-footer->count*sizeof(CNativeSourceBody);
  const auto *dir=reinterpret_cast<const CNativeSourceBody *>(base+size);
  constexpr uintptr_t load=0x23456000;
  const uintptr_t address=load+anchor;
  const auto *adapters=NativeAdapterRows(map,*footer);
  Check(adapters,"Missing public adapter rows");
  const auto *rows=reinterpret_cast<const CNativeSourceRow *>(adapters+1);
  const auto *strings=reinterpret_cast<const char *>(adapters);
  size_t checked=0;
  for (size_t i=0;i<adapters->count;i++) {
    const auto &row=rows[i];
    const auto start=load+row.offset;
    const CNativeSourceRows *table=nullptr;
    Check((!i || rows[i-1].offset<row.offset) &&
          !NativeAdapterRowAt(map,address,start,start,table),"Shadowed adapter entry");
    if (!row.line) {
      Check(!row.file && !NativeSourceRowAt(*adapters,row.offset),"Source in an adapter gap");
      continue;
    }
    Check(i+1<adapters->count,"Unterminated adapter range");
    const auto end=load+rows[i+1].offset;
    Check(row.file>=sizeof(*adapters)+adapters->count*sizeof(row) && row.file<adapters->size &&
          std::memchr(strings+row.file,0,adapters->size-row.file),"Bad adapter path");
    const std::string path=strings+row.file;
    Check(ranges.contains({row.offset,rows[i+1].offset,row.line,path}),
          "Adapter range differs from public map in "+path+" at line "+std::to_string(row.line));
    if (end-start>1) {
      Check(NativeAdapterRowAt(map,address,start,start+1,table)==&row && table==adapters &&
            NativeAdapterRowAt(map,address,start,end-1,table)==&row &&
            !NativeAdapterRowAt(map,address,start,end,table) &&
            !NativeAdapterRowAt(map,address,start-1,start+1,table),"Incorrect adapter extent");
      ++checked;
    }
  }
  Check(checked,"No interior adapter addresses checked");
  CNativeBodyMatch found{};
  size_t lines=0,bytes=0;
  auto expected=ExpectedAssembly(!anchor);
  bool callback=false;
  uint32_t end=0;
  for (size_t i=0;i<footer->count;i++) {
    const auto &body=dir[i];
    Check(end<=body.start && body.start<body.limit,"Overlapping functions");
    if (end<body.start)
      Check(!NativeSourceBodyFind(map,address,load+end,found) &&
            !NativeSourceBodyFind(map,address,load+body.start-1,found),"Function in a gap");
    Check(body.rows<size && !(body.rows%4),"Bad function row offset");
    const auto *rows=NativeSourceRows(base+body.rows,size-body.rows);
    Check(rows,"Malformed function rows");
    const auto length=body.limit-body.start;
    Check(NativeSourceBodyFind(map,address,load+body.start,found) &&
          !found.offset && found.rows==rows && *found.name &&
          NativeSourceBodyFind(map,address,load+body.limit-1,found) &&
          found.offset==length-1 && found.rows==rows,"Wrong relocated function");
    lines+=CheckRows(sources,*rows,length,rows->size,found.name);
    callback|=std::string_view(found.name)=="CallHolyC1";
    // Check both ends of each assembly body. Text sections also contain
    // constants and the message printed if the boot tables do not fit.
    const auto entry=expected.find(found.name);
    if (entry!=expected.end()) {
      const auto &[name,path]=*entry;
      const auto file=[&](uint32_t offset) -> std::string_view {
        const auto *row=NativeSourceRowAt(*found.rows,offset);
        return row?reinterpret_cast<const char *>(found.rows)+row->file:"";
      };
      Check(file(0)==path && (path.ends_with(".UCPP") || file(body.limit-body.start-1)==path),
            "Wrong source range for "+name);
      if (name=="DCMat4x4Norm" || name=="GrScaleFixed")
        Check(i+1<footer->count && body.limit+8==dir[i+1].start,"Expected a double after "+name);
      if (name=="SpriteAngleBlend" || name=="SYS_NO_BOOT_MEMORY")
        Check(!NativeSourceBodyFind(map,address,load+body.limit,found),
              "Expected data after "+name);
      if (name=="GrUpdateTextBGRow")
        Check(i+1<footer->count && body.limit==dir[i+1].start,
              "The background row ends before its strided scanline loop");
      expected.erase(entry);
    }
    bytes+=length;
    end=body.limit;
  }
  Check(!NativeSourceBodyFind(map,address,load+end,found) &&
        !NativeSourceBodyFind(map,address,load-1,found),"Escaped module limits");
  if (!anchor)
    Check(callback,"Missing private callback");
  if (!expected.empty())
    throw std::runtime_error("Missing source range for "+expected.begin()->first);
  for (const auto start:exports)
    Check(!NativeSourceBodyFind(map,address,load+start,found),"Hidden public entry");
  std::cout<<path<<" resolved "<<footer->count<<" private functions, "<<lines
           <<" line ranges and "<<bytes<<" bytes with "<<exports.size()<<" public entries and "
           <<checked<<" adapter ranges in "<<adapters->size<<" bytes\n";
}

static void CheckMap(const Sources &sources,const Bytes &symbols,const char *path)
{
  const auto bytes=FileRead(path);
  const auto zero=std::find(bytes.begin(),bytes.end(),0);
  Check(zero!=bytes.end(),"Missing DolDoc terminator");
  size_t pos=zero-bytes.begin()+1;
  std::string_view text(reinterpret_cast<const char *>(bytes.data()),pos-1);
  uint32_t index=0,anchor=0;
  std::vector<uint32_t> exports,storage;
  AdapterRanges ranges;
  bool kernel=false,doc_write=false;
  std::map<std::string_view,std::pair<uint32_t,uint32_t>> public_ranges;
  std::map<std::string_view,std::string_view> document_entries;
  const bool kernel_map=text.find("$LK,\""s+NATIVE_KERNEL_MAP+"\",")!=text.npos;
  if (kernel_map) {
    for (auto name:{"__unholyos_sysv.F64ArgBits","__unholyos_sysv.F64SqrtBits"})
      document_entries.emplace(name,"Kernel/KMathA.asm");
    for (auto name:{"__unholyos_sysv.FileGuard","__unholyos_sysv.FileCleanup"})
      document_entries.emplace(name,"Kernel/BlkDev/DskCFile.asm");
    document_entries.emplace("__unholyos_sysv.DocPutCpp","Adam/DolDoc/DocDblBuf.UCPP");
    document_entries.emplace("__unholyos_sysv.HashFindPrehashedCpp","Kernel/KHashA.asm");
    document_entries.emplace("throw","Kernel/KExcept.asm");
    for (auto name:{"GrUpdateTaskWin","GrUpdateTaskODEs","GrUpdateTasks"})
      document_entries.emplace(name,"Adam/Gr/GrScrn.asm");
    for (auto name:{"ClusNumNext","ClusBlkRead","ClusBlkWrite"})
      document_entries.emplace(name,"Kernel/BlkDev/DskClus.asm");
    document_entries.emplace("StrPrintJoin","Kernel/StrPrint.asm");
    for (auto name:{"BlkRead","BlkWrite"})
      document_entries.emplace(name,"Kernel/KUtils.asm");
    for (auto name:{"_MALLOC","MAlloc","_FREE","Free"})
      document_entries.emplace(name,"Kernel/Mem/MAllocFree.asm");
    for (auto name:{"__unholyos_sysv.TextLenStrCpp","__unholyos_sysv.TextLenAttrStrCpp",
                    "__unholyos_sysv.TextLenAttrCpp"})
      document_entries.emplace(name,"Adam/Gr/GrTextBase.asm");
  } else {
    document_entries.emplace("LexExcept","Compiler/CExcept.asm");
    for (auto name:{"LastFun","_LAST_FUN"})
      document_entries.emplace(name,"Compiler/CMisc.asm");
    for (auto name:{"ExeFile","ExeFile2","RunFile","RunFile2"})
      document_entries.emplace(name,"Compiler/CMain.asm");
    document_entries.emplace("__unholyos_sysv.ScrnCastCDateDelta","Adam/Gr/ScrnCast.asm");
    for (auto name:{"DocHighlight","DocWordWrapDel","DocRecalcXY","DocSplitTag",
                    "DocWordWrapAdd","DocTmpAttr","DocRecalc","DocEntryRun"})
      document_entries.emplace(name,"Adam/DolDoc/DocRecalc.asm");
    document_entries.emplace("DocUpdateTaskDocs","Adam/DolDoc/DocRecalcLib.asm");
    document_entries.emplace("DrawCtrls","Adam/Ctrls/CtrlsA.asm");
    for (auto name:{"__unholyos_holyc.ODENewGuest","__unholyos_holyc.ODEDelGuest",
                    "__unholyos_holyc.ODEState2InternalGuest","__unholyos_holyc.ODEMPTaskGuest",
                    "__unholyos_holyc.ODECallDerivativeGuest","__unholyos_holyc.ODEOneStepGuest",
                    "__unholyos_holyc.ODERK4OneStepGuest","__unholyos_holyc.ODECashKarpGuest",
                    "__unholyos_holyc.ODERK5OneStepGuest","__unholyos_holyc.ODEsUpdateGuest"})
      document_entries.emplace(name,"Adam/AMathODE.asm");
    document_entries.emplace("__unholyos_sysv.SpriteEditorImports","Adam/Gr/SpriteEd.asm");
    for (auto name:{"PopUpColor","PopUpColorLighting","PopUpTransform",
                    "DitherColorDrawIt","DitherColor2","PopUpColorDither"})
      document_entries.emplace(name,"Adam/DolDoc/DocGr.asm");
    document_entries.emplace("__unholyos_sysv.DocRecalc","Adam/DolDoc/DocRecalc.UCPP");
    document_entries.emplace("__unholyos_sysv.DocEntryRunCpp","Adam/DolDoc/DocRun.UCPP");
  }
  for (;pos<bytes.size();) {
    const auto number=ReadLE(bytes,pos,4);
    const auto size=ReadLE(bytes,pos+8,4);
    pos+=16;
    const auto newline=text.find('\n');
    Check(newline!=text.npos && number==++index && pos<=bytes.size() &&
          size<=bytes.size()-pos,"Malformed map attachment");
    const auto link=text.substr(0,newline);
    text.remove_prefix(newline+1);
    Check(link.ends_with(",BI="+std::to_string(number)+"$"),"Mismatched DolDoc link");
    kernel|=link.starts_with("$LK,\""s+NATIVE_KERNEL_MAP+"\",");
    doc_write|=link.starts_with("$LK,\"DocWrite\",A=\"FL:::/Adam/DolDoc/DocFile.asm,");
    const auto min=ReadLE(bytes,pos,4),max=ReadLE(bytes,pos+4,4);
    const size_t classic=(max-min+4)*4;
    Check(min<=max && classic<size,"Missing native source rows");
    const uint32_t start=ReadLE(bytes,pos+8,4);
    const uint32_t limit=ReadLE(bytes,pos+classic-4,4);
    Check(start<limit,"Bad public function extent");
    // KExcept sees the five-byte jump at .return. The callback has a
    // five-byte call, then a near jump or SpawnQue's short jump to it.
    if (link.starts_with("$LK,\"Spawn\","))
      Check(limit-start==39,"Truncated Spawn adapter");
    if (link.starts_with("$LK,\"SpawnQue\","))
      Check(limit-start==36,"Truncated SpawnQue adapter");
    if (link.starts_with("$LK,\"JobQue\","))
      Check(limit-start==43,"Truncated JobQue adapter");
    exports.push_back(start);
    // DolDoc attachments can start at any byte. Use aligned storage as
    // MapFileLoad does when it reads each attachment into its own block.
    std::vector<uint32_t> copy(CeilDiv(size-classic,4));
    std::memcpy(copy.data(),bytes.data()+pos+classic,size-classic);
    const auto *rows=NativeSourceRows(copy.data(),size-classic);
    Check(rows && rows->size==size-classic,"Invalid native rows");
    const auto *footer=NativeSourceFooter(*rows);
    CheckRows(sources,*rows,limit-start,rows->size-(footer?footer->size:0),link);
    const auto name=link.substr(5,link.find('"',5)-5);
    public_ranges.emplace(name,std::pair{start,limit});
    if (auto it=document_entries.find(name);it!=document_entries.end()) {
      auto path_at=[&](uint32_t offset) -> std::string_view {
        const auto *row=NativeSourceRowAt(*rows,offset);
        return row?reinterpret_cast<const char *>(rows)+row->file:"";
      };
      // Clang can leave a gap after the last C++ line. Assembly has
      // explicit bounds for the final instruction as well as the entry.
      Check(path_at(0)==it->second &&
            (!it->second.ends_with(".asm") || path_at(limit-start-1)==it->second),
            "Wrong document source range for "+std::string(name));
      document_entries.erase(it);
    }
    if (rows->count==1) {
      const auto *row=NativeSourceRowAt(*rows,0);
      ranges.emplace(start,limit,row->line,reinterpret_cast<const char *>(rows)+row->file);
    }
    if (link.starts_with("$LK,\""s+NATIVE_KERNEL_MAP+"\",") ||
        link.starts_with("$LK,\""s+NATIVE_COMPILER_MAP+"\",")) {
      Check(footer && storage.empty(),"Expected one native function directory");
      anchor=start;
      storage=std::move(copy);
    } else
      Check(!footer,"Unexpected function directory");
    pos+=size;
  }
  Check(!storage.empty() && kernel==doc_write,"Incomplete boot map");
  if (!document_entries.empty())
    throw std::runtime_error("Missing document entry "+std::string(document_entries.begin()->first));
  std::set<std::string> labels;
  const auto *base=reinterpret_cast<const char *>(symbols.data());
  MapLabels(text,[&](std::string_view tag,std::string_view location) {
    const std::string name(tag);
    Check(labels.insert(name).second,"Repeated data label "+name);
    const auto *symbol=DocSymbolFind(base,symbols.size(),
        tag=="__unholyos_compiler.CInitStatus"?"CInitStatus":name.c_str());
    Check(symbol && location==std::string_view(symbol,
          std::find(symbol,base+symbols.size(),'\n')-symbol),"Wrong data label "+name);
  });
  Check(kernel ? labels.contains("SYS_CPU_STRUCTS") && labels.contains("MEM_PML2") &&
                 labels.contains("C32_ADD") && labels.contains("SYS_KERNEL_END") &&
                 !labels.contains("NORMAL_KEY_SCAN_DECODE_TABLE")
               : labels.contains("cmp_templates") && labels.contains("CMP_TEMPLATES") &&
                 labels.contains("highlight_hash_type_colors") &&
                 labels.contains("__unholyos_compiler.CInitStatus"),
        "Missing or misplaced data links");
  std::cout<<path<<" verified "<<labels.size()<<" plain source links\n";
  const auto &module=*NativeSourceRows(storage.data(),storage.size()*4);
  // The execute and image labels in BlkRead and BlkWrite, and the
  // Define/DefineSub path in StrPrintJoin, belong to the public call.
  if (kernel_map) {
    auto contiguous=[&](const char *name,const char *next) {
      Check(public_ranges.at(name).second==public_ranges.at(next).first,
            "Truncated assembly range for "s+name);
    };
    contiguous("BlkRead","BlkWrite");
    contiguous("BlkWrite","BlkWriteZero");
    contiguous("StrPrintJoin","StrPrint");
    contiguous("ClusNumNext","ClusBlkRead");
    contiguous("ClusBlkRead","ClusBlkWrite");
    // The file writer shares the public catch and execute labels.
    auto [start,end]=public_ranges.at("ClusBlkWrite");
    Check(end-start==250,"Truncated ClusBlkWrite adapter");
  } else {
    const auto last=public_ranges.at("_LAST_FUN");
    Check(last==public_ranges.at("LastFun") && last.second-last.first==82,
          "LastFun and _LAST_FUN must cover both return paths");
    CNativeBodyMatch body{};
    constexpr uintptr_t load=0x23456000;
    Check(NativeSourceBodyFind(module,load+anchor,load+public_ranges.at("LexExcept").second,body) &&
          !body.offset && std::string_view(body.name)=="LexBootDbg",
          "LexExcept lost the call to RaiseHolyC");
  }
  CheckBodies(sources,module,
              anchor,exports,ranges,path);
}

int main(int argc,char **argv)
try {
  Check(argc>3,"TestNativeBodies native.list Symbols.TXT file.MAP ...");
  Check(NativeBodyName("_ZZ6TSSNewENK3$_0clER9CGDTEntrym")=="TSSNew" &&
        NativeBodyName("_ZZ11DocEntryRunEN3$_18__invokeEPv")=="DocEntryRun" &&
        NativeBodyName("Bad$Name").empty(),"Wrong owner for a local function");
  const auto sources=ReadSources(argv[1]);
  const auto symbols=FileRead(argv[2]);
  for (int i=3;i<argc;i++)
    CheckMap(sources,symbols,argv[i]);
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
