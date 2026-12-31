#pragma once
#include "TestBitmapMovie.hpp"

static void ChangeDVD(CMonitor &vm,const fs::path &media);

static void UploadSupplementalSource(CCharacterGraphicsTest &test,
                                     const fs::path &source,std::string path={})
{
  if (path.empty())
    path=source.filename().string();
  test.cmd("DocClear(,1);");
  test.upload(source, false, false);
  test.cmd("\"        HD source %d DONE\\n\",!!FileWrite(\"B:/" +
           path + "\",cgprobe," +
           std::to_string(fs::file_size(source)) + ");Free(cgprobe);");
  test.wait_text("HD source 1 DONE");
}

static void LoadAdamWaveforms(CCharacterGraphicsTest &test)
{
  test.cmd(R"(AdamFile("B:/SndWaveRef.HC");)");
  test.cmd(R"("        HD waveform %d DONE\n",!!HashFind("SndWaveCtrlNew",adam_task->hash_table,HTT_FUN);)");
  test.wait_text("HD waveform 1 DONE");
}

static void LoadReferenceWaveforms(CCharacterGraphicsTest &test,bool adam=false)
{
  // Stock ASnd.HC lacks the split waveform library's class and routines.
  test.cmd("CBlkDev *hdbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("hdbd->max_blk=4095;BlkDevAdd(hdbd,,0,1);");
  UploadSupplementalSource(
      test, fs::absolute("Home/Supplemental/Sup1Snd/SndMath.HC"));
  UploadSupplementalSource(test, fs::absolute("Linux/Fixtures/SndWaveRef.HC"));
  if (adam)
    return LoadAdamWaveforms(test);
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

static void StageHDInstaller(CCharacterGraphicsTest &test,const fs::path &boot_media)
{
  if (const char *media=std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA")) {
    test.setup_ram_disk("hdbd",'B',4095);
    UploadSupplementalSource(test,fs::absolute("Linux/Fixtures/SndWaveRef.HC"));
    test.enter_setup("Drv('B');");
    ChangeDVD(test.vm,fs::path(media)/"TOS_Supplemental1.ISO.C");
    test.cmd("DskChg('T');HDFromDisc;");
    test.wait_text("HD copied 13 DONE",1200);
    ChangeDVD(test.vm,boot_media);
    test.cmd("DskChg('T');Cd(\"T:/Home\");");
    return LoadAdamWaveforms(test);
  }

  // The reference DVD alone has no supplemental files. Transfer the
  // installed originals, with the same paths and compression as disc 1.
  test.vm.ResetDeadline(720s);
  LoadReferenceWaveforms(test,true);
  test.enter_setup("HDDirs;");
  auto copy=[&](const std::string &name) {
    const auto path="Home/Supplemental/"+name+".HC";
    UploadSupplementalSource(test,fs::absolute(path),path+".Z");
  };
  for (const auto *name:{"Sup1CodeScraps/Mem/Mem2Meg","Sup1HDAudio/HDAudio",
                         "Sup1HDAudio/HDInstall","Sup1HDAudio/HDCfg"})
    copy(name);
  for (const auto *name:{"BeatFreq","Chords","Echo","Guitar","PolyPhonic",
                         "Record","SndScope","Synth"})
    copy("Sup1HDAudio/Examples/"+std::string(name));
}

static void VerifySupplementalHDCompile(CCharacterGraphicsTest &test,const fs::path &boot_media)
{
  test.vm.ResetDeadline(360s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/HDInstallAudioProbe.HC"),true,true,true);
  if (test.reference)
    StageHDInstaller(test,boot_media);
  test.cmd(test.reference?"HDInstallAudioProbe('B');":"HDInstallAudioProbe('T');");
  const auto screen=test.visible(test.wait_text("HD install ",1200));
  if (screen.find("HD install FF DONE")==screen.npos)
    throw std::runtime_error("Wrong HD installer result\n"+screen);
  std::cout<<"HD installer loaded the driver in Adam and scanned in the caller\n";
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
  if (!test.reference)
    test.setup_ram_disk("hd_save_bd",'B',511);
  test.upload(fs::absolute("Linux/Fixtures/HDConfigLinkProbe.HC"),true,true,true);
  const auto saved=test.visible(test.wait_text(" DONE"));
  const auto marker=test.reference?"HD config link 3 DONE":"HD config link F DONE";
  if (saved.find(marker)==saved.npos)
    throw std::runtime_error("Wrong generated HD configuration link\n"+saved);
  std::cout<<marker<<'\n';
  test.cmd("DocClear(,1);");
  test.cmd(test.reference?"HDExamplesProbe('B');":"HDExamplesProbe('T');");
  const auto examples=test.visible(test.wait_text("HD examples ",1200));
  if (examples.find("HD examples FF DONE")==examples.npos)
    throw std::runtime_error("Wrong HD example results\n"+examples);
  std::cout<<"Seven HD examples loaded and Record.HC reported its duplicate filename\n";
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
  test.cmd("I64 supplemental_circuit_result=0;");
  test.upload(fs::absolute("Linux/Fixtures/CircuitLayout.HC"),true,true,true);
  test.wait_text("Circuit layout FFF DONE",600);
  test.snapshot("circuit-layout");
  std::cout<<"Original Circuit.HC point records, layout and connections passed\n";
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

struct CHymnDisc
{
  size_t count;
  uint64_t hash;
  const char *sample;
  uint64_t spaces, edits, size, fingerprint;
};

static constexpr CHymnDisc hymn_discs[]{
    {120, 0xA3C9ECD4C011870E, "age.HC.Z", 10, 4, 1691, 0xFC865B3DC0754DDA},
    {50, 0x6CB9535758E11727, "deemed.HC.Z", 19, 8, 8149, 0xCA1E20D0DA63136A},
    {2, 0x18BEA6A2C3D34409, "allowed.HC.Z", 0, 10, 909, 0x6DFF3BD7FD01A072}};

static void CopyConversionFolder(CCharacterGraphicsTest &test,
                                 const std::string &root,
                                 const std::string &folder, size_t count)
{
  test.cmd("DocClear(,1);\"        Copied " + folder +
           " %d DONE\\n\",CopyTree(\"" + root + folder + "\",\"B:/" + folder +
           "\");");
  // CopyTree2 starts the count at one for the directory.
  test.wait_text("Copied " + folder + " " + std::to_string(count + 1) +
                 " DONE");
}

static void StageConversionFiles(CCharacterGraphicsTest &test,
                                 const fs::path &boot_media,
                                 const char *media_dir)
{
  if (test.reference)
    test.enter_setup("Drv('B');");
  for (size_t i = 0; i < std::size(hymn_discs); i++) {
    const auto disc = std::to_string(i + 1);
    if (test.reference) {
      ChangeDVD(test.vm,
                fs::path(media_dir) / ("TOS_Supplemental" + disc + ".ISO.C"));
      test.cmd("DskChg('T');\"        DVD %d DONE\\n\"," + disc + ";");
      test.wait_text("DVD " + disc + " DONE");
      if (!i)
        CopyConversionFolder(test, "T:/", "Sup1Utils", 12);
    }
    CopyConversionFolder(test, test.reference ? "T:/" : "T:/Home/Supplemental/",
                         "Sup" + disc + "Hymns", hymn_discs[i].count);
  }
  if (test.reference) {
    ChangeDVD(test.vm, boot_media);
    test.cmd("DskChg('T');\"        DVD %d DONE\\n\",4;");
    test.wait_text("DVD 4 DONE");
  }
}

static void CheckConvertedHymns(CCharacterGraphicsTest &test,
                                const std::string &root, bool full_disc)
{
  test.vm.ResetDeadline(180s);
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalHymnCheck.HC"), true);
  else
    test.cmd(
        R"(DocClear(,1);ExeFile("T:/Linux/Fixtures/SupplementalHymnCheck.HC");)");
  test.wait_text("Hymn check ready");

  // CHymnCheck contains a 32-byte name followed by six 64-bit fields.
  constexpr size_t scan = 32, changes = 40, written = 48, length = 56,
                   hash_offset = 64, renamed = 72, stride = 80;
  for (size_t i = 0; i < std::size(hymn_discs); i++) {
    const auto &stock = hymn_discs[i];
    const auto disc = std::to_string(i + 1);
    test.cmd("CheckHymnDisc(" + disc + ",\"" + root + "\");");
    const auto [records, count, width] =
        test.addresses("HYMN" + disc + " ", {128 * stride, 8, 8}, 1800);
    const auto n = ReadPhysical<1>(test.vm, count)[0];
    Check(ReadPhysical<1>(test.vm, width)[0] == stride,
          "Wrong hymn record size");
    Check(n == (full_disc ? stock.count : 1), "Wrong converted hymn count");
    const auto data = FileRead(
        CaptureGuestFile(test.vm, test.dir / ("converted-" + disc + ".bin"),
                         records, n * stride));
    std::map<std::string, size_t> songs;
    for (size_t off = 0; off < data.size(); off += stride) {
      const auto start = data.begin() + off;
      const auto end = std::find(start, start + 32, 0);
      Check(end != start && end != start + 32, "Invalid converted hymn name");
      const std::string name(start, end);
      Check(songs.emplace(name, off).second, "Duplicate converted hymn");
      if (ReadLE(data, off + changes, 8) != ReadLE(data, off + written, 8) ||
          !ReadLE(data, off + length, 8) || ReadLE(data, off + renamed, 8) != 1)
        throw std::runtime_error("Conversion or rename failed for " + name);
    }
    Check(songs.contains(stock.sample), "Missing hymn sample");
    const auto sample = songs.at(stock.sample);
    Check(ReadLE(data, sample + scan, 8) == stock.spaces &&
              ReadLE(data, sample + changes, 8) == stock.edits &&
              ReadLE(data, sample + length, 8) == stock.size &&
              ReadLE(data, sample + hash_offset, 8) == stock.fingerprint,
          "Hymn sample differs from TempleOS");

    // File enumeration order can differ between the DVD and RAM disk.
    uint64_t hash = 0;
    for (const auto &[name, off] : songs)
      for (size_t j = 0; j < stride; j++)
        hash = hash * 31 + data[off + j];
    std::cout << "Sup" << disc << "Hymns converted " << n << " hash "
              << std::hex << hash << std::dec << std::endl;
    if (full_disc)
      Check(hash == stock.hash, "Converted hymns differ from TempleOS");
  }
}

static void VerifySupplementalRuntime(CCharacterGraphicsTest &test,
                                      const fs::path &boot_media)
{
  test.vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  const char *media_dir =
      test.reference ? std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA") : nullptr;
  const std::string root = test.reference ? "B:/" : "T:/Home/Supplemental/";
  constexpr const char *paths[]{
      "Sup1Utils/DblSpaceScan.HC", "Sup1Utils/Reindent.HC",
      "Sup1Utils/SortHeaders.HC",  "Sup1Utils/CvtCmp.HC",
      "Sup1Utils/FileRaw.HC",      "Sup1Hymns/age.HC",
      "Sup2Hymns/deemed.HC",       "Sup3Hymns/allowed.HC",
      "Sup1Utils/CvtSong500.HC"};
  const bool full_disc = !test.reference || media_dir;
  {
    test.setup_ram_disk("srbd",'B',4095);
    for (auto folder : {"Sup1Utils", "Sup1Hymns", "Sup2Hymns", "Sup3Hymns"})
      test.enter_setup("DirMk(\"B:/" + std::string(folder) + "\");");
    if (full_disc)
      StageConversionFiles(test, boot_media, media_dir);
    else {
      // Without the discs the stock guest gets one sample from each directory.
      for (size_t i = 0; i < std::size(paths); i++) {
        const auto path = paths[i];
        const auto marker = "SC" + std::to_string(i) + " ";
        const auto source = fs::absolute(fs::path("Home/Supplemental") / path);
        test.cmd("DocClear(,1);");
        test.upload(source, false, false);
        test.cmd("\"        " + marker + "%d DONE\\n\",!!FileWrite(\"" + root +
                 path + ".Z\",cgprobe," +
                 std::to_string(fs::file_size(source)) + ");Free(cgprobe);");
        test.wait_text(marker + "1 DONE");
      }
    }
  }
  test.vm.ResetDeadline(180s);
  for (size_t i = 0; i < std::size(paths); i++) {
    if (i == 4)
      continue; // CvtCmp includes FileRaw itself.
    if (i == 3) {
      test.cmd("DocClear(,1);\"        Cvt directory %d DONE\\n\",Cd(\"" +
               root + "Sup1Utils\");");
      test.wait_text("Cvt directory 1 DONE");
    }
    const auto marker = "        SR" + std::to_string(i) + " ";
    test.cmd("DocClear(,1);\"" + marker + "%d DONE\\n\",ExeFile(\"" + root +
             paths[i] + ".Z\"" + (i == 3 ? "" : ",CCF_JUST_LOAD") + ");");
    test.wait_text(marker.substr(8) + "1 DONE");
  }
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SupplementalCvtCmpProbe.HC"),
                true);
  else
    test.cmd(
        R"(DocClear(,1);ExeFile("T:/Linux/Fixtures/SupplementalCvtCmpProbe.HC");)");
  test.wait_text("CVTRUNTIME 3F DONE");
  test.snapshot("cvt-cmp");
  std::cout << "Original CvtCmp converted both legacy headers and preserved "
               "payload bytes\n";
  CheckConvertedHymns(test, root, full_disc);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}

static void VerifySupplementalCyrillicFont(CCharacterGraphicsTest &test,const fs::path &boot_media)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.setup_ram_disk("fontbd",'B',4095);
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
  test.setup_ram_disk("mbd",'B',4095);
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

static void VerifySortedHeader(const fs::path &source,const fs::path &dest)
{
  const auto original=ReadText(source),sorted=ReadText(dest);
  if (!original.empty() && original==sorted)
    return;
  // SHCompareSection orders the empty leading section by address. If it
  // lands between two named sections, SortHeader omits that one separator.
  if (original.size()==sorted.size()+1) {
    const size_t pos=std::mismatch(sorted.begin(),sorted.end(),original.begin()).first-
                     sorted.begin();
    if (pos && original[pos-1]=='\n' &&
        std::string_view(original).substr(pos).starts_with("\n#help_index ") &&
        original.compare(pos+1,original.npos,sorted,pos,sorted.npos)==0) {
      std::cout<<source.filename()<<" skipped the section separator at byte "<<pos<<'\n';
      return;
    }
  }
  throw std::runtime_error("Unexpected SortHeaders output for "+source.string());
}

static void VerifySupplementalEditing(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.setup_ram_disk("sebd",'B',2047);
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
  const auto screen=test.visible(cells);
  const bool separated=screen.find("SE SORT 1 103 CF69814E91ED21A DONE")!=screen.npos;
  if (!separated && screen.find("SE SORT 0 102 FBD2D1D5D157C03E DONE")==screen.npos)
    throw std::runtime_error("Unexpected SortHeader report\n"+screen);

  // The probe's MemCmp expects the separator. Check the saved bytes in both
  // cases, including when SHCompareSection put the empty section in the middle.
  test.cmd(R"(I64 se_len;U8 *se_buf=FileRead("B:/Sort.HH",&se_len);)");
  test.cmd(R"("SE BYTES %X %X %X\n",se_buf,se_len,Fs;)");
  const auto [buf,size,owner]=test.addresses("SE BYTES ",{1,1,1});
  std::string expected="#help_index \"A\"\nextern U0 B();\nextern U0 Y();\n";
  if (separated)
    expected+='\n';
  expected+="#help_index \"Z\"\nextern I64 Apple();\nextern I64 Zebra();\n";
  Check(owner && size==expected.size() && test.in_memory(buf,size),
        "Unexpected SortHeader extent");
  const auto saved=CaptureGuestFile(test.vm,test.dir/"Sort.HH",buf,size);
  test.cmd("Free(se_buf);");
  Check(ReadText(saved)==expected,"Original SortHeader produced different bytes");
  std::cout<<"Original SortHeader sorted both sections and declarations ("<<size<<" bytes)\n";
  test.cmd("DocClear(,1);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/HeaderSortProbe.HC"),true);
  else
    test.enter_setup(R"(ExeFile("T:/Linux/Fixtures/HeaderSortProbe.HC");)");
  const auto report=test.visible(test.wait_text("SORT DONE",900));
  std::ofstream(test.dir/"header-sort.txt")<<report;
  Check(report.find("Sorting Headers...")!=std::string::npos,
        "SortHeaders did not run");
  const fs::path root="Linux/Fixtures/DocLinkSources";
  const fs::path sources[]{root/"Kernel/KernelB.HH",root/"Kernel/KernelC.HH",
      root/"Kernel/KExts.HC",root/"Compiler/CExts.HC",root/"Compiler/CompilerB.HH",
      "Adam/AExts.HC"};
  for (size_t i=0;i<std::size(sources);i++) {
    const auto [address,len,task]=test.addresses("SORT "+std::to_string(i)+" ",{1,1,1});
    Check(task && len<=65536 && test.in_memory(address,len),
          "Unexpected sorted header size");
    CaptureGuestFile(test.vm,test.dir/sources[i].filename(),address,len);
  }
  test.enter_setup("I64 si;for (si=0;si<6;si++) Free(sorted_headers[si]);");
  for (const auto &path:sources)
    VerifySortedHeader(path,test.dir/path.filename());
  std::cout<<"SortHeaders processed all six installed headers on a RAM disk\n";

  test.vm.ResetDeadline(90s);
  test.cmd("DocClear(,1);");
  if (test.reference) {
    UploadSupplementalSource(test,fs::absolute("Home/Supplemental/Sup1Utils/CmpChk.HC"));
    UploadSupplementalSource(test,fs::absolute("Home/Supplemental/Sup1Utils/PressKeyHelp.HC"));
    test.upload(fs::absolute("Linux/Fixtures/SupplementalCmpChkProbe.HC"),true);
    test.cmd(R"(CmpChkProbe("B:/CmpChk.HC","B:/PressKeyHelp.HC");DocPut->line_start_col=0;)");
  } else {
    test.cmd(R"(ExeFile("T:/Linux/Fixtures/SupplementalCmpChkProbe.HC");)");
    test.cmd(R"(Cd("T:/Home/Supplemental/Sup1Utils");)");
    // A refresh during the long Missing.HC.Z diagnostic can scroll the
    // result off the left edge. Return to column zero before reading it.
    test.cmd(R"(CmpChkProbe("CmpChk.HC.Z","PressKeyHelp.HC.Z");DocPut->line_start_col=0;)");
  }
  const auto result=test.visible(test.wait([&](const auto &cells) {
    return std::regex_search(test.visible(cells),std::regex("CmpChk [0-9A-F]+ DONE"));
  },"CmpChk did not finish",900));
  if (result.find("CmpChk FF DONE")==result.npos)
    throw std::runtime_error("Unexpected CmpChk results\n"+result);
  test.snapshot("cmpchk");
  std::cout<<"CmpChk compiled nested sources without running them and linked the bad file\n";
}

static void VerifySupplementalReindent(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.setup_ram_disk("ribd",'B',511);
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
    test.cmd(R"(DocClear(,1);ExeFile("T:/Home/Supplemental/Sup1Utils/PressKeyHelp.HC.Z");"KH return %d\n",6*7;)");
  test.wait_text("Press keys to show hndlr code.");
  test.key("ctrl-b");
  const auto command="Cmd /Toggle Border";
  test.wait_text(command);
  test.snapshot("key-help-command");
  test.key("shift-esc");
  test.wait([&](const auto &cells) {
    return test.visible(cells).find(command)==std::string::npos;
  },"Command source editor did not close");
  test.key("ctrl-u");
  const auto format_open=[&](const auto &cells) {
    return test.visible(cells).find("Dol /Underline On")!=std::string::npos;
  };
  test.wait(format_open,"Formatting handler source did not open");
  test.snapshot("key-help-format");
  test.key("shift-esc");
  test.wait([&](const auto &cells) {
    return !format_open(cells);
  },"Formatting source editor did not close");
  test.key("shift-esc");
  if (!test.reference)
    test.wait_text("KH return 42");
  test.cmd(R"("        KH EXIT DONE\n";)");
  test.wait_text("KH EXIT DONE");
  std::cout<<"Original PressKeyHelp opens command and formatting handler sources\n";
}
