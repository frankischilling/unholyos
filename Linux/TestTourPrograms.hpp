#pragma once

#include "TestSuiteTasks.hpp"

void VerifyTourFiles(const fs::path &media)
{
  for (char part : std::string_view("0123456789ABC")) {
    std::string file = "Tour";
    if (part != '0')
      file += part;
    file += ".IN";
    VerifyHostModuleMedia(media, fs::path("Misc/Tour") / file,
                          file.c_str(), "Misc/Tour");
  }
}

inline void CCharacterGraphicsTest::PrepareTourPrograms()
{
  upload(fs::absolute("Linux/Fixtures/DocProtectedProbe.HC"),true);
  wait_text("Protected saves 1F DONE");
  // F5 calls DocWrite before PopUpFile. Point :: at writable media for
  // this exercise while running the unmodified tour from the DVD.
  setup_ram_disk("tp_disk",'A',2047);
  enter_setup(R"(DirMk("A:/Demo");DirMk("A:/Demo/Games");)");
  enter_setup(R"(U8 *tp_file="T:/Demo/Games/CastleFrankenstein.HC";)");
  if (reference)
    enter_setup(R"(tp_file="T:/Demo/Games/CastleFrankenstein.HC.Z";)");
  enter_setup(R"(I64 tp_size;U8 *tp_buf=FileRead(tp_file,&tp_size);)");
  enter_setup(R"(tp_file="A:/Demo/Games/CastleFrankenstein.HC.Z";)");
  enter_setup(R"("Game copy %d\n",!!FileWrite(tp_file,tp_buf,tp_size);Free(tp_buf);)");
  wait_text("Game copy 1");
  enter_setup("blkdev.boot_drv_let='A';");
}

inline void CCharacterGraphicsTest::RunTourPrograms(bool macros)
{
  vm.ResetDeadline(210s);
  cmd("WinMax;AutoComplete(0);");
  if (!macros)
    PrepareTourPrograms();
  cmd(R"("TPM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=addresses("TPM ",{16,1,1});
  cmd(R"("TP %X %X %X\n",Fs,&sys_focus_task,&winmgr.updates;)");
  const auto [term,focus,updates]=addresses("TP ");
  const auto read=[&](uint64_t address) {
    return in_memory(address,8)?ReadPhysical<1>(vm,address)[0]:0;
  };
  const auto playing=[&](uint64_t task) {
    return task && read(task+offsetof(CTask,animate_task)) &&
           read(task+offsetof(CTask,song_task)) && read(task+offsetof(CTask,draw_it));
  };
  auto play=[&](bool popup,const char *label) {
    uint64_t task=0;
    wait([&](const Cells &) {
      task=popup?read(focus):term;
      return (!popup || task!=term) && playing(task);
    },"CastleFrankenstein did not start in the expected task",600);
    const auto start=read(updates);
    std::cout<<label<<" started\n";
    key("up");
    wait([&](const Cells &) {return read(updates)>=start+6 && playing(task);},
         "CastleFrankenstein did not stay active while moving");
    snapshot(label);
    if (macros)
      wait_text("Move around");
    key("shift-esc");
    wait([&](const Cells &) {
      if (popup && macros)
        return read(focus)!=task &&
               ReadPhysical<1>(vm,task+offsetof(CTask,task_signature),'w')[0]!=TASK_SIGNATURE_VAL;
      return !read(task+offsetof(CTask,animate_task)) &&
             !read(task+offsetof(CTask,song_task));
    },"CastleFrankenstein did not release its animation and song tasks");
    return task;
  };

  // Follow Terry A. Davis's Tour3.IN and Tour4.IN from the distribution DVD.
  cmd(R"(Cd("T:/Misc/Tour");InFile("Tour");)");
  if (macros) {
    constexpr auto menu="Part  4: Adding macros to PersonalMenu";
    wait_text(menu);
    for (int i=0;i<3;i++)
      key("down");
    key("spc");
    wait_text("to get to your");
    key("ctrl-m");
    wait_text("Copy this file to your /Home");
    wait_text("to invoke the");
    key("ctrl-l");
    wait_text("until you reach");
    for (int i=0;i<6;i++)
      key("down");
    wait_text("Press <SPACE>.");
    key("spc");
    TourOkay(focus,"visible tag");
    for (bool popup:{false,true}) {
      if (popup) {
        TourOkay(focus,"fancier macro");
        wait_text("check-box",850);
        key("down");
        key("down");
        wait_text("to check the box");
        key("spc");
      }
      wait_text("to exit the form",730);
      wait_text(R"(#include "CastleFrankenstein";)");
      snapshot(popup?"popup-form":"macro-form");
      key("esc");
      wait_text("<CTRL-SHIFT-ENTER>");
      key("ctrl-shift-ret");
      wait_text("to test it");
      wait_text(popup?"Pop-up version":"Click Here");
      // Tour4 queues Ctrl-Up before printing the instruction to press Space.
      // The menu task still has to select the new macro.
      wait([&](const Cells &) {
        const auto doc=read(term+offsetof(CTask,put_doc));
        if (!in_memory(doc,sizeof(CDoc)))
          return false;
        const auto entry=read(doc+offsetof(CDoc,cur_entry));
        return entry!=doc && in_memory(entry,sizeof(CDocEntryBase)) &&
               ReadPhysical<1>(vm,entry+offsetof(CDocEntryBase,type),'b')[0]==DOCT_MACRO &&
               bool(read(entry+offsetof(CDocEntryBase,de_flags))&DOCEF_POPUP)==popup;
      },"PersonalMenu did not select the expected macro");
      snapshot(popup?"popup-entry":"macro-entry");
      key("spc");
      play(popup,popup?"popup-game":"macro-game");
    }
    TourOkay(focus,"to save your");
    wait_text(menu);
    key("shift-esc");
    wait_text("Directory of T:/Home");
    return;
  }
  constexpr std::string_view chapter="Part  3: Editing and running programs";
  wait_text(chapter);
  key("down");
  key("down");
  key("spc");
  wait_text(R"(Cd("::/Demo/Games");Dir;)");
  key("ret");
  wait_text(R"(Ed("CastleFrankenstein.HC.Z");)");
  key("ret");
  wait_text("first-person-shooter");
  wait_text("Okay");
  snapshot("tour-program-editor");
  key("spc");
  wait_text("to abort the editor.");
  key("shift-esc");
  wait_text(R"(#include "CastleFrankenstein";)");
  key("ret");
  play(false,"tour-include");
  wait_text("run it again.");
  wait_text("A:/Demo/Games>CastleFrankenstein;");
  key("ret");
  play(false,"tour-repeat");
  wait_text("Extended ASCII.");
  wait_text("Okay");
  key("spc");
  wait_text("in the editor to run");
  const auto editor=read(focus);
  key("f5");
  wait_text("to kill the task.");
  const auto popup=play(true,"tour-run-file");
  Check(editor && editor!=popup && read(focus)==popup,
        "F5 did not leave a separate task focused for Ctrl-Alt-X");
  key("ctrl-alt-x");
  wait_text("to abort the editor.");
  constexpr std::string_view source="//Uses fixed-point.";
  click_cell(visible(wait_text(source)).find(source),mouse);
  wait([&](const Cells &) {return read(focus)==editor;},
       "The original editor did not regain focus after Ctrl-Alt-X");
  key("shift-esc");
  wait_text("DemoIndex");
  wait_text("Okay");
  key("spc");
  wait_text(chapter);
  snapshot("tour-programs-complete");
  key("shift-esc");
  wait([&](const Cells &cells) {
    return visible(cells).find(chapter)==std::string::npos &&
           visible(cells).find("T:/Home>")!=std::string::npos;
  },"The tour did not return to the original terminal");
  cmd(R"(blkdev.boot_drv_let='T';"Tour home %s\n",Fs->cur_dir;)");
  wait_text("Tour home /Home");
  std::cout<<"Edited CastleFrankenstein and ran it by include, function call and F5\n";
}

static int TourChapter(std::string_view mode)
{
  if (mode.starts_with("--tour-search")) return 7;
  if (mode.starts_with("--tour-masks")) return 8;
  if (mode.starts_with("--tour-filter")) return 9;
  if (mode.starts_with("--tour-debugging")) return 10;
  if (mode.starts_with("--tour-type")) return 11;
  if (mode.starts_with("--tour-suite")) return 12;
  return 0;
}

// TourPut prints Okay before TourPutTask takes focus. Space only
// confirms the prompt when its document has selected the button.
inline void CCharacterGraphicsTest::TourOkay(uint64_t focus,std::string_view line,
                                             unsigned attempts)
{
  const auto message="TourPut did not focus its Okay button for "+std::string(line);
  wait([&](const Cells &cells) {
    const auto view=visible(cells);
    if (view.find(line)==view.npos || view.find("Okay")==view.npos)
      return false;
    const auto task=ReadPhysical<1>(vm,focus)[0];
    if (!in_memory(task,sizeof(CTask)) ||
        std::bit_cast<std::array<char,8>>(
            ReadPhysical<1>(vm,task+offsetof(CTask,task_name))[0])!=
            std::array<char,8>{'T','o','u','r','P','u','t','\0'})
      return false;
    const auto doc=ReadPhysical<1>(vm,task+offsetof(CTask,put_doc))[0];
    if (!in_memory(doc,sizeof(CDoc)))
      return false;
    const auto entry=ReadPhysical<1>(vm,doc+offsetof(CDoc,cur_entry))[0];
    return entry!=doc && in_memory(entry,sizeof(CDocEntryBase)) &&
           ReadPhysical<1>(vm,entry+offsetof(CDocEntryBase,type),'b')[0]==DOCT_BTTN;
  },message.c_str(),attempts);
  key("spc");
}

inline void CCharacterGraphicsTest::RunTourChapter(int chapter)
{
  vm.ResetDeadline(210s);
  cmd("WinMax;AutoComplete(0);");
  if (chapter==8) {
    upload(fs::absolute("Linux/Fixtures/FindMaskProbe.HC"),true);
    wait_text("Mask errors FFFFF DONE");
    snapshot("mask-errors");
  }

  std::array<uint64_t,3> progress{};
  std::vector<uint64_t> initial;
  if (chapter==7 || chapter==8 || chapter==9 || chapter==11) {
    cmd(R"("TPED %X %X %X\n",Fs,&sys_focus_task,&Fs->put_doc;)");
    progress=addresses("TPED ",{sizeof(CTask),8,8});
  }
  if (chapter==12) {
    cmd(R"("TSPROG %X %X %X\n",&progress4,progress3_desc,adam_task;)");
    progress=addresses("TSPROG ",{8,48,1});
    initial=OSTestTasks(*this,progress[2]);
  }
  cmd(R"(Cd("T:/Misc/Tour");InFile("Tour");)");
  constexpr auto menu="Part  7: Search (Find)";
  wait_text(menu);
  for (int i=1;i<chapter;i++)
    key("down");
  key("spc");
  if (chapter==12) {
    wait_text("Press <ENTER>");
    wait_text("::/Misc/OSTestSuite");
    snapshot("tour-suite-prompt");
    key("ret");
    wait([&](const Cells &) {
      const auto words=ReadPhysical<6>(vm,progress[1]);
      const auto bytes=std::bit_cast<std::array<char,48>>(words);
      if (std::string_view(bytes.data(),bytes.size()).find("0. BlackDiamond")==std::string_view::npos ||
          ReadPhysical<1>(vm,progress[0])[0])
        return false;
      for (auto task:OSTestTasks(*this,progress[2]))
        if (std::find(initial.begin(),initial.end(),task)==initial.end() &&
            ReadPhysical<1>(vm,task+offsetof(CTask,task_signature),'w')[0]==TASK_SIGNATURE_VAL &&
            ReadPhysical<1>(vm,task+offsetof(CTask,parent_task))[0]==progress[2] &&
            ReadPhysical<1>(vm,task+offsetof(CTask,draw_it))[0] &&
            OSTestHasFunction(*this,task,"BlackDiamond"))
          return true;
      return false;
    },"TourC.IN did not start BlackDiamond",1000);
    snapshot("tour-suite-game");
    std::cout<<"TourC.IN launched OSTestSuite and the BlackDiamond drawing task\n";
    return;
  }
  const auto focus=progress[1];

  // TourPut runs in a separate task. Its next instruction can appear
  // while the terminal is still listing results for the previous one.
  unsigned long last=0;
  auto result=[&](const char *name) {
    std::string screen;
    unsigned long count=0;
    wait([&](const Cells &cells) {
      screen=visible(cells);
      const auto pos=screen.rfind("s ans=0x");
      if (pos==screen.npos || screen.find("T:/Misc/Tour>",pos)==screen.npos)
        return false;
      if (chapter==7) {
        static const std::regex line(R"(T:/[^ ,\n]+,[0-9]{4})");
        std::smatch match;
        if (!std::regex_search(screen,match,line))
          return false;
        const size_t i=match.position();
        if ((cells[i/81*80+i%81]&0x80000FFF)!=0x80000454)
          return false;
      }
      count=std::stoul(screen.substr(pos+8),nullptr,16);
      return count && (!last || count<last);
    },"Missing next tour command result",2000);
    last=count;
    snapshot(name);
    std::cout<<name<<" returned "<<count<<"\n";
    return screen;
  };

  if (chapter==7) {
    TourOkay(focus,"wrapper around Find");
    auto search=[&](const char *name) {
      wait_text("Press <ENTER>");
      wait_text("F(\"RED\"");
      key("ret");
      wait_text("number of matches",500);
      result(name);
      TourOkay(focus,"number of matches");
    };
    search("tour-substring");
    TourOkay(focus,"whole labels");
    search("tour-label");
    TourOkay(focus,"+l-i");
    search("tour-exact");
    TourOkay(focus,"wrapper function");
    wait_text("Ed(\"~/HomeWrappers");
    key("ret");
    wait_text("to abort");
    wait_text("public I64 F(");
    wait_text(R"(return Find(needle_str,"/*",fu_flags);)");
    wait_text(R"(return Find(needle_str,"*",fu_flags);)");
    wait_text("Home/Home");
    snapshot("tour-wrappers");
    key("shift-esc");
    wait_text("whole label just");
    wait_text("s ans=0x00000000=0");
    snapshot("tour-inherited");
    TourOkay(focus,"whole label just");
  } else if (chapter==8) {
    wait_text("Let's list files");
    wait_text("FF(\"/Kernel/*\");");
    key("ret");
    wait_text("recurse");
    result("tour-recursive");
    wait_text(R"(FF("/Kernel/*","-r");)");
    key("ret");
    wait_text("two mask");
    result("tour-flat");
    wait_text(R"(FF("/Kernel/St*;*.HH*");)");
    key("ret");
    wait_text("Let's unsel");
    const auto both=result("tour-multiple");
    const auto count=last;
    wait_text(R"(FF("/Kernel/St*;*.HH*;!*)");
    key("ret");
    wait_text("no way to include");
    const auto excluded=result("tour-excluded");
    const auto start=excluded.rfind("T:/Misc/Tour>FF(");
    Check(start!=excluded.npos,"Missing exclusion command");
    const auto files=excluded.substr(start);
    for (auto file:{"StrA.HC.Z","StrB.HC.Z","StrScan.HC.Z","KernelA.HH.Z",
                    "KernelB.HH.Z","KernelC.HH.Z"})
      Check(both.find(file)!=both.npos && files.find(file)!=files.npos,
            "A matching Kernel file disappeared");
    // UnholyOS also installs the native source and assembly alongside HolyC.
    for (auto file:{"StrPrint.HC.Z","StrPrint.UCPP","StrPrint.asm"})
      Check((both.find(file)!=both.npos)==(!reference || file=="StrPrint.HC.Z"sv) &&
            files.find(file)==files.npos,"The Print exclusion changed the wrong files");
    Check(count-last==(reference?1U:3U),"Unexpected file mask count difference");
    TourOkay(focus,"no way to include");
  } else if (chapter==9) {
    // The book and TourPut are drawn by different tasks. Wait for both
    // to finish opening before checking DocEd's title and sending Ctrl-F.
    wait([&](const Cells &cells) {
      const auto view=visible(cells);
      return view.find("to find.")!=view.npos &&
             view.find("The Project Gutenberg Etext of The King James Bible")!=view.npos;
    },"Tour9 did not display its Find prompt over the Bible",900);
    const auto term=progress[0],doc=ReadPhysical<1>(vm,progress[2])[0];
    const auto title=std::bit_cast<std::array<char,48>>(
        ReadPhysical<6>(vm,term+offsetof(CTask,task_title)));
    Check(std::string_view(title.data(),title.size()).find("Bible.TXT")!=std::string_view::npos &&
          ReadPhysical<1>(vm,term+offsetof(CTask,title_src),'b')[0]==TTS_ED_FILENAME &&
          in_memory(doc,sizeof(CDoc)),
          "DocEd did not open Bible.TXT in the tour terminal");
    key("ctrl-f");
    wait_text("Cursor down 8 times",500);
    wait_text("Find        :new song");
    for (int i=0;i<8;i++)
      key("down");
    wait_text("to show all lines");
    key("2");
    wait_text("to exit the form");
    wait_text("Filter Lines:2");
    snapshot("tour-find");
    key("esc");
    wait([&](const Cells &cells) {
      const auto screen=visible(cells);
      if (screen.find("turn off")==screen.npos)
        return false;
      size_t pos=0;
      for (auto row:{"33:3 Sing unto","40:3 And he hath","96:1 O sing","98:1 O sing",
                     "144:9 I will","149:1 Praise","42:10 Sing","5:9 And they",
                     "14:3 And they","before the throne"}) {
        pos=screen.find(row,pos);
        if (pos==screen.npos) return false;
      }
      return true;
    },"The filtered Bible rows differ from TempleOS",900);
    snapshot("tour-filter");
    // Escape in TourPutTask kills the tour's parent. InUntilChar must
    // receive the key through the terminal's input filter.
    const auto find=ReadPhysical<1>(vm,doc+offsetof(CDoc,find_replace))[0];
    Check(in_memory(find,sizeof(CEdFindText)),"Missing Bible search settings");
    const auto lines=find+offsetof(CEdFindText,filter_lines);
    wait([&](const Cells &) {
      const auto filter=ReadPhysical<1>(vm,term+offsetof(CTask,next_input_filter_task))[0];
      const auto active=ReadPhysical<1>(vm,focus)[0];
      constexpr auto waiting=TASKF_INPUT_FILTER_TASK|TASKF_AWAITING_MSG;
      return in_memory(filter,sizeof(CTask)) && (active==filter || active==term) &&
             ReadPhysical<1>(vm,filter+offsetof(CTask,parent_task))[0]==term &&
             (ReadPhysical<1>(vm,filter+offsetof(CTask,task_flags))[0]&waiting)==waiting &&
             ReadPhysical<1>(vm,term+offsetof(CTask,display_doc))[0]==doc &&
             ReadPhysical<1>(vm,progress[2])[0]==doc &&
             ReadPhysical<1>(vm,lines)[0]==2;
    },"The filtered Bible did not regain keyboard focus",900);
    key("esc");
    wait([&](const Cells &) {
      return ReadPhysical<1>(vm,progress[2])[0]==doc && !ReadPhysical<1>(vm,lines)[0];
    },"Escape did not clear the Bible filter",900);
    TourOkay(focus,"combine filters",900);
  } else if (chapter==10) {
    wait_text("HI:Debugging");
    key("ret");
    wait_text("to abort");
    wait_text("IsDbgMode",1200);
    snapshot("tour-debugging");
    key("shift-esc");
    wait_text("Uf(\"CAlloc\");",520);
    key("ret");
    wait_text("eight times",500);
    // The tour and the terminal run in different tasks. The cursor must
    // be at the prompt before counting back eight lines to the source link.
    wait([&](const Cells &cells) {
      const auto text=visible(cells);
      return cursor_after_prompt(cells,text,"Code Size:","T:/Misc/Tour>") &&
             text.find("00000010 size")!=text.npos &&
             text.find("00000018 mem_task")!=text.npos &&
             text.find("&CAlloc+0x0000")!=text.npos;
    },"Uf did not list the mapped CAlloc body",650);
    snapshot("tour-named-function");
    for (int i=0;i<8;i++)
      key("up");
    wait_text("Press <SPACE>");
    key("spc");
    wait_text("when finished");
    wait_text(reference?"U8 *CAlloc(I64 size":"HEAP_ALLOC_HOLYC CAllocHC,",900);
    snapshot("tour-allocator-source");
    key("shift-esc");
    wait_text("U(&CAlloc);",500);
    key("ret");
    wait_text("slightly nonstandard");
    wait([&](const Cells &cells) {
      const auto text=visible(cells);
      const auto cmd=text.find("U(&CAlloc);");
      return cmd!=text.npos && text.find("&CAlloc+0x0000",cmd)!=text.npos;
    },"U did not list the allocator address");
    snapshot("tour-address");
    key("spc");
    wait_text("to abort");
    wait_text("OPCODE MOV",1200);
    snapshot("tour-opcodes");
    key("shift-esc");
  } else {
    wait([&](const Cells &cells) {
      const auto text=visible(cells);
      return text.find("Type(\"~/PersonalMenu.DD\");")!=text.npos &&
             text.find("Press <ENTER>")!=text.npos;
    },"TourB did not prompt for the Type command");
    command_enter();
    wait_text("Directory of T:/Misc/Tour");
    wait_text("TourB.IN");
    snapshot("tour-listing");
    TourOkay(focus,"can also be used");
  }
  wait_text(menu);
  key("shift-esc");
  wait_text("Directory of T:/Home");
  if (chapter==11) {
    // TourB.IN starts Dir 1.5 seconds after Enter. Inspect the same
    // menu at the top of the terminal after the tour stops typing.
    wait([&](const Cells &cells) {
      return cursor_after_prompt(cells,visible(cells),"Directory of T:/Home","T:/Home>");
    },"The Type tour did not return to the home prompt");
    key("ctrl-up");
    wait([&](const Cells &cells) {
      const auto text=visible(cells);
      auto attr=[&](const char *word) {
        const auto i=text.find(word);
        return i==text.npos?0U:cells[i/81*80+i%81]&0x80000F00U;
      };
      return text.find("Copy this file to your /Home")!=text.npos &&
             attr("Cd;Dir;")==0x80000900U && attr("Take Tour")==0x80000900U &&
             attr("TOSStdIns")==0x80000400U && attr("BootHDIns")==0x80000400U;
    },"Type did not retain the personal menu macros and links",450);
    snapshot("tour-type");
  }
  if (chapter==7) {
    setup_ram_disk("tour_disk",'A',511);
    enter_setup(R"(DirMk("A:/Home");HomeSet("A:/Home");)");
    enter_setup(R"(FileWrite("~/HomeWrappers.HC.Z","Account source\n",15);)");
    cmd(R"("Account edit %d DONE\n",Ed("~/HomeWrappers.HC.Z");)");
    wait([&](const Cells &cells) {
      const auto screen=visible(cells);
      return screen.find("A:/Home/")!=screen.npos && screen.find("Account source")!=screen.npos &&
             screen.find("Undo:000")!=screen.npos;
    },"The editor did not open the account copy");
    snapshot("tour-override");
    key("shift-esc");
    wait_text("Account edit 1 DONE");
    cmd(R"(HomeSet("T:/Home");)");
  }
  std::cout<<"Finished tour chapter "<<chapter<<"\n";
}

inline void CCharacterGraphicsTest::RunTourSource()
{
  vm.ResetDeadline(200s);
  cmd("WinMax;AutoComplete(0);");
  upload(fs::absolute("Linux/Fixtures/ACScanProbe.HC"),true);
  wait_text("AutoComplete words 3FF DONE");
  cmd(R"("  TCA %X %X %X\n",Fs,&sys_focus_task,&ac;)");
  const auto [term,focus,ac_base]=addresses("TCA ");
  const auto okay=[&] { TourOkay(focus); };
  cmd(R"(Cd("T:/Misc/Tour");InFile("Tour");)");
  constexpr std::string_view chapter="Part  6: AutoComplete";
  wait_text(chapter);
  for (int i=0;i<5;i++)
    key("down");
  key("spc");
  wait_text("dictionary definitions.",2500);
  okay();
  wait_text("CTRL-SHIFT-F1");
  // ACTask can repaint the suggestion while the label is already visible.
  wait([&](const Cells &cells) {
    auto first=visible(cells).find("F01 BootHDIns");
    if (first==std::string::npos) return false;
    first+=4;
    for (char ch:std::string_view("BootHDIns")) {
      const auto cell=cells[first/81*80+first%81];
      if ((cell&0x80000FFF)!=(0x80000400U|uint8_t(ch))) return false;
      first++;
    }
    return true;
  },"The public BootHDIns suggestion lacks its red source link",2200);
  snapshot("tour-source-choices");
  key("ctrl-shift-f1");
  wait_text("to abort the source");
  wait_text("BootHDIns.HC");
  wait_text("public U0 BootHDIns(U8");
  snapshot("tour-boot-source");
  key("shift-esc");
  wait_text("to autocomplete.");
  // ACTask can still be rebuilding the list behind the old F1 label.
  // Wait for its next sleep after the terminal regains the prefix.
  uint64_t first_wake=0;
  bool reported=false;
  wait([&](const Cells &cells) {
    const auto screen=visible(cells);
    if (screen.find("F01 BootHDIns ")==std::string::npos) {
      first_wake=0;
      return false;
    }
    const auto [task,length,count]=ReadPhysical<3>(vm,ac_base+offsetof(CAutoCompleteGlbls,task));
    const auto active=ReadPhysical<1>(vm,focus)[0];
    const auto popup=ReadPhysical<1>(vm,term+offsetof(CTask,popup_task))[0];
    if (active==term && !popup && length==6 && count && in_memory(task,sizeof(CTask)) &&
        screen.find("Word:BootHD ")!=std::string::npos &&
        screen.find("T:/Demo>BootHD ")!=std::string::npos) {
      const auto wake=ReadPhysical<1>(vm,task+offsetof(CTask,wake_jiffy))[0];
      if (!first_wake)
        first_wake=wake;
      if (wake<=first_wake)
        return false;
      const auto match=ReadPhysical<1>(vm,ac_base+offsetof(CAutoCompleteGlbls,fillin_matches))[0];
      if (!in_memory(match,sizeof(CHashAC)))
        return false;
      const auto name=ReadPhysical<1>(vm,match+offsetof(CHash,str))[0];
      constexpr char expected[]="BootHDIns";
      if (!in_memory(name,sizeof(expected)))
        return false;
      const auto text=ReadPhysical<sizeof(expected)>(vm,name,'b');
      return std::equal(text.begin(),text.end(),expected);
    }
    first_wake=0;
    if (!reported) {
      std::cout<<"Waiting for terminal completion, prefix length "<<length
               <<", choices "<<count<<", terminal focus "<<(active==term)
               <<", editor open "<<!!popup<<"\n";
      reported=true;
    }
    return false;
  },"The terminal did not regain its BootHD choices after the editor closed");
  // Give the terminal time to post its suffix before the key-up reaches
  // Tour6.IN. ACQueueProbe covers both orders on the input filter.
  key("ctrl-f1",200ms,230ms);
  wait_text("restart the AutoComplete");
  wait_text("T:/Demo>BootHDIns");
  snapshot("tour-source-completed");
  okay();
  wait_text("short symbol");
  okay();
  wait_text("to abort the source",450);
  wait_text("U(U8 *rip");
  snapshot("tour-disassembler-source");
  key("shift-esc");
  wait_text(chapter);
  key("shift-esc");
  wait_text("Directory of T:/Home");
  std::cout<<"Followed AutoComplete and Man source links from the sixth chapter\n";
}
