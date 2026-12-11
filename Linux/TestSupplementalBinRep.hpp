#pragma once

static void VerifySupplementalBinRep(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *brbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("brbd->max_blk=511;BlkDevAdd(brbd,,0,1);Drv('B');");
  const auto copy=[&](const fs::path &source,const char *name) {
    test.cmd("DocClear(,1);");
    test.upload(fs::absolute(source),false,false);
    test.enter_setup(std::string("\"Copied %d\\n\",!!FileWrite(\"")+name+
        "\",cgprobe,"+std::to_string(fs::file_size(source))+");Free(cgprobe);");
    test.wait_text("Copied 1");
  };
  const auto original=fs::path("Home/Supplemental/Sup1Utils/BinRep.HC");
  if (test.reference) {
    copy(original,"BinRep.HC");
    test.enter_setup(R"(ExeFile2("B:/BinRep.HC");)");
  } else {
    test.enter_setup(R"(ExeFile2("T:/Home/Supplemental/Sup1Utils/BinRep.HC.Z");)");
  }
  test.enter_setup(R"("BinRep loaded %d\n",defined(BinRep);)");
  test.wait_text("BinRep loaded 1");
  if (test.reference) {
    copy("Linux/Fixtures/BinRepPatchProbe.HC","PATCH.HC");
    // Stock AOT starts without the kernel declarations and defines.
    test.enter_setup("U8 *brsrc=CAlloc(128);");
    test.enter_setup(R"(CatPrint(brsrc,"%cinclude \"T:/Kernel/KernelA.HH\"\n",35);)");
    test.enter_setup(R"(CatPrint(brsrc,"%cinclude \"PATCH.HC\"\n",35);)");
    test.enter_setup(R"(FileWrite("PATCH.PRJ",brsrc,StrLen(brsrc));Free(brsrc);)");
    test.enter_setup(R"("Patch compile %d\n",Cmp("PATCH.PRJ",,"PATCH.BIN");)");
  } else {
    test.enter_setup(R"(Copy("T:/Linux/Fixtures/BinRepPatchProbe.HC","PATCH.HC");)");
    test.enter_setup(R"("Patch compile %d\n",Cmp("PATCH.HC",,"PATCH.BIN");)");
  }
  test.wait_text("Patch compile 0");
  test.enter_setup(R"(DocClear(,1);"BinRep result %d DONE\n",BinRep("B:/PATCH.BIN");)");
  const auto cells=test.wait_text("BinRep result 1 DONE");
  const auto report=test.visible(cells);
  Check(report.find("ABS_ADDR")!=std::string::npos &&
        report.find("REL32_EXPORT:BinRepProbeTag")!=std::string::npos &&
        report.find("REL32_EXPORT:BinRepProbeText")!=std::string::npos,
        "BinRep did not report the fixture exports and absolute addresses");
  std::ofstream(test.dir/"binrep.txt")<<report;
  test.enter_setup(R"(Load("PATCH.BIN",LDF_SILENT);)");
  test.enter_setup(R"("Patch tag %d DONE\n",Call(BinRepProbeTag);)");
  test.wait_text("Patch tag 46 DONE");
  std::cout<<"Original BinRep.HC reported the AOT patch table and loaded probe\n";
}
