#pragma once

static void VerifyTourFiles(const fs::path &media)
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

inline void CCharacterGraphicsTest::RunTourPrograms()
{
  vm.ResetDeadline(210s);
  cmd("WinMax;AutoComplete(0);");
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
    key("shift-esc");
    wait([&](const Cells &) {
      return !read(task+offsetof(CTask,animate_task)) &&
             !read(task+offsetof(CTask,song_task));
    },"CastleFrankenstein did not release its animation and song tasks");
    return task;
  };

  // Follow Terry A. Davis's Misc/Tour/Tour3.IN from the distribution DVD.
  cmd(R"(Cd("T:/Misc/Tour");InFile("Tour");)");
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

inline void CCharacterGraphicsTest::RunTourSource()
{
  vm.ResetDeadline(200s);
  cmd("WinMax;AutoComplete(0);");
  upload(fs::absolute("Linux/Fixtures/ACScanProbe.HC"),true);
  wait_text("AutoComplete words 3FF DONE");
  cmd(R"("  TCA %X %X %X\n",Fs,&sys_focus_task,&ac.partial_len;)");
  const auto [term,focus,partial]=addresses("TCA ");
  cmd(R"(Cd("T:/Misc/Tour");InFile("Tour");)");
  constexpr std::string_view chapter="Part  6: AutoComplete";
  wait_text(chapter);
  for (int i=0;i<5;i++)
    key("down");
  key("spc");
  wait_text("dictionary definitions.",2500);
  wait_text("Okay");
  key("spc");
  wait_text("CTRL-SHIFT-F1");
  const auto choices=wait_text("F01 BootHDIns",2200);
  auto first=visible(choices).find("F01 BootHDIns")+4;
  for (char ch : std::string_view("BootHDIns")) {
    auto cell=choices[first/81*80+first%81];
    Check((cell&0x80000FFF)==(0x80000400U|uint8_t(ch)),
          "The public BootHDIns suggestion lacks its red source link");
    first++;
  }
  snapshot("tour-source-choices");
  key("ctrl-shift-f1");
  wait_text("to abort the source");
  wait_text("BootHDIns.HC");
  wait_text("public U0 BootHDIns(U8");
  snapshot("tour-boot-source");
  key("shift-esc");
  wait_text("to autocomplete.");
  // The F1 label alone does not identify the task or the prefix it belongs to.
  bool reported=false;
  wait([&](const Cells &cells) {
    const auto screen=visible(cells);
    if (screen.find("F01 BootHDIns ")==std::string::npos)
      return false;
    const auto [length,count]=ReadPhysical<2>(vm,partial);
    const auto active=ReadPhysical<1>(vm,focus)[0];
    const auto popup=ReadPhysical<1>(vm,term+offsetof(CTask,popup_task))[0];
    if (active==term && !popup && length==6 && count &&
        screen.find("Word:BootHD ")!=std::string::npos &&
        screen.find("T:/Demo>BootHD ")!=std::string::npos)
      return true;
    if (!reported) {
      std::cout<<"Waiting for terminal completion, prefix length "<<length
               <<", choices "<<count<<", terminal focus "<<(active==term)
               <<", editor open "<<!!popup<<"\n";
      reported=true;
    }
    return false;
  },"The terminal did not regain its BootHD choices after the editor closed");
  key("ctrl-f1");
  wait_text("restart the AutoComplete");
  wait_text("T:/Demo>BootHDIns");
  snapshot("tour-source-completed");
  wait_text("Okay");
  key("spc");
  wait_text("short symbol");
  wait_text("Okay");
  key("spc");
  wait_text("to abort the source",450);
  wait_text("U(U8 *rip");
  snapshot("tour-disassembler-source");
  key("shift-esc");
  wait_text(chapter);
  key("shift-esc");
  wait_text("Directory of T:/Home");
  std::cout<<"Followed AutoComplete and Man source links from the sixth chapter\n";
}
