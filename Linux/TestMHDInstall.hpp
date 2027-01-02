#pragma once

static std::array<uint8_t,BLK_SIZE> MasterBootSector(const fs::path &disk)
{
  std::array<uint8_t,BLK_SIZE> sector;
  std::ifstream in(disk,std::ios::binary);
  Check(bool(in.read(reinterpret_cast<char *>(sector.data()),sector.size())),
        "Could not read scratch MBR");
  return sector;
}

static int TestMHDInstall(const char *qemu,const fs::path &iso,
                          const fs::path &image,const fs::path &root)
{
  fs::path dir=root;
  try {
    fs::create_directories(root);
    auto pattern=(root/"run-XXXXXX").string();
    Check(mkdtemp(pattern.data()),"Could not create the install test directory");
    dir=pattern;
    auto disk=dir/"owned.img", install=dir/"install", cold=dir/"cold";
    CopyBootDisk(image,disk);
    fs::create_directory(install);
    const auto master=MasterBootSector(disk);
    auto original=master;
    std::fill_n(original.begin(),446,0);

    {
      const auto *accel=std::getenv("FRAME_ACCEL");
      CMonitor vm(qemu,iso,install,FrameMachine(accel),"512",false,disk,true);
      vm.Connect(accel);
      vm.ResetDeadline(180s);
      const auto boot=vm.Boot(install/"serial.log");
      std::smatch match;
      Check(std::regex_search(boot,match,std::regex(R"(text base (0x[0-9a-f]+))")),
            "Missing installer desktop text address");
      CCharacterGraphicsTest test{vm,install,boot,false,false,false,false,false,false,
                                  false,false,false,{}, {},0x20000000,{},
                                  CStockStartup::None,CDesktopTest::None};
      test.base=std::stoull(match[1].str(),nullptr,16);
      test.verify_editor_input=true;
      Check(test.in_memory(test.base,19200),"Invalid installer desktop text address");
      test.wait([&](const auto &cells) {
        return test.visible(cells).find("T:/Home>")!=std::string::npos;
      },"Missing installer desktop prompt",1200);
      test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
      test.prompt_command(R"(ExeFile2("::/MHDCallers.HC");)",true);
      test.wait_text_at_column("Installer callers 3FFF 25 1 B4B6966160981607 DONE",1);
      Check(MasterBootSector(disk)==master,"The RAM probe touched the ATA disk");
      test.prompt_command("Unmount('C');ATAMount('D',BDT_ATA,0x1F0,0x3F4,0);",true);
      test.prompt_command("Let2BlkDev('D')->flags&=~BDF_READ_ONLY;",true);
      test.prompt_command(R"(ExeFile2("::/MHDInstallProbe.HC");)",true);
      auto step=[&](unsigned n) {
        auto index=std::to_string(n);
        test.enter_setup("mhd"+index+";");
        return test.visible(test.wait_text("MHD STEP "+index+" DONE"));
      };
      step(0);
      Check(MasterBootSector(disk)==original,"Restore changed the saved MBR bytes");

      step(1);
      step(2);
      Check(MasterBootSector(disk)==decltype(original){},"BootMHDZero left data in sector zero");
      step(3);
      Check(MasterBootSector(disk)==original,"MBR save and restore differed");

      Check(step(4).find("MHD INSTALL=1 DONE")!=std::string::npos,
            "Guest MBR installation failed");
      auto written=MasterBootSector(disk);
      Check(written!=original && ReadLE(written,440,4) && ReadLE(written,444,2)==0 &&
            std::equal(original.begin()+446,original.end(),written.begin()+446),
            "Installation changed the partition table or invalidated the MBR");
      auto visible=step(5);
      std::ofstream(install/"guest.txt")<<visible;
      Check(visible.find("MHD REINSTALL=1 DONE")!=std::string::npos &&
            visible.find("MHD OLD SIZE 525")!=std::string::npos &&
            visible.find("MHD NEW SIZE 574")!=std::string::npos,
            "Guest MBR reinstall did not resize the existing stage");
      Check(visible.find("MHD live F DONE")!=std::string::npos,
            "The live master boot labels differ from the installed stages");
      Check(MasterBootSector(disk)==written,"Reinstall moved the live MBR extent");
      vm.Quit();
    }
    Check(MasterBootSector(image)==master,"Install changed the source image");
    if (TestHDBoot(qemu,disk,cold)) return 1;
    std::cout<<"Guest MBR install preserved the partition table and booted without a DVD\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
