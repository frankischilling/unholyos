#pragma once

static int TestMount(int argc, char **argv, std::string_view mode)
{
  const bool reference=mode=="--mount-reference";
  char path[] = "/tmp/unholyos-mount-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  auto dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    if (argc == 5)
      Check(fs::create_directory(dir),
            "Mount capture directory already exists");
    constexpr size_t blk = 512, blocks = 2 * 63 * 255;
    for (bool from_dsk_prt : {false, true}) {
      if ((from_dsk_prt && mode=="--mount-whole") ||
          (!from_dsk_prt && mode=="--mount-partition"))
        continue;
      const auto run = dir / (from_dsk_prt ? "dsk-prt" : "mount");
      fs::create_directory(run);
      const auto disk = run / "owned.img";
      std::ofstream blank(disk, std::ios::binary);
      blank.seekp(blocks * blk - 1);
      blank.put('\0');
      blank.close();
      Check(bool(blank), "Could not create the blank ATA image");

      CMonitor vm(argv[2], argv[3], run, "pc", "512", false, disk, true,
                  reference);
      vm.Connect();
      const auto boot = reference ? std::string{} : vm.Boot(run / "serial.log");
      CCharacterGraphicsTest test{vm,
                                  run,
                                  boot,
                                  reference,
                                  false,
                                  false,
                                  false,
                                  false,
                                  false,
                                  false,
                                  false,
                                  false,
                                  {},
                                  {},
                                  0x20000000,
                                  {},
                                  CStockStartup::None,
                                  CDesktopTest::RebootPrompt};
      test.RunDesktop();
      test.verify_editor_input=!reference;
      vm.ResetDeadline(reference ? 300s : 180s);

      auto select = [&](const char *letter, const char *device, bool ata) {
        test.wait_text("to exit):");
        test.key(letter);
        if (ata) {
          test.wait_text("Partition Num");
          test.key("ret");
        }
        test.wait_text("to skip.");
        test.key("p");
        test.wait_text("I/O Port Base0:");
        test.key(device);
        test.key("ret");
      };
      auto finish_mount = [&](const char *marker) {
        test.wait(
            [&](const auto &cells) {
              auto text = test.visible(cells);
              auto first = text.find("to exit):");
              return first != std::string::npos &&
                     text.find("to exit):", first + 9) != std::string::npos;
            },
            "Mount did not prompt again after attaching a drive");
        test.key("ret");
        test.wait_text(marker);
      };
      test.cmd(from_dsk_prt
                   ? R"(DocClear(,1);"DskPrt mount %d DONE\n",DskPrt(0,1.0);)"
                   : R"(DocClear(,1);"Mount whole %02X DONE\n",Mount(TRUE);)");
      select("c", "1", true);
      test.wait_text("Reformat WHOLE drive!");
      test.key("y");
      const auto result =
          from_dsk_prt ? "DskPrt mount 32130 DONE" : "Mount whole 43 DONE";
      const auto screen = test.visible(test.wait_text(result));
      std::ofstream(run / "whole.txt") << screen;

      if (!from_dsk_prt) {
        test.cmd(R"(DocClear(,1);"Mount repeat %02X DONE\n",Mount;)");
        test.wait_text("to exit):");
        test.key("c");
        test.wait_text("Partition Num");
        test.key("ret");
        test.wait_text("to skip.");
        test.key("s");
        test.wait_text("I/O Port Base0:");
        test.type_command("0x1f0");
        test.key("ret");
        test.wait_text("I/O Port Base1:");
        test.type_command("0x3f4");
        test.key("ret");
        test.wait_text("Unit:");
        test.key("0");
        finish_mount("repeat 00 DONE");
        test.cmd(R"(DocClear(,1);"Mount optical %02X DONE\n",Mount;)");
        select("u", "2", false);
        finish_mount("optical 00 DONE");
        test.cmd(R"("Mount DVD before %d DONE\n",Let2Drv('U')->fs_type;)");
        test.wait_text("DVD before 3 DONE");
        test.cmd(R"(DskChg('U');"Mount DVD %d DONE\n",Let2Drv('U')->fs_type;)");
        const auto optical = test.visible(test.wait_text("DVD 1 DONE"));
        std::ofstream(run / "optical.txt") << optical;

        test.cmd("CBlkDev *il=Let2BlkDev(':');");
        test.cmd("CBlkDev *im=BlkDevNextFreeSlot('Y',BDT_ATAPI);");
        test.cmd("im->base0=il->base0;im->unit=il->unit;");
        test.cmd("im->base1=0x374;");
        test.cmd(R"("IO attached %d\n",BlkDevAdd(im,,FALSE,FALSE);)");
        test.wait_text("attached 1");
        test.cmd("Bool pl=BlkDevLock(il),pa=BlkDevLock(im);");
        test.cmd(R"("IO lock %d %d %d\n",im->lock_fwding==il,pl,pa;)");
        const auto locked = test.visible(test.wait_text("lock 1 1 0"));
        std::ofstream(run / "controller-lock.txt") << locked;
        test.cmd("if (pa) BlkDevUnlock(im); if (pl) BlkDevUnlock(il);");
        test.cmd("Unmount('Y');");

        test.cmd(
            R"(DocClear(,1);blkdev.boot_drv_let='C';"Mount write %02X DONE\n",Mount;)");
        test.wait_text("to exit):");
        test.key("q");
        test.wait_text("Blks of 512 bytes:");
        test.type_command("1024");
        test.key("ret");
        finish_mount("write 00 DONE");
        test.cmd(
            R"("Mount image %d DONE\n",Let2Drv('Q')->fs_type;Unmount('Q');)");
        test.wait_text("image 1 DONE");

        test.cmd(R"(DocClear(,1);"Mount read %02X DONE\n",Mount;)");
        test.wait_text("to exit):");
        test.key("m");
        test.wait_text("File Name:");
        test.type_command("C:/DrvQ.ISO.C");
        test.key("ret");
        finish_mount("read 00 DONE");
        test.cmd(
            R"(blkdev.boot_drv_let='T';"Mount image read %d DONE\n",Let2Drv('M')->fs_type;)");
        const auto images = test.visible(test.wait_text("image read 1 DONE"));
        std::ofstream(run / "images.txt") << images;

        test.cmd(R"(DocClear(,1);"Mount missing %02X DONE\n",Mount;)");
        test.wait_text("to exit):");
        test.key("n");
        test.wait_text("File Name:");
        test.type_command("C:/Missing.ISO.C");
        test.key("ret");
        test.wait_text("missing 00 DONE");
        test.cmd(R"("Mount missing drive %d DONE\n",Let2Drv('N',FALSE)==NULL;)");
        test.wait_text("missing drive 1 DONE");

        test.cmd(
            R"(DocClear(,1);U8 *mount_ram=AMAlloc(1024*512);"Mount RAM %02X DONE\n",Mount;)");
        test.wait_text("to exit):");
        test.key("b");
        test.wait_text("Addr of RAM disk");
        test.type_command("mount_ram");
        test.key("ret");
        test.wait_text("Blks of 512 bytes:");
        test.type_command("1024");
        test.key("ret");
        finish_mount("RAM 00 DONE");
        test.cmd(R"("Mount RAM fs %d DONE\n",Let2Drv('B')->fs_type;)");
        const auto memory = test.visible(test.wait_text("RAM fs 1 DONE"));
        std::ofstream(run / "ram.txt") << memory;

        test.cmd(
            R"(DocClear(,1);CDoc *mcfg=DocNew;"Mount config %02X DONE\n",Mount2('T',mcfg,FALSE);)");
        test.wait_text("to exit):");
        test.key("q");
        test.wait_text("Blks of 512 bytes:");
        test.type_command("1024");
        test.key("ret");
        finish_mount("config 00 DONE");
        test.cmd(
            R"(U8 *mcfg_text=DocSave(mcfg);"Mount config output %d DONE\n",StrMatch("bd->max_blk=(1024)-1;",mcfg_text)>0;Free(mcfg_text);DocDel(mcfg);)");
        const auto config =
            test.visible(test.wait_text("config output 1 DONE"));
        std::ofstream(run / "config.txt") << config;

        test.cmd("DocClear(,1);CDoc *badcfg=DocNew;I64 merr=0;");
        test.cmd("U0 BadMount(){try {Mount2('T',badcfg,FALSE);} catch {"
                 "merr=Fs->except_ch;Fs->catch_except=TRUE;}}");
        test.cmd("DocClear(,1);BadMount;");
        test.wait_text("to exit):");
        test.key("n");
        // The stock terminal can scroll the start of the prompt off screen.
        test.wait_text(" Name:");
        test.type_command("C:/Bad%s.ISO.C");
        test.key("ret");
        test.cmd(R"("Mount error %d DONE\n",merr=='StrPrint';)");
        test.wait_text("error 1 DONE");
        test.cmd("U8 *partial=DocSave(badcfg);");
        test.cmd(R"(Bool has_slot=StrMatch("BlkDevNextFreeSlot",partial)>0;)");
        test.cmd(R"("Mount partial %d DONE\n",has_slot&&!StrMatch("file_dsk_name",partial);)");
        std::ofstream(run / "partial.txt") << test.visible(test.wait_text("partial 1 DONE"));
        test.cmd("Free(partial);DocDel(badcfg);");
      } else {
        const auto before_auto = FileRead(disk);
        test.cmd("Bool (*skip_probe)()=&ATARepExitAllApplications;");
        for (const char *key:{"s","p"}) {
          test.cmd(R"(DocClear(,1);"Probe skip %d DONE\n",(*skip_probe)();)");
          test.wait_text("to skip.");
          test.key(key);
          test.wait_text(*key=='s'?"skip 1 DONE":"skip 0 DONE");
        }
        test.cmd(
            R"(DocClear(,1);I64 m1=MountIDEAuto,m2=MountIDEAuto;"IDE mounts %d %d %d DONE\n",m1,m2,blkdev.mount_ide_auto_cnt;)");
        test.wait_text("mounts 2 2 2 DONE");
        test.cmd(
            R"("IDE disks %X %X DONE\n",Let2BlkDev('D')->base0,Let2BlkDev('E')->base0;)");
        test.wait_text("disks 1F0 1F0 DONE");
        test.cmd(
            R"("IDE optical %X %X DONE\n",Let2BlkDev('U')->base0,Let2BlkDev('V')->base0;)");
        test.wait_text("optical 170 170 DONE");
        test.cmd(R"(CATARep *ih=NULL,*ia=NULL,*ic=NULL;ATARep(FALSE,TRUE,&ih);)");
        test.cmd(R"(CATARep *ib=ATAIDDrvs(ih,&ia,&ic);)");
        test.cmd(
            R"("IDE selected %X %X %d\n",ia->base0,ic->base0,ib==ic;)");
        test.wait_text("selected 1F0 170 1");
        test.cmd("LinkedLstDel(ih);");
        test.cmd(
            R"(CBlkDev *ix=ATAMount('X',BDT_ATAPI,0x170,0x374,0);)");
        test.cmd(
            R"("IDE direct %d\n",ix&&ix==Let2BlkDev('X',FALSE);)");
        test.wait_text("direct 1");
        test.cmd(
            R"("IDE invalid %d\n",ATAMount('X',BDT_ATAPI,0x170,0x374,2)==NULL;)");
        const auto report = test.visible(test.wait_text("invalid 1"));
        std::ofstream(run / "ide-auto.txt") << report;
        test.cmd("CBlkDev *ir=BlkDevNextFreeSlot('X',BDT_ATAPI);");
        test.cmd("ir->base0=ix->base0;ir->unit=ix->unit;");
        if (!reference) {
          test.cmd("Bool ihold=BlkDevLock(ix);");
          test.cmd(R"("IDE held %d %d\n",ihold,BlkDevAdd(ir,,FALSE,TRUE);)");
          test.wait_text("held 1 0");
          test.cmd(R"("IDE kept %d\n",Let2BlkDev('X')==ix;)");
          test.wait_text("kept 1");
          test.cmd("BlkDevUnlock(ix);");
        }
        test.cmd(R"("IDE replace %d\n",BlkDevAdd(ir,,FALSE,TRUE);)");
        test.wait_text("replace 1");
        test.cmd(R"("IDE mapped %d\n",Let2BlkDev('X')==ir;)");
        test.wait_text("mapped 1");
        Check(FileRead(disk) == before_auto, "MountIDEAuto changed the disk");
      }
      vm.Quit();

      const auto data = FileRead(disk);
      constexpr size_t p = 446, start = 63 * blk;
      Check(data.size() == blocks * blk && ReadLE(data, 510, 2) == 0xAA55 &&
                data[p] == 0x80 && data[p + 4] == 0x0B &&
                ReadLE(data, p + 8, 4) == 63 &&
                ReadLE(data, p + 12, 4) == blocks - 63,
            "Mount wrote an unexpected partition table");
      Check(ReadLE(data, start + 510, 2) == 0xAA55 &&
                ReadLE(data, start + 32, 4) == blocks - 63,
            "Mount did not format the new volume");
      std::ofstream(run / "mbr.bin", std::ios::binary)
          .write(reinterpret_cast<const char *>(data.data()), blk);
      std::cout << result << '\n';
    }
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
