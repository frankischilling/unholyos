#pragma once

static constexpr size_t hd_first=2048, hd_code=offsetof(CFAT32Boot,code),
                        hd_signature=offsetof(CFAT32Boot,signature);

static std::array<uint8_t,BLK_SIZE> HDDiskSector(const fs::path &disk,size_t lba)
{
  std::array<uint8_t,BLK_SIZE> sector;
  std::ifstream in(disk,std::ios::binary);
  in.seekg(lba*BLK_SIZE);
  Check(bool(in.read(reinterpret_cast<char *>(sector.data()),sector.size())),
        "Could not read scratch disk sector");
  return sector;
}

static int TestHDInstall(const char *qemu,const fs::path &iso,
                         const fs::path &image,const fs::path &template_path,
                         const fs::path &kernel_path,const fs::path &root)
{
  fs::path dir=root;
  try {
    fs::create_directories(root);
    auto pattern=(root/"run-XXXXXX").string();
    Check(mkdtemp(pattern.data()),"Could not create the partition install test directory");
    dir=pattern;
    const auto original=HDDiskSector(image,hd_first);
    const auto backup_lba=hd_first+ReadLE(original,offsetof(CFAT32Boot,backup_boot_sect),2);
    auto backup=HDDiskSector(image,backup_lba);
    std::fill(backup.begin()+hd_code,backup.begin()+hd_signature,0);
    const auto loader=FileRead(template_path),kernel=FileRead(kernel_path);
    VerifyHostModuleMedia(iso,"Linux/Fixtures/BootLabels.HC","BootLabels.HC");
    VerifyHostModuleMedia(iso,"Linux/Fixtures/BootMakeAll.HC","BootMakeAll.HC");
    Check(loader.size()==BLK_SIZE+8,"Missing partition loader metadata");
    const auto count_offset=ReadLE(loader,BLK_SIZE,2),lba_offset=ReadLE(loader,BLK_SIZE+2,2);
    const auto code_end=ReadLE(loader,BLK_SIZE+6,2);
    Check(count_offset>=hd_code && count_offset+2<=code_end && lba_offset>=hd_code &&
              lba_offset+8<=code_end && code_end<=hd_signature,"Invalid partition loader bounds");

    for (bool redsea : {false,true}) {
      auto run=dir/(redsea?"redsea":"fat32");
      auto disk=run/"owned.img",install=run/"install";
      fs::create_directories(install);
      CopyBootDisk(image,disk);
      auto initial=original;
      std::fill_n(initial.begin(),3,0);
      std::fill(initial.begin()+hd_code,initial.begin()+hd_signature,0);
      {
        std::fstream out(disk,std::ios::binary|std::ios::in|std::ios::out);
        out.seekp(hd_first*BLK_SIZE);
        out.write(reinterpret_cast<const char *>(initial.data()),initial.size());
        if (!redsea) {
          out.seekp(backup_lba*BLK_SIZE);
          out.write(reinterpret_cast<const char *>(backup.data()),backup.size());
        }
        out.close();
        Check(bool(out),"Could not clear partition boot code on the scratch disk");
      }
      {
        // Only the cold boot below uses FRAME_ACCEL. CopyTree is slower under KVM.
        CMonitor vm(qemu,iso,install,"pc","512",false,disk,true);
        vm.Connect();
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
        test.wait_text("T:/Home>");
        test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
        test.prompt_command("Unmount('C');ATAMount('D',BDT_ATA,0x1F0,0x3F4,0);",true);
        test.prompt_command("Let2BlkDev('D')->flags&=~BDF_READ_ONLY;",true);
        test.prompt_command(R"(ExeFile2("::/HDInstallProbe.HC");)",true);
        auto step=[&](const char *command,const char *expected) {
          test.enter_setup(command);
          auto text=test.visible(test.wait_text(expected));
          std::ofstream(install/"guest.txt",std::ios::app)<<text<<'\n';
          return text;
        };
        step(R"(ExeFile2("::/BootLabels.HC");)","Boot labels 7FF DONE");
        if (redsea) {
          step("hdfmt;","PBR FORMAT 1 DONE");
          initial=HDDiskSector(disk,hd_first);
          step("hdbad;","PBR INVALID 0 1 0 DONE");
          Check(HDDiskSector(disk,hd_first)==initial,"Invalid kernel changed the boot record");
          step("hdcopy;","PBR COPY 1 DONE");
        } else {
          step("hdram;","PBR RAM 1 DONE");
          step(R"(ExeFile2("::/BootMakeAll.HC");)","Boot builds F DONE");
          const auto partial=step("DocClear(,1);hdpartial;","PBR INCOMPLETE 1 DONE");
          Check(partial.find("No KCfg.BIN")!=std::string::npos,
                "An incomplete native installation reached the configuration dialog");
          step("DocClear(,1);hdproject;","PBR PROJECT 1 DONE");
        }
        const auto before=HDDiskSector(disk,hd_first);
        auto missing_project=[&](const std::string &path) {
          const auto aborted=step("DocClear(,1);hdbuildfail;","PBR BUILD ABORT DONE");
          Check(aborted.find("Cannot read installer project: "+path)!=std::string::npos &&
                    HDDiskSector(disk,hd_first)==before,
                "The missing project did not abort partition installation");
        };
        if (redsea) {
          // The small installer DVD only supplies the boot files.
          missing_project("/Compiler/Compiler.PRJ.Z");
        } else {
          // The private FAT32 copy contains both complete projects.
          for (const std::string name:{"Compiler","Kernel"}) {
            const auto path="/"+name+"/"+name+".PRJ.Z";
            const std::string saved="/Saved.PRJ.Z";
            auto move=[&](const std::string &from,const std::string &to) {
              test.cmd("DocClear(,1);");
              const auto cmd="\"PBR MOVE %d DONE\\n\",Move(\"D:"+from+
                             "\",\"D:"+to+"\");";
              step(cmd.c_str(),"PBR MOVE 1 DONE");
            };
            move(path,saved);
            missing_project(path);
            move(saved,path);
          }
        }
        step("hdins;","PBR INSTALL 1 DONE");
        const auto after=HDDiskSector(disk,hd_first);
        const auto fields="PBR PATCH "+std::to_string(ReadLE(after,count_offset,2))+" "+
                          std::to_string(ReadLE(after,lba_offset,8))+" DONE";
        step("BootPatch;",fields.c_str());
        Check(ReadLE(after,0,3)==0x9058EB &&
              std::equal(before.begin()+3,before.begin()+hd_code,after.begin()+3) &&
              std::equal(before.begin()+hd_signature,before.end(),after.begin()+hd_signature),
              "Install changed the volume header or signature");
        if (redsea) step("hdmbr;","PBR MASTER 1 DONE");
        test.snapshot("installer");
        vm.Quit();
      }

      const auto written=HDDiskSector(disk,hd_first);
      if (!redsea)
        Check(written==original && HDDiskSector(disk,backup_lba)==backup,
              "FAT32 install differs from the prepared primary record or changed its backup");
      auto blk=ReadLE(written,lba_offset,8);
      const auto count=ReadLE(written,count_offset,2);
      Check(count==(kernel.size()+BLK_SIZE-1)/BLK_SIZE && blk>hd_first &&
            blk+count<=fs::file_size(disk)/BLK_SIZE,
            "Partition boot record points outside the kernel extent");
      std::vector<uint8_t> staged(kernel.size());
      std::ifstream in(disk,std::ios::binary);
      in.seekg(blk*BLK_SIZE);
      Check(bool(in.read(reinterpret_cast<char *>(staged.data()),staged.size())) &&
            staged==kernel,"Partition boot record points to different kernel bytes");
      if (TestHDBoot(qemu,disk,run/"cold",redsea?FSt_REDSEA:FSt_FAT32)) return 1;
    }
    Check(HDDiskSector(image,hd_first)==original,"Install changed the source image");
    std::cout<<"Guest partition boot installation passed on RAM RedSea, ATA FAT32 and ATA RedSea\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
