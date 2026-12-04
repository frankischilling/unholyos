#pragma once

static void VerifyPsalmody(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd("CBlkDev *psbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd(R"(psbd->max_blk=4095;BlkDevAdd(psbd,,0,1);HomeSet("B:/");)");
  test.cmd(R"("PM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("PM ",{16,1,1});
  test.cmd(R"("PW %X %X %X\n",&Fs->pix_left,&Fs->pix_top,Fs;)");
  const auto window=test.addresses("PW ");
  test.cmd(R"(ExeFile("T:/Apps/Psalmody/Install.HC.Z");)");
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

  test.cmd("I64 pssize,psattr;U8 *psdata;");
  const auto read_score=[&](const char *name,std::string marker) {
    test.cmd(R"(psdata=FileRead("~/Psalmody/Tmp.HC.Z",&pssize,&psattr);)");
    test.cmd("\""+marker+R"( %X %X %X\n",psdata,&pssize,&psattr;)");
    const auto [data,size,attr]=test.addresses(marker+" ");
    const auto length=ReadPhysical<1>(test.vm,size)[0];
    Check(length>0 && length<4096 && test.in_memory(data,length) &&
              (ReadPhysical<1>(test.vm,attr)[0]&RS_ATTR_COMPRESSED),
          "Psalmody did not write a compressed song");
    auto source=CaptureCompilerMemory(test.vm,test.dir/name,data,length);
    test.cmd("Free(psdata);");
    return std::string(source.begin(),source.end());
  };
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
  const auto song=read_score("psalmody-song.hc","PSF");
  Check(song==expected,
        "Psalmody saved different HolyC for the edited note");
  std::cout << "Psalmody dragged a note to the staff and saved " << song.size()
            << " bytes of HolyC\n";

  test.vm.ResetDeadline(150s);
  test.cmd(R"("PA %X %X %X\n",&scrncast.snd_head,&scrncast.ona,&music.tempo;)");
  const auto [head,ona,tempo]=test.addresses("PA ",{sizeof(CSndData),1,16});
  test.cmd("ScrnCast(1,1);Psalmody;");
  test.wait_text("Deletes Last Note");
  test.key("ctrl-o");
  test.wait_text("Sel a song and preview it.");
  test.snapshot("psalmody-open-help");
  test.key("esc");
  test.wait_text("to delete a song.");
  test.wait_text("0Tmp");
  test.snapshot("psalmody-jukebox");
  constexpr uint8_t g4=58;
  constexpr auto last_offset=offsetof(CSndData,last), note_offset=offsetof(CSndData,ona);
  const auto before_preview=ReadPhysical<1>(test.vm,head+last_offset)[0];
  test.key("spc");
  test.wait([&](const auto &) {
    auto node=ReadPhysical<1>(test.vm,before_preview)[0];
    for (unsigned i=0;node!=head && i<16;i++) {
      Check(test.in_memory(node,sizeof(CSndData)),"Invalid Psalmody preview sound queue");
      if (ReadPhysical<1>(test.vm,node+note_offset,'b')[0]==g4)
        return true;
      node=ReadPhysical<1>(test.vm,node)[0];
    }
    return false;
  },"The jukebox did not preview the saved note");
  test.snapshot("psalmody-preview");
  test.key("shift-esc");
  // The jukebox closes before the editor finishes reading the score.
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    if (screen.find("Deletes Last Note")==std::string::npos ||
        screen.find("to delete a song.")!=std::string::npos)
      return false;
    const auto settings=ReadPhysical<2>(test.vm,tempo);
    return settings[0]==std::bit_cast<uint64_t>(2.480-0.0005) &&
           settings[1]==std::bit_cast<uint64_t>(0.902-0.0005) &&
           !ReadPhysical<1>(test.vm,ona,'b')[0];
  },"Psalmody did not restore the saved tempo and staccato settings");
  test.snapshot("psalmody-reopened");

  test.key("ret");
  test.wait_text("Set Word");
  test.key("spc");
  test.wait_text(R"(Word(""):)");
  test.type("test note");
  test.key("ret");

  const auto last=ReadPhysical<1>(test.vm,head+last_offset)[0];
  test.key("x");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,head+last_offset)[0]!=last &&
           !ReadPhysical<1>(test.vm,ona,'b')[0];
  },"Psalmody did not play the reopened score");
  const auto onset=ReadPhysical<1>(test.vm,last)[0];
  Check(onset!=head && test.in_memory(onset,sizeof(CSndData)),"Missing Psalmody note onset");
  const auto [release,previous,tone_time]=ReadPhysical<3>(test.vm,onset);
  Check(previous==last && release!=head && test.in_memory(release,sizeof(CSndData)),
        "Missing Psalmody note release");
  const uint8_t notes[]{uint8_t(ReadPhysical<1>(test.vm,onset+note_offset,'b')[0]),
                        uint8_t(ReadPhysical<1>(test.vm,release+note_offset,'b')[0])};
  const auto release_time=ReadPhysical<1>(test.vm,release+offsetof(CSndData,tS))[0];
  const double elapsed=std::bit_cast<double>(release_time)-std::bit_cast<double>(tone_time);
  Check(notes[0]==g4 && notes[1]==0 && elapsed>0,
        "Psalmody playback differs from the saved note");
  std::ofstream out(test.dir/"psalmody-notes.bin",std::ios::binary);
  out.write(reinterpret_cast<const char *>(notes),sizeof(notes));
  out.close();
  std::cout << "Psalmody previewed and reopened G4. Editor sounded it for "
            << elapsed*1000 << " ms\n";
  test.key("ctrl-a");
  test.wait_text("FileName:");
  test.key("esc");
  test.wait_text("Deletes Last Note");
  test.key("shift-esc");
  test.wait_text("T:/Apps/Psalmody>");
  test.cmd("ScrnCast(0,1);");
  constexpr std::string_view play=R"(Play("4stG");)";
  std::string expected_lyric(song);
  expected_lyric.replace(4,std::string_view("no nothing").size(),"has words");
  expected_lyric.replace(expected_lyric.find(play),play.size(),
                         "Play(\"4stG\",\n\t\t\"test\x1Fnote\\0\");");
  const auto lyric=read_score("psalmody-lyric.hc","PSL");
  Check(lyric==expected_lyric,"Psalmody saved different HolyC after the lyric edit");
  std::cout << "Psalmody saved " << lyric.size() << " bytes with the lyric\n";
}
