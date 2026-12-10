#pragma once

static std::string CaptureWebLogFile(CCharacterGraphicsTest &test,
                                     const char *guest,const char *output,
                                     const char *marker)
{
  test.cmd(std::string("wl_data=FileRead(\"")+guest+"\",&wl_size);");
  test.cmd(std::string("\"")+marker+R"(%X %X %X\n",wl_data,&wl_size,&wl_data;)");
  const auto [data,size,slot]=test.addresses(marker,{1,8,8});
  const auto length=ReadPhysical<1>(test.vm,size)[0];
  Check(length && length<=4096 && test.in_memory(data,length),
        "Invalid web log test file length");
  const auto bytes=CaptureCompilerMemory(test.vm,test.dir/output,data,length);
  test.cmd("Free(wl_data);");
  return {bytes.begin(),bytes.end()};
}

static void VerifyScrambledWebLog(const std::string &before,const std::string &after)
{
  std::istringstream original(before),scrambled(after);
  const std::regex ipv4(R"(([0-9]{1,3})\.([0-9]{1,3})\.([0-9]{1,3})\.([0-9]{1,3}))");
  std::array<std::string,6> old_ips,new_ips;
  for (size_t i=0;i<old_ips.size();i++) {
    std::string old_line,new_line;
    Check(std::getline(original,old_line) && std::getline(scrambled,new_line),
          "Scrambled log is missing an input record");
    const auto old_space=old_line.find(' '),new_space=new_line.find(' ');
    Check(old_space!=old_line.npos && new_space!=new_line.npos &&
          old_line.substr(old_space)==new_line.substr(new_space),
          "Scrambler changed a request field after the client address");
    old_ips[i]=old_line.substr(0,old_space);
    new_ips[i]=new_line.substr(0,new_space);
    std::smatch octets;
    Check(std::regex_match(new_ips[i],octets,ipv4),"Scrambler emitted an invalid address");
    for (size_t octet=1;octet<octets.size();octet++)
      Check(std::stoi(octets[octet])<=255,"Scrambler emitted an invalid address octet");
    for (size_t j=0;j<i;j++)
      Check((old_ips[i]==old_ips[j])==(new_ips[i]==new_ips[j]),
            "Scrambler changed which requests shared a client");
  }
  std::string remainder;
  Check(!std::getline(scrambled,remainder),"Scrambled log contains an extra record");
  Check(old_ips!=new_ips,"Scrambler retained every address");
}

static void VerifyWebLogDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/WebLogDemoProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/WebLogDemoProbe.HC");)");
  test.cmd("WebLogSetup;");
  test.wait_text("Web log setup 42");
  test.cmd("I64 wl_size;U8 *wl_data;");

  for (const auto *name:{"WebLogRep.HC","WebLogScramble.HC"}) {
    const std::string path=std::string("Demo/WebLogDemo/")+name;
    if (test.reference) {
      const auto source=fs::absolute(path);
      test.enter_setup("DocClear(,1);");
      test.wait([&](const auto &cells) {
        const auto screen=test.visible(cells);
        return screen.find("T:/Home>")!=screen.npos &&
               screen.find("CGPROBE:")==screen.npos;
      },"The previous source transfer marker remained on the terminal");
      test.upload(source,false,false);
      test.enter_setup(std::string(R"(FileWrite("B:/WebLog/)")+name+R"(",cgprobe,)"+
                       std::to_string(fs::file_size(source))+");Free(cgprobe);");
    } else {
      test.cmd(R"(Copy("T:/)"+path+R"(","B:/WebLog/)"+name+R"(");)");
    }
  }
  test.cmd(R"(ExeFile("B:/Report.HC");"Web log saved %d\n",6*7;)");
  test.wait_text("Start(");
  test.key("ret");
  test.wait_text("End  (");
  test.key("ret");
  test.wait_text("FileName:B:/LogReport.DD.Z");
  test.key("esc");
  test.wait_text("Web log saved 42");
  const auto report=CaptureWebLogFile(test,"B:/LogReport.DD.Z","web-log-report.dd","Log report ");
  for (const auto *entry:{"File Hits","3:/TOS_Distro.ISO","Downloads of /TOS_Distro.ISO",
                          "Total:3  Dups:1  Uniques:2"})
    Check(report.find(entry)!=report.npos,"Saved web log report differs from the expected totals");
  Check(report.find("/Robot")==report.npos,"Saved web log report included a rejected robot");

  const char *sample="B:/WebLog/Probe.log";
  const auto before=CaptureWebLogFile(test,sample,"web-log-original.log","Log original ");
  test.cmd(R"(ExeFile("B:/WebLog/WebLogScramble.HC");)");
  test.wait_text("ARE YOU SURE");
  test.key("y");
  test.wait_text("Scrambling: B:/WebLog/Probe.log");
  const auto after=CaptureWebLogFile(test,sample,"web-log-scrambled.log","Log scrambled ");
  VerifyScrambledWebLog(before,after);
  std::cout<<"Web log report totals and scrambled address groups matched\n";
}
