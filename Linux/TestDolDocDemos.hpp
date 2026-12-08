#pragma once

constexpr const char *doldoc_demos[]{
    "Data.HC", "DefineStr.HC", "FileRead.HC", "TextDemo.HC", "TreeDemo.HC"};

static void VerifyDolDocDemoText(CCharacterGraphicsTest &test)
{
  constexpr std::string_view labels[]{"Super    : 32=9", "Sub      : H2O",
      "Color    : Test", "Blink    : Test", "Invert   : Test", "UnderLine: Test",
      "Link     : Genesis,1:1", "Bttn   :     OKAY"};
  // Stock TextDemo emits the same eight rows with both markup spellings.
  constexpr uint32_t stock_cells=0x2597E3E5;
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    uint32_t hash=2166136261U;
    size_t start=0;
    for (unsigned group=0;group<2;++group)
      for (const auto label:labels) {
        const auto pos=screen.find(label,start);
        if (pos==screen.npos)
          return false;
        const auto first=pos-pos/81;
        for (const auto cell:std::span(cells).subspan(first,label.size()))
          for (unsigned shift=0;shift<32;shift+=8)
            hash=(hash^uint8_t(cell>>shift))*16777619U;
        start=pos+label.size();
      }
    return hash==stock_cells;
  },"TextDemo character and attribute cells differ from TempleOS");
  test.snapshot("doldoc-text");
}

static void VerifyDolDocDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup(R"(Cd("T:/Demo/DolDoc");)");
  auto run=[&](const char *name) {
    test.enter_setup("DocClear(,1);");
    const std::string path=std::string("T:/Demo/DolDoc/")+name+
                           (test.reference ? ".Z" : "");
    test.enter_setup("ExeFile(\""+path+"\");");
  };

  run("DefineStr.HC");
  test.wait_text("Company: Acme Inc");
  test.wait_text("years");
  test.wait_text("Time:");
  test.snapshot("doldoc-defines");

  run("TextDemo.HC");
  VerifyDolDocDemoText(test);

  run("FileRead.HC");
  auto profile=[&](bool parsed) {
    test.wait([&](const auto &cells) {
      const auto screen=test.visible(cells);
      const auto begin=screen.rfind("-------::/Doc/Welcome.DD-------");
      if (begin==screen.npos || screen.find("PRESS A KEY",begin)==screen.npos)
        return false;
      const auto report=std::string_view(screen).substr(begin);
      return report.find(parsed ? "TX:349" : "TX:96")!=report.npos &&
             report.find("CR:135")!=report.npos &&
             (parsed ? report.find("LK:77")!=report.npos : report.find("LK:")==report.npos);
    },parsed ? "The parsed profile counts differ" : "The plain-text profile counts differ");
    test.snapshot(parsed ? "doldoc-profile" : "doldoc-profile-plain");
    test.key("spc");
  };
  profile(true);
  profile(false);
  test.wait_text("T:/Demo/DolDoc>");

  test.enter_setup("CBlkDev *ddbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("ddbd->max_blk=511;BlkDevAdd(ddbd,,0,1);");
  test.enter_setup(R"(DirMk("B:/BRANCH");)");
  test.enter_setup(R"(FileWrite("B:/BRANCH/LEAF.TXT","leaf",4);)");
  test.enter_setup("Drv('B');");
  run("TreeDemo.HC");
  const auto collapsed=test.visible(test.wait_text("+] BRANCH"));
  Check(collapsed.find("LEAF.TXT")==collapsed.npos,"The tree opened its child at startup");
  test.enter_setup("DocCollapse(0);");
  test.wait_text("LEAF.TXT");
  test.snapshot("doldoc-tree");

  run("Data.HC");
  test.wait_text("Str:Terry");
  test.enter_setup(R"("DDVALUE %X %X %X\n",&i,buf,Fs;)");
  const auto addresses=test.addresses("DDVALUE ",{2,8,1});
  const auto initial=ReadPhysical<1>(test.vm,addresses[0])[0]&0xFFFF;
  test.wait([&](const auto &) {
    return (ReadPhysical<1>(test.vm,addresses[0])[0]&0xFFFF)!=initial;
  },"The original live data task did not update the field");
  test.snapshot("doldoc-live-data");
  std::cout<<"Original DolDoc demos ran with live fields, defines, profiles, text and trees\n";
}
