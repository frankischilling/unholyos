#pragma once

static void ChangeDVD(CMonitor &vm,const fs::path &media);
static Bytes SupplementaryDVD();
static void WriteDVDImage(const fs::path &image,const Bytes &disc);

static void VerifySupplementalRaw(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *rawbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("rawbd->max_blk=511;BlkDevAdd(rawbd,,0,1);Drv('B');");
  test.enter_setup("if(!Let2Drv('C',0))ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);");
  if (test.reference)
    test.upload(fs::absolute("Home/Supplemental/Sup1Utils/FileRaw.HC"),true);
  else
    test.cmd(R"(ExeFile("::/Home/Sup1/Sup1Utils/FileRaw.HC.Z");)");
  test.cmd(R"(DocClear(,1);"Raw utility %d\n",!!HashFind("FileReadRaw",Fs->hash_table,HTT_FUN)&&!!HashFind("FileWriteRaw",Fs->hash_table,HTT_FUN);)");
  test.wait_text_at_column("Raw utility 1",1);
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalRawProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/SupplementalRawProbe.HC");)");
  test.wait_text_at_column("Supplemental raw 1FFF DONE",1);
  if (!test.reference) {
    const auto image=test.dir/"raw-iso9660.iso";
    WriteDVDImage(image,SupplementaryDVD());
    test.enter_setup("CDrv *rawiso=Let2Drv('T');");
    ChangeDVD(test.vm,image);
    test.enter_setup("DskChg('T');");
    test.enter_setup("I64 isz=123,ia=123;U8 *ib;");
    test.enter_setup(R"(ib=ISO1FileRead(rawiso,"/","READ.TXT",&isz,&ia);)");
    test.cmd(R"("ISO raw %d\n",ib && isz==5 && !MemCmp(ib,"HELLO",5) && !ib[5];)");
    test.wait_text_at_column("ISO raw 1",1);
    test.enter_setup("Free(ib);");
  }
  std::cout<<"The original supplemental FileRaw utility preserved raw archives and whole-file data\n";
}
