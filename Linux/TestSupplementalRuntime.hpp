#pragma once
#include "TestBitmapMovie.hpp"

static void ChangeDVD(CMonitor &vm,const fs::path &media);

static void UploadSupplementalSource(CCharacterGraphicsTest &test,
                                     const fs::path &source)
{
  test.cmd("DocClear(,1);");
  test.upload(source, false, false);
  test.cmd("\"        HD source %d DONE\\n\",!!FileWrite(\"B:/" +
           source.filename().string() + "\",cgprobe," +
           std::to_string(fs::file_size(source)) + ");Free(cgprobe);");
  test.wait_text("HD source 1 DONE");
}

static void LoadReferenceWaveforms(CCharacterGraphicsTest &test)
{
  // Stock ASnd.HC lacks the split waveform library's class and routines.
  test.cmd("CBlkDev *hdbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("hdbd->max_blk=1023;BlkDevAdd(hdbd,,0,1);");
  UploadSupplementalSource(
      test, fs::absolute("Home/Supplemental/Sup1Snd/SndMath.HC"));
  UploadSupplementalSource(test, fs::absolute("Linux/Fixtures/SndWaveRef.HC"));
  test.cmd("DocClear(,1);\"        HD waveform %d "
           "DONE\\n\",ExeFile(\"B:/SndWaveRef.HC\",CCF_JUST_LOAD);");
  test.wait_text("HD waveform 1 DONE");
}

static void LoadHDAudio(CCharacterGraphicsTest &test, const char *program)
{
  const char *paths[]{"Sup1CodeScraps/Mem/Mem2Meg.HC", "Sup1HDAudio/HDAudio.HC",
                      program};
  if (test.reference)
    LoadReferenceWaveforms(test);
  // Load Mem2Meg first because JUST_LOAD does not execute HDAudio's AdamFile.
  for (size_t i = 0; i < std::size(paths); i++) {
    const auto source = fs::absolute(fs::path("Home/Supplemental") / paths[i]);
    const auto dst =
        test.reference ? "B:/" + source.filename().string()
                       : "T:/Home/Supplemental/" + std::string(paths[i]) + ".Z";
    const auto marker = "HD compile " + std::to_string(i) + " ";
    if (test.reference)
      UploadSupplementalSource(test, source);
    test.cmd("DocClear(,1);\"        " + marker + "%d DONE\\n\",ExeFile(\"" +
             dst + "\",CCF_JUST_LOAD);");
    test.wait_text(marker + "1 DONE");
    std::cout << paths[i] << " compiled\n";
  }
}

static void VerifySupplementalSynth(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(360s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  // Synth.HC uses the older mouse names. Limit both aliases to this load.
  test.cmd(R"(CHash *sx=DefineLoad("msx","ms.pos.x");)");
  test.cmd(R"(CHash *sy=DefineLoad("msy","ms.pos.y");)");
  test.cmd(R"("        SYPOS %d DONE\n",&msx==&ms.pos.x && &msy==&ms.pos.y;)");
  test.wait_text("SYPOS 1 DONE");
  LoadHDAudio(test, "Sup1HDAudio/Examples/Synth.HC");
  test.cmd("HashRemDel(sy,Fs->hash_table);HashRemDel(sx,Fs->hash_table);");
  test.cmd("DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/SynthProbe.HC"), true, true, true);
  const auto tables = test.addresses("SYDATA ", {16384, 16384, 16384}, 1200);
  test.cmd(R"("SYFRAME %X %X %X\n",my_buf,sy_dc->body,sy_times;)");
  const auto frame = test.addresses("SYFRAME ", {32768, 64000, 24});
  const struct
  {
    const char *name;
    uint64_t address, size, hash;
  } expected[]{{"waveform", tables[0], 16384, 0xd051b7694c0b36c7ULL},
               {"frequency", tables[1], 16384, 0x18656513e1e29f64ULL},
               {"envelope", tables[2], 16384, 0xaaea6a8e485f4015ULL},
               {"samples", frame[0], 32768, 0x41113a36fd8f4202ULL},
               {"drawing", frame[1], 64000, 0x9b90369abff0bff8ULL}};
  for (const auto &part : expected) {
    const auto data = FileRead(
        CaptureGuestFile(test.vm, test.dir / (std::string(part.name) + ".bin"),
                         part.address, part.size));
    uint64_t hash = 0;
    for (auto b : data)
      hash = hash * 31 + b;
    Check(hash == part.hash,
          (std::string("Synth mismatch in ") + part.name).c_str());
  }
  const auto times = ReadPhysical<3>(test.vm, frame[2]);
  std::cout << "Synth frame us " << times[0] << " " << times[1] << " "
            << times[2] << std::endl;
  test.cmd(R"(DCDel(sy_dc);"        Synth done %d\n",6*7;)");
  test.wait_text("Synth done 42");
}

static void VerifySupplementalHDCompile(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(360s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  constexpr const char *checks[]{
    "DFT_CACHE_LINE_WIDTH==128&&sizeof(CSema)==128",
    "SEMA_DEBUG==0&&SEMA_RECORD_MACRO==1",
    "SEMA_SYS_TIMER==2&&SEMA_SYS_DATE==3",
    "SEMA_DBG_MODE==4&&SEMA_SND==5",
    "SEMA_HEAPLOG_ACTIVE==6&&SEMA_HEAPLOG_LOCK==7",
    "SEMA_REFRESH_IN_PROGRESS==8&&SEMA_FLUSH_VGA_IMAGE==9",
    "SEMA_SINGLE_USER==10&&SEMA_DSK_CACHE==11",
    "SEMA_FAR_CALL32==12&&SEMA_DEV_MEM==13",
    "SEMA_VGA==14&&SEMA_UPDATE_WIN_Z_BUF==15",
    "SEMA_TT==16&&SEMA_MUTE==17",
    "SEMA_JUST_PUMP_MSGS==18&&SEMA_TMBEAT==19",
    "SEMA_FIX==20&&SEMA_SEMAS_NUM==21"};
  for (size_t i=0;i<std::size(checks);i++) {
    const auto marker="Sema"+std::to_string(i)+" ";
    test.cmd("\""+marker+"%d\\n\","+checks[i]+";");
    test.wait_text(marker+"1");
  }
  LoadHDAudio(test, "Sup1HDAudio/HDCfg.HC");
  test.snapshot("hd-compile");
  test.cmd("DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/HDGraphProbe.HC"), true, true, true);
  const auto [graph, colors, clean] =
      test.addresses("HDGRAPH ", {4608, 8, 8}, 800);
  const auto data = FileRead(
      CaptureGuestFile(test.vm, test.dir / "hd-graph.bin", graph, 4608));
  Check(ReadPhysical<1>(test.vm, colors)[0] == 0x274,
        "HD configuration mixer or selector spring has the wrong color");
  Check(ReadPhysical<1>(test.vm, clean)[0] == 1,
        "HD configuration left a solver on the task queue");
  constexpr uint64_t expected[]{
      0xdc14ca71ee646f92ULL, 0x4a591e51f4581f30ULL, 0x97b0f9cbf23051d8ULL,
      0xebbd6da2a9d2b2fdULL, 0xf0a8c98607eaad50ULL, 0x16915881963a9f9eULL,
      0x29d11ee2df2caba2ULL, 0xddc65b68c864b908ULL, 0xa101f9a009ef4e9cULL,
      0x6c572a4bbb9a14f2ULL, 0x564889e5ace3c190ULL, 0x83615f0f10bef9c3ULL};
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < 384; j++)
      hash = hash * 31 + data[384 * i + j];
    Check(hash == expected[i],
          ("HD configuration graph differs at step " + std::to_string(i))
              .c_str());
  }
  std::cout << "Supplemental HD Audio sources, semaphores and 12 graph steps "
               "passed\n";
}

static void VerifySupplementalPointRecords(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  constexpr auto path="Sup1CodeScraps/Circuit.HC";
  const auto source=fs::absolute(fs::path("Home/Supplemental")/path);
  const auto dst=test.reference ? "B:/Circuit.HC" :
      "T:/Home/Supplemental/"+std::string(path)+".Z";
  if (test.reference) {
    test.cmd("CBlkDev *prbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.cmd("prbd->max_blk=511;BlkDevAdd(prbd,,0,1);");
    test.cmd("DocClear(,1);");
    test.upload(source,false,false);
    test.cmd("\"        Circuit source %d DONE\\n\",!!FileWrite(\""+dst+"\",cgprobe,"+
             std::to_string(fs::file_size(source))+");Free(cgprobe);");
    test.wait_text("Circuit source 1 DONE");
  }
  test.cmd("DocClear(,1);\"        Circuit compile %d DONE\\n\",ExeFile(\""+dst+"\",CCF_JUST_LOAD);");
  test.wait_text("Circuit compile 1 DONE");
  test.cmd("CD2I64 pri;CD2 prf;pri.x=-7;pri.y=13;prf.x=1.25;prf.y=-2.5;");
  test.cmd("DocClear(,1);\"        Points %d DONE\\n\",sizeof(CD2I64)==16&&sizeof(CD2)==16&&offset(CD2I64.y)==8&&offset(CD2.y)==8&&pri.x==-7&&pri.y==13&&prf.x==1.25&&prf.y==-2.5;");
  test.wait_text("Points 1 DONE");
  test.snapshot("point-records");
  std::cout<<"Original Circuit.HC compile and point record checks passed\n";
}

static void VerifySupplementalSpriteConversion(CCharacterGraphicsTest &test,const fs::path &media)
{
  test.vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  const auto root=test.reference ? "T:/" : "T:/Home/Supplemental/";
  if (test.reference) {
    const char *media_dir=std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media_dir,"Missing supplemental reference media directory");
    ChangeDVD(test.vm,fs::path(media_dir)/"TOS_Supplemental1.ISO.C");
    test.cmd("DskChg('T');");
  }
  const auto path = std::string(root) + "Sup1Utils/CvtSprite300.HC.Z";
  test.cmd("I64 cvt_len;U8 *cvt_buf=FileRead(\"" + path + "\",&cvt_len);");
  test.cmd(
      R"(DocClear(,1);"        CONVERTSRC %X %X %X\n",cvt_buf,&cvt_len,&cvt_buf;)");
  const auto source = test.addresses("CONVERTSRC ", {1, 8, 8});
  const auto bytes = ReadPhysical<1>(test.vm, source[1])[0];
  const auto disc = FileRead("Home/Supplemental/Sup1Utils/CvtSprite300.HC");
  Check(bytes == disc.size() && test.in_memory(source[0], bytes) &&
            FileRead(CaptureGuestFile(test.vm, test.dir / "CvtSprite300.HC",
                                      source[0], bytes)) == disc,
        "The supplemental sprite converter differs from disc one");
  test.cmd("Free(cvt_buf);");
  test.cmd("DocClear(,1);\"        Sprite source %d DONE\\n\",ExeFile(\"" +
           path + "\",CCF_JUST_LOAD);");
  test.wait_text("Sprite source 1 DONE");
  if (test.reference) {
    ChangeDVD(test.vm,media);
    test.cmd("DskChg('T');");
    test.upload(fs::absolute("Linux/Fixtures/SupplementalSpriteProbe.HC"),true);
  } else
    test.cmd(R"(DocClear(,1);ExeFile("T:/Linux/Fixtures/SupplementalSpriteProbe.HC");)");
  test.wait_text("Sprite conversion 1 DONE");
  test.snapshot("sprite-conversion");
  std::cout<<"Original CvtSprite300.HC converted three packed sprite elements\n";

  test.cmd("DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/SpriteConvertProbe.HC"), true, true,
              true);
  test.cmd("    ConvertRecords;");
  const auto [before, after, count] =
      test.addresses("CONVERTDATA ", {4096, 4096, 128}, 1500);
  auto expected = FileRead(
      CaptureGuestFile(test.vm, test.dir / "original.bin", before, 4096));
  const auto converted = FileRead(
      CaptureGuestFile(test.vm, test.dir / "converted.bin", after, 4096));
  const auto counts = ReadPhysical<16>(test.vm, count);
  for (unsigned i = 0; i < 16; i++) {
    // The converter advances by the old bitmap size before swapping fields.
    const size_t bitmap = i * 256 + 2;
    const size_t ellipse = bitmap + 17 + ((i + 16) & ~7U) * (2 + i % 3);
    const size_t polygon = ellipse + 25 + 9 + 6;
    uint64_t changed = 0;
    for (auto pos : {bitmap, ellipse, polygon}) {
      if (expected[pos] & SPF_SEL)
        continue;
      auto first = expected.begin() + pos + 1;
      std::swap_ranges(first, first + 8, first + 8);
      changed++;
    }
    Check(counts[i] == changed, "Wrong number of converted sprite records");
  }
  Check(expected == converted, "Sprite conversion changed other record bytes");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Converted 16 streams with selected and unselected records\n";
}

static void VerifySupplementalProcessorDefines(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  // Kernel/KernelA.HH, Processor: interrupt vectors and RFLAGS bit positions.
  constexpr const char *checks[]{
    "I_DIV_ZERO==0&&I_SINGLE_STEP==1&&I_NMI==2&&I_BPT==3&&I_PAGE_FAULT==14",
    "I_TIMER==32&&I_MP_CRASH==48&&I_WAKE==49&&I_DBG==50&&I_USER==64",
    "RFLAGf_CARRY==0&&RFLAGf_PARITY==2&&RFLAGf_AUX_CARRY==4&&RFLAGf_ZERO==6&&RFLAGf_SIGN==7",
    "RFLAGf_TRAP==8&&RFLAGf_INT==9&&RFLAGf_DIR==10&&RFLAGf_OVERFLOW==11",
    "RFLAGf_IOPL0==12&&RFLAGf_IOPL1==13&&RFLAGf_NESTED_TASK==14&&RFLAGf_RESUME==16",
    "RFLAGf_V8086==17&&RFLAGf_ALIGN_CHECK==18&&RFLAGf_VINT==19&&RFLAGf_VINT_PENDING==20&&RFLAGf_ID==21",
    "RFLAGG_START==0&&RFLAGG_NORMAL==512"};
  for (size_t i=0;i<std::size(checks);i++) {
    const auto marker="PD"+std::to_string(i)+" ";
    test.cmd("DocClear(,1);\"        "+marker+"%d DONE\\n\","+checks[i]+";");
    test.wait_text(marker+"1 DONE");
  }
  constexpr auto path="Sup1CodeScraps/Mem/PageTableEntries.HC";
  const auto source=fs::absolute(fs::path("Home/Supplemental")/path);
  const auto dst=test.reference ? "B:/PageTableEntries.HC" :
      "T:/Home/Supplemental/"+std::string(path)+".Z";
  if (test.reference) {
    test.cmd("CBlkDev *pdbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.cmd("pdbd->max_blk=511;BlkDevAdd(pdbd,,0,1);");
    test.cmd("DocClear(,1);");
    test.upload(source,false,false);
    test.cmd("\"        Page source %d DONE\\n\",!!FileWrite(\""+dst+"\",cgprobe,"+
             std::to_string(fs::file_size(source))+");Free(cgprobe);");
    test.wait_text("Page source 1 DONE");
  }
  // Compile the original interrupt handler without triggering the page fault demo.
  test.cmd("DocClear(,1);\"        Page compile %d DONE\\n\",ExeFile(\""+dst+"\",CCF_JUST_LOAD);");
  test.wait_text("Page compile 1 DONE");
  test.snapshot("page-table-compile");
  std::cout<<"Processor defines and original PageTableEntries.HC compile passed\n";
}

static void VerifySupplementalRuntime(CCharacterGraphicsTest &test,const fs::path &boot_media)
{
  test.vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  const std::string root=test.reference ? "B:/" : "T:/Home/Supplemental/";
  constexpr const char *paths[]{"Sup1Utils/DblSpaceScan.HC", "Sup1Utils/Reindent.HC",
      "Sup1Utils/SortHeaders.HC", "Sup1Utils/CvtCmp.HC", "Sup1Utils/FileRaw.HC",
      "Sup1Hymns/age.HC", "Sup2Hymns/deemed.HC", "Sup3Hymns/allowed.HC",
      "Sup1Utils/CvtSong500.HC"};
  {
    test.cmd("CBlkDev *srbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.cmd("srbd->max_blk=511;BlkDevAdd(srbd,,0,1);");
    for (auto folder:{"Sup1Utils","Sup1Hymns","Sup2Hymns","Sup3Hymns"})
      test.enter_setup("DirMk(\"B:/"+std::string(folder)+"\");");
    const char *media_dir=test.reference?std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA"):nullptr;
    if (media_dir) {
      test.enter_setup("Drv('B');");
      for (int disc=1;disc<=3;disc++) {
        ChangeDVD(test.vm,fs::path(media_dir)/("TOS_Supplemental"+std::to_string(disc)+".ISO.C"));
        test.cmd("DskChg('T');\"        DVD %d DONE\\n\","+std::to_string(disc)+";");
        test.wait_text("DVD "+std::to_string(disc)+" DONE");
        for (size_t i=0;i<std::size(paths);i++) {
          const auto path=paths[i];
          if (path[3]!='0'+disc) continue;
          const auto marker="SC"+std::to_string(i)+" ";
          test.cmd("DocClear(,1);\"        "+marker+"%d DONE\\n\",Copy(\"T:/"+std::string(path)+".Z\",\"B:/"+path+".Z\");");
          test.wait_text(marker+"1 DONE");
        }
      }
      ChangeDVD(test.vm,boot_media);
      test.cmd("DskChg('T');\"        DVD %d DONE\\n\",4;");
      test.wait_text("DVD 4 DONE");
    } else for (size_t i=0;i<std::size(paths);i++) {
      const auto path=paths[i];
      const auto marker="SC"+std::to_string(i)+" ";
      const auto source=fs::absolute(fs::path("Home/Supplemental")/path);
      if (!test.reference) {
        if (std::string_view(path).find("Hymns/")!=std::string_view::npos) {
          test.cmd("DocClear(,1);\"        "+marker+"%d DONE\\n\",Copy(\""+root+path+".Z\",\"B:/"+path+".Z\");");
          test.wait_text(marker+"1 DONE");
        }
        continue;
      }
      test.cmd("DocClear(,1);");
      test.upload(source,false,false);
      test.cmd("\"        "+marker+"%d DONE\\n\",!!FileWrite(\""+root+path+".Z\",cgprobe,"+
               std::to_string(fs::file_size(source))+");Free(cgprobe);");
      test.wait_text(marker+"1 DONE");
    }
  }
  for (size_t i=0;i<std::size(paths);i++) {
    if (i==4) continue; // CvtCmp includes FileRaw itself.
    if (i==3) {
      test.cmd("DocClear(,1);\"        Cvt directory %d DONE\\n\",Cd(\""+root+"Sup1Utils\");");
      test.wait_text("Cvt directory 1 DONE");
    }
    const auto marker="        SR"+std::to_string(i)+" ";
    test.cmd("DocClear(,1);\""+marker+"%d DONE\\n\",ExeFile(\""+root+paths[i]+".Z\""+(i==3 ? "" : ",CCF_JUST_LOAD")+");");
    test.wait_text(marker.substr(8)+"1 DONE");
  }
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalCvtCmpProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("T:/Linux/Fixtures/SupplementalCvtCmpProbe.HC");)");
  test.wait_text("CVTRUNTIME 3F DONE");
  test.snapshot("cvt-cmp");
  std::cout<<"Original CvtCmp converted both legacy headers and preserved payload bytes\n";
  for (size_t i=5;i<=7;i++) {
    const auto marker="        DS"+std::to_string(i)+" ";
    test.cmd("DocClear(,1);\""+marker+"%d DONE\\n\",DblSpaceScan(\""+root+paths[i]+".Z\");");
    constexpr int scan_counts[]{10,19,0};
    test.wait_text(marker.substr(8)+std::to_string(scan_counts[i-5])+" DONE");
    test.cmd("CDoc *sr_doc=DocRead(\""+root+paths[i]+".Z\");");
    const auto cvt="        CT"+std::to_string(i)+" ";
    test.cmd("DocClear(,1);\""+cvt+"%d DONE\\n\",CvtSong500Doc(sr_doc);DocDel(sr_doc);");
    constexpr int cvt_counts[]{4,8,10};
    test.wait_text(cvt.substr(8)+std::to_string(cvt_counts[i-5])+" DONE");
    test.cmd("DocClear(,1);\"        CW"+std::to_string(i)+" %d DONE\\n\",CvtSong500(\"B:/"+paths[i]+".Z\");");
    test.wait_text("CW"+std::to_string(i)+" "+std::to_string(cvt_counts[i-5])+" DONE");
    const auto path=std::string("B:/")+paths[i]+".Z";
    test.cmd("I64 sr_len;U8 *sr_buf=FileRead(\""+path+"\",&sr_len);");
    const auto hash_marker="HASH"+std::to_string(i)+" ";
    test.cmd("U64 sr_hash=0;I64 sr_j;for(sr_j=0;sr_j<sr_len;sr_j++) sr_hash=sr_hash*31+sr_buf[sr_j];\"        "+hash_marker+"%d %X DONE\\n\",sr_len,sr_hash;");
    constexpr const char *fingerprints[]{"1691 FC865B3DC0754DDA", "8149 CA1E20D0DA63136A", "909 6DFF3BD7FD01A072"};
    test.wait_text(hash_marker+fingerprints[i-5]+" DONE");
    auto upper=path;
    for (size_t j=upper.find_last_of('/')+1;j<upper.size();j++)
      if (upper[j]>='a' && upper[j]<='z') upper[j]+='A'-'a';
    test.cmd("DocClear(,1);UnzipCmp270(\""+path+"\");");
    test.cmd("I64 sr_newlen;U8 *sr_new=FileRead(\""+upper+"\",&sr_newlen);");
    const auto move_marker="MOVE"+std::to_string(i)+" ";
    test.cmd("\"        "+move_marker+"%d DONE\\n\",sr_new&&sr_len==sr_newlen&&!MemCmp(sr_new,sr_buf,sr_len)&&!FileFind(\""+path+"\");Free(sr_new);Free(sr_buf);");
    test.wait_text(move_marker+"1 DONE");
  }
  std::cout<<"Supplemental utilities and three hymn files passed conversion and rename checks\n";
}

static void VerifySupplementalCyrillicFont(CCharacterGraphicsTest &test,const fs::path &boot_media)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *fontbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("fontbd->max_blk=4095;BlkDevAdd(fontbd,,0,1);");
  if (test.reference) {
    const char *media_dir=std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media_dir,"Missing supplemental reference media directory");
    ChangeDVD(test.vm,fs::path(media_dir)/"TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');");
  }
  const std::string root=test.reference ? "T:/" : "T:/Home/Supplemental/";
  test.cmd("DocClear(,1);\"        FONT COPY %d DONE\\n\",Copy(\""+root+
           "Sup1Utils/CyrillicFont.HC.Z\",\"B:/CyrillicFont.HC.Z\");");
  test.wait_text("FONT COPY 1 DONE");
  if (test.reference) {
    ChangeDVD(test.vm,boot_media);
    test.enter_setup("DskChg('T');");
  }
  test.enter_setup("Drv('B');");
  test.wait_text("B:/>");
  test.cmd("I64 font_len;U8 *font_buf;");
  const auto capture=[&](const char *name,const char *marker) {
    test.cmd("font_buf=FileRead(\"B:/"+std::string(name)+"\",&font_len);");
    test.cmd(std::string("\"")+marker+R"(%X %X %X\n",font_buf,&font_len,&font_buf;)");
    const auto fields=test.addresses(marker,{1,8,8});
    const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
    Check(size && size<=256*1024 && test.in_memory(fields[0],size),
          "Invalid CyrillicFont file extent");
    const auto data=FileRead(CaptureGuestFile(test.vm,test.dir/name,fields[0],size));
    test.cmd("Free(font_buf);");
    return data;
  };
  Check(capture("CyrillicFont.HC.Z","FONT SRC ")==
        FileRead("Home/Supplemental/Sup1Utils/CyrillicFont.HC"),
        "CyrillicFont source differs from original");
  // The original program waits for a key after each of its two bitmap views.
  test.cmd(R"("FONT TASK %X %X %X\n",&Fs->task_flags,Fs,&Fs->task_flags;)");
  const auto flags=test.addresses("FONT TASK ",{4,1,4})[0];
  test.cmd(R"(DocClear(,1);"        FONT EXEC %d DONE\n",ExeFile("B:/CyrillicFont.HC.Z");)");
  for (int view=0;view<2;view++) {
    test.wait([&](const auto &) {
      const auto state=ReadPhysical<1>(test.vm,flags,'w')[0];
      return (state&(TASKF_IDLE|TASKF_CMD_LINE_PMT))==TASKF_IDLE;
    },"CyrillicFont did not wait for a key",900);
    test.key("spc");
  }
  test.wait([&](const auto &cells) {
    return test.visible(cells).find("FONT EXEC 1 DONE")!=std::string::npos;
  },"CyrillicFont did not finish",900);
  const auto data=capture("CyrillicFont.DD","FONT OUT ");
  uint64_t hash=0;
  for (auto b:data) hash=hash*31+b;
  std::cout<<"Original CyrillicFont generated "<<data.size()<<" bytes, "
           <<std::uppercase<<std::hex<<hash<<std::dec<<'\n';
  Check(data.size()==2209 && hash==0x78C169672F1909B7,
        "CyrillicFont generated different glyph definitions");
  test.snapshot("cyrillic-font");
  test.upload(fs::absolute("Linux/Fixtures/CyrillicRasterProbe.HC"), true, true,
              true);
  const auto [body, count, restored] =
      test.addresses("CYRASTER ", {192 * 96, 8, 8});
  Check(ReadPhysical<1>(test.vm, count)[0] == 96 &&
            ReadPhysical<1>(test.vm, restored)[0] == 1,
        "Cyrillic font draw count or font restoration failed");
  std::vector<uint8_t> expected(192 * 96, 15);
  for (unsigned i = 0; i < 96; i++) {
    const auto *line = reinterpret_cast<const char *>(data.data() + i * 23);
    const auto glyph = std::stoull(std::string(line, 18), nullptr, 16);
    Check(data[i * 23 + 21] == 0xA0 + i, "Unexpected Cyrillic character order");
    const auto left = i % 12 * 16 + (i & 7), top = i / 12 * 12 + 2;
    for (unsigned b = 0; b < 64; b++)
      if ((glyph >> b) & 1)
        expected[(top + b / 8) * 192 + left + b % 8] = 1;
  }
  const auto pixels = FileRead(CaptureGuestFile(
      test.vm, test.dir / "cyrillic.raw", body, expected.size()));
  Check(pixels == expected,
        "Cyrillic raster differs from the generated glyphs");
  test.cmd("DCDel(cy_dc);");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}

static void VerifySupplementalMovieBMP(CCharacterGraphicsTest &test,const fs::path &boot_media)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *mbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("mbd->max_blk=4095;BlkDevAdd(mbd,,0,1);");
  if (test.reference) {
    const char *media_dir=std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media_dir,"Missing supplemental reference media directory");
    ChangeDVD(test.vm,fs::path(media_dir)/"TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');");
  }
  const std::string root=test.reference ? "T:/" : "T:/Home/Supplemental/";
  test.cmd("DocClear(,1);\"        MOVIE COPY %d DONE\\n\",Copy(\""+root+
           "Sup1Utils/FileBMP.HC.Z\",\"B:/FileBMP.HC.Z\");");
  test.wait_text("MOVIE COPY 1 DONE");
  if (test.reference) {
    ChangeDVD(test.vm,boot_media);
    test.enter_setup("DskChg('T');");
  }
  test.enter_setup("Drv('B');");
  test.wait_text("B:/>");
  test.cmd("I64 movie_len;U8 *movie_buf=FileRead(\"B:/FileBMP.HC.Z\",&movie_len);");
  test.cmd(R"("MOVIE SRC %X %X %X\n",movie_buf,&movie_len,&movie_buf;)");
  const auto fields=test.addresses("MOVIE SRC ",{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
  Check(size && size<=65536 && test.in_memory(fields[0],size),
        "Invalid supplemental FileBMP source extent");
  Check(FileRead(CaptureGuestFile(test.vm,test.dir/"FileBMP.HC",fields[0],size))==
        FileRead("Home/Supplemental/Sup1Utils/FileBMP.HC"),
        "Supplemental FileBMP source differs");
  test.cmd("Free(movie_buf);");
  test.cmd(R"(DocClear(,1);"        MOVIE COMPILE %d DONE\n",ExeFile("B:/FileBMP.HC.Z",CCF_JUST_LOAD);)");
  test.wait_text("MOVIE COMPILE 1 DONE");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalFileBMPProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("T:/Linux/Fixtures/SupplementalFileBMPProbe.HC");)");
  test.wait([&](const auto &cells) {
    return test.visible(cells).find("MOVIE RESULT 3 1 1 1 1 DONE")!=std::string::npos;
  },"Supplemental FileBMP frame count, composite or deletion differs",900);
  test.snapshot("supplemental-movie-bmp");
  std::cout<<"Original supplemental FileBMP generated three frames from filename timestamps\n";
  VerifyBitmapMovie(test);
}

static void VerifySupplementalEditing(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *sebd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("sebd->max_blk=511;BlkDevAdd(sebd,,0,1);");
  const auto source=fs::absolute("Home/Supplemental/Sup1Utils/SortHeaders.HC");
  const std::string dest=test.reference ? "B:/SortHeaders.HC" :
    "T:/Home/Supplemental/Sup1Utils/SortHeaders.HC.Z";
  if (test.reference) {
    test.cmd("DocClear(,1);");
    test.upload(source,false,false);
    test.cmd("\"        SE COPY %d DONE\\n\",!!FileWrite(\""+dest+"\",cgprobe,"+
             std::to_string(fs::file_size(source))+");Free(cgprobe);");
    test.wait_text("SE COPY 1 DONE");
  }
  test.cmd("DocClear(,1);\"        SE LOAD %d DONE\\n\",ExeFile(\""+dest+"\",CCF_JUST_LOAD);");
  test.wait_text("SE LOAD 1 DONE");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalEditingProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("T:/Linux/Fixtures/SupplementalEditingProbe.HC");)");
  const auto cells=test.wait([&](const auto &cells) {
    return std::regex_search(test.visible(cells),std::regex("SE SORT [01] [0-9]+ [0-9A-F]+ DONE"));
  },"Supplemental header sort did not finish",900);
  if (test.visible(cells).find("SE SORT 1 103 CF69814E91ED21A DONE")==std::string::npos)
    throw std::runtime_error("Original SortHeader produced different bytes\n"+test.visible(cells));
  std::cout<<"Original SortHeader sorted both sections and declarations (103 bytes, CF69814E91ED21A)\n";
}

static void VerifySupplementalReindent(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *ribd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("ribd->max_blk=511;BlkDevAdd(ribd,,0,1);");
  const auto source=fs::absolute("Home/Supplemental/Sup1Utils/Reindent.HC");
  const std::string dest=test.reference ? "B:/Reindent.HC" :
      "T:/Home/Supplemental/Sup1Utils/Reindent.HC.Z";
  if (test.reference) {
    test.cmd("DocClear(,1);");
    test.upload(source,false,false);
    test.cmd("\"        RI COPY %d DONE\\n\",!!FileWrite(\""+dest+"\",cgprobe,"+
             std::to_string(fs::file_size(source))+");Free(cgprobe);");
    test.wait_text("RI COPY 1 DONE");
  }
  test.cmd("DocClear(,1);\"        RI LOAD %d DONE\\n\",ExeFile(\""+dest+"\",CCF_JUST_LOAD);");
  test.wait_text("RI LOAD 1 DONE");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalReindentProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("T:/Linux/Fixtures/SupplementalReindentProbe.HC");)");
  test.wait_text("RI 229 B1143E1D3AE47D08 DONE");
  test.wait_text("RIB 1 13 78 58 DONE");
  std::cout<<"Original Reindent saved 229 bytes (B1143E1D3AE47D08) with reference servant bounds\n";
  test.snapshot("reindent");
}

static void VerifySupplementalKeyHelp(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalKeyHelpProbe.HC"),true);
  else
    test.cmd(R"(ExeFile("T:/Linux/Fixtures/SupplementalKeyHelpProbe.HC");)");
  test.wait_text("KH 15 DONE");
  const auto source=fs::absolute("Home/Supplemental/Sup1Utils/PressKeyHelp.HC");
  if (test.reference)
    test.upload(source,true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("T:/Home/Supplemental/Sup1Utils/PressKeyHelp.HC.Z");)");
  test.wait_text("Press keys to show hndlr code.");
  test.key("ctrl-b");
  const auto command=test.reference ? "KeyDescSet(\"Cmd /Toggle Border\")" :
    "DocKeyCommandCpp(int64_t ch";
  test.wait_text(command);
  test.snapshot("key-help-command");
  test.key("shift-esc");
  test.wait([&](const auto &cells) {
    return test.visible(cells).find(command)==std::string::npos;
  },"Command source editor did not close");
  test.key("ctrl-u");
  // GCC and Clang can map the same native handler entry to different
  // lines in this translation unit because of inlining.
  const auto format_open=[&](const auto &cells) {
    const auto screen=test.visible(cells);
    if (test.reference)
      return screen.find("KeyDescSet(\"Dol /Underline On\")")!=std::string::npos;
    return screen.find("DocPutKeyCpp(CDoc *doc")!=std::string::npos ||
           screen.find("static bool DocFormatKey(CDoc &doc")!=std::string::npos;
  };
  test.wait(format_open,"Formatting handler source did not open");
  test.snapshot("key-help-format");
  test.key("shift-esc");
  test.wait([&](const auto &cells) {
    return !format_open(cells);
  },"Formatting source editor did not close");
  test.key("shift-esc");
  test.cmd(R"("        KH EXIT DONE\n";)");
  test.wait_text("KH EXIT DONE");
  std::cout<<"Original PressKeyHelp opens command and formatting handler sources\n";
}
