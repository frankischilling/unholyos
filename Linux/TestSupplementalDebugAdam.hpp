#pragma once

static void VerifySupplementalDebugAdam(CCharacterGraphicsTest &test,
                                        const fs::path &boot_media)
{
  auto &vm = test.vm;
  vm.ResetDeadline(360s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *dbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("dbd->max_blk=2047;BlkDevAdd(dbd,,0,1);");
  test.enter_setup(R"(Drv('B');DirMk("B:/Adam");)");

  // Demo/AcctExample/TOS/TOSDistro.HC builds the debug Adam directory
  // from five ordinary Adam sources and two files from Sup1Distro.
  unsigned copied = 0;
  test.cmd("DocClear;I64 dbg_files=0;");
  auto wait_for = [&](const std::string &marker) {
    return test.wait(
        [&](const auto &cells) {
          return test.visible(cells).find(marker) != std::string::npos;
        },
        ("Missing " + marker).c_str(), 750);
  };
  auto copy = [&](const std::string &src, const std::string &dst) {
    test.cmd("dbg_files+=Copy(\"" + src + "\",\"B:/Adam/" + dst + "\");");
    const auto n = std::to_string(++copied);
    wait_for("ans=0x0000000" + n + "=" + n);
  };
  for (std::string name : {"AExts", "AMath", "Training", "AMem", "TaskRep"}) {
    name += test.reference ? ".HC.Z" : ".HC";
    copy("T:/Adam/" + name, name);
  }
  std::string root = "T:/Home/Supplemental/Sup1Distro/";
  if (test.reference) {
    auto *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media,
          "Set UNHOLYOS_SUPPLEMENTAL_MEDIA to the original disc directory");
    ChangeDVD(vm, fs::path(media) / "TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');Drv('B');");
    root = "T:/Sup1Distro/";
  }
  copy(root + "DbgMakeAdam.HC.Z", "MakeAdam.HC.Z");
  copy(root + "DbgMount.HC.Z", "DbgMount.HC.Z");
  if (test.reference) {
    ChangeDVD(vm, boot_media);
    test.enter_setup("DskChg('T');Drv('B');");
  }
  test.cmd("I64 old_report=&TaskRep,old_mount=&Mount,old_walk=&HeapWalk;");
  test.cmd(
      R"(DocClear;"Debug load %d DONE\n",ExeFile("B:/Adam/MakeAdam.HC.Z");)");
  const auto load = test.visible(wait_for("Debug load 1 DONE"));
  test.snapshot("debug-load");
  Check(load.find("Unused extern") != std::string::npos &&
            load.find("Fun Header return mismatch") != std::string::npos &&
            load.find("Fun header args mismatch") != std::string::npos,
        "Missing debug Mount declaration warnings");
  test.cmd("I64 replaced=old_report!=&TaskRep&&old_mount!=&Mount;");
  test.cmd(
      R"("Debug names %d DONE\n",replaced&&old_walk!=&HeapWalk&&HeapWalk;)");
  wait_for("Debug names 1 DONE");
  // AExts.HC declares DocClear, but this reduced project omits DolDoc.
  test.cmd(R"(TaskRep;"Debug report %d DONE\n",TaskMemUsed>0;)");
  auto text = test.visible(wait_for("Debug report 1 DONE"));
  Check(text.find("CPU00") != std::string::npos, "Missing debug task report");
  test.cmd(R"("Debug mount %d DONE\n",Mount;)");
  wait_for("Drive Letter (<ENTER> to exit):");
  test.snapshot("debug-mount");
  test.key("a");
  test.wait_text("Addr of RAM disk (<ENTER> to MAlloc):");
  test.key("ret");
  test.wait_text("Blks of 512 bytes:");
  test.type("1024");
  test.key("ret");
  test.wait_text("A REDSEA   RAM");
  test.key("ret");
  test.wait_text("Debug mount 1 DONE");
  test.cmd(R"(CBlkDev *da=Let2BlkDev('A');)");
  test.cmd(R"("Debug disk %X %X\n",da->max_blk,da->drv_offset;)");
  wait_for("Debug disk 400 58");
  test.cmd(R"(FileWrite("A:/Check.TXT","TaskRep",7);)");
  test.cmd(R"(U8 *dr=FileRead("A:/Check.TXT");)");
  test.cmd(R"("Debug read %s DONE\n",dr;Free(dr);)");
  wait_for("Debug read TaskRep DONE");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Sup1Distro loaded the debug Adam sources, reported tasks and "
               "mounted a writable RAM drive\n";
}
