#pragma once

inline void CCharacterGraphicsTest::RunFileDiff()
{
  cmd("WinMax;AutoComplete(0);");
  cmd(R"("DFM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=addresses("DFM ",{16,1,1});
  if (reference)
    upload(fs::absolute("Linux/Fixtures/FileDiffProbe.HC"),true);
  else
    cmd(R"(ExeFile2("::/FileDiffProbe.HC");0;)");
  wait_text("Diff setup 1");
  auto click=[&](std::string_view label) {
    const auto screen=visible(wait_text("ABORT ALL FILES"));
    const auto pos=screen.find(label);
    Check(pos!=std::string::npos,"Missing Diff choice");
    click_cell(pos,mouse);
  };
  auto run=[&] { cmd("DocClear(,1);FileDiffRun;"); };
  run();
  wait_text("old one");
  wait_text("new one");
  snapshot("diff-first-hunk");
  click("USE FILE2");
  wait_text("new two");
  click("REMAINDER ALL FILE2");
  wait_text("Diff result 1 49 0 1");

  cmd("FileDiffWrite;");
  run();
  click("USE FILE2");
  wait_text("new two");
  click("ABORT FILE");
  wait_text("Diff result 1 53 1 0");

  run();
  click("ABORT ALL FILES");
  wait_text("Diff result 1 62 1 0");
  run();
  wait_text("Diff result 1 20 1 0");

  // An anonymous command can resolve to a different preceding symbol
  // each run. Give Caller four known frames that fit the 78 text cells.
  enter_setup("U0 DF2(){FileDiffMerge;}U0 DF1(){DF2;}");
  cmd("DocClear(,1);DF1;");
  click("REMAINDER ALL FILE2");
  const auto merged=visible(wait_text("Merge result 1 1"));
  Check(merged.find("&Merge &FileDiffMerge &DF2 &DF1 WARNING: "
                    "This is based strictly on file dates.")!=std::string::npos &&
        merged.find("Does Not Exist:B:/DIFFB/Only.HC")!=std::string::npos &&
        merged.find("$FG$")==std::string::npos &&
        merged.find("$BROWN$")==std::string::npos &&
        merged.find("$CYAN$")==std::string::npos,
        "Merge report differs");
  snapshot("merge");

  cmd("DocClear(,1);FileDiffReports;");
  const auto reports=visible(wait_text("Reports done"));
  const auto newer=reports.find("New files"),zip=reports.find("Zip report");
  Check(newer!=std::string::npos && zip!=std::string::npos && newer<zip,
        "Missing file report headings");
  const auto dates=reports.substr(newer,zip-newer);
  Check(dates.find("B:/DIFFB/Test.HC")!=std::string::npos &&
        dates.find("B:/DIFFB/Only.HC")==std::string::npos,
        "NewFiles included an equal timestamp or omitted a newer file");
  const auto zipped=reports.substr(zip);
  const auto only=zipped.find("525.0% 0004 B:/DIFFB/Only.HC");
  const auto test=zipped.find("132.5% 0028 B:/DIFFB/Test.HC");
  Check(only<test && test!=std::string::npos,"ZipRep output or order differs");
  std::ofstream file(dir/"file-diff.txt");
  file<<reports;
  file.close();
  Check(bool(file),"Could not record the file report");
  snapshot("file-reports");
  cmd("DocClear(,1);FileDiffBins;");
  wait_text("Bin Data is Different");
  wait_text("Binary result 1 1 0");
  snapshot("diff-binary");
  if (!reference) {
    cmd(R"(DocClear(,1);ExeFile2("::/UnholyCPPSource.HC");0;)");
    const auto report=visible(wait_text("Source counts "));
    for (auto row:{"A.HC 2","B.HH 3","C.UCPP 4","D.UHPP 5","E.UCPP.Z 6",
                   "F.UHPP.Z 7","G.UCPP 8","Source counts F 7 35 27 18"})
      Check(report.find(row)!=std::string::npos,("LineRep failed\n"+report).c_str());
    snapshot("source-report");
    std::cout << "HolyC and UnholyC++ line counts matched, including compressed files\n";
  }
  std::cout << "Diff choices, aborts, Merge, NewFiles and ZipRep passed\n";
}

static int TestFileDiff(int argc,char **argv,bool reference)
{
  char path[]="/tmp/unholyos-diff-XXXXXX";
  if (argc==4 && !mkdtemp(path))
    return 1;
  const fs::path dir=argc==5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    fs::create_directories(dir);
    if (!reference) {
      VerifyHostModuleMedia(argv[3],"Linux/Fixtures/FileDiffProbe.HC",
                            "FileDiffProbe.HC");
      VerifyHostModuleMedia(argv[3],"Linux/Fixtures/UnholyCPPSource.HC",
                            "UnholyCPPSource.HC");
    }
    const auto *accel=reference ? nullptr : std::getenv("FRAME_ACCEL");
    CMonitor vm(argv[2],argv[3],dir,FrameMachine(accel),"512",false,{},false,reference);
    vm.Connect(accel);
    const auto boot=reference ? "" : vm.Boot(dir/"serial.log");
    DriveCharacterGraphics(vm,dir,boot,reference,false,false,false,false,
                           false,false,false,false,{},{},0x20000000,{},
                           CStockStartup::None,CDesktopTest::FileDiff);
    vm.Quit();
    if (argc==4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
