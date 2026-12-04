#pragma once

static void VerifyPsalmody(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd("CBlkDev *psbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd(R"(psbd->max_blk=4095;BlkDevAdd(psbd,,0,1);HomeSet("B:/");)");
  test.cmd(R"(ExeFile("T:/Apps/Psalmody/Install.HC.Z");)");
  test.cmd(R"("PSMMOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("PSMMOUSE ",{16,1,1});
  test.cmd(R"("PSMWIN %X %X %X\n",&Fs->pix_left,&Fs->pix_top,Fs;)");
  const auto window=test.addresses("PSMWIN ");
  test.cmd(R"(ExeFile("T:/Apps/Psalmody/Run.HC.Z");)");
  test.wait_text("Deletes Last Note");
  test.snapshot("psalmody-empty");

  const auto left=ReadPhysical<1>(test.vm,window[0])[0];
  const auto top=ReadPhysical<1>(test.vm,window[1])[0];
  test.move_pointer(left+220,top+118,mouse,1);
  test.pointer_button(true,mouse);
  test.move_pointer(left+96,top+61,mouse,1);
  test.pointer_button(false,mouse);
  test.wait([&](const auto &) {
    test.snapshot("psalmody-edited");
    const auto pixels=ReadVGA(test.dir/"psalmody-edited.ppm");
    // Stock DVD control area, below the pointer and staff cursor.
    constexpr size_t row_bytes=640*3, first_row=104, last_row=224;
    uint64_t hash=14695981039346656037ULL;
    for (size_t i=first_row*row_bytes;i<last_row*row_bytes;i++)
      hash=(hash^pixels[i])*1099511628211ULL;
    return hash==0xEDEC2A2DBF410427ULL;
  },"Psalmody controls differ from the stock DVD",60);
  test.key("ctrl-a");
  test.wait_text("FileName:");
  test.key("esc");
  test.wait_text("Deletes Last Note");
  test.key("shift-esc");
  test.wait_text("T:/Apps/Psalmody>");

  test.cmd("I64 pssize,psattr;");
  test.cmd(R"(U8 *psdata=FileRead("~/Psalmody/Tmp.HC.Z",&pssize,&psattr);)");
  test.cmd(R"("PSMFILE %X %X %X\n",psdata,&pssize,&psattr;)");
  const auto [data,size,attr]=test.addresses("PSMFILE ");
  const auto length=ReadPhysical<1>(test.vm,size)[0];
  Check(length>0 && length<4096 && test.in_memory(data,length) &&
            (ReadPhysical<1>(test.vm,attr)[0]&RS_ATTR_COMPRESSED),
        "Psalmody did not write a compressed song");
  const auto song=CaptureCompilerMemory(test.vm,test.dir/"psalmody-song.hc",data,length);
  const std::string_view expected=R"(//0 no nothing
U0 Song()
{
  Fs->task_end_cb=&SndTaskEndCB;
  MusicSettingsRst;
  music.tempo= 2.480;
  music.stacatto_factor= 0.902;
  try {
    while (!ScanKey) {
	Play("4stG");
    }
  } catch
    PutExcept;
  Snd;
}

Song;
)" "\x05";
  Check(std::string_view(reinterpret_cast<const char *>(song.data()),song.size())==expected,
        "Psalmody saved different HolyC for the edited note");
  std::cout << "Psalmody dragged a note to the staff and saved " << length
            << " bytes of HolyC\n";
}
