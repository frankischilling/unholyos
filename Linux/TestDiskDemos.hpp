#pragma once

static void VerifyDiskDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *demo_bd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("demo_bd->max_blk=511;BlkDevAdd(demo_bd,,0,1);");
  if (test.reference) {
    test.upload(fs::absolute("Linux/Fixtures/DiskBlockExceptionProbe.HC"),false,false);
    test.enter_setup(R"(FileWrite("B:/BlkErr.HC",cgprobe,StrLen(cgprobe));)");
    test.cmd(R"(ExeFile2("B:/BlkErr.HC");)");
  } else
    test.cmd(R"(ExeFile2("::/Linux/Fixtures/DiskBlockExceptionProbe.HC");)");
  std::string errors;
  try {
    errors=test.visible(test.wait_text_at_column("Block exceptions ",1));
  } catch (...) {
    test.snapshot("block-exception-failure");
    throw;
  }
  Check(errors.find("Block exceptions 1F DONE")!=errors.npos,
        ("Block exceptions differ\n"+errors).c_str());
  if (test.reference)
    test.enter_setup(R"(Del("B:/BlkErr.HC");Free(cgprobe);)");

  test.enter_setup(R"(Cd("B:/");DirMk("TreeDir");)");
  test.enter_setup(R"(FileWrite("Root.TXT","root",4);FileWrite("TreeDir/Leaf.TXT","leaf",4);)");
  auto demo=[&](const char *name) {
    return std::string("ExeFile(\"T:/Demo/Dsk/")+name+(test.reference?".HC.Z\");":".HC\");");
  };
  test.cmd(demo("FPrintF")+R"("Tree prompt %d\n",6*7;)");
  test.wait_text("FileName:");
  test.key("shift-esc");
  test.wait_text_at_column("Tree prompt 42",1);
  test.enter_setup(R"(FPrintFDemo("B:/Tree.DD");)");
  test.enter_setup(R"(I64 tree_size;U8 *tree=FileRead("Tree.DD",&tree_size);)");
  test.cmd(R"("Tree bytes %X %X %X\n",tree,&tree_size,&tree;)");
  const auto [tree,size,slot]=test.addresses("Tree bytes ",{1,8,8});
  const auto length=ReadPhysical<1>(test.vm,size)[0];
  Check(length>0 && length<=4096 && test.in_memory(tree,length),"Invalid tree document");
  const auto bytes=CaptureCompilerMemory(test.vm,test.dir/"disk-tree.dd",tree,length);
  const std::string doc(bytes.begin(),bytes.end());
  constexpr std::string_view expected_tree=R"dd($TR-C,""$
$ID,2$$TR,""$$MA,"TreeDir",LM="Cd(\"B:/TreeDir\");Dir;\n"$
$ID,2$$LK,"Leaf.TXT",A="FI:B:/TreeDir/Leaf.TXT"$
$ID,-2$$LK,"Root.TXT",A="FI:B:/Root.TXT"$
$ID,-2$)dd" "\x05";
  Check(doc==expected_tree,("Saved tree differs from TempleOS\n"+doc).c_str());

  test.enter_setup("Free(tree);CDrv *demo_dv=Let2Drv('B');U8 *demo_sector=CAlloc(512);");
  test.enter_setup(R"(MemCpy(demo_sector,"RAW BLOCK 511",13);)");
  test.enter_setup("BlkWrite(demo_dv,demo_sector,511,1);");
  test.enter_setup("I64 demo_size=demo_dv->size;demo_dv->drv_offset=1;demo_dv->size=510;");
  test.cmd(demo("DskRaw")+R"("Raw done %d %d\n",demo_dv->drv_offset,demo_dv->size;)");
  test.wait_text("PRESS A KEY");
  test.key("spc");
  test.wait_text("drv_offset");
  test.key("spc");
  test.wait_text("max_blk");
  test.key("spc");
  test.wait_text("Blk to Read:");
  test.key("backspace");
  test.type("511");
  test.key("ret");
  const auto dump=test.visible(test.wait_text_at_column("Raw done 1 510",1));
  Check(dump.find("00000000 52 41 57 20 42 4C 4F 43 4B 20 35 31 31 00 00 00 RAW BLOCK 511")!=dump.npos,
        ("DskRaw did not read the whole device\n"+dump).c_str());
  test.snapshot("raw-block");
  test.enter_setup("demo_dv->drv_offset=0;demo_dv->size=demo_size;");
  test.enter_setup("Free(demo_sector);");
  if (test.reference) {
    test.upload(fs::absolute("Linux/Fixtures/DiskDumpProbe.HC"),false,false);
    test.enter_setup(R"(FileWrite("B:/DumpProbe.HC",cgprobe,StrLen(cgprobe));)");
    test.cmd(R"(ExeFile2("B:/DumpProbe.HC");)");
  } else
    test.cmd(R"(ExeFile2("::/Linux/Fixtures/DiskDumpProbe.HC");)");
  const auto dumps=test.visible(test.wait_text_at_column("Disk dump ",1));
  Check(dumps.find("Disk dump 7F DONE")!=dumps.npos,
        ("Disk dump commands differ\n"+dumps).c_str());
  if (test.reference)
    test.enter_setup(R"(Del("B:/DumpProbe.HC");Free(cgprobe);)");
  std::cout<<"Disk dump commands returned live buffers, wrote edits and cancelled changes\n";
  std::cout<<"Disk demos wrote "<<doc.size()<<" tree bytes and read sector 511\n";
}
