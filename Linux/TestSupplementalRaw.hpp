#pragma once

static void ChangeDVD(CMonitor &vm,const fs::path &media);
static Bytes SupplementaryDVD(bool scan);
static void WriteDVDImage(const fs::path &image,const Bytes &disc);

static void VerifySupplementalRawMedia(CCharacterGraphicsTest &test,const fs::path &boot_media,
                                      const fs::path &media_dir)
{
  test.vm.ResetDeadline(180s);
  // Keep the same drive and device while DskChg replaces the disc.
  // Only the distribution has the installed symbol index.
  auto check_index=[&](const std::string &stage,bool available) {
    if (test.reference) return;
    const auto marker="Index "+stage+" ";
    test.cmd("\""+marker+R"(%d\n",EdLinkCvt("MN:CompileDemo",,,,EDF_BAIL);)");
    test.wait_text_at_column(marker+(available?"3":"-1"),1);
  };
  check_index("before",true);
  constexpr const char *paths[]{"Sup1Hymns/age.HC","Sup2Hymns/deemed.HC",
      "Sup3Hymns/allowed.HC"};
  for (size_t i=0;i<std::size(paths);i++) {
    ChangeDVD(test.vm,media_dir/("TOS_Supplemental"+std::to_string(i+1)+".ISO.C"));
    test.refresh_disc();
    check_index(std::to_string(i+1),false);
    const std::string path=std::string("T:/")+paths[i];
    const auto source=FileRead(fs::path("Home/Supplemental")/paths[i]);
    uint64_t fingerprint=0;
    for (auto b:source) fingerprint=fingerprint*31+b;
    std::ostringstream expected;
    expected<<"Raw disc 1 "<<source.size()<<" "<<std::uppercase<<std::hex<<fingerprint<<" DONE";
    test.cmd("DocClear(,1);");
    test.enter_setup("SupplementalRawMediaProbe(\""+path+"\");");
    test.wait_text(expected.str());
  }
  ChangeDVD(test.vm,boot_media);
  test.refresh_disc();
  check_index("after",true);
  if (!test.reference)
    std::cout<<"DskChg discarded the previous DVD index and reopened it on return\n";
  std::cout<<"Original supplemental discs preserved raw archive and expanded bytes through all three swaps\n";
}

static void VerifySupplementalRaw(CCharacterGraphicsTest &test,const fs::path &boot_media)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *rawbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("rawbd->max_blk=511;BlkDevAdd(rawbd,,0,1);Drv('B');");
  test.wait_text("B:/>");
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
  test.wait_text_at_column("Raw read locks F DONE",1);
  test.wait_text_at_column("Raw resident F F DONE",1);
  std::cout<<"FileRaw and FileWrite shared resident archives on RedSea and FAT32\n";
  test.wait_text_at_column("Raw write sectors 3F 3F 1 DONE",1);
  std::cout<<"RedSea and FAT32 preserved every supplied byte in the last sector\n";
  test.wait_text_at_column("Raw drive exceptions 1F DONE",1);
  if (!test.reference) {
    test.cmd("RawWriteBounds;");
    test.wait_text_at_column("Raw short buffers 1 1 1 DONE",1);
  }
  if (const char *media_dir=std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA"))
    VerifySupplementalRawMedia(test,boot_media,media_dir);
  if (!test.reference) {
    const auto image=test.dir/"raw-iso9660.iso";
    WriteDVDImage(image,SupplementaryDVD(false));
    test.enter_setup("CDrv *rawiso=Let2Drv('T');");
    ChangeDVD(test.vm,image);
    test.refresh_disc();
    test.prompt="T:/>";
    test.prompt_command("I64 isz=123,ia=123;U8 *ib;");
    test.prompt_command(R"(ib=ISO1FileRead(rawiso,"/","READ.TXT",&isz,&ia);)");
    test.prompt_command(R"("ISO raw %d\n",ib && isz==5 && !MemCmp(ib,"HELLO",5) && !ib[5];)");
    test.wait_text_at_column("ISO raw 1",1);
    test.prompt_command("Free(ib);");
    test.prompt_command(R"(ib=FileReadRaw("T:/PAIR.HC",&isz,&ia);)");
    test.prompt_command(R"("ISO pair %d\n",ib && isz==5 && !MemCmp(ib,"HELLO",5) && !ib[5];)");
    test.wait_text_at_column("ISO pair 1",1);
    test.prompt_command("Free(ib);CDirEntry jentry;CDateStruct jdate;");
    test.prompt_command(R"(Bool jfound=FileFind("T:/PAIR.HC",&jentry);)");
    test.prompt_command("Date2Struct(&jdate,jentry.datetime);",true);
    test.cmd(R"("ISO date %d %d %d %d %d %d\n",jfound,jentry.size,jdate.year,jdate.mon,jdate.day_of_mon,jdate.sec100;)");
    test.wait_text_at_column("ISO date 1 5 2026 12 8 67",1);
    test.enter_setup("Free(jentry.full_name);");
  }
  std::cout<<"The original supplemental FileRaw utility preserved raw archives and whole-file data\n";
}

static void VerifySupplementalMemory(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  if (test.reference) {
    test.setup_ram_disk("membd",'B',511);
    test.cmd(R"(DirMk("B:/Mem");)");
    const fs::path source="Home/Supplemental/Sup1CodeScraps/Mem";
    for (const char *name:{"Mem2Meg","UncachedAlloc","UncachedAlias","PageTableEntries"}) {
      test.cmd("DocClear(,1);");
      const auto path=source/(std::string(name)+".HC");
      test.upload(fs::absolute(path),false,false);
      // Keep the echo inside the stock 80-column terminal.
      test.enter_setup("\"Mem %d\\n\",!!FileWrite(\"B:/Mem/"+std::string(name)+
                       ".HC.Z\",cgprobe,"+std::to_string(fs::file_size(path))+");");
      test.wait_text_at_column("Mem 1",1);
      test.cmd("Free(cgprobe);");
    }
    test.upload(fs::absolute("Linux/Fixtures/HeapReuse.HC"),true);
  } else
    test.prompt_command(R"(ExeFile("::/Linux/Fixtures/HeapReuse.HC");)");
  // HeapReuse runs nine batches of 100,000 allocation and free pairs.
  // Under TCG the first result can take longer than a terminal redraw.
  test.wait_text_at_column("Heap reuse 7F FF DONE",1,
                           "HeapReuse did not report both allocation masks",1000);
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalMemory.HC"),true);
  else
    test.prompt_command(R"(ExeFile("::/Linux/Fixtures/SupplementalMemory.HC");)");
  test.wait_text_at_column("Supplemental memory FF F DONE",1);
  std::cout<<"Heap reuse, 2 MiB pages, uncached aliases and the VGA write fault passed\n";

  if (test.reference) {
    const fs::path source="Home/Supplemental/Sup1CodeScraps";
    for (const char *name:{"KUSB.HC","USB.HC","DocIDE.HC"})
      test.upload_file(fs::absolute(source/name),std::string("B:/")+name);
    test.upload(fs::absolute("Linux/Fixtures/SupplementalScraps.HC"),true);
  } else
    test.prompt_command(R"(ExeFile("::/Linux/Fixtures/SupplementalScraps.HC");)");
  test.wait_text_at_column("Supplemental drafts 3FFFFFF DONE",1);
  test.snapshot("supplemental-drafts");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout<<"KUSB, USB and DocIDE diagnostics, links and surviving declarations matched\n";
}

static void VerifySupplementalRezip(CCharacterGraphicsTest &test)
{
  // Both original utilities declare the same FAT32 externs. Loading
  // Rezip after FileRaw raises UndefExt on the stock DVD too.
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *zipbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("zipbd->max_blk=511;BlkDevAdd(zipbd,,0,1);Drv('B');");
  test.wait_text("B:/>");
  if (test.reference) {
    test.upload(fs::absolute("Home/Supplemental/Sup1CodeScraps/Rezip.HC"),false,false);
    test.cmd(R"(FileWrite("B:/Rezip.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
    test.upload(fs::absolute("Linux/Fixtures/RezipProbe.HC"),true);
  } else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/RezipProbe.HC");)");
  test.wait_text_at_column("Legacy archives 7FF DONE",1);
  std::cout<<"Rezip converted stored, seven-bit and eight-bit archives on a FAT32 RAM disk\n";
}
