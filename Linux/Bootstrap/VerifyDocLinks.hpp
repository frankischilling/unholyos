#pragma once

#include "../../Adam/DolDoc/DocLinkIndex.UHPP"
#include "AssemblyLinks.hpp"
#include "DocLinkConstants.hpp"
#include "DocLinkSites.hpp"
#include "DocBindings.hpp"
#include "RandomEntry.hpp"
#include "VerifyKernelC.hpp"
#include "VerifyNativeLinks.hpp"
#include <charconv>
#include <sstream>
#include <stdexcept>

// Check the installed files, including compression and the line numbers
// seen by the editor. Stop before the binary records at the end of a DolDoc.
static void VerifyDocLinks(const CFiles &dvd)
{
  // A same-named constant in the right file still has to match the value.
  auto matches=[](std::string_view original,std::string_view declaration,bool duplicate=false) {
    CDocConstants constants;
    CDocConstants::CScan scan;
    std::string file="Doc/Source/Adam/Example.HC";
    unsigned line=1;
    constants.Define(file,line,original);
    scan.Read(constants,"Adam/Example.UCPP",2,declaration);
    if (duplicate)
      scan.Read(constants,"Adam/Example.UCPP",3,declaration);
    if (constants.Resolve("NAME",file,line))
      return file=="Adam/Example.UCPP" && line==2;
    Require(file=="Doc/Source/Adam/Example.HC" && line==1,"Changed original constant link");
    return false;
  };
  Require(matches("(-1)","constexpr int64_t NAME=-1;") &&
          !matches("(-1)","constexpr uint32_t NAME=-1;") &&
          !matches("(-1)","constexpr int64_t NAME=-1;",true) &&
          !matches("(-1)","constexpr int64_t NAME=1;") &&
          !matches("(DOCT_ERROR+1)","constexpr int64_t NAME=DOCT_ERROR+2;") &&
          !matches("(DOCT_ERROR+1)","constexpr int64_t NAME=OTHER+1;") &&
          !matches("BASE+1+2","constexpr int64_t NAME=BASE+1+2;") &&
          !matches(R"("~/One")",R"(constexpr char NAME[]="~/Two";)") &&
          !matches(R"("$HOME")",R"(constexpr char NAME[]="$HOME";)"),
          "Incorrect DolDoc constant match");
  {
    CDocConstants constants;
    CDocConstants::CScan scan;
    std::string file="Doc/Source/Adam/Example.HH";
    unsigned line=1;
    constants.Define(file,line,"0x10");
    scan.Read(constants,"Adam/Example.UCPP",2,"constexpr int64_t NAME=16;");
    Require(!constants.Resolve("NAME",file,line),"Local constant hid a header macro");
    scan.Read(constants,"Adam/Example.UHPP",3,"constexpr int64_t NAME=16;");
    Require(constants.Resolve("NAME",file,line) && file=="Adam/Example.UHPP" && line==3,
            "Header macro missed its matching declaration");
  }
  auto text=[&](std::string path) {
    if (!dvd.contains(path))
      path+=".Z";
    auto data=Expand(path,FindFile(dvd,path));
    return std::string(data.begin(),std::find(data.begin(),data.end(),0));
  };
  VerifyKernelC(text("Kernel/KernelC.HH"),text("Kernel/KernelC.UHPP"));
  std::map<std::string,std::vector<std::string>> sources;
  auto check=[&](const std::string &target,const std::string &needle,bool indexed=false) {
    const auto comma=target.rfind(',');
    Require(comma!=target.npos,"Missing line number in "+target);
    const auto file=target.substr(0,comma);
    constexpr std::string_view prefix="Doc/Source/";
    if (indexed && file.starts_with(prefix)) {
      const auto installed=file.substr(prefix.size());
      Require(!dvd.contains(installed) && !dvd.contains(installed+".Z"),
              "DolDoc bypasses the installed source for "+target);
    }
    const auto *end=target.data()+target.size();
    size_t line=0;
    auto number=std::from_chars(target.data()+comma+1,end,line);
    auto [it,added]=sources.try_emplace(file);
    auto &lines=it->second;
    if (added) {
      std::istringstream input(text(file));
      std::string row;
      while (std::getline(input,row))
        lines.push_back(row);
    }
    Require(number.ec==std::errc{} && number.ptr==end && line && line<=lines.size(),
            "Invalid source position "+target);
    const bool continued=line>1 && lines[line-2].ends_with(needle+"(");
    if (file=="Kernel/KMathB.asm")
      if (const auto random=RandomEntry(lines[line-1]);!random.empty()) {
        Require(needle==random || needle==std::string(random)+"HC" ||
                needle==std::string(random)+"Cpp","Wrong random entry for "+needle);
        return;
      }
    Require(continued || lines[line-1].find(needle)!=std::string::npos ||
            (file.starts_with("Kernel/") && KernelAliasLine(needle,lines[line-1])),
            "Missing "+needle+" at "+target);
  };

  auto index=text("Doc/Source/Symbols.TXT");
  VerifyNativeLinks(dvd,index);
  // The symbol index is one buffer. Bound each view by its end so a
  // prefix check never scans the rest of the index for a terminator.
  auto index_tail=[&](const char *p) {
    return std::string_view(p,index.data()+index.size()-p);
  };
  auto lookup=[&](const std::string &key) {
    return DocSymbolFind(index.data(),index.size(),key.c_str());
  };
  std::map<std::string,std::string> entries{
      {"GodInit","int64_t GodInitCpp("},{"Who","void WhoCpp("},
      {"GR2MVCpp","int64_t GR2MVCpp("},{"ISO9660ISO","int64_t ISO9660ISOCpp("},
      {"DVDFileCreate2","int64_t DVDFileCreate2Cpp("},
      {"CISO1PriDesc","struct [[gnu::packed]] CISO1PriDesc"},
      {"CDualBuf","struct CDualBuf"},
      {"CISO1Date","struct CISO1Date"},{"CISO1DirEntry","struct CISO1DirEntry"},
      {"DVDTableLen","int64_t DVDTableLenCpp("},{"DVDFillPathTable","void DVDFillPathTableCpp("},
      {"CCDVDUserData","struct CCDVDUserData"},{"CISO1PathEntry","struct CISO1PathEntry"},
      {"BMPRead","static CDC *BMPRead("},{"BMPReadCpp","CDC *BMPReadCpp("},
      {"DocPhoto","void DocPhotoCpp("},
      {"ODEOneStepCpp","ODEOneStepHC:"},{"ODERK4OneStepCpp","ODERK4OneStepHC:"},
      {"ODERK5OneStepCpp","ODERK5OneStepHC:"},
      {"ODEAdvanceCpp","static void ODEAdvance("},{"ODEAdvanceHC","HOLYC_COMMAND ODEsUpdateHC,"},
      {"ODEMPDeriveCpp","frame.Invoke(ode,reinterpret_cast<void (*)()>(ode->mp_derive)"},
      {"ODEMPDeriveHC","HOLYC_COMMAND ODEMPTaskHC,"},
      {"OptStorePointer","const CIntermediateCode *OptStorePointer("},
      {"ICFPointer","static bool ICFPointer("},{"ICFPointerAssign","bool ICFPointerAssign("},
      {"ICFUpdate","static void ICFUpdate("},{"ICFLoadPointer","static void ICFLoadPointer("},
      {"ICPointerUpdate","void ICPointerUpdate("},{"ICAssign","void ICAssignCpp("},
      {"ICPointerImm","bool ICPointerImm("},{"ICStoreOperand","void ICStoreOperand("},
      {"CStoreOperand","struct CStoreOperand : CIntOperand"},
      {"CTraceImage","class CTraceImage"},{"CCodeOut","class CCodeOut"},
      {"CMemUsed","struct CMemUsed"},{"CMemUnused","struct CMemUnused"},
      {"CKCfgDev","using CKCfgDev="},{"CKCfgBoot1","using CKCfgBoot1="},
      {"CKCfgBoot4","using CKCfgBoot4="},{"CKCfgBoot","using CKCfgBoot="},
      {"CBlkExecute","using CBlkExecute="},{"CLexStmtRetained","using CLexStmtRetained="},
      {"CExt","using CExt ="},{"CTemplateAddr","typedef uint32_t CTemplateAddr"},
      {"CLexExecute","using CLexExecute="},{"CFileCleanup","using CFileCleanup="},
      {"CDrvMapTry","using CDrvMapTry="},{"GrCurveDraw","using GrCurveDraw ="},
      {"GrLinePlotFn","using GrLinePlotFn ="},{"COdeStage","using COdeStage ="},
      {"COdeDerivatives","using COdeDerivatives="},{"CppWords","using CppWords="},
      {"NasmWords","using NasmWords="},{"CACScanBody","using CACScanBody="},
      {"CACScanTry","using CACScanTry="},
      {"CLexBuffer","class CLexBuffer"},{"CMemLock","class CMemLock"},
      {"CYieldLock","class CYieldLock"},{"CDiskLock","class CDiskLock"},
      {"CDocLock","class CDocLock"},{"CDocOut","class CDocOut"},
      {"CAsm","class CAsm"},{"CSndQueueLock","class CSndQueueLock"},
      {"CSortCompare","struct CSortCompare"},{"CUSBTD","struct alignas(16) CUSBTD"},
      {"CICode","enum CICode : uint8_t"},{"CLoadError","enum CLoadError : uint8_t"},
      {"CMem32Insert","enum class CMem32Insert"},{"DocSource","enum class DocSource {"},
      {"CBlkResult","enum class CBlkResult : uint8_t {"},
      {"Yield","_YIELD:"},{"TestExcept","_TEST_EXCEPT:"},
      {"TaskContextRestore","_TASK_CONTEXT_RESTORE:"},
      {"TaskEndNow","_TASK_END_NOW:"},{"Exit","ExitHC:"},
      {"TakeExcept","_TAKE_EXCEPT:"},{"SaveExceptRegs","_SAVE_EXCEPT_REGS:"},
      {"throw","extern \"C\" void ThrowCpp("},
      {"Spawn","CTask *Spawn("},{"JobQue","CJob *JobQue("},
      {"SpawnQue","CTask *SpawnQue("},{"DeathWait","void DeathWaitGuest("},
      {"JobDel","void JobDelCpp("},{"JobQueDel","static void JobQueDel("},
      {"TaskExe","static CJob *TaskExe("},{"TaskText","static CJob *TaskText("},
      {"TaskMsg","static CJob *TaskMsg("},{"PostMsg","static void PostMsg("},
      {"PostMsgWait","PostMsgWaitHC:"},{"Msg","void MsgCpp("},
      {"In","void InGuest("},{"InStr","void InStrGuest("},{"InFile","void InFileGuest("},
      {"XTalk","void XTalkGuest("},{"XTalkWait","void XTalkWaitGuest("},
      {"XTalkStr","void XTalkStrGuest("},{"XTalkStrWait","void XTalkStrWaitGuest("},
      {"Adam","int64_t AdamText("},
      {"PopUp","static int64_t PopUp("},{"PopUpPrint","int64_t PopUpPrintGuest("}};
  const CAssemblyLinks assembly_links(dvd);
  // Read the two macro arguments from the installed assembly. The
  // HolyC source, assembly entry and C++ callee must all stay reachable.
  size_t translations=0;
  auto at=[&](const std::string &name,const std::string &prefix) {
    const auto *p=lookup(name);
    return p && index_tail(p).starts_with(prefix);
  };
  for (const auto &[name,site]:assembly_links.adam_calls) {
    const auto stem=site.file.substr(0,site.file.size()-4);
    if (!at(name,stem+".HC,")) continue;
    Require(at(name+"Cpp",stem+".UCPP,") &&
            at(site.label,site.file+","+std::to_string(site.line)+"\n"),
            "Missing native translation or assembly entry for "+name);
    entries.emplace(name+"Cpp",name+"(");
    translations++;
  }
  Require(translations==83,"Unexpected number of Adam source translations");
  std::cout<<"Verified "<<translations<<" HolyC, assembly and C++ link sets\n";
  for (const auto &[name,site]:assembly_links.sites)
    entries.emplace(name,site.label);
  const auto bindings=DocBindings();
  for (const auto &[label,body]:bindings.modules) {
    Require(lookup(label),"Missing native module link for "+label);
    entries.emplace(label,body);
  }
  std::string previous;
  size_t symbols=0,topics=0;
  for (size_t pos=0;pos<index.size();) {
    const auto tab=index.find('\t',pos),nl=index.find('\n',pos);
    Require(tab<nl && nl!=index.npos,"Malformed DolDoc symbol index");
    const auto key=index.substr(pos,tab-pos);
    Require(previous<key && lookup(key)==index.data()+tab+1,"Wrong DolDoc lookup for "+key);
    Require(DocSymbolLength(index.data()+tab+1,index.data()+index.size())==nl-tab-1,
            "Invalid DolDoc filename or line for "+key);
    const auto entry=entries.find(key);
    check(index.substr(tab+1,nl-tab-1),entry==entries.end() ? key : entry->second,true);
    if (key=="ICU8" || key=="AsmHashLoad")
      check(index.substr(tab+1,nl-tab-1),key+"Cpp(");
    if (key=="PrsExpression2" || key=="PrsStmt" || key=="PrsGlblVarLst")
      check(index.substr(tab+1,nl-tab-1),key+"(");
    if (key=="Char2ScanCodeCpp" || key=="MsSetCpp" || key=="KbdStageByte")
      check(index.substr(tab+1,nl-tab-1),key+"(");
    if (key=="Char2ScanCodeHC" || key=="MsSetHC")
      check(index.substr(tab+1,nl-tab-1),"HOLYC_CPP "+key+",");
    if (key=="KeyDevRemHC")
      check(index.substr(tab+1,nl-tab-1),"HOLYC_COMMAND "+key+",KeyDevRemGuestCpp,");
    if (key=="PutKeyHC")
      check(index.substr(tab+1,nl-tab-1),"PutKeyHC:");
    previous=key;
    pos=nl+1;
    symbols++;
  }
  // Compare all three entry points on the installed media. A file-only
  // check cannot distinguish the two C++ functions in the same source.
  auto destination=[&](const std::string &name) {
    const auto *path=lookup(name);
    Require(path,"Missing source for "+name);
    return std::string(path,index_tail(path).find('\n'));
  };
  for (const std::string name:{
           "PrsAsmBlk","AsmLexExpression","AOTLocalsResolve","AOTGlblsResolve","CmpBuf","CmpJoin",
           "LexD2I32","LexD3I32","PrsClass","PrsFunJoin","PrsNoWarn","PrsExpression","PrsSizeOf","PrsOffsetOf",
           "PrsFunCall","PrsUnaryTerm","PrsUnaryModifier","LexExpression2Bin","IsLexExpression2Bin",
           "LexExpression","LexExpressionI64","LexExpressionF64","PrsVarInit","PrsVarInit2",
           "PrsGlblInit","PrsStaticInit","PrsArrayDims","PrsType","PrsDotDotDot","PrsVarLst"}) {
    Require(destination(name)==destination(name+"Linked"),"Wrong parser body for "+name);
    check(destination(name),name+"Linked(");
    check(destination(name+"Cpp"),name+"Cpp(");
    check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"Cpp,");
  }
  for (const std::string name:{"PrsAsmImm","PrsAsmArg","PrsAsmDefine","PrsBinFile","AsmResolve"}) {
    check(destination(name),name+"(");
    check(destination(name+"Cpp"),name+"Cpp(");
    check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"Cpp,");
  }
  for (const std::string name:{"Cmp","LexExtStr","PrsDollarCmd","PrsDocFlags","PrsDocFlagSingle",
                               "MenuNew","MenuNewSub","MenuFile","MenuPush","MenuFilePush",
                               "Code2Sprite","Code2SpriteElem"})
    check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"Cpp,");
  for (const char *name:{"ACDictGen","BootHDInsRecord","DVDEject","DitherColorDrawIt",
                         "EFIDim","EFIStretch","HDMicRead","ISightPreview","MacInfo",
                         "WebCamPreview","WebCamRead","WebCamStart","WebCamStop","WebCamWindow"})
    Require(bindings.commands.contains(name) && destination(name)==destination(std::string(name)+"Cpp"),
            "Native command missed its C++ body for "+std::string(name));
  for (const auto &[name,path]:std::map<std::string,std::string>{
      {"TimeFileRead","Apps/TimeClock/TimeClk.HC,15"},
      {"Budget","Apps/Budget/BgtMain.HC,170"},
      {"VocabQuiz","Apps/Vocabulary/VocabQuiz.HC,17"},
      {"PSMR_FLAT","Apps/Psalmody/PsalmodyMain.HC,1"},
      {"OnceDemo","Demo/OnceDemo.HC,1"},
      {"CompileDemo","Demo/CompileDemo.HC,3"},
      {"_HELLO_WORLD","Demo/Asm/AsmHelloWorld.HC,33"},
      {"_BEEPS","Demo/Asm/AsmAndC1.HC,14"},
      {"Beeps","Demo/Asm/AsmAndC1.HC,38"},
      {"_BEEPS2","Demo/Asm/AsmAndC2.HC,20"},
      {"Beeps2","Demo/Asm/AsmAndC2.HC,55"},
      {"_DIV_U64_BY_U64","Demo/Asm/DivByHand.HC,2"},
      {"DivU64ByU64","Demo/Asm/DivByHand.HC,20"},
      {"_MUL_U64_U64_TO_U128","Demo/Asm/MulByHand.HC,34"},
      {"MulU64","Demo/Asm/MulByHand.HC,56"},
      {"PUT_DEC_U64","Demo/Asm/PutDec.HC,2"},
      {"_ASM_FLOAT","Demo/Lectures/FixedPointAdvanced.HC,49"},
      {"AsmFloat","Demo/Lectures/FixedPointAdvanced.HC,74"},
      {"WordSearch","Demo/WordSearch.HC,144"},
      {"TOS_CFG","Demo/AcctExample/TOS/TOSCfg.HC,54"},
      {"ST_FAMLY_PHOTOS","Demo/AcctExample/TOS/TOSExt.HC,274"},
      {"FindSrc","Home/Snippets/FindSrc.HC,4"},
      {"ISO3Include","Home/Snippets/LoadISO3.HC,3"},
      {"ISO3ClassRep","Home/Snippets/LoadISO3.HC,30"},
      {"RunGodDict","Home/Snippets/RunGodDict.HC,2"},
      {"ACDWord","Home/Supplemental/Sup1Words/GodDict.HC,1"},
      {"GodDict","Home/Supplemental/Sup1Words/GodDict.HC,19"},
      {"BinRep","Home/Supplemental/Sup1Utils/BinRep.HC,28"},
      {"Rezip","Home/Supplemental/Sup1CodeScraps/Rezip.HC,179"},
      {"DbgFunFind","Home/Supplemental/Sup1CodeScraps/DocIDE.HC,24"},
      {"DBG16_PUT_CHAR","Home/Supplemental/Sup1CodeScraps/Dbg16.HC,1"},
      {"DBG16_PUTS","Home/Supplemental/Sup1CodeScraps/Dbg16.HC,9"},
      {"DBG16_INIT","Home/Supplemental/Sup1CodeScraps/Dbg16.HC,18"},
      {"DBG16_PT","Home/Supplemental/Sup1CodeScraps/Dbg16.HC,26"},
      {"S1_START","Home/Supplemental/Sup1Videos/NewOS.HC,3"},
      {"S1_DAP_BLK","Home/Supplemental/Sup1Videos/NewOS.HC,39"},
      {"S2_START","Home/Supplemental/Sup1Videos/NewOS.HC,43"},
      {"S2_END","Home/Supplemental/Sup1Videos/NewOS.HC,54"},
      {"Mem2MegAlloc","Home/Supplemental/Sup1CodeScraps/Mem/Mem2Meg.HC,5"},
      {"Mem2MegUncachedAlloc","Home/Supplemental/Sup1CodeScraps/Mem/Mem2Meg.HC,110"},
      {"Mem2MegWriteThruAlloc","Home/Supplemental/Sup1CodeScraps/Mem/Mem2Meg.HC,134"},
      {"Mem2MegFree","Home/Supplemental/Sup1CodeScraps/Mem/Mem2Meg.HC,158"},
      {"HeapCtrlBPInit","Home/Supplemental/Sup1CodeScraps/Mem/Mem2Meg.HC,186"},
      {"IntPageFault","Home/Supplemental/Sup1CodeScraps/Mem/PageTableEntries.HC,15"},
      {"PageTableDemo","Home/Supplemental/Sup1CodeScraps/Mem/PageTableEntries.HC,25"}})
    Require(destination(name)==path,"Wrong program source for "+name);
  Require(!lookup("DrawIt") && !lookup("Main") && !lookup("Init"),
          "Ambiguous program name acquired a source link");
  Require(!lookup("DBG16_PAGE") && !lookup("DBG16_RET") && !lookup("MY_WORLD_MSG") &&
          !lookup("S1_DAP_BUF"),
          "Private assembly label acquired a program link");
  Require(destination("FileWrite").starts_with("Kernel/BlkDev/DskFile.UCPP,"),
          "A supplemental definition replaced FileWrite");
  for (const std::string name:{"DD_OS_NAME_VERSION","DD_TEMPLEOS_AGE","DD_KERNEL",
          "DD_KERNEL_END","DD_TEMPLEOS_LOC","DD_MP_VECT","DD_MP_VECT_END",
          "DD_SYS_FIXED_AREA_BASE","DD_SYS_FIXED_AREA_END","DD_MEM_HEAP_BASE",
          "DD_MEM_HEAP_LIMIT","DD_MEM_MIN_MEG","DD_UNCACHED_ALIAS",
          "DD_PHYSICAL_SPACE_END","DD_MAPPED_SPACE_END","DD_JIFFY_HZ"}) {
    const auto row=destination(name);
    Require(row.starts_with("Adam/ADefine.UCPP,"),"Wrong document definition for "+name);
    check(row,"DefinePrint(\""+name+"\"");
  }
  for (const std::string name:{"DD_BOOT_HIGH_LOC_DVD","DD_BOOT_HIGH_LOC_DVD_END",
          "DD_BOOT_HIGH_LOC_HD","DD_BOOT_HIGH_LOC_MHD","DD_BOOT_HIGH_LOC_MHD2"}) {
    const auto row=destination(name);
    Require(row.starts_with("Adam/Opt/Boot/MakeBoot.UCPP,"),"Wrong boot location for "+name);
    check(row,"DefinePrint(\""+name+"\"");
  }
  check(destination("ST_BIBLE_LINES"),"DefinePrint(\"ST_BIBLE_LINES\"");
  for (const std::string name:{"INS_REG_MACHINE_NUM","INS_REG_PERSONAL_INITIALS"}) {
    const auto row=destination(name);
    Require(row.starts_with("Adam/InsReg.UCPP,"),"Wrong registration definition for "+name);
    check(row,"\\n#define "+name+" ");
  }
  for (const auto &[name,site]:assembly_links.sites)
    Require(destination(name)==site.file+","+std::to_string(site.line),
            "Wrong assembly site for "+name);
  // The plain name opens the translated body. The Cpp suffix opens
  // the adapter, even when both signatures are on the same screen.
  for (const std::string name:{
           "ACHashAdd","ACSingleFileAdd","AsmPrsInsFlags","BMP24Color","BMPRead",
           "BlkDevsRelease","BlkPoolAdd","BlkPoolInit","ChkCodePtr","ChkPtr",
           "ClassMemberLstDel","ClassRep2","Date2Struct","DayOfWeek","DirLongNameFill","DirTreeDel",
           "Doc2PlainText","DocBinPtrRst","DocBinsValidate","DocDataFmt","DocDataScan","DocFileEd",
           "DocHighlight","DocInsDoc","DocLoad","DocPutS","DocRead","DocRemSoftNewLines",
           "DocRst","DocSave","DocTop","DocBottom","DocType","DocUnlock","DrvsRelease",
           "EdLineDown","EdLineUp","FAT32Cd","ISO1Cd","RedSeaCd",
           "EdLite","FATNameTo","FifoI64Del","FifoU8Del","FileNameChk","FunSegCacheAdd",
           "FileExtDot","FirstDayOfMon","FirstDayOfYear","FramePtrAdd","FramePtrDel","FunSegCacheFind","FunSegFind",
           "HashDefineLstAdd","HashDel","HashEntrySize2","HashFunSegFind",
           "HashGenericAdd","HashLstAdd","HashSrcFileSet","HashTableDel","ISO1FromName","InstEntriesCompare","KbdHndlr",
           "InstEntryFind","KbdInit","KbdLEDsSet","LastDayOfMon","LastDayOfYear",
           "LexPutLine","LexPutPos","MapFileLoad","MapFileWrite","MemPagAlloc",
           "MemPagTaskAlloc","MemberFind","MemberLstCmp","MemberLstDel","MemberLstSize","Now","NowDateTimeStruct",
           "OptMVCompare","PopUpRangeF64","PrsBinFile","PrsDollarCmd",
           "TaskFocusNext","YearStartDate"}) {
    const auto body=destination(name),adapter=destination(name+"Cpp");
    Require(body!=adapter && body.substr(0,body.rfind(','))==adapter.substr(0,adapter.rfind(',')),
            "Wrong forwarded body for "+name);
    check(body,name+"(");
    check(adapter,name+"Cpp(");
  }
  Require(destination("EdSprite")==destination("EdSpriteCpp"),"Wrong sprite editor callback");
  // Both startup and HolyC call the same implementation through different adapters.
  check(destination("MapFileLoad"),"static void MapFileLoad(");
  for (const std::string name:{"KCfgAddDev","KCfgOptions","KCfgNew","KCfgDel"}) {
    auto body=destination(name);
    Require(body==destination(name+"Cpp") && body.starts_with("Kernel/KCfg.UCPP,"),
            "Wrong kernel configuration routine for "+name);
    check(body,name+"Cpp(");
    check(destination(name+"HC"),"HOLYC_CPP "+name+"HC,"+name+"Cpp,");
  }
  check(destination("kernel_cfg_options"),"kernel_cfg_options=options;");
  for (const std::string name:{
           "BDVD_START","BDVD_BLK_LO","BDVD_BLK_HI","BDVD_BLK_CNT","BDVD_SHIFT_BLKS",
           "BDVD_PROGRESS_STEP","BDVD_PROGRESS_VAL","BDVD_PUT_CHAR","BDVD_RET","BDVD_PUTS",
           "BDVD_MAIN","BDVD_END","BHD_CODE","BHD_BLK_CNT","BHD_DAP_BLK","BHD_END",
           "BMHD_START","BMHD_CODE","BMHD_BLK_CNT","BMHD_DAP_BLK","BMHD_END",
           "BMHD2_START","BMHD2_BOOT_MSG","BMHD2_BLK_ARRAY","BMHD2_DAP_BLK",
           "BMHD2_PUT_CHAR","BMHD2_RET","BMHD2_PUTS","BMHD2_END"}) {
    const auto row=destination(name);
    Require(row.starts_with("Adam/Opt/Boot/Boot") && row.find(".HC,")!=row.npos,
            "Wrong boot loader for "+name);
    check(row,name+"::");
  }
  check(destination("FileReadAtCpp"),"FileReadAtCpp(");
  check(destination("FileWriteAtCpp"),"FileWriteAtCpp(");
  check(destination("DocPrint"),"CDocEntryBase *DocPrint(");
  check(destination("DocPutKey"),"void DocPutKey(");
  check(destination("DocPutLine"),"CDocEntryBase *DocPutLine(");
  check(destination("PutKey"),"uint64_t PutKey(");
  check(destination("PutS"),"void PutS(");
  check(destination("GetOutOfDollar"),"void GetOutOfDollar(");
  check(destination("StreamPrint"),"void StreamPrint(");
  check(destination("DocSourceHighlight"),"DocSourceHighlight(");
  check(destination("DocReadGuestCpp"),"DocReadGuestCpp(");
  check(destination("DocReadHC"),"HOLYC_COMMAND DocReadHC,DocReadFrameCpp,");
  check(destination("DocWrite"),"static uint64_t DocWrite(");
  check(destination("DocWriteCpp"),"uint64_t DocWriteCpp(");
  check(destination("DocWriteGuestCpp"),"uint64_t DocWriteGuestCpp(");
  RedSeaMedia::Require(destination("DocWrite")!=destination("DocWriteCpp") &&
                       destination("DocWrite")!=destination("DocWriteGuestCpp") &&
                       destination("DocWriteCpp")!=destination("DocWriteGuestCpp"),
                       "DocWrite and its two adapters need distinct source links");
  check(destination("DocWriteHC"),"HOLYC_COMMAND DocWriteHC,DocWriteGuestCpp,");
  check(destination("DocFileEdHC"),"HOLYC_COMMAND DocFileEdHC,DocFileEdCpp,");
  check(destination("DocLinkChkHC"),"HOLYC_COMMAND DocLinkChkHC,DocLinkChkCpp,");
  check(destination("EdLinkCvtHC"),"HOLYC_COMMAND EdLinkCvtHC,EdLinkCvtCpp,");
  check(destination("DocLinkFileHC"),"HOLYC_COMMAND DocLinkFileHC,DocLinkFileGuestCpp,");
  check(destination("DocEntryLinkHC"),"HOLYC_COMMAND DocEntryLinkHC,DocEntryLinkGuestCpp,");
  check(destination("Ed"),"bool EdGuestCpp(");
  check(destination("Plain"),"bool PlainGuestCpp(");
  check(destination("Doc2PlainText"),"static char *Doc2PlainText(");
  check(destination("Doc2PlainTextFrameCpp"),"char *Doc2PlainTextFrameCpp(");
  check(destination("DocSaveFrameCpp"),"uint8_t *DocSaveFrameCpp(");
  for (const std::string name:{"GetKey","KbdMsHndlr","KbdMsgsQue"}) {
    Require(destination(name)==destination(name+"GuestCpp"),"Wrong input callback for "+name);
    check(destination(name),name+"GuestCpp(");
    check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"GuestCpp,");
  }
  check(destination("KbdHndlr"),"static bool KbdHndlr(");
  check(destination("KbdBuildSC"),"void KbdBuildSCCpp(");
  for (const std::string name:{"KbdBuildSC","KbdHndlr"})
    check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"Cpp,");
  assembly_links.CheckCallers(destination,check);
  for (const std::string name:{"DrvChk","BlkDevChk","Let2BlkDev","DrvIsWritable"}) {
    check(destination(name+"HC"),"DRV_LOOKUP "+name+"HC,"+name+"Cpp");
    Require(destination(name)==destination(name+"Cpp"),"Wrong drive entry for "+name);
  }
  for (const std::string name:{"DrvsRelease","BlkDevsRelease"}) {
    const auto unlock=name=="DrvsRelease"?"DrvUnlockHC":"BlkDevUnlockHC";
    check(destination(name+"HC"),"DISK_RELEASE "+name+"HC,"+name+"Next,"+unlock);
    check(destination(name+"Next"),name+"Next(");
  }
  for (const auto &[name,callee]:std::map<std::string,std::string>{
           {"AMAlloc","AMAllocOrThrowCpp"},{"CAlloc","CAllocOrThrowCpp"},
           {"ACAlloc","ACAllocOrThrowFromHolyC"},{"MAllocIdent","MAllocIdentFromHolyC"},
           {"AMAllocIdent","AMAllocIdentCpp"},{"MAllocAligned","MAllocAlignedCpp"},
           {"CAllocAligned","CAllocAlignedCpp"},{"StrNew","StrNewCpp"},{"AStrNew","AStrNewCpp"}}) {
    const auto target=destination(name);
    Require(target==destination(callee) && target.starts_with("Kernel/Mem/MAllocFree.UCPP,"),
            "Wrong heap entry for "+name);
    check(target,callee+"(");
    check(destination(name+"HC"),"HEAP_ALLOC_HOLYC "+name+"HC,"+callee+",");
    if (callee!=name+"Cpp" && name!="AMAlloc")
      check(destination(name+"Cpp"),name+"Cpp(");
  }
  // Check the definition on disk for every HolyC function in either map.
  const auto kernel_map=text("Kernel/Kernel.MAP");
  std::set<std::string> definitions;
  auto check_definitions=[&](const std::string &map) {
    std::istringstream records(map);
    for (std::string row;std::getline(records,row);) {
      constexpr std::string_view prefix="$LK,\"",source="\",A=\"FL:::/";
      const auto split=row.find(source);
      if (split==row.npos)
        continue;
      const auto start=split+source.size(),bin=row.find("\",BI=",start);
      if (row.find(".HC.Z,",start)>=bin)
        continue;
      Require(row.compare(start,7,"Kernel/")==0 || row.compare(start,9,"Compiler/")==0,
              "Expected an installed project definition: "+row);
      Require(row.starts_with(prefix) && bin!=row.npos,"Invalid function link "+row);
      const auto name=row.substr(prefix.size(),split-prefix.size());
      Require(definitions.insert(name).second,"Duplicate function link for "+name);
      check(row.substr(start,bin-start),name);
    }
  };
  check_definitions(kernel_map);
  check_definitions(text("Compiler/Compiler.MAP"));
  Require(definitions.size()==868,"Expected 868 HolyC definitions, got "+
          std::to_string(definitions.size()));
  std::cout<<"Verified "<<definitions.size()<<" HolyC function definitions in both maps\n";

  // These exports share instructions in a NASM macro. Check the actual
  // macro invocation and the matching entry in the installed address map.
  auto assembly=[&](const std::string &file,const std::string &macro,
                    std::initializer_list<const char *> names) {
    for (const char *name:names) {
      const auto *path=lookup(name);
      Require(path && index_tail(path).starts_with("Kernel/"+file+".asm,"),
              std::string("Wrong assembly destination for ")+name);
      const std::string dest(path,index_tail(path).find('\n'));
      check(dest,macro+" "+name+",");
      Require(kernel_map.find(std::string("$LK,\"")+name+"\",A=\"FL:::/"+dest+"\",BI=")!=kernel_map.npos,
              std::string("Wrong assembly address map for ")+name);
    }
  };
  assembly("KMathA","F64_ROUND",{"_ROUND","_TRUNC","_FLOOR","_CEIL"});
  assembly("KMathA","F64_EXP",{"_POW10","_EXP"});
  assembly("KMathA","F64_LOG",{"_LOG10","_LOG2","_LN"});
  assembly("Mem/MAllocFree","HEAP_QUERY",{"_MSIZE","_MSIZE2","_MHEAP_CTRL"});
  for (const std::string name:{"_MALLOC","_FREE"}) {
    auto site=destination(name);
    Require(site.starts_with("Kernel/Mem/MAllocFree.asm,"),"Wrong heap entry for "+name);
    check(site,name+":");
  }
  check(destination("_MEMCPY"),"_MEMCPY:");
  check(destination("InPrintHC"),"HOLYC_PRINT InPrintHC,InPrintCpp,");
  for (const std::string name:{"InSetMsPlot","DrawCtrlBttn","ClassRep2"})
    check(destination(name+"HC"),"HOLYC_CPP "+name+"HC,"+name+"Cpp,");
  assembly("KUtils","MEMSET",{"_MEMSET_U16","_MEMSET_I64"});
  assembly("KUtils","REP_IO",{"_REP_IN_U32","_REP_IN_U16","_REP_IN_U8",
                              "_REP_OUT_U32","_REP_OUT_U16","_REP_OUT_U8"});
  assembly("KUtils","XCHG_HC",{"_XCHG_I64","_XCHG_U32","_XCHG_U16","_XCHG_U8",
                               "_LXCHG_I64","_LXCHG_U32","_LXCHG_U16","_LXCHG_U8"});
  assembly("StrA","PUT_HEX",{"PUT_HEX_U64","PUT_HEX_U32","PUT_HEX_U16","PUT_HEX_U8"});
  for (int i=1;i<=4;i++) {
    unsigned line=209+6*(i-1);
    for (const auto &[suffix,field]:std::initializer_list<std::pair<const char *,const char *>>{
             {"",""},{"_DESC","_desc"},{"_MAX","_max"},{"_T0","_t0"},{"_TF","_tf"}}) {
      const auto name="SYS_PROGRESS"+std::to_string(i)+suffix;
      const auto *path=lookup(name);
      Require(path && index_tail(path).starts_with("Kernel/KStart32.asm,"),
              "Wrong progress record for "+name);
      check(std::string(path,index_tail(path).find('\n')),name+":");
      const auto alias="progress"+std::to_string(i)+field;
      if (std::string_view(field)=="_desc")
        line++;
      const auto *decl=lookup(alias);
      Require(decl && index_tail(decl).starts_with("Kernel/KernelB.HH,"+std::to_string(line++)+"\n"),
              "Wrong progress declaration for "+alias);
    }
  }
  auto constants=[&](const std::string &source,std::string_view prefix,
                     const std::string &target,unsigned count,std::string_view skip={}) {
    std::istringstream input(text("Doc/Source/"+source+(source.ends_with(".HH")?"":".HC")));
    std::string row;
    unsigned found=0;
    while (std::getline(input,row)) {
      if (!row.starts_with("#define "))
        continue;
      std::istringstream fields(row);
      std::string directive,name;
      fields>>directive>>name;
      if (!name.starts_with(prefix) || name==skip)
        continue;
      auto *file=lookup(name);
      Require(file && index_tail(file).starts_with(target+","),
              "Wrong constant destination for "+name+" from "+source);
      found++;
    }
    Require(found==count,"Wrong constant count in "+source+" for "+std::string(prefix));
  };
  constants("Kernel/KernelA.HH","VGAP_","Kernel/KernelA.UHPP",13);
  constants("Kernel/KernelA.HH","VGAR_","Kernel/KernelA.UHPP",1);
  for (const std::string name:{"GrSetUpTablesCpp","GrInit2Cpp","GrInitPrepare","GrInitPrepareNative"}) {
    auto target=destination(name);
    Require(target.starts_with("Adam/Gr/GrInitB.UCPP,"),"Wrong graphics initializer for "+name);
    check(target,name+"(");
  }
  constants("Adam/Win","PROGRESS_BAR_","Adam/Win.UCPP",2);
  constants("Adam/ABlkDev/FileMgr","FMR_","Adam/ABlkDev/FileMgr.UCPP",14);
  constants("Adam/AHash","HDR_NUM","Adam/AHash.UCPP",1);
  check(destination("HDR_NUM"),"constexpr int64_t HDR_NUM=16;");
  Require(destination("PostMsgWait")==destination("PostMsgWaitHC"),"Wrong PostMsgWait entry");
  constants("Adam/ARegistry","REGISTRY_FILENAME","Adam/ARegistry.UCPP",1);
  constants("Adam/DolDoc/DocWidgetWiz","EST_","Adam/DolDoc/DocWidgetWiz.UCPP",7);
  constants("Adam/DolDoc/DocWidgetWiz","WIZ_HIGHLIGHT_","Adam/DolDoc/DocWidgetWiz.UCPP",2);
  constants("Adam/DolDoc/MakeDoc","DHT_","Adam/DolDoc/DolDoc.UHPP",3);
  constants("Adam/DolDoc/MakeDoc","BIBLE_FILENAME","Adam/God/GodBible.UHPP",1);
  constants("Adam/Gr/MakeGr","SPE_","Adam/Gr/SpriteEd.UHPP",3);
  constants("Adam/InsReg","RR_","Adam/InsReg.UCPP",3);
  constants("Adam/Snd/SndMath","WF_","Adam/Snd/MakeSnd.UHPP",7);
  constants("Compiler/BackLib","MODR_","Compiler/BackLib.UCPP",9);
  constants("Compiler/BackLib","SLASH_OP_","Compiler/CompilerB.UHPP",23);
  constants("Compiler/BackFA","CN_","Compiler/CompilerB.UHPP",4);
  constants("Compiler/OptLib","FBO1_","Compiler/CompilerB.UHPP",3);
  constants("Compiler/PrsExp","PE_","Compiler/PrsExp.UCPP",13);
  constants("Adam/DolDoc/DocLink","LK_","Adam/DolDoc/DolDoc.UHPP",17);
  constants("Adam/DolDoc/DocTerm","RIGHT_","Adam/DolDoc/DocTerm.UCPP",10);
  constants("Adam/DolDoc/DocMacro","MT_","Adam/DolDoc/DocMacro.UCPP",3);
  constants("Adam/DolDoc/DocMacro","SM_","Adam/DolDoc/DocMacro.UCPP",5);
  constants("Adam/God/GodSong","DUR_","Adam/God/GodSong.UCPP",7);
  constants("Adam/Ctrls/CtrlsA","VIEWANGLES_","Adam/Ctrls/CtrlsA.UCPP",4);
  constants("Kernel/BlkDev/DskDirA","SK_","Kernel/BlkDev/DskDirA.UCPP",2);
  constants("Kernel/KMathB","LIN_CONGRUE_","Kernel/KernelA.inc",2);
  constants("Kernel/KCfg","CFG_","Kernel/KCfgImage.UHPP",11,"CFG_HELP");
  check(destination("DocLinkBaseName"),"static const char *DocLinkBaseName(const char *path)");
  Require(destination("CFG_HELP")=="Kernel/KCfg.HC,18",
          "CFG_HELP shares its value with CFG_OPTIONS_NUM but has its own source");
  for (const char *name:{"CFifoU8","CFifoI64"})
    Require(destination(name).starts_with("Kernel/KernelA.HH,"),
            std::string("Native alias hid HolyC class ")+name);
  for (const char *miss:{"","namespace","U8","F64","DocPrin","DocPrint_","SettingsPUSH","regs","~",
                         "alignas","HOLYC_CP","Char2ScanCodeH","MsSetCPp",".resume",
                         "RAND_ENTRy","RandI16H","HEAP_QUER","HeapLogActive","Digit",
                         "CDC_WIDTH","MODULE_SIZE","HC_MAX_ENTRY_ARGS","HC_KERNEL_ARGS",
                         "HC_SHARED_RETURNS","MEMSET_U8_BYTES","VGA_RUN_BYTES","sample_bits"})
    Require(!lookup(miss),std::string("Spurious DolDoc match for ")+miss);
  Require(destination("BOOT_RAM_BASE").starts_with("Kernel/KernelA.HH,") &&
          destination("TEXT_COLS").starts_with("Adam/Gr/GrGlbls.HC,"),
          "Assembly constants hid HolyC definitions");
  for (const auto &[target,needle]:doc_lines)
    check(target,needle);
  for (const auto &[name,target]:doc_destinations)
    if (!at(name,std::string(target)+"\n"))
      throw std::runtime_error(std::string("Wrong symbol destination for ")+name+'\t'+target);
  // Follow the registration call. DefineSub in the editor refers to
  // the same name each time it draws an entry.
  const auto sprite_list=[&](const std::string &name,const std::string &file) {
    const auto target=destination(name);
    Require(target.starts_with("Adam/Gr/"+file+".UCPP,"),"Wrong source for "+name);
    check(target,"CDefineListInit{\""+name+"\",");
  };
  sprite_list("ST_SPRITE_ED_MENU","SpriteEd");
  sprite_list("ST_SPRITE_BITMAP_MENU","SpriteBitMap");
  sprite_list("ST_SPRITE_ELEM_TYPES","GrInitA");
  sprite_list("ST_SPRITE_ELEM_CODES","GrInitA");
  const auto print=destination("TMP_BUF_LEN");
  Require(print.starts_with("Kernel/StrPrint.UCPP,") && print==destination("SLOP"),
          "Wrong print buffer constant destinations");
  check(print,"constexpr size_t TMP_BUF_LEN=256,SLOP=8,TMP_NUM_LEN=TMP_BUF_LEN-SLOP;");
  const auto jobs=destination("JOB_DONE");
  Require(jobs.starts_with("Kernel/Job.UCPP,") &&
          jobs==destination("JOB_CONT") && jobs==destination("JOB_EXIT"),
          "Split job result destinations");
  check(jobs,"JOB_DONE, JOB_CONT, JOB_EXIT,");
  const auto stack=destination("STK_REP_LEN");
  Require(stack.starts_with("Kernel/KDbg.UCPP,"),"Wrong stack report definition");
  check(stack,"constexpr size_t STK_REP_LEN=32;");
  Require(destination("throw").starts_with("Kernel/KExcept.UCPP,"),
          "Wrong throw implementation");
  // Both CPU counters share one declaration. Follow the installed
  // line to distinguish it from the assignments in Core0Init.
  const auto counters=destination("mp_cnt_initial");
  Require(counters.starts_with("Kernel/MultiProc.UCPP,") &&
          counters==destination("mp_cnt_lock"),"Split CPU counter destinations");
  check(counters,"uint64_t mp_cnt_initial = 1, mp_cnt_lock = 1;");
  check(destination("mp_admission_closed"),"uint32_t mp_admission_closed;");
  check(destination("mp_start_limit"),"CCPU *mp_start_limit;");
  check(destination("JobRunOne"),"int64_t JobRunOne(");
  // The live HolyC symbols point to KGlbls.HC. The DVD index also
  // needs a native destination when those symbols are out of scope.
  for (const char *name:{"sys_macro_head","sys_macro_task","sys_clip_doc","adam_task",
                         "sys_num_spawned_tasks","sys_winmgr_task","sys_task_being_scrn_updated",
                         "rev_bits_table","set_bits_table","local_time_offset","pow10_I64",
                         "sys_os_version","acd","ac","blkdev","cnts","dbg","dev","ms_grid",
                         "ms","ms_last","kbd","keydev","ms_hard","ms_hard_last","scrncast",
                         "text","fp_getstr2","fp_update_ctrls","fp_doc_put","fp_set_std_palette"}) {
    const auto *path=lookup(name);
    const auto *file=std::string_view(name)=="keydev" ? "Kernel/KeyDev.UCPP," : "Kernel/KGlbls.UCPP,";
    Require(path && index_tail(path).starts_with(file),
            std::string("Wrong native global destination for ")+name);
  }
  // Check initialized objects, arrays and the last declarator in a list.
  for (const auto &[file,names]:std::map<std::string,std::vector<std::string>>{
      {"Adam/Win",{"winmgr","old_ms","ext_ASCII_task"}},
      {"Adam/InsReg",{"ins_reg"}},
      {"Adam/Snd/SndMusic",{"music","MusicJiffyRate"}},
      {"Adam/DolDoc/DocInit",{"doc_commands","doc_flags","doc_defaults"}},
      {"Adam/Gr/MakeGr",{"gr_plot_source","gr_peek_source","gr_plot3b_source","gr_plot3_source"}},
      {"Adam/Opt/Utils/Profiler",{"pf_array","pf_cpu","pf_buf_in_ptr","pf_depth","pf_prof_active"}},
      {"Compiler/Asm",{"asm_seg_prefixes"}},
      {"Compiler/CInit",{"cmp","internal_types_table"}},
      {"Compiler/CMain",{"CInitStatus"}},
      {"Kernel/StrA",{"char_bmp_word","char_bmp_displayable","char_bmp_zero_tab_cr_nl_cursor_dollar"}},
      {"Kernel/KeyDev",{"efi_stretch","efi_dim"}},
      {"Kernel/SerialDev/Keyboard",{"num_lock_map","scan_code_map"}},
      {"Kernel/BlkDev/DskDrv",{"blkdev_text_attr","drv_text_attr"}}})
    for (const auto &name:names)
      Require(destination(name).starts_with(file+".UCPP,"),"Wrong global definition for "+name);
  for (const char *name:{"__kernel_image_limit","cpp_words","cam_owner","bulk_td"})
    Require(!lookup(name),std::string("Indexed private data or an extern declaration for ")+name);
  for (const auto &[name,target]:doc_files)
    if (!at(name,std::string(target)+","))
      throw std::runtime_error(std::string("Wrong native source for ")+name+'\t'+target);
  auto adapter_source=[&](const std::string &name,const std::string &base,bool direct=false) {
    auto *cpp=lookup(direct?name:name+"Cpp");
    auto *adapter=lookup(name+"HC");
    Require(cpp && index_tail(cpp).starts_with(base+".UCPP,") &&
            adapter && index_tail(adapter).starts_with(base+".asm,"),
            "Wrong native implementation for "+name);
  };
  for (const char *name:{"ACDWordsLoad","ACHashAdd","ACSingleFileAdd","ACMainFileLstTraverse",
                         "ACProgressTask","ACInit","AutoCompleteSize"})
    adapter_source(name,"Adam/AutoComplete/ACInit");
  for (const char *name:{"ACDDefGet","ACDDefsGet","ACDWordPtAt","ACDDefsPut","ACDPopUpDef"})
    adapter_source(name,"Adam/AutoComplete/ACFill");
  for (const char *name:{"ACDFillin","ACDDef","ACFillIn","ACMan"})
    adapter_source(name,"Adam/AutoComplete/ACFill",true);
  adapter_source("ACDictGen","Adam/AutoComplete/ACDictGen");
  for (const char *name:{"ACDDictWordsAdd","ACDocRst","ACSkipCrap","ACPriorWordInStr",
                         "ACFillInAdd","ACPutChoices","ACTaskNormal","ACTaskCtrl",
                         "ACTaskAlt","ACTaskEndCB","ACTask","AutoComplete"})
    adapter_source(name,"Adam/AutoComplete/ACTask");
  for (const char *name:{"PopUpDiffMenu","DiffEntriesCompare","DiffSel","DiffSub","DiffBins","ZRepCompare",
                         "Diff","ZipRep"})
    adapter_source(name,"Adam/Opt/Utils/Diff");
  for (const char *name:{"PopUpFindMenu","FindFile",
                         "Find","FileOcc"})
    adapter_source(name,"Adam/Opt/Utils/Find");
  for (const char *name:{"LineRep1","LineRep2","LineRep","SizeRep1","SizeRep2","SizeRep"})
    adapter_source(name,"Adam/Opt/Utils/LineRep");
  for (const char *name:{"LinkChkDoc","LinkChkFile","LinkChk"})
    adapter_source(name,"Adam/Opt/Utils/LinkChk");
  for (const char *name:{"MGFind","Merge2",
                         "Merge","NewFiles"})
    adapter_source(name,"Adam/Opt/Utils/Merge");
  for (const char *name:{"DEPtrCompare","DocWordsFile","LongLinesFile","SUFile",
                         "Sort","Words","LongLines","SU","S2T"})
    adapter_source(name,"Adam/Opt/Utils/StrUtils");
  for (const char *name:{"CursorRemFile","CollapseFile","DocOptEntry","DocOptDoc","DocOptFile","DocOptLst",
                         "CursorRem","Collapse","DocOpt"})
    adapter_source(name,"Adam/Opt/Utils/DocUtils");
  for (const char *name:{"ProfTimerInt","Prof","ProfCompare","ProfRep"})
    adapter_source(name,"Adam/Opt/Utils/Profiler");
  adapter_source("FindWiz","Adam/Opt/Utils/FindWiz");
  adapter_source("HostChgDsk","Adam/Host");
  for (const char *name:{"PopUpColor","PopUpColorLighting","PopUpTransform",
                         "DitherColorDrawIt","DitherColor2","PopUpColorDither"})
    adapter_source(name,"Adam/DolDoc/DocGr");
  for (const char *name:{"TOSStaffIns","TOSStdIns"})
    adapter_source(name,"Adam/Opt/Utils/TOS");
  adapter_source("ToDolDoc","Adam/Opt/Utils/ToDolDoc");
  for (const char *name:{"TXTPutS","Doc2TXT","ToTXT"})
    adapter_source(name,"Adam/Opt/Utils/ToTXT");
  for (const char *name:{"ChkDskConfirm","RedSeaChkDskLst","RedSeaChkDsk",
                         "FAT32ChkDskLst","FAT32ChkDsk","DskChk","RedSeaDrvView",
                         "FAT32DrvView","DrvView","DskView","RedSeaUnusedDrvSpace",
                         "FAT32UnusedDrvSpace","DrvUnused"})
    adapter_source(name,"Adam/ABlkDev/DskChk");
  adapter_source("DskPrt","Adam/ABlkDev/DskPrt");
  for (const char *name:{"Mount2","Mount","Unmount","MountFile"})
    adapter_source(name,"Adam/ABlkDev/Mount");
  for (const char *name:{"ATABlkSel","ATAWaitNotBUSY","ATAWaitDRQ","ATANop","ATACmd",
                         "ATAGetRes","ATAPIWritePktWord","ATAPISetMaxSpeed","ATAPISeek",
                         "ATAPIStartStop","ATAGetDevId","ATAReadNativeMax","ATAPIReadCapacity",
                         "ATAPIReadTrackInfo",
                         "ATAInit","ATAPIWaitReady","ATAReadBlks","ATAProbe","ATAPIReadBlks2",
                         "ATAPIReadBlks","ATARBlks","ATAWriteBlks","ATAPISync","ATAPIClose",
                         "ATAPIWriteBlks","ATAWBlks"})
    adapter_source(name,"Kernel/BlkDev/DskATA");
  for (const char *name:{"ATARep","ATARepFind","ATAIDDrvs","ATAMount","MountIDEAuto"})
    adapter_source(name,"Kernel/BlkDev/DskATAId");
  for (const char *name:{"BootDVDProbe","BootDVDProbeAll","ATARepEntry","ATARepExitAllApplications"})
    adapter_source(name,"Kernel/BlkDev/DskATAId",true);
  for (const char *name:{"DVDImageRead","DVDImageWriteTask","DVDImageWrite"})
    adapter_source(name,"Kernel/BlkDev/DskCDDVDImage");
  for (const char *name:{"BlkDevLockFwdingSet","SysGetI64","GetBaseUnit","BlkDevsInitAll"})
    adapter_source(name,"Kernel/BlkDev/DskAddDev");
  for (const char *name:{"CDate2Dos","Dos2CDate","FATNameTo","FATNameXSum",
                         "FATFromName","DirLongNameFill","FAT32CDirFill","FAT32DirFill","FAT32Cd"})
    adapter_source(name,"Kernel/BlkDev/FileSysFAT");
  adapter_source("ISOInit","Kernel/BlkDev/DskCDDVD");
  for (const char *name:{"RedSeaInit","RedSeaFilesDel","RedSeaFilesFind","RedSeaMkDir"})
    adapter_source(name,"Kernel/BlkDev/FileSysRedSea");
  for (const char *name:{"FAT32Init","FAT32Fmt","FAT32FilesDel","FAT32FilesFind","FAT32MkDir"})
    adapter_source(name,"Kernel/BlkDev/FileSysFAT");
  adapter_source("CopySingleZ","Kernel/BlkDev/DskCopy");
  adapter_source("DrvTypeSet","Kernel/BlkDev/DskFmt");
  for (const char *name:{"SysBadFree","SysBadMAlloc","MemPagAlloc","MemPagTaskAlloc","MemPagTaskFree"})
    adapter_source(name,"Kernel/Mem/MemPag");
  adapter_source("MemPagFree","Kernel/Mem/MemPag",true);
  for (const char *name:{"TaskFocusNext","TaskQueIns","TaskQueRem","TaskQueInsChild"})
    adapter_source(name,"Kernel/Sched");
  for (const char *name:{"JobQueDel","JobCtrlInit","JobRunOne","JobResScan","JobsHndlr"})
    adapter_source(name,"Kernel/Job",true);
  for (const char *name:{"JobResScan","JobResGet","TaskWait","JobsHndlr"})
    adapter_source(name,"Kernel/Job");
  for (const char *name:{"SysTimerRead","HPET","TimeCal"})
    adapter_source(name,"Kernel/KMisc",true);
  for (const char *name:{"PortNop","EndianU16","EndianU32","EndianI64","BCnt",
                         "tS","Blink","Busy","Sleep","Ona2Freq","Freq2Ona","Snd",
                         "ScrnCast","SndRst","Beep","Mute","IsMute","Silent","IsSilent",
                         "SysDbg","IsSysDbg","Raw","IsRaw","SingleUser","IsSingleUser",
                         "DbgMode","IsDbgMode"})
    adapter_source(name,"Kernel/KMisc");
  for (const char *name:{"DefineLoad","DefineLstLoad","DefinePrint","Define","DefineSub","DefineCnt","DefineMatch"})
    adapter_source(name,"Kernel/KDefine");
  for (const std::string name:{"Define","DefineSub","DefineCnt","DefineMatch"})
    check(destination(name),name+"HC:");
  for (const char *name:{"NativeLink","NativeLinkObjects","NativeKernelLink"})
    adapter_source(name,"Compiler/Native/NativeLink");
  adapter_source("NativeKernelImage","Compiler/Native/NativeKernelImage");
  for (const char *name:{"UndefinedDefine","SysDefinesLoad"})
    adapter_source(name,"Kernel/KDefine",true);
  adapter_source("SysGetStr2","Kernel/KDbg");
  for (const char *name:{"DbgHelp","Dbg2","Fault3","Fault2"})
    adapter_source(name,"Kernel/KDbg",true);
  for (const char *name:{"IntsInit","IntFaultHndlrsNew","IntInit1","IntInit2"})
    adapter_source(name,"Kernel/KInts",true);
  adapter_source("IntCore0TimerHndlr","Kernel/KMisc",true);
  for (const char *name:{"TSSNew","MPAPICInit","Core0Init"})
    adapter_source(name,"Kernel/MultiProc",true);
  adapter_source("CoreAPSethInit","Kernel/MultiProc");
  for (const char *name:{"Mem32DevIns","Mem32DevInit","Mem32DevAlloc","Mem32DevFree",
                         "Mem64DevAlloc","Mem64DevFree","UncachedAliasAlloc"})
    adapter_source(name,"Kernel/Mem/MemPhysical",true);
  for (const char *name:{"BIOSTotalMem","BIOSTotalMemHC","Scale2Mem","Scale2MemHC"}) {
    auto *source=lookup(name);
    Require(source && index_tail(source).starts_with("Kernel/Mem/MemPhysical.asm,"),
            std::string("Wrong memory entry for ")+name);
  }
  for (const char *name:{"BlkPoolAdd","BlkPoolInit"})
    adapter_source(name,"Kernel/Mem/BlkPool");
  adapter_source("BlkPoolsInit","Kernel/Mem/BlkPool",true);
  for (const char *name:{"SysGlblsInit","SysGrInit","TimersInit"})
    adapter_source(name,"Kernel/KMain",true);
  adapter_source("KMain","Kernel/KMain");
  for (const char *name:{"LoadOneImport","LoadPass1","LoadPass2","Load","LoadKernel"})
    adapter_source(name,"Kernel/KLoad");
  adapter_source("EdLiteUpdate","Kernel/EdLite",true);
  for (const char *name:{"KDRawPutKey","KDRawPutS","KDInputFilterPutKey","KDInputFilterPutS",
                         "CtrlAltDel","CtrlAltC","CtrlAltD","CtrlAltF","CtrlAltM","CtrlAltN",
                         "CtrlAltT","CtrlAltV","CtrlAltX","CtrlAltCBSet","KeyDevAdd","KeyDevRem"})
    adapter_source(name,"Kernel/KeyDev");
  adapter_source("KeyDevInit","Kernel/KeyDev",true);
  for (const char *name:{"KbdCmdFlush","KbdPktRead"})
    adapter_source(name,"Kernel/SerialDev/Keyboard",true);
  for (const char *name:{"KbdCmdSend","KbdCmdRead","KbdLEDsSet","KbdMsCmdAck",
                         "KbdBuildSC","KbdHndlr"})
    adapter_source(name,"Kernel/SerialDev/Keyboard");
  for (const char *name:{"MsHardPktRead","MsHardRst","KbdMsRst"})
    adapter_source(name,"Kernel/SerialDev/Mouse",true);
  adapter_source("MsHardGetType","Kernel/SerialDev/Mouse");
  for (const std::string name:{"Char2KeyName","ScanCode2KeyName"}) {
    check(destination(name),name+"GuestCpp(");
    check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"GuestCpp,");
  }
  for (const std::string name:{"KeyMapKeyMStrPrint","KeyMapKeyPrint","KeyMapCtrlAltFamily",
                              "KeyMapFamily2","KeyMapFamily"}) {
    check(destination(name+"Cpp"),name+"(");
    check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+",");
  }
  for (const char *name:{"SPutChar","OutStr","MPrintQ","MPrintq"})
    adapter_source(name,"Kernel/StrPrint");
  adapter_source("ArcDetermineCompressionType","Kernel/Compress");
  adapter_source("QSortI64","Kernel/QSort");
  for (const std::string name:{"QSort","QSort2a","QSort2b"}) {
    adapter_source(name,"Kernel/QSort",true);
    check(destination(name),name+"(");
    check(destination(name+"HC"),name+"HC:");
  }
  for (const char *name:{"HasLower","HashFunSegFind","FunSegFind","FunSegCacheAdd",
                         "FunSegCacheFind","StrPrintFunSeg","SrcLineNum","SrcFileName",
                         "PutSrcLink","E","Man"})
    adapter_source(name,"Kernel/FunSeg");
  adapter_source("SrcEdLink","Kernel/FunSeg",true);
  for (const char *name:{"GrPlot0","GrPeek0","GrPutChar","GrPrint","GrVPrint",
                         "GrRect","GrHLine","GrVLine"})
    adapter_source(name,"Adam/Gr/GrBitMap");
  for (const char *name:{"Line","Circle","Ellipse","RegPoly","DCSymmetry3Set","DCReflect"})
    adapter_source(name,"Adam/Gr/GrMath");
  for (const char *name:{"GrLine3","GrLineFat3","GrPrint3","GrVPrint3","GrEllipse3",
                         "GrRegPoly3","GrFillTri0"})
    adapter_source(name,"Adam/Gr/GrPrimatives");
  for (const char *name:{"GrFillPoly3","GrRectB","GrRect3","GrBorder","GrArrow3",
                         "GrTextBox3","GrTextDiamond3","Gr3Mesh","DrawStdMs","DrawWaitMs",
                         "GRScrnCaptureRead","GRScrnCaptureWrite"})
    adapter_source(name,"Adam/Gr/GrComposites");
  for (const char *name:{"DbgWaitForMouse","OutPointer","GrOverlayWord"}) {
    auto *path=lookup(name);
    Require(path,"Missing function with an inline attribute: "+std::string(name));
    const std::string_view row(path);
    check(std::string(row.substr(0,row.find('\n'))),"void "+std::string(name)+"(");
  }
  const auto &topics_doc=text("Doc/Source/Topics.DD");
  for (const char *target:{"$LK,\"DolDoc\",A=\"FL:::/Adam/DolDoc/DocExt.HC,1\"$",
                           "$LK,\"God\",A=\"FL:::/Adam/God/GodExt.HC,1\"$"})
    Require(topics_doc.find(target)!=topics_doc.npos,
            "Missing Adam declaration topic: "+std::string(target));
  std::istringstream help(topics_doc);
  std::string row;
  while (std::getline(help,row)) {
    constexpr std::string_view prefix="$LK,\"",separator="\",A=\"FL:::/";
    const auto at=row.find(separator);
    Require(row.starts_with(prefix) && at!=row.npos && row.ends_with("\"$"),
            "Invalid help topic link "+row);
    const auto start=at+separator.size();
    check(row.substr(start,row.size()-start-2),row.substr(prefix.size(),at-prefix.size()),true);
    topics++;
  }
  Require(topics>0,"Empty DolDoc topic index");
  // The lexer records the line after #help_file. Check the two directives
  // against the installed sources, including the two uses of Streams.DD.
  std::istringstream files(text("Doc/Source/HelpFiles.TXT"));
  std::set<std::pair<std::string,unsigned>> sites;
  while (std::getline(files,row)) {
    std::istringstream fields(row);
    std::string group,doc,src;
    unsigned line=0;
    Require(std::getline(fields,group,'\t') && std::getline(fields,doc,'\t') &&
            std::getline(fields,src,'\t') && fields>>line && fields.eof() && line>2 &&
            doc.starts_with("::/Doc/") && doc.ends_with(".DD.Z") &&
            (src.starts_with("/Kernel/") || src.starts_with("/Compiler/") || src.starts_with("/Adam/")) &&
            src.ends_with(".Z") && sites.emplace(src,line).second,
            "Invalid help file registration "+row);
    const auto path=doc.substr(3,doc.size()-5);
    Require(dvd.contains(path) || dvd.contains(path+".Z"),"Missing help document "+doc);
    src.erase(0,1);
    check(src+","+std::to_string(line-2),"#help_index \""+group+"\"");
    check(src+","+std::to_string(line-1),"#help_file \""+doc.substr(0,doc.size()-5)+"\"");
  }
  Require(sites.size()==33,"Missing native startup help files");
  // EdLinkCvt splits a file link at its last comma. Check the project
  // copy directly so the archive fallback cannot hide missing media.
  std::set<std::string> project_links;
  auto project_link=[&](const std::string &link) {
    if (!project_links.insert(link).second)
      return;
    const auto comma=link.rfind(',');
    const auto file=link.substr(6,comma==link.npos?link.npos:comma-6);
    const auto data=text(file);
    Require(!data.empty(),"Empty project link target: "+link);
    if (link.starts_with("FI:"))
      return;
    Require(comma!=link.npos,"Missing file link argument: "+link);
    auto number=[&](const char *first) {
      size_t value=0;
      const auto *end=link.data()+link.size();
      const auto parsed=std::from_chars(first,end,value);
      Require(parsed.ec==std::errc{} && parsed.ptr==end && value,"Bad link number: "+link);
      return value;
    };
    if (link.starts_with("FL:")) {
      const size_t lines=std::count(data.begin(),data.end(),'\n')+(data.back()!='\n');
      Require(number(link.data()+comma+1)<=lines,"Missing project line: "+link);
      return;
    }
    const auto colon=link.rfind(':');
    const auto count=colon>comma?number(link.data()+colon+1):1;
    const auto needle=link.substr(comma+1,colon>comma?colon-comma-1:link.npos);
    Require(!needle.empty(),"Missing search string: "+link);
    auto pos=data.begin();
    for (size_t i=0;i<count;i++) {
      pos=std::search(pos,data.end(),needle.begin(),needle.end(),[](char a,char b) {
        auto lower=[](char ch) { return ch>='A' && ch<='Z'?ch+32:ch; };
        return lower(a)==lower(b);
      });
      Require(pos!=data.end(),"Missing project text: "+link);
      pos+=needle.size();
    }
  };
  size_t links=0;
  std::set<std::string> names;
  constexpr std::string_view marker="A=\"MN:";
  for (const auto &[path,packed]:dvd) {
    const auto file=SourceName(path);
    if (!file.ends_with(".DD") && !file.ends_with(".HC") && !file.ends_with(".HH") &&
        !file.ends_with(".PRJ"))
      continue;
    const auto source=text(path);
    for (size_t pos=0;(pos=source.find("A=\"F",pos))!=source.npos;) {
      pos+=3;
      const auto target=std::string_view(source).substr(pos);
      if (!(target.starts_with("FI:::/") || target.starts_with("FF:::/") ||
            target.starts_with("FL:::/")) ||
          !(target.substr(6).starts_with("Kernel/") || target.substr(6).starts_with("Compiler/")))
        continue;
      std::string link;
      for (;pos<source.size() && source[pos]!='"';pos++) {
        if (source[pos]=='\\' && pos+1<source.size() && source[pos+1]=='"')
          pos++;
        link+=source[pos];
      }
      project_link(link);
    }
    for (size_t pos=0;(pos=source.find(marker,pos))!=source.npos;) {
      pos+=marker.size();
      const auto end=source.find('"',pos);
      if (end==source.npos)
        break;
      const auto key=source.substr(pos,end-pos);
      pos=end+1;
      if (key.empty() || key.find_first_not_of(
          "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=key.npos)
        continue;
      Require(lookup(key),"Unindexed MN:"+key+" in "+path);
      names.insert(key);
      links++;
    }
  }
  std::cout<<"Verified "<<symbols<<" DolDoc symbols and "<<topics<<" topic links in "
           <<sources.size()<<" source files\n";
  std::cout<<"Resolved "<<links<<" literal MN links to "<<names.size()<<" distinct names\n";
  Require(project_links.contains("FF:::/Kernel/Kernel.PRJ,KStart16:1") &&
          project_links.contains("FF:::/Compiler/CMain.HC,16 ALIGN"),
          "Missing KStart16 project links");
  std::cout<<"Verified "<<project_links.size()<<" distinct kernel and compiler file links\n";
}
