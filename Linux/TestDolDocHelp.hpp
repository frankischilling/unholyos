#pragma once

#include "TestBootDiskHeaders.hpp"
#include "TestBootHomeHeaders.hpp"
#include <iomanip>

static void VerifyAdamHelp(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"(Ed("HI:Ctrls");)");
  test.wait_text("To create a TempleOS graphic ctrl");
  test.snapshot("ctrls-help");
  test.key("esc");
  test.enter_setup(R"(Ed("HI:Profiler");)");
  test.wait_text("The profiler records where the CPU");
  test.snapshot("profiler-help");
  test.key("esc");
  test.enter_setup(R"(Ed("HI:God");)");
  test.wait_text("can puppet you.");
  test.snapshot("god-help");
  std::cout<<"Ctrls, Profiler and God help opened the original documents\n";
}

struct CDocLinkTarget {
  std::string link,path;
  unsigned line=0;
};

static void VerifySourceDestinations(CCharacterGraphicsTest &test,
    const std::vector<CDocLinkTarget> &sources)
{
  // Fill each 64 KiB transfer by byte count. Leave space for the last
  // link and the report, which checks the running total after each upload.
  for (size_t first=0,last;first<sources.size();first=last) {
    const auto id=std::to_string(first);
    const auto file=test.dir/("DocPaths"+id+".HC");
    std::ofstream out(file);
    if (!first)
      out<<R"(I64 dls_ok=0;
U0 DLS(U8 *link,U8 *expected,I64 line=0)
{
  U8 *p=DocLinkFile(link);
  I64 actual=0;
  if (line)
    EdLinkCvt(link,,,&actual);
  if (p && *p==blkdev.boot_drv_let && !StrCmp(p+1,expected) && line==actual)
    dls_ok++;
  else
    "Wrong destination %s -> %s,%d\n",link,p,actual;
  Free(p);
}
)";
    out<<"U0 CheckPaths"<<id<<"(){\n";
    for (last=first;last<sources.size() && out.tellp()<60*1024;last++) {
      const auto &[link,path,line]=sources[last];
      out<<"DLS("<<std::quoted(link)<<","<<std::quoted(":/"+path);
      if (line) out<<","<<line;
      out<<");\n";
    }
    const auto marker="Paths "+id+" done ";
    out<<"\""<<marker<<"%d!\\n\",dls_ok;\n}\nCheckPaths"<<id<<";\n";
    out.close();
    Check(bool(out),"Could not write the source path probe");
    test.vm.ResetDeadline(180s);
    test.upload(file,true,true,true);
    const auto expected=marker+std::to_string(last)+"!";
    const auto screen=test.visible(test.wait([&](const auto &cells) {
      const auto text=CCharacterGraphicsTest::visible(cells);
      const auto pos=text.find(marker);
      return pos!=text.npos && text.find('!',pos)!=text.npos;
    },"Missing source path report",4000));
    if (screen.find(expected)==screen.npos)
      throw std::runtime_error("Wrong DolDoc source destination\n"+screen);
  }
  std::cout<<"DocLinkFile matched "<<sources.size()<<" source paths on the boot drive\n";
}

static void VerifyHelpFiles(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.upload(fs::absolute("Linux/Fixtures/HelpFilesProbe.HC"),true,true,true);
  const auto [rows,opened,links]=test.addresses("HELPROWS ",{8192,8,8},1800);
  const auto bytes=FileRead(CaptureGuestFile(test.vm,test.dir/"help-files.bin",rows,8192));
  std::istringstream input(std::string(bytes.begin(),std::find(bytes.begin(),bytes.end(),0)));
  std::vector<std::string> names;
  std::string row;
  while (std::getline(input,row))
    names.push_back(row);
  std::sort(names.begin(),names.end());
  std::ifstream original("Linux/Fixtures/HelpFiles.TXT");
  for (const auto &name:names)
    Check(std::getline(original,row) && row==name,("Unexpected help registration "+name).c_str());
  Check(names.size()==43 && !std::getline(original,row),"Missing TempleOS help registration");
  Check(ReadPhysical<1>(test.vm,opened)[0]==names.size(),"Could not open every help document");
  Check(ReadPhysical<1>(test.vm,links)[0]==names.size(),"Wrong help directive source or line");
  std::cout<<"Verified "<<names.size()<<" help registrations, documents and source links\n";
}

static void VerifySymbolDestinations(CCharacterGraphicsTest &test,bool hard_drive)
{
  test.vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/DocIndexProbe.HC"),true,true,true);
  const auto screen=test.visible(test.wait([](const auto &cells) {
    const auto text=CCharacterGraphicsTest::visible(cells);
    auto pos=text.find("Index rows ");
    if (pos==text.npos)
      pos=text.find("Index check failed ");
    return pos!=text.npos && text.find(" DONE",pos)!=text.npos;
  },"Missing DolDoc symbol report",4800));
  std::smatch m;
  if (!std::regex_search(screen,m,std::regex(R"(Index rows (\d+) (\d+) (\d+) (\d+) DONE)")))
    throw std::runtime_error("Invalid DolDoc symbol destination\n"+screen);
  const auto total=std::stoul(m[1]),checked=std::stoul(m[2]);
  const auto direct=std::stoul(m[3]),live=std::stoul(m[4]);
  if (total<14000 || checked>total || checked!=direct+live ||
      (hard_drive ? checked<100 : checked!=total || !live))
    throw std::runtime_error("Incomplete DolDoc symbol scan\n"+screen);
  std::cout<<"EdLinkCvt and DocLinkFile matched "<<direct<<" indexed and "
           <<live<<" live destinations out of "<<total<<" symbols\n";
  test.vm.ResetDeadline(90s);
}

static std::array<uint64_t,3> VerifyDolDocOverview(CCharacterGraphicsTest &test,bool hard_drive)
{
  if (!test.reference) {
    test.prompt=hard_drive?"D:/Home>":"T:/Home>";
    test.verify_editor_input=true;
    test.enter_setup(R"(Ed("MN:Tmp");)");
    test.wait_text("U0 Tmp()");
    test.wait_text("OnceExe;");
    test.key("shift-esc");
  }
  test.upload(fs::absolute("Linux/Fixtures/HeaderLayout.HC"),true,true,true);
  test.wait_text("Header layout FFF DONE");
  test.upload(fs::absolute("Linux/Fixtures/NativeR9Probe.HC"),true,true,true);
  test.wait_text("Native R9 FF DONE");
  std::cout<<"Verified R9 masks, register contents and argument cleanup across 26 calls\n";
  std::cout<<"Verified class members, callback declarations and parameter slots\n";
  test.upload(fs::absolute("Linux/Fixtures/GlobalStorage.HC"),true,true,true);
  test.wait_text("Global storage FFFF DONE");
  if (!test.reference) {
    test.upload(fs::absolute("Linux/Fixtures/ResidentStorage.HC"),true,true,true);
    test.wait_text("Resident storage 1 1 DONE");
  }
  std::cout<<"Verified global flags, memory charges and pointer defaults\n";
  VerifyHelpFiles(test);
  test.upload(fs::absolute("Linux/Fixtures/DocHomeLinks.HC"),true,true,true);
  test.wait_text("Home link paths 8 DONE");
  std::cout<<"Verified inherited Home names, installed files and editor searches\n";
  test.enter_setup(R"(Ed("HI:DolDoc/Task");)");
  test.wait_text("There is one");
  test.wait_text("Fs->display_doc");
  test.key("shift-esc");
  test.wait_text("/Home>");
  test.enter_setup(R"("DDH %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("DDH ",{16,1,1});
  test.enter_setup(R"("DDP %X %X %X\n",&progress1,&progress1_max,progress1_desc;)");
  const auto progress=test.addresses("DDP ",{8,8,48});
  Check(progress[1]==progress[0]+8,"Unexpected help progress layout");
  // Who opens each source to read its help comment. Give the report its
  // own deadline so it cannot consume the later editor checks' time.
  test.vm.ResetDeadline(180s);
  test.enter_setup(R"(Ed("HI:DolDoc");)");
  unsigned polls=0,last_change=0;
  uint64_t completed=0,total=0;
  const auto heading=test.visible(test.wait([&](const auto &cells) {
    const auto screen=CCharacterGraphicsTest::visible(cells);
    if (screen.find("DolDoc in memory")!=std::string::npos)
      return true;
    if (++polls%10==0) {
      const auto [done,count]=ReadPhysical<2>(test.vm,progress[0]);
      if (count)
        total=count;
      if (done>completed && done<=count) {
        completed=done;
        last_change=polls;
      }
      if (polls-last_change>=900)
        throw std::runtime_error("DolDoc help stalled after "+std::to_string(completed)+
            " of "+std::to_string(total)+" entries\n"+screen);
    }
    return false;
  },"Missing DolDoc help heading",4800));
  test.vm.ResetDeadline(90s);
  std::cout<<"DolDoc help appeared after "<<polls<<" polls, last observed "
           <<completed<<" of "<<total<<" entries\n";
  test.click_cell(heading.find("DolDoc in memory"),mouse);
  test.wait_text("DolDoc Overview");
  test.wait_text("DolDoc is a TempleOS document type");
  test.snapshot("doldoc-overview");
  std::cout<<"DolDoc help opened the original document\n";
  if (test.reference)
    return mouse;
  test.key("shift-esc");
  test.wait_text("DolDoc in memory");
  test.key("shift-esc");
  test.wait_text("/Home>");
  test.upload(fs::absolute("Linux/Fixtures/DocIndexChanges.HC"),true,true,true);
  test.wait_text("Source index edits 3FFF FFF DONE");
  std::cout<<"Verified source links after archive edits, deletion and resident file changes\n";
  test.enter_setup(R"(Ed("MN:TaskRegAddr");)");
  test.wait_text("I64 *TaskRegAddr(CTask *task,I64 reg_num)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KDbg.UCPP,TaskRegAddr");)");
  test.wait_text("int64_t *TaskRegAddr(CTask *task");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KDbg.asm,TaskRegAddrHC:2");)");
  test.wait_text("HOLYC_CPP TaskRegAddrHC,TaskRegAddr,2");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:UpdateRegVarImg");)");
  test.wait_text("U0 UpdateRegVarImg(CHashFun *tmpf");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/ADbg.UCPP,UpdateRegVarImgCpp");)");
  test.wait_text("void UpdateRegVarImgCpp(const CHashFun");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/ADbg.asm,UpdateRegVarImgHC:2");)");
  test.wait_text("HOLYC_CPP UpdateRegVarImgHC,UpdateRegVarImgCpp,3");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:DocGoToLine");)");
  test.wait_text("public Bool DocGoToLine(CDoc *doc");
  test.snapshot("doldoc-find-link");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocFind.asm,DocGoToLineHC:2");)");
  test.wait_text("HOLYC_COMMAND DocGoToLineHC,DocGoToLineCpp");
  test.snapshot("doldoc-wrapper-link");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:DocUndoDel");)");
  test.wait_text("U0 DocUndoDel(CDoc *,CDocUndo *u)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocNew.asm,DocUndoDelHC:2");)");
  test.wait_text("HOLYC_COMMAND DocUndoDelHC,DocUndoDelCpp,2");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:DocEntryNewBase");)");
  test.wait_text("CDocEntry *DocEntryNewBase(CDoc *doc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocNew.UCPP,DocEntryNewBaseCpp");)");
  test.wait_text("CDocEntryBase *DocEntryNewBaseCpp(CDoc &doc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocNew.asm,DocEntryNewBaseHC:2");)");
  test.wait_text("HOLYC_COMMAND DocEntryNewBaseHC,DocEntryNewBaseCpp,6");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocNew.asm,DocEntryNewTagHC:2");)");
  test.wait_text("HOLYC_COMMAND DocEntryNewTagHC,DocEntryNewTagCpp,3");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocFind.UCPP,DocGoToLineCpp");)");
  test.wait_text("bool DocGoToLineCpp(CDoc *doc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KMain.HC,StartOS");)");
  test.wait_text("try ExeFile");
  test.snapshot("doldoc-original-source-link");
  test.key("shift-esc");
  test.cmd(R"(CDoc *link_doc=DocRead("::/Kernel/KLoad.HC.Z");)");
  test.cmd(R"("Archived drive link %d\n",DocLinkChk(link_doc,"FF:D:/Kernel/KStart32.HC,CPatchTableAbsAddr");)");
  test.wait_text("Archived drive link 1");
  test.cmd(R"(DocDel(link_doc);link_doc=DocRead("::/Kernel/KLoad.HC.Z");)");
  test.cmd(R"("Project drive link %d\n",DocLinkChk(link_doc,"FF:D:/Kernel/KStart32.HC,CPatchTableAbsAddr");)");
  test.wait_text("Project drive link 1");
  test.cmd("DocDel(link_doc);");
  test.enter_setup(R"(Ed("FF:::/Kernel/Kernel.PRJ,KStart16:1");)");
  test.wait_text("#include \"KStart16\"");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/CMain.HC,16 ALIGN");)");
  test.wait_text("Needs 16 ALIGN");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("HI:Circular Queue");)");
  test.wait_text("Data Types/Circular Queue");
  test.snapshot("doldoc-source-topic");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:CompileDemo");)");
  test.wait_text("F64 CompileDemo(U8 *st)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:BinRep");)");
  test.wait_text("public Bool BinRep(U8 *filename)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ST_LINK_TYPES");)");
  test.wait_text("CDefineListInit{\"ST_LINK_TYPES\"");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:progress4_max");)");
  test.wait_text("I64 progress4_max;");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ToUpper");)");
  test.wait_text("IC_TOUPPER I64 ToUpper");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:Bsf");)");
  test.wait_text("IC_BSF I64 Bsf(");
  test.key("shift-esc");
  test.cmd("I64 bsf_line,bt_line,len_line;");
  test.cmd(R"(EdLinkCvt("MN:Bsf",,,&bsf_line);EdLinkCvt("MN:Bt",,,&bt_line);)");
  test.cmd(R"(EdLinkCvt("MN:StrLen",,,&len_line);)");
  test.cmd(R"("Source rows %d %d %d\n",bsf_line,bt_line,len_line;)");
  test.wait_text("Source rows 10 14 61");
  test.enter_setup(R"(Ed("MN:DBG16_PUTS");)");
  test.wait_text("DBG16_PUTS::");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:Beeps");)");
  test.wait_text("_extern _BEEPS U0 Beeps(I64 cnt);");
  test.key("shift-esc");
  return mouse;
}

static void VerifyDolDocSources(CCharacterGraphicsTest &test)
{
  // Keep interactive navigation above and below. Run the path comparisons
  // inside the guest to avoid typing a command for every symbol.
  std::vector<CDocLinkTarget> sources;
  auto verify_source=[&](std::string_view link,std::string_view path) {
    sources.push_back({std::string(link),std::string(path)});
  };
  // Read the destinations in Terry A. Davis's boot article, including
  // repeated links to Kernel.PRJ and the glossary search for Adam Task.
  const auto boot_bytes=FileRead("Doc/Boot.DD");
  const std::string boot(boot_bytes.begin(),boot_bytes.end());
  const auto boot_count=sources.size();
  for (size_t pos=0;(pos=boot.find("$LK,\"",pos))!=boot.npos;) {
    pos+=5;
    const auto end=boot.find('$',pos);
    Check(end!=boot.npos && end>pos && boot[end-1]=='"',"Truncated link in Doc/Boot.DD");
    const auto attr=boot.find("\",A=\"",pos);
    if (attr<end)
      pos=attr+5;
    const auto link=boot.substr(pos,end-pos-1);
    if (link.starts_with("MN:")) {
      verify_source(link,"Adam/Opt/Boot/"+link.substr(3)+".HC");
    } else if (link=="::/StartOS.HC") {
      verify_source(link,"Doc/Source/StartOS.HC.Z");
    } else {
      Check(link.starts_with("FI:::/") || link.starts_with("FF:::/"),
            ("Unexpected link in Doc/Boot.DD: "+link).c_str());
      auto name=link.substr(6);
      if (auto comma=name.find(',');comma!=name.npos)
        name.resize(comma);
      if (!name.starts_with("Adam/Opt/Boot/"))
        name+=".Z";
      verify_source(link,name);
    }
    pos=end+1;
  }
  Check(sources.size()==boot_count+21,"Missing links in Doc/Boot.DD");
  verify_source("FI:::/Doc/Boot.DD","Doc/Boot.DD.Z");
  verify_source("FI:::/Doc/UnholyBoot.DD","Doc/UnholyBoot.DD.Z");
  verify_source("FI:::/Downloads/ReadMe.TXT","Downloads/ReadMe.TXT");
  verify_source("FI:::/Downloads/Linux/TOSZ.CPP","Downloads/Linux/TOSZ.CPP");
  verify_source("FI:::/Downloads/TemplarLetters/TSheikhs/171207SerialPort.DD",
                "Downloads/TemplarLetters/TSheikhs/171207SerialPort.DD.Z");
  test.enter_setup(R"(Ed("FI:::/Doc/Boot.DD");)");
  test.wait_text("Booting A PC");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FI:::/Doc/UnholyBoot.DD");)");
  test.wait_text("Booting from DVD");
  test.key("shift-esc");
  for (const char *file:{"MakeHome.HC","HomeSys.HC","HomeKeyPlugIns.HC","HomeWrappers.HC",
                         "HomeLocalize.HC","Once.HC","Misc/OSInstall.HC"})
    verify_source(std::string("FI:::/")+file,std::string(file)+".Z");
  verify_source("MN:VMInstallDrv","Misc/OSInstall.HC.Z");
  verify_source("MN:VMInstallWiz","Misc/OSInstall.HC.Z");
  for (const char *file:{"PersonalMenu.DD","PersonalNotes.DD","HomeWrappers.HC","HomeSys.HC"}) {
    const auto archive=std::string("Doc/Source/")+file+".Z";
    verify_source("::/"+archive,archive);
  }
  for (const char *link:{"::/TempleOS/Adam/Snd/HDCfg.HC.Z",
                         "FI:::/TempleOS/Adam/Snd/HDCfg.HC",
                         "FF:::/TempleOS/Adam/Snd/HDCfg.HC,HDCfgSave",
                         "FI:::/Home/Supplemental/Sup1HDAudio/HDCfg.HC"})
    verify_source(link,"Home/Supplemental/Sup1HDAudio/HDCfg.HC.Z");
  verify_source("FI:::/Home/Sup1/Sup1HDAudio/HDCfg.HC","Home/Sup1/Sup1HDAudio/HDCfg.HC.Z");
  for (const char *game:{"Chess","MissileDefense","Rocks"}) {
    const auto link=std::string("::/TempleOS/Demo/Games/")+game;
    const auto path=std::string("Home/Supplemental/Sup1Games/")+game+".HC.Z";
    verify_source(link,path);
    verify_source("FI:"+link+".HC",path);
    verify_source("PI:"+link+".HC.Z",path);
  }
  verify_source("::/TempleOS/Apps/Pilgrims/Run","Home/Supplemental/Sup1Games/Pilgrims/Pilgrims.HC.Z");
  verify_source("::/TempleOS/Demo/Graphics/Bling","Home/Supplemental/Sup1Graphics/Bling.HC.Z");
  verify_source("::/templeos/demo/graphics/bling.hc.z","Home/Supplemental/Sup1Graphics/Bling.HC.Z");
  for (const char *name:{"Rocks2.HC","Rocks.DD","Rocks.HC.BAK","Rocks/H.HC"})
    verify_source(std::string("::/TempleOS/Demo/Games/")+name,
                  std::string("TempleOS/Demo/Games/")+name);
  test.enter_setup(R"(Ed("FF:::/TempleOS/Adam/Snd/HDCfg.HC,HDCfgSave");)");
  test.wait_text("U0 HDCfgSave()");
  test.key("shift-esc");
  for (const char *name:{"DefineLoad","DefineLstLoad"}) {
    verify_source(std::string("MN:")+name+"Cpp","Kernel/KDefine.UCPP");
    verify_source(std::string("MN:")+name+"HC","Kernel/KDefine.asm");
  }
  verify_source("MN:BDVD_READ_MSG","Adam/Opt/Boot/BootDVD.asm");
  verify_source("MN:EFI_ENTER","Adam/Opt/Boot/BootEFI.asm");
  verify_source("MN:EfiMain","Adam/Opt/Boot/BootEFI.UCPP");
  verify_source("MN:CNativeLinkObject","Compiler/Native/NativeLink.UHPP");
  verify_source("MN:NativeLinkCpp","Compiler/Native/NativeLink.UCPP");
  verify_source("MN:NativeKernelLinkFilesHC","Compiler/Native/NativeLink.asm");
  verify_source("MN:NativeKernelImageHC","Compiler/Native/NativeKernelImage.asm");
  verify_source("MN:CmpBufBinCpp","Compiler/CMain.UCPP");
  for (const char *name:{"NativeKernelImageFileCpp","KernelImageSize","SizeExpression",
                         "BootCode","BootImport","KernelImageMount"})
    verify_source(std::string("MN:")+name,"Compiler/Native/NativeKernelImageIO.UCPP");
  verify_source("MN:Bsf","Kernel/KernelB.HH.Z");
  verify_source("MN:progress4_max","Kernel/KernelB.HH.Z");
  verify_source("MN:IC_ADD","Compiler/CompilerA.HH.Z");
  test.vm.ResetDeadline(120s);
  for (const auto &entry:KernelBindings::functions) {
    const std::string source=entry.source;
    auto path=source.substr(0,source.find(','));
    if (path=="Kernel/KernelC.HH")
      path+=".Z";
    const auto link=std::string("MN:")+entry.name;
    verify_source(link,path);
    if (path=="Kernel/KHashB.HC.Z") {
      verify_source(link+"Cpp","Kernel/KHashB.UCPP");
      verify_source(link+"HC","Kernel/KUtils.asm");
    }
  }
  verify_source("MN:HashDefineLstAddHolyC","Kernel/KHashB.UCPP");
  verify_source("MN:HashGenericAddGuestCpp","Kernel/KHashB.UCPP");
  test.vm.ResetDeadline(90s);
  test.enter_setup(R"(Ed("MN:Yield");)");
  test.wait_text("_extern _YIELD U0 Yield()");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/Sched.asm,_YIELD:2");)");
  test.wait_text("_YIELD:");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:StrUtil");)");
  test.wait_text("U8 *StrUtil(U8 *_src,I64 flags)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/StrA.UCPP,StrUtilCpp");)");
  test.wait_text("char *StrUtilCpp(char *_src, int64_t flags)");
  test.key("shift-esc");
  test.vm.ResetDeadline(90s);
  verify_source("MN:TRUE","Kernel/KernelA.HH.Z");
  verify_source("MN:MRT_RAM","Kernel/KernelA.HH.Z");
  verify_source("MN:GR_WIDTH","Kernel/KernelA.HH.Z");
  verify_source("MN:ACD_WORD_FILENAME","Kernel/KernelA.HH.Z");
  verify_source("FF:::/Kernel/KernelA.HH,ACD_DEF_FILENAME_Z","Kernel/KernelA.HH.Z");
  verify_source("FF:::/Kernel/KernelA.UHPP,ACD_DEF_FILENAME_Z","Kernel/KernelA.UHPP");
  verify_source("MN:ACDWordsLoadCpp","Adam/AutoComplete/ACInit.UCPP");
  verify_source("MN:ACDWordsLoadHC","Adam/AutoComplete/ACInit.asm");
  verify_source("MN:ACDDefsPutHC","Adam/AutoComplete/ACFill.asm");
  verify_source("MN:AutoCompleteHC","Adam/AutoComplete/ACTask.asm");
  verify_source("MN:MakeAll","Adam/Opt/Boot/BootHDIns.HC");
  verify_source("MN:BootHDNative","Adam/Opt/Boot/BootHDInsCmd.UCPP");
  verify_source("MN:BootInsLoad","Adam/Opt/Boot/BootHDInsCmd.asm");
  verify_source("MN:TimeFileRead","Apps/TimeClock/TimeClk.HC");
  verify_source("MN:Budget","Apps/Budget/BgtMain.HC.Z");
  verify_source("MN:VocabQuiz","Apps/Vocabulary/VocabQuiz.HC");
  verify_source("MN:PSMR_FLAT","Apps/Psalmody/PsalmodyMain.HC.Z");
  verify_source("MN:CompileDemo","Demo/CompileDemo.HC");
  // Check source rows before the interpreter has seen the assembly.
  auto assembly=[&](const char *path,std::initializer_list<std::pair<const char *,unsigned>> names) {
    for (auto [name,line]:names)
      sources.push_back({std::string("MN:")+name,path,line});
  };
  assembly("Demo/Asm/AsmHelloWorld.HC",{{"_HELLO_WORLD",33}});
  assembly("Demo/Asm/AsmAndC1.HC",{{"_BEEPS",14},{"Beeps",38}});
  assembly("Demo/Asm/AsmAndC2.HC",{{"_BEEPS2",20},{"Beeps2",55}});
  assembly("Demo/Asm/BuzzFizz.HC",{{"_BUZZ_FIZZ",8}});
  assembly("Demo/Asm/PutDec.HC",{{"PUT_DEC_U64",2},{"_DO_IT",41}});
  assembly("Demo/Asm/DivByHand.HC",{{"_DIV_U64_BY_U64",2},{"DivU64ByU64",20}});
  assembly("Demo/Asm/MulByHand.HC",{{"_MUL_BY_HAND_U8_U8_TO_U16",24},{"MulU8",49},
                                   {"_MUL_U64_U64_TO_U128",34},{"MulU64",56}});
  assembly("Demo/Lectures/FixedPointAdvanced.HC",{{"_ASM_FIXED_POINT",23},{"_ASM_FLOAT",49},
                                                 {"AsmFixedPt",73},{"AsmFloat",74}});
  assembly("Demo/Lectures/InterruptDemo.HC",{{"F_UNARY_MINUS_INT",11},{"F_UNARY_MINUS_CALL",21},
                                            {"_F_UM_INT",31},{"_F_UM_CALL",41},
                                            {"UnaryMinusInt",50},{"UnaryMinusCall",51}});
  assembly("Demo/Lectures/Optimization.HC",{{"LIMIT",17},{"_BADLY_UNOPTIMIZED",19},
                                           {"_WELL_OPTIMIZED1",30},{"_WELL_OPTIMIZED2",38},
                                           {"_WELL_OPTIMIZED3",60},{"Loop1",68},
                                           {"Loop2",69},{"Loop3",70},{"Loop4",71}});
  assembly("Demo/Lectures/Ring3.HC",{{"INT_TO_RING0",15}});
  assembly("Demo/Progress.HC",{{"_PROGRESS_DEMO",71},{"AsmProgressDemo",79}});
  assembly("Apps/Elijah/SIMD.HC",{{"_HQ_SSE_BEGIN",7},{"_HQ_SSE_END",24},{"_ELIJAH_SIMD_LEVEL",34},
                                  {"_ELIJAH_DOTS_SSE2",75},{"_HQ_QUANT",184},{"_HQ_ROT",324},
                                  {"_HQ_GLU",438},{"_HQ_SPLITPROBS",537},{"_ELIJAH_DOT32",724},
                                  {"_HQ_PROBS",807},{"_ELIJAH_DOTS_AVX",989},{"ElijahSIMDLevel",1133},
                                  {"ElijahDotsSSE2Stride",1134},{"ElijahDotsAVX",1139},
                                  {"ElijahDot32",1141},{"HQProbs",1143},{"HQQuant",1145},
                                  {"HQRot",1147},{"HQGlu",1149},{"HQSSEBegin",1151},
                                  {"HQSSEEnd",1152},{"HQSplitProbs",1153}});
  verify_source("MN:WordSearch","Demo/WordSearch.HC");
  verify_source("MN:OnceDemo","Demo/OnceDemo.HC");
  verify_source("MN:TOS_CFG","Demo/AcctExample/TOS/TOSCfg.HC.Z");
  verify_source("MN:ST_FAMLY_PHOTOS","Demo/AcctExample/TOS/TOSExt.HC.Z");
  verify_source("MN:FindSrc","Home/Snippets/FindSrc.HC");
  verify_source("MN:ISO3Include","Home/Snippets/LoadISO3.HC");
  verify_source("MN:ISO3ClassRep","Home/Snippets/LoadISO3.HC");
  verify_source("MN:RunGodDict","Home/Snippets/RunGodDict.HC");
  verify_source("MN:ACDWord","Home/Supplemental/Sup1Words/GodDict.HC.Z");
  verify_source("MN:GodDict","Home/Supplemental/Sup1Words/GodDict.HC.Z");
  verify_source("MN:BinRep","Home/Supplemental/Sup1Utils/BinRep.HC.Z");
  verify_source("MN:Rezip","Home/Supplemental/Sup1CodeScraps/Rezip.HC.Z");
  verify_source("MN:DbgFunFind","Home/Supplemental/Sup1CodeScraps/DocIDE.HC.Z");
  assembly("Home/Supplemental/Sup1CodeScraps/Dbg16.HC.Z",{{"DBG16_PUT_CHAR",1},
           {"DBG16_PUTS",9},{"DBG16_INIT",18},{"DBG16_PT",26}});
  assembly("Home/Supplemental/Sup1Videos/NewOS.HC.Z",{{"S1_START",3},{"S1_DAP",33},
           {"S1_DAP_BLK_CNT",35},{"S1_DAP_BLK",39},{"S1_END",41},{"S2_START",43},{"S2_END",54}});
  for (const char *name:{"Mem2MegAlloc","Mem2MegUncachedAlloc","Mem2MegWriteThruAlloc",
                         "Mem2MegFree","HeapCtrlBPInit"})
    verify_source(std::string("MN:")+name,"Home/Supplemental/Sup1CodeScraps/Mem/Mem2Meg.HC.Z");
  for (const char *name:{"IntPageFault","PageTableDemo"})
    verify_source(std::string("MN:")+name,"Home/Supplemental/Sup1CodeScraps/Mem/PageTableEntries.HC.Z");
  verify_source("MN:BootDVDIns","Adam/Opt/Boot/BootDVDIns.HC");
  verify_source("MN:BootRAM","Adam/Opt/Boot/BootRAM.HC");
  verify_source("MN:_HI_CALL","Adam/Opt/Boot/BootRAM.HC");
  verify_source("MN:_HI_MEMCPY","Adam/Opt/Boot/BootRAM.HC");
  verify_source("MN:C32_ADD","Kernel/PCIBIOS.asm");
  verify_source("MN:MEM_PML2","Kernel/Mem/PageTables.asm");
  verify_source("MN:cmp_templates","Compiler/CompilerB.UHPP");
  verify_source("MN:CMP_TEMPLATES","Compiler/Templates.asm");
  verify_source("MN:BDVD_BLK_LO","Adam/Opt/Boot/BootDVD.HC");
  verify_source("MN:BHD_CODE","Adam/Opt/Boot/BootHD.HC");
  verify_source("MN:BMHD_BLK_CNT","Adam/Opt/Boot/BootMHD.HC");
  verify_source("MN:BMHD2_BLK_ARRAY","Adam/Opt/Boot/BootMHD2.HC");
  verify_source("MN:BHD_START","Adam/Opt/Boot/BootHD.HC");
  verify_source("MN:MODULE_SIZE","Adam/Opt/Boot/BootMHD2.HC");
  verify_source("MN:BOOT_HIGH_LOC_HD","Adam/Opt/Boot/BootHD.HC");
  for (const auto &home:home_signatures)
    verify_source("MN:"+std::string(home.name),std::string(home.source.substr(0,home.source.find(','))));
  test.vm.ResetDeadline(90s);
  verify_source("MN:GR_HEIGHT","Kernel/KernelA.HH.Z");
  verify_source("FF:::/Compiler/CompilerDefines.inc,IC_ADD","Compiler/CompilerDefines.inc");
  verify_source("FF:::/Compiler/RuntimeFileUtils.inc,PopUpDiffMenu","Compiler/RuntimeFileUtils.inc");
  verify_source("MN:AMATH_INVERSE","Adam/AMath.inc");
  verify_source("MN:HOLYC_CPP","Kernel/KernelA.inc");
  verify_source("MN:KCFG_FIELD","Kernel/KCfgMembers.inc");
  verify_source("MN:COMPILER_BIND","Kernel/KLoad.UCPP");
  verify_source("MN:UNHOLYCPP_MASK","Kernel/KernelA.UHPP");
  for (auto *name:{"SPHT_ELEM_CODE","GR_PEN_BRUSHES_NUM","GR_SCRN_ZOOM_MAX",
                   "gr","TEXT_ROWS","TEXT_COLS"})
    verify_source(std::string("MN:")+name,"Adam/Gr/GrGlbls.HC");
  verify_source("MN:ST_RAINBOW_10","Adam/Gr/GrPalette.UCPP");
  verify_source("MN:GrPaletteInit","Adam/Gr/GrPalette.UCPP");
  verify_source("MN:ST_SPRITE_ED_MENU","Adam/Gr/SpriteEd.UCPP");
  verify_source("MN:ST_SPRITE_BITMAP_MENU","Adam/Gr/SpriteBitMap.UCPP");
  for (const char *name:{"GrInit3","GrInit4"}) {
    const auto link=std::string("MN:")+name;
    const std::string base=name[6]=='3' ? "Adam/Gr/SpriteEd" : "Adam/Gr/SpriteBitMap";
    verify_source(link,base+".HC");
    verify_source(link+"Cpp",base+".UCPP");
    verify_source(std::string("MN:gr_init")+name[6]+"_lists",base+".UCPP");
    verify_source(link+"GuestHC",base+".asm");
  }
  verify_source("MN:ST_SPRITE_ELEM_TYPES","Adam/Gr/GrInitA.UCPP");
  verify_source("MN:ST_SPRITE_ELEM_CODES","Adam/Gr/GrInitA.UCPP");
  verify_source("MN:GrInit1","Adam/Gr/GrInitA.HC");
  verify_source("MN:GrInit1Cpp","Adam/Gr/GrInitA.UCPP");
  verify_source("MN:GrInit1GuestHC","Adam/Gr/GrInitA.asm");
  for (const char *name:{"WinZBufFill","WinZBufUpdate","GrSetUpTables","GrInit2"}) {
    const auto link=std::string("MN:")+name;
    verify_source(link,"Adam/Gr/GrInitB.HC");
    verify_source(link+"GuestHC","Adam/Gr/GrInitB.asm");
  }
  verify_source("MN:WinZBufFillCpp","Adam/Gr/GrInitB.UCPP");
  verify_source("MN:ST_DAYS_OF_WEEK","Kernel/KDefine.UCPP");
  verify_source("MN:ST_ARG_TYPES","Compiler/CInit.UCPP");
  verify_source("MN:ST_DOC_FLAGS","Adam/DolDoc/DocInit.UCPP");
  verify_source("MN:MODR_RIP_REL","Compiler/BackLib.UCPP");
  verify_source("MN:SLASH_OP_DIV","Compiler/CompilerB.UHPP");
  verify_source("MN:PE_DO_BINARY_OP","Compiler/PrsExp.UCPP");
  for (const auto &e:PopUpHeaders::editor_defines) {
    const std::string source=e.source;
    verify_source(std::string("MN:")+e.name,"Adam/DolDoc/"+source.substr(0,source.find(',')));
  }
  verify_source("FF:::/Adam/DolDoc/DolDoc.UHPP,LK_MAN_PAGE","Adam/DolDoc/DolDoc.UHPP");
  test.vm.ResetDeadline(90s);
  for (const auto &entry:InputHeaders::desktop) {
    const std::string source=entry.source;
    verify_source(std::string("MN:")+entry.name,"Adam/"+source.substr(0,source.find(',')));
  }
  for (auto name:{"wall","CWallPaperGlbls","CTaskWallPaperData"})
    verify_source(std::string("MN:")+name,"Adam/WallPaper.HC.Z");
  for (auto name:{"in_plot_l","in_plot_r"})
    verify_source(std::string("MN:")+name,"Adam/InFile.HC.Z");
  verify_source("FF:::/Adam/WallPaper.UHPP,struct CWallPaperGlbls","Adam/WallPaper.UHPP");
  verify_source("FF:::/Adam/WallPaper.UCPP,void WallPaper(","Adam/WallPaper.UCPP");
  verify_source("FF:::/Adam/TaskSettings.UCPP,void SettingsPop2(","Adam/TaskSettings.UCPP");
  verify_source("FF:::/Adam/InFile.UCPP,bool InSetMsPlotCpp(","Adam/InFile.UCPP");
  verify_source("MN:InSetMsPlotHC","Adam/InFile.asm");
  verify_source("MN:InPrintHC","Adam/InFile.asm");
  verify_source("MN:DrawCtrlBttnHC","Adam/Ctrls/CtrlsBttn.asm");
  test.vm.ResetDeadline(90s);
  verify_source("FI:::/Compiler/BackLib.HC","Compiler/BackLib.HC.Z");
  verify_source("FI:::/Doc/Source/Compiler/BackLib.HC","Doc/Source/Compiler/BackLib.HC.Z");
  verify_source("FF:::/Kernel/Kernel.PRJ,KStart16:1","Kernel/Kernel.PRJ.Z");
  verify_source("FF:::/Compiler/CMain.HC,16 ALIGN","Compiler/CMain.HC.Z");
  verify_source("FI:::/Compiler/Compiler.PRJ","Compiler/Compiler.PRJ.Z");
  test.enter_setup(R"(Ed("MN:SLASH_OP_DIV");)");
  test.wait_text("0x0000000000F7F606");
  test.key("shift-esc");
  verify_source("MN:KeyDevInit","Kernel/KeyDev.HC.Z");
  verify_source("MN:UndefinedDefine","Kernel/KDefine.HC.Z");
  verify_source("MN:SysDefinesLoad","Kernel/KDefine.HC.Z");
  verify_source("MN:SysGetStr2","Kernel/KDbg.HC.Z");
  for (const char *name:{"DbgHelp","Dbg2","Fault3","Fault2"})
    verify_source(std::string("MN:")+name,"Kernel/KDbg.HC.Z");
  for (const char *name:{"IntsInit","IntFaultHndlrsNew","IntInit1","IntInit2"})
    verify_source(std::string("MN:")+name,"Kernel/KInts.HC.Z");
  verify_source("MN:IntCore0TimerHndlr","Kernel/KMisc.HC.Z");
  for (const char *name:{"TSSNew","CPUStructInit","MPAPICInit","CoreAPSethInit","Core0Init"})
    verify_source(std::string("MN:")+name,"Kernel/MultiProc.HC.Z");
  for (const char *name:{"Mem32DevIns","Mem32DevInit","UncachedAliasAlloc","BIOSTotalMem"})
    verify_source(std::string("MN:")+name,"Kernel/Mem/MemPhysical.HC.Z");
  verify_source("MN:BlkPoolsInit","Kernel/Mem/BlkPool.HC.Z");
  for (const char *name:{"LoadOneImport","LoadPass1","LoadPass2","LoadKernel"})
    verify_source(std::string("MN:")+name,"Kernel/KLoad.HC.Z");
  verify_source("MN:EdLiteUpdate","Kernel/EdLite.HC.Z");
  for (const char *name:{"JobQueDel","JobCtrlInit","JobRunOne","JobsHndlr","JobResScan","JobResGet"})
    verify_source(std::string("MN:")+name,"Kernel/Job.HC.Z");
  for (const char *name:{"KbdCmdSend","KbdCmdRead","KbdCmdFlush","KbdLEDsSet","KbdMsCmdAck",
                         "KbdBuildSC","KbdPktRead","KbdHndlr"})
    verify_source(std::string("MN:")+name,"Kernel/SerialDev/Keyboard.HC.Z");
  for (const char *name:{"MsHardPktRead","MsHardGetType","MsHardRst","KbdMsRst"})
    verify_source(std::string("MN:")+name,"Kernel/SerialDev/Mouse.HC.Z");
  for (const char *name:{"KDRawPutKey","KDRawPutS","KDInputFilterPutKey","KDInputFilterPutS",
                         "CtrlAltDel","CtrlAltC","CtrlAltD","CtrlAltF","CtrlAltM","CtrlAltN",
                         "CtrlAltT","CtrlAltV","CtrlAltX"})
    verify_source(std::string("MN:")+name,"Kernel/KeyDev.HC.Z");
  verify_source("FF:::/Adam/DolDoc/DocMacro.UCPP,Cmd2MT","Adam/DolDoc/DocMacro.UCPP");
  verify_source("FF:::/Adam/DolDoc/DolDoc.UHPP,struct CMacroTmp","Adam/DolDoc/DolDoc.UHPP");
  verify_source("FF:::/Adam/DolDoc/DocWidgetWiz.UCPP,EdInsLink","Adam/DolDoc/DocWidgetWiz.UCPP");
  test.vm.ResetDeadline(90s);
  for (const auto &entry:ControlHeaders::functions)
    verify_source(std::string("MN:")+entry.name,"Adam/Ctrls/CtrlsA.HC.Z");
  for (const auto &entry:ControlHeaders::constants) {
    const std::string path=entry.path;
    verify_source(std::string("MN:")+entry.name,path.substr(6,path.size()-7));
  }
  verify_source("FF:::/Adam/Ctrls/CtrlsA.UCPP,CtrlInsideRectCpp","Adam/Ctrls/CtrlsA.UCPP");
  test.vm.ResetDeadline(90s);
  for (const auto &entry:ControlHeaders::adam) {
    const std::string path=entry.source;
    verify_source(std::string("MN:")+entry.name,"Adam/"+path.substr(0,path.find(',')));
  }
  verify_source("MN:CCtrlBttnState","Adam/Ctrls/CtrlsBttn.HC.Z");
  for (auto name:{"CTemplateCSSlider","CTemplateCS"})
    verify_source(std::string("MN:")+name,"Adam/Ctrls/CtrlsSlider.HC.Z");
  test.vm.ResetDeadline(90s);
  for (auto name:{"winmgr","ProgressBarsRegTf","WinGrid","WinFocus","WinToTop","WinMax"})
    verify_source(std::string("MN:")+name,"Adam/Win.HC.Z");
  for (auto name:{"Refresh","WinMgrSleep","WinMgrTask"})
    verify_source(std::string("MN:")+name,"Adam/WinMgr.HC.Z");
  verify_source("MN:DrawGrabMs","Adam/AMouse.HC.Z");
  test.enter_setup(R"(Ed("MN:WinFocus");)");
  test.wait_text("public CTask *WinFocus(CTask *task=NULL)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/Win.UCPP,WinFocusCpp");)");
  test.wait_text("CTask *WinFocusCpp(CTask *task)");
  test.key("shift-esc");
  test.vm.ResetDeadline(90s);
  for (auto name:{"DocPut","DocDisplay","DocBorder","DocDblBufStart","DocDblBufEnd","DocDblBufSwap"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DocDblBuf.HC.Z");
  for (auto name:{"ClipDel","ClipCopy","ClipCut","ClipPaste","DocCut","DocCopy"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DocClipBoard.HC.Z");
  for (auto name:{"CDolDocGlbls","doldoc","BIBLE_FILENAME"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/MakeDoc.HC.Z");
  for (auto name:{"CGodGlbls","god","GOD_BAD_BITS","GOD_GOOD_BITS"})
    verify_source(std::string("MN:")+name,"Adam/God/GodExt.HC.Z");
  for (auto name:{"SPE_ABORT","SPE_EXIT","SPE_CONT"})
    verify_source(std::string("MN:")+name,"Adam/Gr/MakeGr.HC.Z");
  verify_source("MN:DocEntryRun","Adam/DolDoc/DocRun.HC.Z");
  verify_source("FL:::/Adam/DolDoc/DocExt.HC,1","Adam/DolDoc/DocExt.HC.Z");
  verify_source("FL:::/Adam/God/GodExt.HC,1","Adam/God/GodExt.HC.Z");
  verify_source("FI:::/Doc/Source/Adam/God/GodExt.HC","Doc/Source/Adam/God/GodExt.HC.Z");
  verify_source("FI:::/Doc/Source/Adam/DolDoc/DocExt.HC","Doc/Source/Adam/DolDoc/DocExt.HC.Z");
  sources.push_back({"MN:DocGoToLine","Adam/DolDoc/DocFind.HC.Z",3});
  sources.push_back({"MN:DocLoad","Adam/DolDoc/DocFile.HC.Z",3});
  sources.push_back({"MN:DocSave","Adam/DolDoc/DocFile.HC.Z",56});
  sources.push_back({"MN:CGodGlbls","Adam/God/GodExt.HC.Z",6});
  sources.push_back({"MN:god","Adam/God/GodExt.HC.Z",17});
  sources.push_back({"MN:CmpBuf","Compiler/CMain.HC.Z",157});
  sources.push_back({"MN:DVDImageRead","Kernel/BlkDev/DskCDDVD.HC.Z",65});
  sources.push_back({"MN:GrPlot1","Adam/Gr/GrPrimatives.HC",81});
  sources.push_back({"MN:GrPlot1HC","Adam/Gr/GrPrimatives.asm",41});
  sources.push_back({"MN:GrPlot1Cpp","Adam/Gr/GrPrimatives.UCPP",88});
  sources.push_back({"MN:MeshInit","Adam/Gr/SpriteMesh.HC",823});
  sources.push_back({"MN:MeshInitGuestHC","Adam/Gr/SpriteMesh.asm",63});
  sources.push_back({"MN:MeshInitCpp","Adam/Gr/SpriteMesh.UCPP",962});
  sources.push_back({"MN:ODECashKarp","Adam/AMathODE.HC",488});
  sources.push_back({"MN:ODECashKarpHC","Adam/AMathODE.asm",613});
  sources.push_back({"MN:ODECashKarpCpp","Adam/AMathODE.UCPP",439});
  sources.push_back({"MN:ODEOneStepCpp","Adam/AMathODE.asm",275});
  sources.push_back({"MN:ODERK4OneStepCpp","Adam/AMathODE.asm",395});
  sources.push_back({"MN:ODERK5OneStepCpp","Adam/AMathODE.asm",645});
  sources.push_back({"MN:ODEMPDeriveCpp","Adam/AMathODE.UCPP",309});
  sources.push_back({"MN:ODEMPDeriveHC","Adam/AMathODE.asm",232});
  sources.push_back({"MN:ODEAdvanceCpp","Adam/AMathODE.UCPP",473});
  sources.push_back({"MN:ODEAdvanceHC","Adam/AMathODE.asm",777});
  sources.push_back({"MN:ODEOneStep","Adam/AMathODE.HC",419});
  sources.push_back({"MN:ODERK4OneStep","Adam/AMathODE.HC",428});
  sources.push_back({"MN:ODEsUpdate","Adam/AMathODE.HC",567});
  sources.push_back({"MN:ODEsUpdateCpp","Adam/AMathODE.UCPP",507});
  sources.push_back({"MN:ODEMPTask","Adam/AMathODE.HC",333});
  sources.push_back({"MN:ODEMPTaskCpp","Adam/AMathODE.UCPP",301});
  test.enter_setup(R"(Ed("MN:GrPlot1Cpp");)");
  test.wait_text("bool GrPlot1(CDC *dc, int64_t x, int64_t y)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocExt.HC,extern U8 *DocSave(");)");
  test.wait_text("extern U8 *DocSave(CDoc *doc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:CGodGlbls");)");
  test.wait_text("public class CGodGlbls");
  test.key("shift-esc");
  verify_source("MN:HostChgDsk","Adam/Host.HC.Z");
  verify_source("MN:DrawIt","Adam/DolDoc/DocGr.HC");
  test.enter_setup(R"(Ed("MN:DrawIt");)");
  test.wait_text("U0 DrawIt(CTask *task,CDC *dc)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocGr.UCPP,DitherColorDrawItCpp");)");
  test.wait_text("void DitherColorDrawItCpp(CTask *task, CDC *dc)");
  test.key("shift-esc");
  test.vm.ResetDeadline(90s);
  test.enter_setup(R"(Ed("MN:ACMan");)");
  test.wait_text("U0 ACMan(I64 n,CTask *parent_task=NULL)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/AutoComplete/ACFill.UCPP,void ACMan(");)");
  test.wait_text("void ACMan(");
  test.key("shift-esc");
  test.vm.ResetDeadline(90s);
  auto widget_source=[&](const char *name) {
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DocWidgetWiz.HC.Z");
  };
  widget_source("ctrl_L_footer");
  for (const auto &entry:WidgetHeaders::functions)
    widget_source(entry.name);
  for (const auto &entry:WidgetHeaders::constants)
    widget_source(entry.name);
  test.vm.ResetDeadline(90s);
  for (const auto &entry:CompilerHeaders::bindings) {
    const std::string path=entry.source;
    verify_source(std::string("MN:")+entry.name,"Compiler/"+path.substr(0,path.find(',')));
  }
  test.vm.ResetDeadline(90s);
  verify_source("FF:::/Compiler/Lex.asm,HOLYC_CPP LexGetCharHC","Compiler/Lex.asm");
  for (const char *name:{"InstEntriesCompare","InstEntryFind","UAsmHashLoad","Ui","U","Un"}) {
    const auto link=std::string("MN:")+name;
    verify_source(link+"Cpp","Compiler/UAsm.UCPP");
    verify_source(link+"HC","Compiler/UAsm.asm");
  }
  verify_source("MN:UnBodyCpp","Compiler/UAsm.UCPP");
  for (const char *name:{"CUiOut","CUiReader","CUiPrefix","InstOwner","InstOpcodeCount",
                         "InstOpcodeCompare","InstHasArg","InstImm64","InstPtrCompare",
                         "InstSearchCompare","InstTableFind","UiPutSrcLink","UiPrefixes",
                         "UiMem","UiReg","UiImmSize","UiRegName","UiSize","UiSigned",
                         "UiMemory","UiDecode","UiListing"})
    verify_source(std::string("MN:")+name,"Compiler/UAsm.UCPP");
  verify_source("MN:DbgInstruction","Kernel/KDbg.UCPP");
  test.enter_setup(R"(Ed("MN:Ui");)");
  test.wait_text("U0 Ui(U8 *buf,U8 **_rip");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:UiCpp");)");
  test.wait_text("void UiCpp(char *buf,const uint8_t **rip");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:UiHC");)");
  test.wait_text("HOLYC_CPP UiHC,UiCpp,5");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/UAsm.UCPP,*UCpp(");)");
  test.wait_text("const uint8_t *UCpp(const uint8_t *rip");
  test.key("shift-esc");
  verify_source("MN:LexDocRead","Compiler/Lex.HC.Z");
  verify_source("MN:LexSkipBuffered","Compiler/Lex.UCPP");
  verify_source("MN:CRILex","Adam/DolDoc/DocCodeTools.HC.Z");
  verify_source("MN:CRenum","Adam/DolDoc/DocCodeTools.HC.Z");
  verify_source("MN:CTransformForm","Adam/DolDoc/DocGr.HC");
  verify_source("FF:::/Adam/DolDoc/DocCodeTools.UHPP,struct CRenum","Adam/DolDoc/DocCodeTools.UHPP");
  verify_source("FF:::/Adam/DolDoc/DocCodeToolsLex.UCPP,void EdRIExp(","Adam/DolDoc/DocCodeToolsLex.UCPP");
  verify_source("FF:::/Adam/DolDoc/DocCodeTools.asm,EdRIExpHC:2","Adam/DolDoc/DocCodeTools.asm");
  test.vm.ResetDeadline(90s);
  for (const char *name:{"MenuTask","sys_cur_submenu_entry","MenuSubEntryFind","MenuEntryFind",
                         "MenuNewSub","MenuNew","MenuFile","MenuDelSub","MenuDel","MenuEntryWidth",
                         "MenuPush","MenuFilePush","MenuPop","DrawMenu"})
    verify_source(std::string("MN:")+name,"Adam/Menu.HC.Z");
  verify_source("FF:::/Adam/MenuParse.UCPP,MenuNewSub","Adam/MenuParse.UCPP");
  for (const char *name:{"DocBinFindNum","DocBinFindTag","DocBinsValidate","DocBinDel","DocBinPtrRst"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DocBin.HC.Z");
  verify_source("FF:::/Adam/DolDoc/DocBin.UCPP,DocBinPtrRst","Adam/DolDoc/DocBin.UCPP");
  for (const char *name:{"DocWordWrapDel","DocRecalcXY","DocSplitTag",
                         "DocWordWrapAdd","DocTmpAttr","DocRecalc"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DocRecalc.HC.Z");
  verify_source("FF:::/Adam/DolDoc/DocRecalc.UCPP,DocTmpAttrCpp","Adam/DolDoc/DocRecalc.UCPP");
  verify_source("FF:::/Adam/DolDoc/DocRecalc.asm,DocRecalcXYHC","Adam/DolDoc/DocRecalc.asm");
  verify_source("FF:::/Adam/DolDoc/DocRecalcLib.UHPP,DocCharDist","Adam/DolDoc/DocRecalcLib.UHPP");
  test.vm.ResetDeadline(90s);
  auto manager_source=[&](const char *name) {
    verify_source(std::string("MN:")+name,"Adam/ABlkDev/FileMgr.HC.Z");
  };
  for (const auto &entry:FileManagerHeaders::functions)
    manager_source(entry.name);
  for (const auto &entry:FileManagerHeaders::definitions)
    manager_source(entry.name);
  for (const char *name:{"CFMUncollapsedLst","fm_ms_str","fp_old_final_scrn_update"})
    manager_source(name);
  test.vm.ResetDeadline(90s);
  verify_source("FF:::/Adam/ABlkDev/FileMgr.UCPP,FMRebuildDocCpp","Adam/ABlkDev/FileMgr.UCPP");
  verify_source("MN:RandI16","Kernel/KMathB.HC.Z");
  verify_source("MN:RandI16HC","Kernel/KMathB.asm");
  verify_source("MN:RandU64Cpp","Kernel/KMathB.asm");
  test.vm.ResetDeadline(90s);
  for (const char *name:{"CTryStk","SaveExceptRegs","TestExcept","TakeExcept",
                         "BreakHC","BreakLockHC","BreakUnlockHC"})
    verify_source(std::string("MN:")+name,"Kernel/KExcept.asm");
  verify_source("MN:BREAK_FOCUS_USER","Kernel/Sched.asm");
  test.enter_setup(R"(Ed("MN:CTryStk");)");
  test.wait_text("STRUC CTryStk");
  test.key("shift-esc");
  verify_source("MN:_FLOOR","Kernel/KMathA.asm");
  verify_source("MN:_LOG2","Kernel/KMathA.asm");
  verify_source("MN:_LXCHG_U8","Kernel/KUtils.asm");
  verify_source("MN:PUT_HEX_U32","Kernel/StrA.asm");
  test.enter_setup(R"(Ed("MN:_FLOOR");)");
  test.wait_text("F64_ROUND _FLOOR,0x0400");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("AD:&MemSetI64,1");)");
  test.wait_text("public _extern _MEMSET_I64 I64 *MemSetI64(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:_MEMSET_I64");)");
  test.wait_text("MEMSET _MEMSET_I64,STOSQ");
  test.key("shift-esc");
  test.cmd(R"(I64 hex_pc=HashVal(HashFind("PUT_HEX_U32",Fs->hash_table,HTT_EXPORT_SYS_SYM));)");
  test.enter_setup(R"(Ed("AD:hex_pc,1");)");
  test.wait_text("PUT_HEX PUT_HEX_U32,8");
  test.key("shift-esc");
  verify_source("MN:SYS_PROGRESS3_DESC","Kernel/KStart32.asm");
  verify_source("MN:progress3_desc","Kernel/KernelB.HH.Z");
  verify_source("MN:MEM_PML3","Kernel/Mem/PageTables.asm");
  verify_source("MN:SYS_CPU_STRUCTS","Kernel/KGlbls.UCPP");
  verify_source("FI:::/Kernel/KMathB.HC","Kernel/KMathB.HC.Z");
  test.enter_setup(R"(Ed("MN:RandU64Cpp");)");
  test.wait_text("RAND_ENTRY RandU64");
  test.key("shift-esc");
  verify_source("FI:::/Kernel/KMain.HC","Kernel/KMain.HC.Z");
  for (const char *name:{"SysGlblsInit","SysGrInit","TimersInit","KMain"})
    verify_source(std::string("MN:")+name,"Kernel/KMain.HC.Z");
  test.enter_setup(R"(Ed("MN:SysGrInit");)");
  test.wait_text("U0 SysGrInit()");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:SysGrInitHC");)");
  test.wait_text("HOLYC_CPP SysGrInitHC,SysGrInit,0");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:JobRunOne");)");
  test.wait_text("I64 JobRunOne(I64 run_flags,CJobCtrl *ctrl)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:JobRunOneHC");)");
  test.wait_text("HOLYC_COMMAND JobRunOneHC,JobRunOne,2,0,HC_CALL_JOB");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:JobsHndlrHC");)");
  test.wait_text("HOLYC_COMMAND JobsHndlrHC,JobsHndlr,2,0,HC_CALL_USER");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:JobResScanHC");)");
  test.wait_text("HOLYC_COMMAND JobResScanHC,JobResScan,2,0,HC_CALL_USER");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KMain.UCPP,SysGrInit");)");
  test.wait_text("bool SysGrInit()");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ICU8");)");
  test.wait_text("U0 ICU8(CIntermediateCode *tmpi,U8 b)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ICU8HC");)");
  test.wait_text("HOLYC_CPP ICU8HC,ICU8Cpp,2");
  test.key("shift-esc");
  for (const char *name:{"ChkDskConfirm","RedSeaChkDskLst","RedSeaChkDsk",
                         "FAT32ChkDskLst","FAT32ChkDsk","DskChk","RedSeaDrvView",
                         "FAT32DrvView","DrvView","DskView","RedSeaUnusedDrvSpace",
                         "FAT32UnusedDrvSpace","DrvUnused"})
    verify_source(std::string("MN:")+name,"Adam/ABlkDev/DskChk.HC");
  test.enter_setup(R"(Ed("MN:FAT32ChkDskLstCpp");)");
  test.wait_text("int64_t FAT32ChkDskLstCpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:FAT32ChkDskLstHC");)");
  test.wait_text("HOLYC_COMMAND FAT32ChkDskLstHC,FAT32ChkDskLstCpp,6");
  test.key("shift-esc");
  for (const char *name:{"ROUND_DRV_TO","DRV_HEADER","CPlannedDrv","DskPrt"})
    verify_source(std::string("MN:")+name,"Adam/ABlkDev/DskPrt.HC");
  for (const char *name:{"Mount2","Mount","Unmount","MountFile"})
    verify_source(std::string("MN:")+name,"Adam/ABlkDev/Mount.HC.Z");
  test.enter_setup(R"(Ed("MN:DskPrtHC");)");
  test.wait_text("HOLYC_PRINT DskPrtHC,DskPrtCpp,1");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:MountFileHC");)");
  test.wait_text("HOLYC_COMMAND MountFileHC,MountFileCpp,1,1,HC_CALL_PRINT_HEAP");
  test.key("shift-esc");
  verify_source("MN:ChkDsk","Adam/ABlkDev/ChkDsk.HC.Z");
  verify_source("FI:::/Doc/Source/Adam/Gr/GrMV.HC","Doc/Source/Adam/Gr/GrMV.HC.Z");
  test.enter_setup(R"(Ed("MN:RedSeaUnusedDrvSpace");)");
  test.wait_text("I64 RedSeaUnusedDrvSpace(U8 drv_let=0)");
  test.key("shift-esc");
  verify_source("MN:COptReg","Compiler/CompilerA.HH.Z");
  verify_source("MN:OptStorePointer","Compiler/OptPass6.UCPP");
  for (const char *name:{"ICPointerUpdate","ICPointerImm","ICArithMemory",
                         "ICUpdateDirect","ICUpdateStore","ICUpdateOperands","ICUpdateResult"})
    verify_source(std::string("MN:")+name,"Compiler/BackA.UCPP");
  verify_source("MN:ICRegIncDec","Compiler/BackB.UCPP");
  verify_source("MN:ICStoreOperand","Compiler/BackC.UCPP");
  for (const char *name:{"CStoreOperand","CTraceImage","CCodeOut"})
    verify_source(std::string("MN:")+name,"Compiler/CompilerB.UHPP");
  verify_source("MN:CLexBuffer","Compiler/Lex.UHPP");
  verify_source("MN:FileUtilityFind","Adam/ABlkDev/ADskA.UCPP");
  verify_source("MN:EdLinkCvtPaths","Adam/DolDoc/DocLink.UCPP");
  verify_source("MN:DocLinkChecked","Adam/DolDoc/DocLink.UCPP");
  verify_source("MN:DocLinkFileChecked","Adam/DolDoc/DocLink.UCPP");
  verify_source("MN:DocDefineSource","Adam/DolDoc/DocLink.UCPP");
  verify_source("MN:MakeGodHelp","Adam/God/MakeGod.UCPP");
  verify_source("MN:MakeGod","Adam/God/MakeGod.UCPP");
  verify_source("MN:CExeFrame","Kernel/KernelACompiler.UHPP");
  verify_source("MN:GodCallHolyC1","Adam/God/MakeGod.asm");
  verify_source("MN:GodCallHolyC2","Adam/God/MakeGod.asm");
  verify_source("MN:MakeCtrlsHelp","Adam/Ctrls/MakeCtrls.UCPP");
  verify_source("MN:MakeUtils","Adam/Opt/Utils/MakeUtils.UCPP");
  verify_source("MN:DocLinkFind","Adam/DolDoc/MakeDocHelp.UCPP");
  for (const char *name:{"DocSymbolIndex","DocSymbolDel","DocSymbolRelease",
                         "DocBootDVD","DocHelpFiles","DolDocHelpInit","DocHelpRegister"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/MakeDocHelp.UCPP");
  verify_source("MN:FileReadStored","Kernel/BlkDev/DskFile.UCPP");
  verify_source("MN:FileExpandStored","Kernel/BlkDev/DskFile.UCPP");
  verify_source("MN:DskCacheRevision","Kernel/BlkDev/DskCache.UCPP");
  verify_source("MN:kernel_exports","Kernel/KLoadExports.UCPP");
  verify_source("MN:kernel_native_exports","Kernel/KLoadExports.UCPP");
  verify_source("MN:HOME_DIR","Kernel/KernelA.UHPP");
  verify_source("MN:DFT_TMP_FILENAME","Kernel/KernelA.UHPP");
  verify_source("MN:BOOT_DVD_RELOC_BASE","Kernel/KStart16.UHPP");
  for (const char *name:{"KCFG_DEVICE_SLOTS","KCFG_CODE_SIZE","KCFG_MOUNT_DOC","KCfgBootCode"})
    verify_source(std::string("MN:")+name,"Kernel/KCfgBoot.UHPP");
  verify_source("MN:KCfgBootSize","Kernel/KMain.UCPP");
  for (const char *name:{"CKCfgTerm","CKCfgCode"})
    verify_source(std::string("MN:")+name,"Kernel/KCfgImage.UHPP");
  for (const char *name:{"CKCfgOp","CKCfgValue","KCfgApply","KCfgReadExpr","KCfgReadSize",
                         "KCFG_EXPR_CAP","KCFG_EXPR_DEPTH","KCFG_EXPR_SIZE",
                         "KCFG_CODE_CAP","KCFG_MOUNT_CAP","KCFG_UNSIGNED","KCFG_CHAIN"})
    verify_source(std::string("MN:")+name,"Kernel/KCfgExpr.UHPP");
  for (const char *name:{"CFG_MEM_INIT","CFG_HEAP_INIT","CFG_VAR_INIT","CFG_STAFF_MODE",
                         "CFG_HOME_DIR","CFG_NO_MP","CFG_TEXT_MODE","CFG_DONT_PROBE",
                         "CFG_MOUNT_IDE_AUTO","CFG_DBG_DISTRO","CFG_OPTIONS_NUM"})
    verify_source(std::string("MN:")+name,"Kernel/KCfgImage.UHPP");
  for (const char *name:{"VGAP_ATTR_INDEX","VGAP_ATTR_DATA_WRITE","VGAP_ATTR_DATA_READ",
                         "VGAP_MISC_OUTPUT","VGAP_IDX","VGAP_DATA","VGAP_PALETTE_MASK",
                         "VGAP_REG_READ","VGAP_REG_WRITE","VGAP_PALETTE_DATA","VGAP_CRTC_INDEX",
                         "VGAP_CRTC_DATA","VGAP_INPUT_STAT","VGAR_MAP_MASK"}) {
    verify_source(std::string("MN:")+name,"Kernel/KernelA.HH.Z");
    verify_source(std::string("FF:::/Kernel/KernelA.UHPP,")+name,"Kernel/KernelA.UHPP");
  }
  for (const char *name:{"GrSetUpTablesCpp","GrInit2Cpp","GrInitPrepare","GrInitPrepareNative"})
    verify_source(std::string("MN:")+name,"Adam/Gr/GrInitB.UCPP");
  verify_source("MN:DCNewForStartup","Adam/Gr/GrDC.UCPP");
  verify_source("MN:DCAliasForStartup","Adam/Gr/GrDC.UCPP");
  verify_source("MN:CFG_HELP","Kernel/KCfg.HC.Z");
  for (const char *name:{"KCfgAddDev","KCfgOptions","KCfgNew","KCfgDel","kernel_cfg_options"})
    verify_source(std::string("MN:")+name,"Kernel/KCfg.UCPP");
  verify_source("MN:KCfgState","Kernel/KCfg.asm");
  verify_source("FF:::/Kernel/KCfg.HC,KCfgAddDev","Kernel/KCfg.HC.Z");
  for (const char *name:{"SK_NAME","SK_CLUS"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskDirA.UCPP");
  for (const char *name:{"LIN_CONGRUE_A","LIN_CONGRUE_C"})
    verify_source(std::string("MN:")+name,"Kernel/KernelA.inc");
  verify_source("MN:ATA_LBA48_SECTORS","Kernel/BlkDev/DskATA.UHPP");
  verify_source("MN:AC_STANDBY","Adam/AutoComplete/AutoComplete.UHPP");
  verify_source("MN:GOD_WORD_FILE_MASK","Adam/God/GodExt.UHPP");
  verify_source("MN:DocLinkFallbackModule","Adam/DolDoc/MakeDocHelp.UCPP");
  for (const char *name:{"CMemLock","CYieldLock","CDiskLock"})
    verify_source(std::string("MN:")+name,"Kernel/KernelB.UHPP");
  for (const char *name:{"CDocLock","CDocOut"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DolDoc.UHPP");
  verify_source("MN:CAsm","Compiler/AsmNative.UCPP");
  verify_source("MN:CSndQueueLock","Adam/Snd/SndFile.UCPP");
  for (const char *name:{"SndWaveAtLeast","SndWaveCtrlTryNew","SndWaveTurn","SndWaveNoise"})
    verify_source(std::string("MN:")+name,"Adam/Snd/SndMath.UCPP");
  for (const char *name:{"SndWaveASin","SndWaveDescendingPhase","SndWavePhaseStep",
                         "SndWaveTrianglePhase","SndWaveNoiseY","SndWaveMixFrames",
                         "SndWaveSineY","SndWaveNoiseI64"})
    verify_source(std::string("MN:")+name,"Adam/Snd/SndMath.asm");
  for (const char *name:{"SinPhaseCont","SndWaveCtrlNew","SndWaveCtrlDel",
                         "SndWaveAddBuf","SndFileCreate"}) {
    const auto link=std::string("MN:")+name;
    const bool file=link=="MN:SndFileCreate";
    verify_source(link,file ? "Adam/Snd/SndFile.HC.Z" :
                              "Adam/Snd/SndMath.HC.Z");
    verify_source(link+"Cpp",file ? "Adam/Snd/SndFile.UCPP" : "Adam/Snd/SndMath.UCPP");
    verify_source(link+"HC",file ? "Adam/Snd/SndFile.asm" : "Adam/Snd/SndMath.asm");
  }
  verify_source("MN:CSortCompare","Kernel/QSort.UCPP");
  verify_source("MN:CUSBTD","Kernel/SerialDev/KUSB.UCPP");
  verify_source("MN:CExtent","Kernel/BlkDev/DskAHCIImage.UHPP");
  verify_source("FF:::/Adam/Opt/Boot/BootEFI.UCPP,CExtent","Adam/Opt/Boot/BootEFI.UCPP");
  verify_source("MN:CICode","Compiler/CompilerA.UHPP");
  verify_source("MN:CLoadError","Kernel/KLoad.UCPP");
  verify_source("MN:CMem32Insert","Kernel/Mem/MemPhysical.UCPP");
  verify_source("MN:DocSource","Adam/DolDoc/DocSource.UHPP");
  verify_source("MN:CBlkResult","Kernel/KernelB.UHPP");
  for (const char *name:{"Char2ScanCodeCpp","HashSingleTableFindCpp","MAllocCpp",
                         "TaskWaitCpp","SYS_PCIBIOS_SERVICE_DIR","_TASK_CONTEXT_RESTORE"})
    verify_source(std::string("FF:::/Kernel/KernelC.UHPP,")+name,"Kernel/KernelC.UHPP");
  verify_source("FF:::/Kernel/KernelC.HH,TaskWait(","Kernel/KernelC.HH.Z");
  verify_source("FF:::/Kernel/KernelC.UHPP,inline void PortNop(","Kernel/KernelC.UHPP");
  verify_source("MN:PortNopCpp","Kernel/KMisc.UCPP");
  test.enter_setup(R"(Ed("MN:HashSrcFileSet");)");
  test.wait_text("U0 HashSrcFileSet(CCmpCtrl *cc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:HashSrcFileSetCpp");)");
  test.wait_text("void HashSrcFileSetCpp(const CCmpCtrl *cc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:HashSrcFileSetHC");)");
  test.wait_text("HOLYC_COMMAND HashSrcFileSetHC,HashSrcFileSetGuestCpp,3,0,HC_CALL_PRINT_HEAP");
  test.key("shift-esc");
  verify_source("MN:ICAssignCpp","Compiler/BackC.UCPP");
  verify_source("MN:ICAssignHC","Compiler/BackC.asm");
  for (const char *name:{"ICFPointer","ICFLoadPointer","ICFPointerAssign","ICFUpdate","ICFOpEquCpp"})
    verify_source(std::string("MN:")+name,"Compiler/BackFB.UCPP");
  verify_source("MN:ICFOpEquHC","Compiler/BackFB.asm");
  verify_source("FI:::/Compiler/BackFB.HC","Compiler/BackFB.HC.Z");
  verify_source("FF:::/Compiler/BackCNative.UCPP,static bool ICAssign(","Compiler/BackCNative.UCPP");
  verify_source("FI:::/Compiler/OptPass5.HC","Compiler/OptPass5.HC.Z");
  verify_source("MN:CIntermediateStruct","Compiler/CompilerA.HH.Z");
  verify_source("FF:::/Compiler/CompilerA.UHPP,struct COptReg","Compiler/CompilerA.UHPP");
  verify_source("MN:CIntermediateCode","Kernel/KernelA.HH.Z");
  verify_source("FF:::/Kernel/KernelACompiler.UHPP,CIntermediateCode","Kernel/KernelACompiler.UHPP");
  verify_source("MN:CDoc","Kernel/KernelA.HH.Z");
  verify_source("FF:::/Kernel/KernelADolDoc.UHPP,CDoc","Kernel/KernelADolDoc.UHPP");
  verify_source("MN:CMemUsed","Kernel/KernelA.HH.Z");
  verify_source("MN:CJob","Kernel/KernelA.HH.Z");
  verify_source("MN:intermediate_code_table","Compiler/CInit.UCPP");
  verify_source("MN:cmp_templates","Compiler/CompilerB.UHPP");
  verify_source("MN:CMP_TEMPLATES","Compiler/Templates.asm");
  verify_source("MN:lex_zeros","Compiler/Lex.UCPP");
  verify_source("MN:cmp_type_flags_src_code","Compiler/Lex.UCPP");
  verify_source("MN:sys_font_cyrillic","Kernel/FontCyrillic.UCPP");
  test.vm.ResetDeadline(90s);
  for (const auto &entry:GodHeaders::functions) {
    const std::string source=entry.source;
    verify_source(std::string("MN:")+entry.name,"Adam/God/"+source.substr(0,source.find(',')));
  }
  for (auto name:GodHeaders::durations)
    verify_source(std::string("MN:")+name,"Adam/God/GodSong.HC.Z");
  for (auto name:GodHeaders::tables)
    verify_source(std::string("MN:")+name,"Adam/God/GodSong.HC.Z");
  verify_source("MN:CMakeSongSettings","Adam/God/GodSong.HC.Z");
  verify_source("FF:::/Adam/God/HolySpirit.UCPP,int64_t PopUpTimerOk(","Adam/God/HolySpirit.UCPP");
  verify_source("FF:::/Adam/God/HolySpirit.UCPP,int64_t GodPick(","Adam/God/HolySpirit.UCPP");
  verify_source("FF:::/Adam/God/GodBible.UCPP,void BibleInit(","Adam/God/GodBible.UCPP");
  verify_source("FF:::/Adam/God/GodBible.UCPP,void CtrlAltBCpp(","Adam/God/GodBible.UCPP");
  verify_source("FF:::/Adam/God/GodSong.UCPP,void InsNote(","Adam/God/GodSong.UCPP");
  verify_source("FF:::/Adam/God/GodSong.UHPP,CMakeSongSettings","Adam/God/GodSong.UHPP");
  verify_source("FF:::/Adam/God/GodDoodle.UCPP,void GodDoodleSmooth(","Adam/God/GodDoodle.UCPP");
  test.vm.ResetDeadline(90s);
  for (const auto &entry:ProcessorHeaders::devices)
    verify_source(std::string("MN:")+entry.name,entry.file);
  for (const auto &entry:ProcessorHeaders::registers) {
    const std::string path=entry.file;
    verify_source(std::string("MN:")+entry.name,path.ends_with(".HH") ? path+".Z" : path);
  }
  verify_source("MN:PCI_DEV_FILE","Adam/DevInfo.HC");
  for (auto *name:{"PCILookUpSingleHC","PCILookUpDevsHC","PCIRepHC","MemBIOSRepHC","MemPageRepHC"})
    verify_source(std::string("MN:")+name,"Adam/DevInfo.asm");
  verify_source("FF:::/Adam/DevInfo.UCPP,void PCILookUpSingle(","Adam/DevInfo.UCPP");
  verify_source("FF:::/Adam/DevInfo.UCPP,void PCILookUpDevs(","Adam/DevInfo.UCPP");
  verify_source("FF:::/Kernel/PCIBIOS.UCPP,uint16_t PCIReadU16(","Kernel/PCIBIOS.UCPP");
  verify_source("FF:::/Kernel/PCIBIOS.asm,C32_EAX:","Kernel/PCIBIOS.asm");
  test.enter_setup(R"(Ed("FF:::/Compiler/Asm.UCPP,PrsAsmInstCpp");)");
  test.wait_text("bool PrsAsmInstCpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/Asm.HC,PrsAsmInst");)");
  test.wait_text("Bool PrsAsmInst(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:CAsm");)");
  test.wait_text("class CAsm");
  test.wait_text("CAsm(CCmpState &state");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:CLoadError");)");
  test.wait_text("enum CLoadError : uint8_t");
  test.key("shift-esc");
  test.vm.ResetDeadline(90s);
  for (const auto &entry:PopUpHeaders::editing) {
    const std::string source=entry.source;
    verify_source(std::string("MN:")+entry.name,"Adam/DolDoc/"+source.substr(0,source.find(',')));
  }
  test.enter_setup(R"(Ed("MN:EdCharIns");)");
  test.wait_text("U0 EdCharIns(I64 ch,I64 sc,CDoc *doc)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocChar.UCPP,void EdCharIns(");)");
  test.wait_text("void EdCharIns(int64_t ch,int64_t sc,CDoc &doc,CExeFrame frame)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocChar.asm,EdCharInsHC:2");)");
  test.wait_text("HOLYC_COMMAND EdCharInsHC,EdCharIns,3,0,HC_CALL_PRINT");
  test.key("shift-esc");
  verify_source("FF:::/Adam/DolDoc/DocEd.asm,EdMoreCBHC","Adam/DolDoc/DocEd.asm");
  verify_source("MN:DocCaptureUndo","Adam/DolDoc/DocFile.HC.Z");
  test.enter_setup(R"(Ed("MN:DocInsDoc");)");
  test.wait_text("public U0 DocInsDoc(CDoc *doc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocFile.UCPP,DocInsDoc");)");
  test.wait_text("bool DocInsDoc(CDoc &doc");
  test.key("shift-esc");
  verify_source("MN:DocLineReadHC","Adam/DolDoc/DocFile.asm");
  verify_source("MN:DocLineWriteHC","Adam/DolDoc/DocFile.asm");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocFile.asm,DocInsDocHC:2");)");
  test.wait_text("HOLYC_COMMAND DocInsDocHC,DocInsDocFrameCpp,2");
  test.key("shift-esc");
  verify_source("MN:EdLinkCvt","Adam/DolDoc/DocLink.HC.Z");
  for (const char *name:{"HelpIndexCnt","HelpIndexStr","HelpComment","Who","HDR_NUM","HashDepthRep"})
    verify_source(std::string("MN:")+name,"Adam/AHash.HC.Z");
  verify_source("MN:LoadDocDefines","Adam/ADefine.HC.Z");
  for (const char *name:{"DocPrint","DocPrintPartial","DocPrintAtomic","DocDump",
                         "DocPutLine","DocDm","DocD"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DocPutS.HC.Z");
  for (const char *name:{"DocD","DocDm"}) {
    const auto link=std::string("MN:")+name;
    verify_source(link+"Cpp","Adam/DolDoc/DocPutSExtras.UCPP");
    verify_source(link+"HC","Adam/DolDoc/DocPutS.asm");
  }
  verify_source("MN:DocHighlight","Adam/DolDoc/DocHighlight.HC.Z");
  verify_source("MN:highlight_hash_type_colors","Adam/DolDoc/DocHighlight.HC.Z");
  test.vm.ResetDeadline(90s);
  for (const char *name:{"DocCharDist","DocDelToNum","DocDelToEntry","DocBorderLstDraw",
                         "DocTop","DocCenter","DocBottom","DocClear","DocCursor",
                         "DocHighlightCursor","DocScroll","DocCollapse","DocMax","DocUpdateTaskDocs"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DocRecalcLib.HC.Z");
  verify_source("MN:CEdFindText","Kernel/KernelA.HH.Z");
  verify_source("MN:CEdLineGoTo","Adam/DolDoc/DocFind.HC.Z");
  for (const char *name:{"CEdFileFindLink","CEdProject","CEdPageSetting2",
                         "CEdDataStr","CEdMenuSprite"})
    verify_source(std::string("MN:")+name,"Adam/DolDoc/DocWidgetWiz.HC.Z");
  test.enter_setup(R"(Ed("MN:CEdProject");)");
  test.wait_text("class CEdProject");
  test.key("shift-esc");
  verify_source("MN:RIGHT_ED","Adam/DolDoc/DocTerm.HC.Z");
  verify_source("MN:KeyDescSet","Kernel/KeyDev.HC.Z");
  verify_source("MN:PutS","Kernel/KeyDev.HC.Z");
  test.vm.ResetDeadline(90s);
  for (auto name:{"LinkedLstCopy","QueSize","QueVectU8Put","FifoU8Peek","FifoI64Ins"})
    verify_source(std::string("MN:")+name,"Kernel/KDataTypes.HC.Z");
  test.enter_setup(R"(Ed("FF:::/Kernel/KDataTypes.UCPP,QueVectU8PutCpp");)");
  test.wait_text("void QueVectU8PutCpp(CQueVectU8 *v, int64_t idx, uint8_t ch)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KUtils.asm,FifoI64InsHC:2");)");
  test.wait_text("HOLYC_CPP FifoI64InsHC,FifoI64InsCpp,2,1");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:KeyDevRem");)");
  test.wait_text("U0 KeyDevRem(CKeyDevEntry *tmpk)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KeyDev.UCPP,KeyDevRemCpp");)");
  test.wait_text("void KeyDevRemCpp(CKeyDevEntry *entry)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KeyDev.asm,KeyDevRemHC:2");)");
  test.wait_text("HOLYC_CPP KeyDevRemHC,KeyDevRemCpp,1");
  test.key("shift-esc");
  verify_source("MN:Char2ScanCode","Kernel/SerialDev/Keyboard.HC.Z");
  verify_source("MN:MsSet","Kernel/SerialDev/Mouse.HC.Z");
  test.vm.ResetDeadline(90s);
  for (const auto &entry:GlobalHeaders::bitmaps)
    verify_source(std::string("MN:")+entry.name,"Kernel/StrA.HC.Z");
  for (const auto &entry:GlobalHeaders::globals) {
    const std::string source=entry.source;
    verify_source(std::string("MN:")+entry.name,source.substr(0,source.find(',')));
  }
  verify_source("FF:::/Compiler/CInit.UCPP,cmp","Compiler/CInit.UCPP");
  verify_source("FF:::/Compiler/UAsm.UCPP,uasm","Compiler/UAsm.UCPP");
  verify_source("FF:::/Kernel/KDate.UCPP,mon_start_days1","Kernel/KDate.UCPP");
  verify_source("FF:::/Kernel/KDate.UCPP,mon_start_days2","Kernel/KDate.UCPP");
  verify_source("FF:::/Adam/Win.UCPP,old_ms","Adam/Win.UCPP");
  verify_source("FF:::/Adam/Win.UCPP,ext_ASCII_task","Adam/Win.UCPP");
  verify_source("MN:kbd","Kernel/KGlbls.HC.Z");
  verify_source("MN:sys_clip_doc","Kernel/KGlbls.HC.Z");
  verify_source("MN:fp_doc_put","Kernel/KGlbls.HC.Z");
  verify_source("MN:char_bmp_word","Kernel/StrA.HC.Z");
  verify_source("MN:MusicJiffyRate","Adam/Snd/SndMusic.UCPP");
  verify_source("MN:gr_plot3_source","Adam/Gr/MakeGr.UCPP");
  verify_source("MN:doc_defaults","Adam/DolDoc/DocInit.UCPP");
  verify_source("MN:asm_seg_prefixes","Compiler/Asm.UCPP");
  verify_source("MN:CInitStatus","Compiler/CMain.UCPP");
  test.enter_setup(R"(Ed("MN:MusicJiffyRate");)");
  test.wait_text("MusicJiffyRate=F64(JIFFY_FREQ)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:sys_macro_head");)");
  test.wait_text("CJob sys_macro_head;");
  test.key("shift-esc");
  verify_source("MN:NORMAL_KEY_SCAN_DECODE_TABLE","Kernel/SerialDev/Keyboard.HC.Z");
  test.enter_setup(R"(Ed("MN:Char2ScanCode");)");
  test.wait_text("I64 Char2ScanCode(I64 ch,I64 sc_flags=0)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/SerialDev/Keyboard.UCPP,Char2ScanCodeCpp");)");
  test.wait_text("int64_t Char2ScanCodeCpp(int64_t ch");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/SerialDev/Keyboard.asm,Char2ScanCodeHC:2");)");
  test.wait_text("HOLYC_CPP Char2ScanCodeHC,Char2ScanCodeCpp,2");
  test.key("shift-esc");
  verify_source("MN:Char2ScanCodeCpp","Kernel/SerialDev/Keyboard.UCPP");
  verify_source("MN:Char2ScanCodeHC","Kernel/SerialDev/Keyboard.asm");
  test.enter_setup(R"(Ed("FF:::/Kernel/SerialDev/Keyboard.UCPP,KbdPktRead");)");
  test.wait_text("void KbdPktRead()");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/SerialDev/Mouse.UCPP,MsHardPktRead");)");
  test.wait_text("void MsHardPktRead()");
  test.key("shift-esc");
  verify_source("MN:KbdStageByte","Kernel/SerialDev/Keyboard.UCPP");
  verify_source("MN:KbdMsRetry","Kernel/SerialDev/Keyboard.UHPP");
  verify_source("MN:MsHardResetWait","Kernel/SerialDev/Mouse.UHPP");
  verify_source("MN:MsHardStageByte","Kernel/SerialDev/Mouse.UCPP");
  verify_source("MN:MsSetCpp","Kernel/SerialDev/Mouse.UCPP");
  verify_source("MN:MsSetHC","Kernel/SerialDev/Mouse.asm");
  verify_source("MN:CIntermediateCodeABI","Kernel/KernelACompiler.UHPP");
  test.enter_setup(R"(Ed("MN:Char2ScanCodeCpp");)");
  test.wait_text("int64_t Char2ScanCodeCpp(int64_t ch");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:Char2ScanCodeHC");)");
  test.wait_text("HOLYC_CPP Char2ScanCodeHC,Char2ScanCodeCpp,2");
  test.key("shift-esc");
  verify_source("MN:SC_ENTER","Kernel/KernelA.HH.Z");
  verify_source("MN:TK_SHR","Kernel/KernelA.HH.Z");
  verify_source("MN:DOCEf_LINK","Kernel/KernelA.HH.Z");
  verify_source("MN:CFAT32DirEntryLong","Kernel/KernelA.HH.Z");
  verify_source("MN:CPatchTableAbsAddr","Kernel/KernelA.HH.Z");
  verify_source("MN:CAP16BitInit","Kernel/KernelA.HH.Z");
  verify_source("MN:CATAPITrack","Kernel/KernelA.HH.Z");
  verify_source("MN:FAT32_ENTRIES_BITS","Kernel/KernelA.HH.Z");
  verify_source("MN:KBD_PORT","Kernel/KernelA.HH.Z");
  verify_source("MN:CKeyDevEntry","Kernel/KernelA.HH.Z");
  test.enter_setup(R"(Ed("MN:SC_ENTER");)");
  test.wait_text("#define SC_ENTER");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KernelChar.inc,SC_ENTER");)");
  test.wait_text("SC_ENTER,0x1C,3500");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KCfg.inc,KCFG_MEM_INIT");)");
  test.wait_text("%define KCFG_MEM_INIT -1");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:AMATH_INVERSE");)");
  test.wait_text("%macro AMATH_INVERSE 2");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:KCFG_FIELD");)");
  test.wait_text("#define KCFG_FIELD(c,m)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:CFG_MEM_INIT");)");
  test.wait_text("CFG_MEM_INIT,CFG_HEAP_INIT,CFG_VAR_INIT");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:SK_CLUS");)");
  test.wait_text("enum { SK_NAME, SK_CLUS };");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:LIN_CONGRUE_A");)");
  test.wait_text("%define LIN_CONGRUE_A");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KCfgMembers.inc,KCfgCDirEntry");)");
  test.wait_text("KCFG_FIELD(CDirEntry,attr)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/KernelDefines.inc,TK_SHR");)");
  test.wait_text(R"("TK_SHR","0x10A",2093)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/KernelBootRecords.inc,CFAT32DirEntryLong");)");
  test.wait_text("auto *long_dir=CmpKernelClass");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/KernelISORecords.inc,type_m_path_table");)");
  test.wait_text("type_m_path_table\",desc1,u32");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/RuntimeMemory.inc,MemCmp");)");
  test.wait_text(R"(.name="MemCmp", .result=I64)");
  test.key("shift-esc");
  verify_source("MN:DocDataFmt","Adam/DolDoc/DocForm.HC.Z");
  verify_source("MN:PrsDocFlags","Adam/DolDoc/DocPlain.HC.Z");
  test.enter_setup(R"(Ed("MN:Doc2PlainText");)");
  test.wait_text("U8 *Doc2PlainText(CDoc *doc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocPlain.UCPP,Doc2PlainTextCpp");)");
  test.wait_text("char *Doc2PlainTextCpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocPlain.asm,Doc2PlainTextHC:2");)");
  test.wait_text("HOLYC_COMMAND Doc2PlainTextHC,Doc2PlainTextFrameCpp,2");
  test.key("shift-esc");
  verify_source("MN:PopUpRangeF64","Adam/DolDoc/DocPopUp.HC.Z");
  test.enter_setup(R"(Ed("MN:PopUp2");)");
  test.wait_text("public I64 PopUp2(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocPopUp.UCPP,PopUp2Cpp");)");
  test.wait_text("int64_t PopUp2Cpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocPopUp.asm,PopUp2HC:2");)");
  test.wait_text("HOLYC_CPP PopUp2HC,PopUp2Cpp,6");
  test.key("shift-esc");
  test.vm.ResetDeadline(90s);
  test.enter_setup(R"(Ed("MN:RD");)");
  test.wait_text("public I64 RD(U8 *needle_str");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:MyPutS");)");
  test.wait_text("Bool MyPutS(U8 *)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:StartUpTasks");)");
  test.wait_text("U0 StartUpTasks()");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:HiMemCpy");)");
  test.wait_text("_extern _HI_MEMCPY U8 *HiMemCpy");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/HomeWrappers.UCPP,RDCpp");)");
  test.wait_text("int64_t RDCpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:EdLinkCvt");)");
  test.wait_text("public I64 EdLinkCvt(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocLink.UCPP,EdLinkCvtCpp");)");
  test.wait_text("int64_t EdLinkCvtCpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocLink.asm,EdLinkCvtHC:2");)");
  test.wait_text("HOLYC_COMMAND EdLinkCvtHC,EdLinkCvtCpp,");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:RESTORE_RSI_TASK");)");
  test.wait_text("RESTORE_RSI_TASK:");
  test.wait_text("RESTORE_RSI_TASK2:");
  test.snapshot("scheduler-label");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:CTask_WIN_LEFT");)");
  test.wait_text("%define CTask_WIN_LEFT");
  test.snapshot("task-offset");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:kernel_native_exports");)");
  test.wait_text("asm(\"kernel_native_exports\")");
  test.snapshot("native-exports");
  test.key("shift-esc");
  verify_source("MN:SpawnQue","Kernel/MultiProc.HC.Z");
  verify_source("MN:TaskKillDying","Kernel/KTask.HC.Z");
  verify_source("MN:JobResGet","Kernel/Job.HC.Z");
  // The disk commands alone require over a hundred separate terminal calls.
  test.vm.ResetDeadline(90s);
  verify_source("MN:DskCacheInit","Kernel/BlkDev/DskCache.HC.Z");
  verify_source("MN:CCacheClusterRun","Kernel/KernelB.UHPP");
  verify_source("MN:DskCacheClusterRun","Kernel/BlkDev/DskCache.UCPP");
  for (const char *name:{"FReadBuffered","FBlkWrite2","FSetClusCpp"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskCFile.UCPP");
  verify_source("MN:BlkRAMReadRun","Kernel/BlkDev/DskBlk.UCPP");
  for (const char *name:{"FAT32StreamReadRun","FAT32StreamWriteRun","FAT32ReadWhole"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/FileSysFAT.UCPP");
  verify_source("MN:DskCacheInvalidate","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:FSize","Kernel/BlkDev/DskCFile.HC.Z");
  verify_source("MN:FOpen","Kernel/BlkDev/DskCFile.HC.Z");
  verify_source("MN:FClose","Kernel/BlkDev/DskCFile.HC.Z");
  verify_source("MN:FBlkRead","Kernel/BlkDev/DskCFile.HC.Z");
  verify_source("MN:FBlkWrite","Kernel/BlkDev/DskCFile.HC.Z");
  for (const char *name:{"FOpen","FClose","FBlkRead","FBlkWrite"}) {
    const auto link=std::string("MN:")+name;
    verify_source(link+"Cpp","Kernel/BlkDev/DskCFile.UCPP");
    verify_source(link+"GuestCpp","Kernel/BlkDev/DskCFile.UCPP");
    verify_source(link+"HC","Kernel/KUtils.asm");
  }
  verify_source("MN:DirContextDel","Kernel/BlkDev/DskDirContext.HC.Z");
  verify_source("MN:DirContextNew","Kernel/BlkDev/DskDirContext.HC.Z");
  verify_source("MN:DirNew","Kernel/BlkDev/DskDirA.HC.Z");
  verify_source("MN:FileAttr","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:DirEntryDel","Kernel/BlkDev/DskDirA.HC.Z");
  verify_source("MN:DirEntryDel2","Kernel/BlkDev/DskDirA.HC.Z");
  verify_source("MN:DirTreeDel","Kernel/BlkDev/DskDirA.HC.Z");
  verify_source("MN:DirTreeDel2","Kernel/BlkDev/DskDirA.HC.Z");
  verify_source("MN:FileFind","Kernel/BlkDev/DskFind.HC.Z");
  verify_source("MN:FileRead","Kernel/BlkDev/DskFile.HC.Z");
  verify_source("MN:FileWrite","Kernel/BlkDev/DskFile.HC.Z");
  verify_source("MN:FilesFind","Kernel/BlkDev/DskFind.HC.Z");
  verify_source("MN:BlkDevChk","Kernel/BlkDev/DskBlkDev.HC.Z");
  verify_source("MN:BlkDevDel","Kernel/BlkDev/DskBlkDev.HC.Z");
  verify_source("MN:BlkDevLock","Kernel/BlkDev/DskBlkDev.HC.Z");
  verify_source("MN:BlkDevNextFreeSlot","Kernel/BlkDev/DskBlkDev.HC.Z");
  verify_source("MN:BlkDevUnlock","Kernel/BlkDev/DskBlkDev.HC.Z");
  verify_source("MN:BlkDevsRelease","Kernel/BlkDev/DskBlkDev.HC.Z");
  verify_source("MN:BlkRead","Kernel/BlkDev/DskBlk.HC.Z");
  verify_source("MN:BlkWrite","Kernel/BlkDev/DskBlk.HC.Z");
  verify_source("MN:BlkWriteZero","Kernel/BlkDev/DskBlk.HC.Z");
  for (const char *name:{"BlkReadHC","BlkWriteHC","BlkWriteZeroHC","DrvChkHC","BlkDevChkHC",
                         "Let2BlkDevHC","DrvIsWritableHC","Let2DrvHC","BlkDevInitHC"})
    verify_source(std::string("MN:")+name,"Kernel/KUtils.asm");
  verify_source("MN:BlkDevNextFreeSlotHC","Kernel/KUtils.asm");
  verify_source("MN:DrvMakeFreeSlotHC","Kernel/BlkDev/DskDrv.asm");
  verify_source("MN:DrvNextFreeLetHC","Kernel/BlkDev/DskDrv.asm");
  for (const char *symbol:{"MN:Drv2LetHC","MN:Let2LetHC","MN:Let2BlkDevTypeHC",
                           "MN:DrvMapHC","MN:DrvTextAttrGetHC","MN:DskCacheInvalidateHC",
                           "MN:DskChgHC","MN:DrvHC","MN:DrvSerialNumHC","MN:DrvModelNumHC",
                           "MN:DrvRepHC"})
    verify_source(symbol,"Kernel/BlkDev/DskDrv.asm");
  verify_source("MN:ATAMountHC","Kernel/BlkDev/DskATAId.asm");
  verify_source("MN:Clus2Blk","Kernel/BlkDev/DskClus.HC.Z");
  verify_source("MN:ClusAlloc","Kernel/BlkDev/DskClus.HC.Z");
  verify_source("MN:ClusBlkRead","Kernel/BlkDev/DskClus.HC.Z");
  verify_source("MN:ClusBlkWrite","Kernel/BlkDev/DskClus.HC.Z");
  verify_source("MN:ClusNumNext","Kernel/BlkDev/DskClus.HC.Z");
  verify_source("MN:ClusRead","Kernel/BlkDev/DskClus.HC.Z");
  verify_source("MN:ClusWrite","Kernel/BlkDev/DskClus.HC.Z");
  verify_source("MN:CopySingleZ","Kernel/BlkDev/DskCopy.HC.Z");
  verify_source("MN:CopySingle","Kernel/BlkDev/DskCopy.HC.Z");
  verify_source("MN:Drv2Let","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvChk","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvDel","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvLock","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvMakeFreeSlot","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvModelNum","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvNextFreeLet","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvSerialNum","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvTextAttrGet","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvUnlock","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvsRelease","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:CFileLookup","Kernel/KernelB.UHPP");
  verify_source("MN:CDirScan","Kernel/KernelB.UHPP");
  verify_source("MN:CFileSearch","Kernel/BlkDev/DskFind.UCPP");
  verify_source("MN:CdGuestCpp","Kernel/BlkDev/DskDirB.UCPP");
  verify_source("MN:IsDirGuestCpp","Kernel/BlkDev/DskDirB.UCPP");
  verify_source("MN:DirContextNewGuestCpp","Kernel/BlkDev/DskDirContext.UCPP");
  verify_source("MN:DirContextDelGuestCpp","Kernel/BlkDev/DskDirContext.UCPP");
  verify_source("MN:DrvGuestCpp","Kernel/BlkDev/DskDrv.UCPP");
  verify_source("MN:FAT32FreeClus","Kernel/BlkDev/FileSysFAT.HC.Z");
  for (const char *name:{"CFAT32Chain","CFAT32StreamLinks","FAT32ChainLength",
                         "FAT32StreamNext","FAT32ValidClus","CFAT32CheckedChain",
                         "FAT32ChainSafe","FAT32ChainRun","FAT32ClusPos","FAT32ReadChain"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/FileSysFAT.UHPP");
  for (const char *name:{"FAT32FreeClusCpp","FAT32GuestFree","FAT32ReleaseCheck",
                         "FAT32GuestContiguous","FAT32GuestFinish"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/FileSysFAT.UCPP");
  verify_source("MN:Let2BlkDev","Kernel/BlkDev/DskBlkDev.HC.Z");
  verify_source("MN:BlkDevAddImage","Kernel/BlkDev/DskAddDev.UCPP");
  verify_source("MN:FOpenImageRead","Kernel/BlkDev/DskCFile.UCPP");
  for (const char *name:{"BlkDevRAMInit","BlkDevInitPrivate","BlkDevInitGuestCpp",
                         "BlkDevEnsureInitialized","BlkDevInitCpp",
                         "BlkDevShortImage","BlkDevImageError"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskBlkDev.UCPP");
  verify_source("MN:RedSeaSignature","Kernel/BlkDev/FileSysRedSea.UCPP");
  verify_source("MN:Let2BlkDevType","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:Let2Drv","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:Let2Let","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:Name2DirClus","Kernel/BlkDev/DskStrB.HC.Z");
  verify_source("MN:Name2ParentDirClus","Kernel/BlkDev/DskStrB.HC.Z");
  verify_source("MN:ISOInit","Kernel/BlkDev/DskCDDVD.HC.Z");
  for (const char *name:{"RedSeaInit","RedSeaValidate","RedSeaCd","RedSeaFilesDel","RedSeaFilesFind","RedSeaMkDir"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/FileSysRedSea.HC.Z");
  verify_source("MN:RedSeaValidateHC","Kernel/BlkDev/FileSysRedSea.asm");
  verify_source("MN:RedSeaFreeClus","Kernel/BlkDev/FileSysRedSea.HC.Z");
  verify_source("MN:DrvEnable","Kernel/BlkDev/DskAddDev.HC.Z");
  verify_source("MN:BlkDevAdd","Kernel/BlkDev/DskAddDev.HC.Z");
  for (const char *name:{"ATABlkSel","ATAWaitNotBUSY","ATAWaitDRQ","ATANop","ATACmd",
                         "ATAGetRes","ATAPIWritePktWord","ATAPISetMaxSpeed","ATAPISeek",
                         "ATAGetDevId","ATAReadNativeMax","ATAPIReadCapacity","ATAInit",
                         "ATAPIReadTrackInfo",
                         "ATAPIWaitReady","ATAPIReadBlks2","ATAPIReadBlks","ATARBlks",
                         "ATAPISync","ATAPIClose","ATAPIWriteBlks","ATAWBlks"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskATA.HC.Z");
  test.enter_setup(R"(Ed("MN:ATAReadNativeMaxCpp");)");
  test.wait_text("int64_t ATAReadNativeMaxCpp");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ATAInitCpp");)");
  test.wait_text("bool ATAInitCpp");
  test.key("shift-esc");
  for (const char *name:{"ATAPIStartStop","ATAReadBlks","ATAProbe","ATAWriteBlks"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskATA.HC.Z");
  for (const char *name:{"ATARep","ATARepFind","ATAIDDrvs","ATAMount","MountIDEAuto"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskATAId.HC.Z");
  for (const char *name:{"BootDVDProbe","BootDVDProbeAll","ATARepEntry","ATARepExitAllApplications"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskATAId.HC.Z");
  verify_source("MN:BlkDevLockFwdingSet","Kernel/BlkDev/DskAddDev.HC.Z");
  verify_source("MN:BlkDevAddDrive","Kernel/BlkDev/DskAddDev.UCPP");
  verify_source("MN:BlkDevAddBootHD","Kernel/BlkDev/DskAddDev.UCPP");
  verify_source("MN:ATAEndLink","Kernel/BlkDev/DskAddDev.UCPP");
  verify_source("MN:BlkDevSlot","Kernel/BlkDev/DskAddDev.UHPP");
  verify_source("MN:SysGetI64","Kernel/BlkDev/DskAddDev.HC.Z");
  verify_source("MN:GetBaseUnit","Kernel/BlkDev/DskAddDev.HC.Z");
  verify_source("MN:BlkDevsInitAll","Kernel/BlkDev/DskAddDev.HC.Z");
  verify_source("MN:CDualBuf","Kernel/BlkDev/DskCDDVDImage.UHPP");
  test.enter_setup(R"(Ed("MN:CDualBuf");)");
  test.wait_text("struct CDualBuf");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FL:::/Doc/Source/Kernel/BlkDev/DskCDDVD.HC.Z,105");)");
  test.wait_text("class CDualBuf");
  test.key("shift-esc");
  verify_source("MN:DVDImageWriteTask","Kernel/BlkDev/DskCDDVD.HC.Z");
  for (const char *name:{"CDate2Dos","Dos2CDate","FATNameTo","FATNameXSum",
                         "FATFromName","DirLongNameFill","FAT32CDirFill","FAT32DirFill","FAT32Cd",
                         "FAT32Init","FAT32Fmt","FAT32FilesDel","FAT32FilesFind","FAT32MkDir"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/FileSysFAT.HC.Z");
  verify_source("MN:DrvTypeSet","Kernel/BlkDev/DskFmt.HC.Z");
  test.enter_setup(R"(Ed("FF:::/Kernel/BlkDev/DskATAId.UCPP,ATARepEntry");)");
  test.wait_text("void ATARepEntry(int64_t base0");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ATARepEntryHC");)");
  test.wait_text("HOLYC_CPP ATARepEntryHC,ATARepEntry,6");
  test.key("shift-esc");
  verify_source("MN:Cd2DirEntry","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:DirCur","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:DirFile","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:DirNameAbs","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:DrvIsWritable","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:ExtChg","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:ExtDft","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:FileExtDot","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:FileExtRem","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:FileNameAbs","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:FileNameChk","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:FilesFindMatch","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:IsDir","Kernel/BlkDev/DskDirB.HC.Z");
  verify_source("MN:IsDotC","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:IsDotZ","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:PutDirLink","Kernel/BlkDev/DskDirA.HC.Z");
  verify_source("MN:PutFileLink","Kernel/BlkDev/DskDirA.HC.Z");
  verify_source("MN:ToFileLine","Kernel/EdLite.HC.Z");
  verify_source("MN:ToggleZorNotZ","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:FileNameTmpTxt","Kernel/BlkDev/DskStrA.HC.Z");
  verify_source("MN:Cd","Kernel/BlkDev/DskDirB.HC.Z");
  verify_source("MN:Del","Kernel/BlkDev/DskCopy.HC.Z");
  verify_source("MN:Dir","Kernel/BlkDev/DskDirB.HC.Z");
  verify_source("MN:DirMk","Kernel/BlkDev/DskDirB.HC.Z");
  verify_source("MN:Drv","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DskChg","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:HomeSet","Kernel/BlkDev/DskDirB.HC.Z");
  verify_source("MN:DrvMap","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DrvRep","Kernel/BlkDev/DskDrv.HC.Z");
  verify_source("MN:DBlk","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:DClus","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:Dump","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:Copy","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:Move","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:CopyTree2","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:CopyTree","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:DelTreeDirs","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:DelTreeFiles","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:DelTree","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:TouchFile","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:Touch","Adam/ABlkDev/ADskA.HC.Z");
  verify_source("MN:DirTreeSerializeSize","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:DirTreeSerializeFill","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:DirTreeSerialize","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:DirTreeUnserialize2","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:DirTreeUnserialize","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:FOFlatten","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:Size1","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:Size","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:FileCnt","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:FF","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:Zip","Adam/ABlkDev/ADskB.HC.Z");
  verify_source("MN:Unzip","Adam/ABlkDev/ADskB.HC.Z");
  test.vm.ResetDeadline(90s);
  verify_source("MN:CElTorito","Adam/Opt/Boot/DskISORedSea.HC");
  for (const char *name:{"FillU16Palindrome","FillU32Palindrome","RedSeaISO9660Stage1",
                         "RedSeaISO9660","RedSeaISOPass1","RedSeaISO"}) {
    verify_source(std::string("MN:")+name,"Adam/Opt/Boot/DskISORedSea.HC");
    verify_source(std::string("MN:")+name+"Cpp","Adam/Opt/Boot/DskISORedSea.UCPP");
    verify_source(std::string("MN:")+name+"HC","Adam/Opt/Boot/DskISORedSea.asm");
  }
  verify_source("MN:RedSeaISODescriptors","Adam/Opt/Boot/DskISORedSeaImage.UCPP");
  verify_source("MN:RedSeaISO9660Write","Adam/Opt/Boot/DskISORedSeaImage.UCPP");
  verify_source("MN:CFind","Adam/Opt/Utils/Find.HC");
  verify_source("MN:GR2MV","Adam/Gr/ScrnCast.HC");
  verify_source("MN:GR2MVCpp","Adam/Gr/ScrnCast.UCPP");
  for (const auto *name:{"BMP4To","BMPRLE4To","BMP24To","BMPWrite","BMPPaletteNew",
                         "BMP24Color","BMPRead","DocBMP","DocPhoto","BMPScrnCapture","GR2BMPLst"}) {
    verify_source(std::string("MN:")+name,"Adam/Opt/Utils/FileBMP.UCPP");
    verify_source(std::string("MN:")+name+"HC","Adam/Opt/Utils/FileBMP.asm");
  }
  verify_source("MN:PF_ARRAY_CNT","Adam/Opt/Utils/Profiler.HC");
  for (const auto &entry:ReportHeaders::globals)
    verify_source(std::string("MN:")+entry.name,"Adam/Opt/Utils/Profiler.HC");
  test.vm.ResetDeadline(90s);
  for (const auto &entry:DiskHeaders::utility_defines) {
    const std::string path=entry.source;
    verify_source(std::string("MN:")+entry.name,"Adam/Opt/Utils/"+path.substr(0,path.find(',')));
  }
  test.vm.ResetDeadline(90s);
  for (const auto &entry:DiskHeaders::reports) {
    const std::string path=entry.source;
    verify_source(std::string("MN:")+entry.name,"Adam/Opt/Utils/"+path.substr(0,path.find(',')));
  }
  test.vm.ResetDeadline(90s);
  for (const char *name:{"SPutChar","OutStr","MPrintQ","MPrintq"})
    verify_source(std::string("MN:")+name,"Kernel/StrPrint.HC.Z");
  verify_source("MN:ArcDetermineCompressionType","Kernel/Compress.HC.Z");
  for (const char *name:{"QSort2a","QSort2b"})
    verify_source(std::string("MN:")+name,"Kernel/QSort.HC.Z");
  for (const char *name:{"HasLower","HashFunSegFind","FunSegFind","FunSegCacheAdd",
                         "FunSegCacheFind","StrPrintFunSeg","SrcLineNum","SrcFileName",
                         "SrcEdLink","PutSrcLink","E","Man"}) {
    verify_source(std::string("MN:")+name,"Kernel/FunSeg.HC.Z");
    if (std::string_view(name)!="SrcEdLink")
      verify_source(std::string("MN:")+name+"Cpp","Kernel/FunSeg.UCPP");
    verify_source(std::string("MN:")+name+"HC","Kernel/FunSeg.asm");
  }
  for (const char *name:{"FunSourceRange","StrPrintFunSegBuf","LineFromMap",
                         "HasMappedSource","ExportSourceRows","ExportSourceRow",
                         "ExportSourceFile","SourceSymbol","HashSourceSymbol",
                         "SourceMapAddress","SourceString","SrcLocation"})
    verify_source(std::string("MN:")+name,"Kernel/FunSeg.UCPP");
  for (const char *name:{"StrPrintJoin","StrPrint","CatPrint","Print","MStrPrint",
                         "PrintErr","PrintWarn"})
    verify_source(std::string("MN:")+name+"HC","Kernel/StrPrint.asm");
  verify_source("MN:OutPointer","Kernel/StrPrint.UCPP");
  verify_source("MN:DbgWaitForMouse","Kernel/KDbg.UCPP");
  verify_source("MN:GrOverlayWord","Adam/Gr/GrScrn.UCPP");
  auto graphics_source=[&](const std::string &name,const std::string &base) {
    verify_source("MN:"+name,base+".HC");
    verify_source("MN:"+name+"Cpp",base+".UCPP");
    verify_source("MN:"+name+"HC",base+".asm");
  };
  for (const char *name:{"GrFillPoly3","GrRectB","GrRect3","GrBorder",
                         "GrArrow3","GrTextBox3","GrTextDiamond3","Gr3Mesh",
                         "DrawStdMs","DrawWaitMs","GRScrnCaptureRead","GRScrnCaptureWrite"})
    graphics_source(name,"Adam/Gr/GrComposites");
  for (const char *name:{"GrClamp","GrPlot","GrFloodFill","GrFillCircle",
                         "GrPlot3B","GrPlot3","GrLine","GrCircle",
                         "GrEllipse","GrRegPoly","Gr2Bezier","Gr3Bezier",
                         "Gr2BSpline","Gr3BSpline","GrLine3","GrPutChar3",
                         "GrPrint3","GrVPrint3","GrEllipse3","GrCircle3",
                         "GrRegPoly3","GrFloodFill3","GrBlot3","Gr2Bezier3",
                         "Gr3Bezier3","Gr2BSpline3","Gr3BSpline3","GrFillTri0"})
    graphics_source(name,"Adam/Gr/GrPrimatives");
  for (const char *name:{"GrPlot0","GrPeek0","GrPutChar","GrPrint",
                         "GrVPrint","GrRect","GrHLine","GrVLine"})
    graphics_source(name,"Adam/Gr/GrBitMap");
  for (const char *name:{"Line","DCSymmetry3Set","DCReflect","Circle",
                         "Ellipse","RegPoly","Bezier2","Bezier3",
                         "BSpline2","BSpline3"})
    graphics_source(name,"Adam/Gr/GrMath");
  test.enter_setup(R"(Ed("MN:GrTextBox3");)");
  test.wait_text("Bool GrTextBox3(CDC *dc=gr.dc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:GrTextBox3Cpp");)");
  test.wait_text("bool GrTextBox3Cpp(CDC *dc, int64_t x1");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:GrTextBox3HC");)");
  test.wait_text("HOLYC_CPP GrTextBox3HC,GrTextBox3Cpp,6,1");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:SrcLineNum");)");
  test.wait_text("I64 SrcLineNum(U8 *addr,I64 cnt=1)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:SrcLineNumCpp");)");
  test.wait_text("int64_t SrcLineNumCpp(uintptr_t addr,int64_t count)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:SrcLineNumHC");)");
  test.wait_text("HOLYC_CPP SrcLineNumHC,SrcLineNumCpp,2");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:CopyTree2");)");
  test.wait_text("I64 CopyTree2(CDirEntry *tmpde");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/ABlkDev/ADskA.UCPP,CopyTree2Cpp");)");
  test.wait_text("int64_t CopyTree2Cpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/ABlkDev/ADskA.asm,CopyTree2HC:2");)");
  test.wait_text("HOLYC_COMMAND CopyTree2HC,CopyTree2Cpp,4");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:JobQue");)");
  test.wait_text("CJob *JobQue(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/MultiProc.UCPP,SpawnQue(");)");
  test.wait_text("CTask *SpawnQue(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/MultiProc.asm,JobQueHC:2");)");
  test.wait_text("HOLYC_CPP JobQueHC,JobQue,8");
  test.key("shift-esc");
  verify_source("MN:CAlloc","Kernel/Mem/MAllocFree.HC.Z");
  for (const char *name:{"SysBadFree","SysBadMAlloc","MemPagTaskAlloc","MemPagTaskFree"})
    verify_source(std::string("MN:")+name,"Kernel/Mem/MemPag.HC.Z");
  for (const char *name:{"TaskFocusNext","TaskQueInsChild"})
    verify_source(std::string("MN:")+name,"Kernel/Sched.HC.Z");
  verify_source("MN:MSize2","Kernel/Mem/MAllocFree.HC.Z");
  for (const char *name:{"_MALLOC","_FREE","HEAP_LOCK","_MSIZE","_MSIZE2","_MHEAP_CTRL"})
    verify_source(std::string("MN:")+name,"Kernel/Mem/MAllocFree.asm");
  for (const char *name:{"JOB_DONE","JOB_CONT","JOB_EXIT"})
    verify_source(std::string("MN:")+name,"Kernel/Job.UCPP");
  verify_source("MN:TMP_BUF_LEN","Kernel/StrPrint.UCPP");
  verify_source("MN:SLOP","Kernel/StrPrint.UCPP");
  verify_source("MN:STK_REP_LEN","Kernel/KDbg.UCPP");
  verify_source("MN:BMP_COLORS_NUM","Adam/Opt/Utils/FileBMP.UHPP");
  for (const char *name:{"Date2ISO1","CISO1DirEntry","CISO1Date","CISO1PriDesc"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/FileSysISO.UHPP");
  for (const char *name:{"DVDFileCreate2","DVDTableLen","DVDFillPathTable","ISO9660ISO"}) {
    verify_source(std::string("MN:")+name,"Adam/Opt/Boot/DskISO9660.HC.Z");
    verify_source(std::string("MN:")+name+"Cpp","Adam/Opt/Boot/DskISO9660.UCPP");
  }
  for (const char *name:{"DVDFileCreate2HC","DVDTableLenHC","DVDFillPathTableHC","DVDOpen"})
    verify_source(std::string("MN:")+name,"Adam/Opt/Boot/DskISO9660.asm");
  for (const char *name:{"ISO1DateStruct2CDate","ISO1FromName","ISO1CDirFill",
                         "ISO1DirOpen","ISO1DirNext","ISO1RecordValid","ISO1FileFind",
                         "ISO1FileRead","ISO1Cd","ISO1FilesFind"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/FileSysISO.UCPP");
  for (const char *name:{"Date2ISO1HC","ISO1DateStruct2CDateHC","ISO1FromNameHC",
                         "ISO1CDirFillHC","ISO1FileFindHC","ISO1FileReadHC","ISO1CdHC","ISO1FilesFindHC"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/FileSysISO.asm");
  for (const char *name:{"DrvISOState","ISO1NameMode","ISO1SetNameMode"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskDrv.UCPP");
  verify_source("MN:ISO1Joliet","Kernel/BlkDev/DskCDDVD.UCPP");
  for (const char *suffix:{"FileFindHC","FileReadHC","FileWriteHC"}) {
    verify_source(std::string("MN:RedSea")+suffix,"Kernel/BlkDev/FileSysRedSea.asm");
    verify_source(std::string("MN:FAT32")+suffix,"Kernel/BlkDev/FileSysFAT.asm");
  }
  verify_source("MN:RedSeaFileRead","Kernel/BlkDev/FileSysRedSea.HC.Z");
  verify_source("MN:FAT32FileRead","Kernel/BlkDev/FileSysFAT.HC.Z");
  test.enter_setup(R"(Ed("MN:ISO1FilesFind");)");
  test.wait_text("static bool ISO1FilesFind(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ISO1FilesFindHC");)");
  test.wait_text("HOLYC_CPP ISO1FilesFindHC,ISO1FilesFindCpp,3");
  test.key("shift-esc");
  for (unsigned argc=0;argc<=4;argc++)
    verify_source("MN:HC_COMMAND_"+std::to_string(argc),"Kernel/KernelA.inc");
  test.enter_setup(R"(Ed("MN:HC_COMMAND_3");)");
  test.wait_text("HC_COMMAND_ENTRY HC_COMMAND_3,3,RCX,R8");
  test.key("shift-esc");
  for (const std::string prefix:{"HC_ENTRY_","HC_RETURN_","HC_RETURN_U8_"})
    for (unsigned argc=0;argc<=12;argc++)
      verify_source("MN:"+prefix+std::to_string(argc),"Kernel/KernelA.inc");
  verify_source("MN:FMFilesFind","Adam/ABlkDev/FileMgr.asm");
  verify_source("MN:SpriteGrLine3","Adam/Gr/SpriteMain.asm");
  for (const char *name:{"DVDImageReadHC","DVDImageWriteHC","DVDImageYield"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskCDDVDImage.asm");
  for (const char *name:{"DVDImageReadSize","DVDImageReadCpp","DVDImageWriteCpp"})
    verify_source(std::string("MN:")+name,"Kernel/BlkDev/DskCDDVDImage.UCPP");
  verify_source("MN:FilesDelChecked","Kernel/BlkDev/DskCopy.UCPP");
  verify_source("MN:FOpenNew","Kernel/BlkDev/DskCFile.UCPP");
  verify_source("MN:FOpenChecked","Kernel/BlkDev/DskCFile.UCPP");
  verify_source("MN:_Z11AsmHashLoadv","Kernel/KExts.asm");
  verify_source("MN:MemberMetaDataCpp","Compiler/LexLib.UCPP");
  verify_source("MN:ClusReadCpp","Kernel/BlkDev/DskClus.UCPP");
  test.enter_setup(R"(Ed("MN:HC_RETURN_U8_12");)");
  test.wait_text("HC_RETURN_U8_%+%%argc:");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:FMFilesFind");)");
  test.wait_text("SPRITE_DRAW_IMPORT FMFilesFind,FilesFindHC,2");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:_MSIZE2");)");
  test.wait_text("HEAP_QUERY _MSIZE2,CMemUsed_SIZE");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:CAlloc");)");
  test.wait_text("U8 *CAlloc(I64 size,CTask *mem_task=NULL)");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/Mem/MAllocFree.UCPP,CAllocOrThrowCpp");)");
  test.wait_text("uint8_t *CAllocOrThrowCpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/Mem/MAllocFree.asm,HEAP_ALLOC_HOLYC CAllocHC");)");
  test.wait_text("HEAP_ALLOC_HOLYC CAllocHC,");
  test.key("shift-esc");
  verify_source("FF:::/Kernel/KUtils.asm,DocTreeWriteHC","Kernel/KUtils.asm");
  test.enter_setup(R"(Ed("MN:COptReg");)");
  test.wait_text("class COptReg");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/CompilerA.UHPP,struct COptReg");)");
  test.wait_text("struct COptReg");
  test.key("shift-esc");
  verify_source("FI:::/Doc/Source/Kernel/KernelB.HH","Doc/Source/Kernel/KernelB.HH.Z");
  test.enter_setup(R"(Ed("FF:::/Kernel/KernelB.HH,IC_QUE_INS");)");
  test.wait_text("IC_QUE_INS U0 QueIns(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/TaskSettings.HC,SettingsPush");)");
  test.wait_text("CTaskSettings *SettingsPush(");
  test.key("shift-esc");
  VerifySourceDestinations(test,sources);
}

static void VerifyDolDocFallbacks(CCharacterGraphicsTest &test,const std::array<uint64_t,3> &mouse)
{
  test.vm.ResetDeadline(90s);
  test.upload(fs::absolute("Linux/Fixtures/DistributionFiles.HC"),true,true,true);
  const auto files=test.visible(test.wait_text("Distribution files "));
  if (files.find("Distribution files 7F DONE")==files.npos)
    throw std::runtime_error("Guest read different distribution files\n"+files);
  std::cout<<"Guest verified six Downloads files and Boot.DD\n";
  test.upload(fs::absolute("Linux/Fixtures/DocBodyLinksProbe.HC"),true,true,true);
  const auto pairs=test.visible(test.wait_text("Native link pairs "));
  if (pairs.find("Native link pairs 21 DONE")==pairs.npos)
    throw std::runtime_error("Wrong native source link\n"+pairs);
  std::cout<<"Verified 21 translated bodies, 18 C++ adapters and three assembly entries\n";
  test.cmd(R"("Doc body links %d\n",NativeLinkPair("DocRead")+NativeLinkPair("DocTop")+NativeLinkPair("DocBottom")+NativeLinkPair("Doc2PlainText");)");
  test.wait_text("Doc body links 4");
  test.cmd(R"("Settings body %d\n",NativeLinkPair("SettingsPop");)");
  test.wait_text("Settings body 1");
  test.upload(fs::absolute("Linux/Fixtures/SndSourceProbe.HC"),true,true,true);
  const auto sound=test.visible(test.wait_text("Sound sources "));
  if (sound.find("Sound sources 16 DONE")==sound.npos)
    throw std::runtime_error("Wrong sound declaration or source link\n"+sound);
  std::cout<<"Verified 16 sound declarations and source lines\n";
  test.cmd("U0 LinkTargetProbe() {}");
  test.cmd(R"(CHashFun *link_sym=HashFind("LinkTargetProbe",Fs->hash_table,HTT_FUN);)");
  test.cmd(R"(U8 *saved_link=link_sym->src_link,*link_word=NULL; I64 link_num;)");
  test.cmd(R"(link_sym->src_link="DN:word,3";)");
  test.cmd(R"(EdLinkCvt("MN:LinkTargetProbe",&link_word,,&link_num);)");
  test.cmd(R"(link_sym->src_link=saved_link;)");
  test.cmd(R"("Nested definition %s %d\n",link_word,link_num;)");
  test.wait_text("Nested definition word 3");
  test.cmd("Free(link_word);");
  test.cmd("U0 CompileDemo() {}");
  test.cmd(R"(link_sym=HashFind("CompileDemo",Fs->hash_table,HTT_FUN);)");
  test.cmd(R"(saved_link=link_sym->src_link;link_sym->src_link=NULL;)");
  test.cmd(R"(EdLinkCvt("MN:CompileDemo",&link_word,,&link_num,EDF_BAIL);)");
  test.cmd(R"(link_sym->src_link=saved_link;)");
  test.cmd(R"("Live demo %d DONE\n",!link_word;Free(link_word);)");
  test.wait_text("Live demo 1 DONE");
  // Temporarily clear each live source link to exercise the DVD index.
  test.cmd(R"(U8 *guest_path;I64 guest_row;)");
  auto fallback=[&](std::string name,std::string callee) {
    test.cmd("link_sym=HashFind(\""+name+"\",Fs->hash_table,HTT_FUN);");
    test.cmd("saved_link=link_sym->src_link;link_sym->src_link=NULL;");
    test.cmd("EdLinkCvt(\"MN:"+name+"\",&link_word,,&link_num);");
    test.cmd("link_sym->src_link=saved_link;");
    test.cmd("EdLinkCvt(\"MN:"+callee+"\",&guest_path,,&guest_row);");
    test.cmd("\""+name+R"( entry %d\n",guest_row>0 && link_num==guest_row && !StrCmp(link_word,guest_path);)");
    test.wait_text(name+" entry 1");
    test.cmd("Free(link_word);Free(guest_path);");
  };
  fallback("BlkRead","BlkReadGuestCpp");
  fallback("BlkWrite","BlkWriteGuestCpp");
  fallback("FBlkRead","FBlkReadGuestCpp");
  fallback("CAlloc","CAllocOrThrowCpp");
  test.cmd(R"(CHashDefineStr *link_def=HashFind("FMR_HELP",Fs->hash_table,HTT_DEFINE_STR);)");
  test.cmd("saved_link=link_def->src_link;link_def->src_link=NULL;");
  test.cmd(R"(EdLinkCvt("MN:FMR_HELP",&link_word,,&link_num);)");
  test.enter_setup(R"(Ed("MN:FMR_HELP");)");
  test.wait_text("FMR_MAKE_REDSEA_ISO_C,FMR_BURN_ISO,FMR_HELP");
  test.key("shift-esc");
  test.cmd("link_def->src_link=saved_link;");
  test.cmd(R"("Menu define %s %d\n",link_word+1,link_num;)");
  test.wait_text("Menu define :/Adam/ABlkDev/FileMgr.UCPP 422");
  test.cmd("Free(link_word);");
  test.enter_setup(R"(Ed("MN:FMR_HELP");)");
  test.wait_text("#define FMR_HELP");
  test.key("shift-esc");
  test.cmd(R"(link_def=HashFind("VGAP_ATTR_INDEX",Fs->hash_table,HTT_DEFINE_STR);)");
  test.cmd("saved_link=link_def->src_link;link_def->src_link=NULL;");
  test.enter_setup(R"(Ed("MN:VGAP_ATTR_INDEX");)");
  test.wait_text("VGAP_ATTR_INDEX = 0x03C0,");
  test.key("shift-esc");
  test.cmd("link_def->src_link=saved_link;");
  test.enter_setup(R"(Ed("MN:VGAP_ATTR_INDEX");)");
  test.wait_text("#define VGAP_ATTR_INDEX");
  test.key("shift-esc");
  test.cmd(R"(CHashGlblVar *link_var=HashFind("winmgr",Fs->hash_table,HTT_GLBL_VAR);)");
  test.cmd("saved_link=link_var->src_link;link_var->src_link=NULL;");
  test.cmd(R"(EdLinkCvt("MN:winmgr",&link_word,,&link_num);)");
  test.cmd("link_var->src_link=saved_link;");
  test.cmd(R"("Native winmgr %s %d\n",link_word+1,link_num;)");
  test.wait_text("Native winmgr :/Adam/Win.UCPP 10");
  test.cmd("Free(link_word);");
  test.enter_setup(R"(Ed("FF:::/Doc/ChgLog.DD,Profanity");)");
  const auto change = test.visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("Added chk for Profanity")!=std::string::npos;
  }, "Missing the historical changelog link", 900));
  test.click_cell(change.find("Added chk for Profanity") + sizeof("Added chk for ") - 1,mouse);
  test.wait_text("public I64 Profanity(");
  test.snapshot("doldoc-history-link");
  test.key("shift-esc");
  test.wait_text("Added chk for Profanity");
  test.key("shift-esc");
  test.wait_text(test.prompt);
  test.verify_editor_input=false;
  std::cout<<"DolDoc opened native code, installed HolyC headers and the source archive\n";
}

#include "TestUnholyHelp.hpp"

static void VerifyDolDocHelp(CCharacterGraphicsTest &test,bool hard_drive,std::string_view mode)
{
  test.vm.ResetDeadline(90s);
  // The old prompt can still be visible while WinMax redraws. Wait for
  // output from this command before typing the first editor link.
  test.cmd(R"(WinMax;AutoComplete(0);Refresh(2,TRUE);"Links ready %d\n",6*7;)");
  test.wait_text("Links ready 42");
  if (mode=="--doldoc-guides" || mode=="--doldoc-guides-hd") {
    VerifyUnholyHelp(test,hard_drive);
    return;
  }
  if (mode=="--doldoc-sources" || mode=="--doldoc-sources-hd") {
    test.prompt=hard_drive?"D:/Home>":"T:/Home>";
    test.verify_editor_input=true;
    VerifyDolDocSources(test);
    return;
  }
  const bool full=mode=="--doldoc-help" || mode=="--distro-hd-boot";
  if (full || hard_drive || mode=="--doldoc-index")
    VerifySymbolDestinations(test,hard_drive);
  if (mode=="--doldoc-index")
    return;
  const auto mouse=VerifyDolDocOverview(test,hard_drive);
  if (test.reference)
    return;
  if (full)
    VerifyDolDocSources(test);
  VerifyDolDocFallbacks(test,mouse);
}
