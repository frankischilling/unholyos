#pragma once

static void VerifyUnholyHelp(CCharacterGraphicsTest &test,bool hard_drive)
{
  test.prompt=hard_drive?"D:/Home>":"T:/Home>";
  test.verify_editor_input=true;
  test.vm.ResetDeadline(150s);
  test.enter_setup(R"("GDM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("GDM ",{16,1,1});
  auto follow=[&](std::string_view link,std::string_view heading) {
    test.click_link(link,mouse);
    test.wait_text(heading);
  };
  auto close=[&](std::string_view heading) {
    test.key("shift-esc");
    test.wait_text(heading);
  };
  constexpr auto hardware="UnholyOS hardware and setup";
  test.key("f1");
  test.wait_text("Keyboard Ctrls");
  test.wait_text("TempleOS requirements");
  follow("UnholyOS requirements",hardware);
  test.snapshot("hardware");
  follow("Boot UnholyOS","Booting from DVD");
  test.wait_text("Try the live DVD");
  close(hardware);
  follow("Using UnholyOS","Try HolyC");
  test.snapshot("using-unholyos");
  close(hardware);
  follow("W541 build","ThinkPad W541");
  test.wait_text("BIOS AHCI build");
  close(hardware);
  follow("iMac guide","iMac hardware in HolyC");
  follow("USB sticks and internal storage","Internal disk and USB storage");
  close("iMac hardware in HolyC");
  close(hardware);
  close("Keyboard Ctrls");
  follow("TempleOS requirements","Requirements for TempleOS");
  test.wait_text("User Skills Required");
  follow("UnholyOS requirements",hardware);
  close("Requirements for TempleOS");
  close("Keyboard Ctrls");
  close(test.prompt);

  test.enter_setup(R"("%d\n",6*7;)");
  test.wait_text_at_column("42",1,"HolyC arithmetic example did not print 42");
  test.enter_setup(R"(Ed("::/Demo/Print.HC");)");
  test.wait_text("TempleOS supports standard");
  close(test.prompt);
  test.enter_setup(R"(ExeFile("::/Demo/Print.HC");)");
  test.wait_text("zzzz");
  test.enter_setup(R"(Dir("::/Home/Supplemental/*");)");
  test.wait_text("Sup1CodeScraps");
  test.enter_setup(R"("Online CPUs %d\n",mp_cnt;)");
  test.wait_text("Online CPUs 1");
  std::cout<<"F1 opened both requirements pages, boot and machine guides. HolyC examples passed.\n";

  test.vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/GuideFiles.HC"),true,true,true);
  const auto report=test.visible(test.wait([](const auto &cells) {
    const auto screen=CCharacterGraphicsTest::visible(cells);
    const auto start=screen.find("Guide paths ");
    return start!=screen.npos && screen.find(" DONE",start)!=screen.npos;
  },"Missing guide link report",5200));
  if (report.find("Guide paths 189 1841 1757 5 0 DONE")==report.npos)
    throw std::runtime_error("Unexpected guide link report\n"+report);
  std::cout<<"Parsed 189 guides and checked 1,757 file links, including five registry paths\n";
}
