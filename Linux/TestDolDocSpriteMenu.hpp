#pragma once

static void VerifyDolDocSpriteMenu(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd(R"("MSPT %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MSPT ",{16,1,1});
  test.cmd(R"("MSON %X %X %X\n",&scrncast.ona,&winmgr.updates,Fs;)");
  const auto sound=test.addresses("MSON ",{1,8,1});
  const auto ona=sound[0],updates=sound[1];
  const auto note=[&] {return ReadPhysical<1>(test.vm,ona,'b')[0];};
  auto command=[&](const char *name) {
    return std::string("ExeFile(\"T:/Demo/DolDoc/")+name+
           (test.reference ? ".Z" : "")+"\");";
  };

  test.cmd(command("MenuSprite.HC"));
  test.wait_text("100 Hz");
  // The text layer can change before the window manager publishes the VGA frame.
  const auto first=ReadPhysical<1>(test.vm,updates)[0];
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,updates)[0]>=first+2;
  },"MenuSprite did not complete a new screen refresh");
  const auto rgb=CaptureDemoVGA(test,"menu-sprite");
  // The 17 by 19 pixel sprite crop from the pinned TempleOS DVD.
  uint64_t bitmap=14695981039346656037ULL;
  for (size_t y=24;y<43;y++)
    for (const auto byte:std::span(rgb).subspan(3*(640*y+50),17*3))
      bitmap=(bitmap^byte)*1099511628211ULL;
  Check(bitmap==0x629A0BF9EE8C4EEDULL,"MenuSprite bitmap differs from TempleOS");
  test.click_pixel(58,33,mouse);
  test.wait([&](const auto &) {return note()==22;},"The sprite did not select 50 Hz");
  test.click_cell(test.visible(test.wait_text("200 Hz")).find("200 Hz"),mouse);
  test.wait([&](const auto &) {return note()==46;},"The text item did not select 200 Hz");
  test.click_cell(test.visible(test.wait_text("CANCEL")).find("CANCEL"),mouse);
  test.wait([&](const auto &) {return !note();},"MenuSprite left the speaker playing");
  test.cmd(R"("Menu returned %d\n",6*7;)");
  test.wait_text_at_column("Menu returned 42",1);
  std::cout<<"MenuSprite matched the stock bitmap, played both notes and stopped on cancel"
           <<std::endl;

  auto read_result=[&](std::string_view label) {
    const std::regex result("(^|\n)."+std::string(label)+" ([0-9]+) *\n");
    std::string screen;
    std::smatch match;
    test.wait([&](const auto &cells) {
      screen=test.visible(cells);
      return std::regex_search(screen,match,result);
    },("Missing result for "+std::string(label)).c_str(),1800);
    return std::stoull(match[2]);
  };

  test.vm.ResetDeadline(230s);
  test.prompt_command("CBlkDev *nbbd=BlkDevNextFreeSlot('B',BDT_RAM);",true);
  test.prompt_command("nbbd->max_blk=65535;BlkDevAdd(nbbd,,FALSE,TRUE);",true);
  test.prompt_command(R"(DirMk("B:/Home");blkdev.home_dir=AStrNew("B:/Home");)",true);
  test.cmd("F64 nbstart=tS;"+command("NumBible.HC")+
           R"("Numbered Bible done %d\n",ToI64((tS-nbstart)*1000);)");
  const auto duration=read_result("Numbered Bible done");
  std::cout<<"NumBible finished in "<<duration<<" ms"<<std::endl;
  test.cmd(R"(I64 nbs;U8 *nb=FileRead("B:/Home/DemoNumBible.DD.Z",&nbs);)"
           R"("Numbered Bible read %d\n",nb!=NULL;)");
  Check(read_result("Numbered Bible read")==1,"NumBible did not write its output");
  test.cmd(R"("NBRES %X %X %X\n",nb,&nbs,nb;)");
  const auto [doc,size_ptr,alias]=test.addresses("NBRES ",{1,8,1});
  const auto size=ReadPhysical<1>(test.vm,size_ptr)[0];
  Check(doc==alias && size==4920719 && test.in_memory(doc,size),
        "NumBible generated an incomplete document");
  const auto bytes=FileRead(CaptureGuestFile(test.vm,test.dir/"DemoNumBible.DD",doc,size));
  uint64_t hash=14695981039346656037ULL;
  for (const auto byte:bytes)
    hash=(hash^byte)*1099511628211ULL;
  Check(hash==0xC780285BAD1E76B6ULL,"NumBible output differs from TempleOS");
  std::cout<<"NumBible wrote "<<size<<" bytes with checksum "
           <<std::hex<<hash<<std::dec<<std::endl;

  test.cmd("I64 nbi,nbn;U8 *nbcopy=NULL;F64 nbt;");
  test.cmd(R"(CDoc *nbd=DocRead("B:/Home/DemoNumBible.DD.Z",DOCF_NO_CURSOR);)"
           R"("Numbered document loaded %d\n",nbd&&nbd->head.next!=nbd;)");
  Check(read_result("Numbered document loaded")==1,"DocRead lost the numbered document");
  test.cmd("nbt=tS;for(nbi=0;nbi<4;nbi++){Free(nbcopy);nbcopy=DocSave(nbd,&nbn);}nbt=tS-nbt;"
           R"("DocSave done %d %d\n",nbcopy&&nbn==nbs&&!MemCmp(nbcopy,nb,nbs),ToI64(nbt*1000);)");
  const auto saved=read_result("DocSave done 1");
  std::cout<<"Four DocSave calls took "<<saved<<" ms"<<std::endl;
}
