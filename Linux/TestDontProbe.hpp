#pragma once

static void CheckDVDPrompt(CMonitor &vm,const fs::path &dir,const char *text,
                           const char *filename)
{
  vm.WaitSerial(dir/"serial.log",text);
  const auto screen=dir/filename;
  vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
             screen.string()+R"("}})");
  if (!BootScreenHas(screen,text,0))
    throw std::runtime_error(std::string("Missing VGA prompt: ")+text);
}

static int TestDontProbe(const char *qemu,const fs::path &iso,
                         const fs::path &kernel,const fs::path &dir)
{
  try {
    auto media=VerifyMedia(iso,kernel);
    constexpr struct {
      const char *name;
      bool slave,unit;
    } cases[]{{"master",false,false},{"slave",true,true},{"wrong-unit",false,true}};
    for (const auto &test:cases) {
      auto capture=dir/test.name;
      fs::create_directories(capture);
      CMonitor vm(qemu,iso,capture,"pc","512",test.slave);
      vm.Connect();
      CheckDVDPrompt(vm,capture,DVD_PORT_PROMPT,"port.ppm");
      for (const char *key:{"1","7","0","ret"}) {
        vm.Hmp(std::string("sendkey ")+key+" 35");
        std::this_thread::sleep_for(65ms);
      }
      CheckDVDPrompt(vm,capture,DVD_UNIT_PROMPT,"unit.ppm");
      vm.Hmp("sendkey 2 35");
      std::this_thread::sleep_for(65ms);
      vm.Hmp(test.unit?"sendkey 1 35":"sendkey 0 35");
      const bool found=test.slave==test.unit;
      const auto output=found?vm.Boot(capture/"serial.log"):
                              vm.WaitSerial(capture/"serial.log",COMPILER_FAILURE_MARKER);
      const auto report=std::string(test.unit?"1":"0")+"Port: 0170,0000 Unit: 0"+
                        (test.unit?"1":"0")+(found?"   ATAPI Started Found\n":"   Nope\n");
      const auto probe=std::string_view(output).substr(0,output.find("UnholyOS: PS/2 heap FIFOs"));
      const auto port=probe.find("Port: ");
      Check(probe.find("Subcode:")==probe.npos && port!=probe.npos &&
                probe.find("Port: ",port+1)==probe.npos &&
                probe.find(report)!=probe.npos,
            "Manual DVD entry probed more than the selected unit or reported the wrong result");
      VerifyBootDrive(vm,output,media,found,test.slave);
      vm.Quit();
    }
    std::cout<<"Manual CD/DVD entry opened both IDE units and rejected the wrong unit\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
