#pragma once

static void VerifySupplementalAwake(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/AwakeDrawProbe.HC"), true, true,
              true);
  if (test.reference) {
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media, "Missing supplemental reference media directory");
    ChangeDVD(vm, fs::path(media) / "TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');");
  }
  const std::string root = test.reference ? "T:/" : "::/Home/Supplemental/";
  const auto path = root + "Sup1Hymns/awake.HC.Z";
  const auto expected = FileRead("Home/Supplemental/Sup1Hymns/awake.HC");
  test.cmd("I64 aw_len;U8 *aw_buf=FileRead(\"" + path + "\",&aw_len);");
  test.cmd(R"("AWSOURCE %X %X %X\n",aw_buf,&aw_len,&aw_buf;)");
  const auto fields = test.addresses("AWSOURCE ", {expected.size(), 8, 8});
  Check(ReadPhysical<1>(vm, fields[1])[0] == expected.size() &&
            FileRead(CaptureGuestFile(vm, test.dir / "awake.HC", fields[0],
                                      expected.size())) == expected,
        "Sup1Hymns/awake.HC differs from the installed source");
  test.cmd("Free(aw_buf);AwakeDraw(\"" + path + "\");");
  constexpr size_t size = 640 * 480;
  const auto [pixels, times, draw] =
      test.addresses("AWAKEDATA ", {6 * size, 48, 1}, 1600);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "awake.raw", pixels, 6 * size));
  const auto us = ReadPhysical<6>(vm, times);
  constexpr uint64_t stock[]{0x7818a8c8109d9e1dULL, 0xc667efcfe2c4712bULL,
                             0x233ccb7e0899befbULL, 0xaaa3a781c5eaa6f3ULL,
                             0x81f60e5d2235ab4aULL, 0xe6d51c514c9990dfULL};
  for (size_t frame = 0; frame < std::size(stock); frame++) {
    uint64_t hash = 0;
    for (size_t i = 0; i < size; i++)
      hash = hash * 31 + data[frame * size + i];
    std::cout << "Awake frame " << frame << " " << std::hex << hash << std::dec
              << " in us " << us[frame] << std::endl;
    Check(hash == stock[frame],
          "Sup1Hymns/awake.HC drawing differs from TempleOS");
  }
  test.cmd("Free(awake_pixels);6*7;");
  test.wait_text("ans=0x0000002A=42");
}

static void VerifyHymnInterpolation(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/HymnInterpolateProbe.HC"), true,
              true, true);
  test.cmd("I64 hi_len;U8 *hi_src;");
  constexpr size_t size = 640 * 480;
  // Sup1Hymns/worship.HC produces color and depth. Sup2Hymns/deemed.HC
  // uses a flat canvas. Each row follows the beat order in the probe.
  constexpr uint64_t stock[2][8]{
      {0x2fd374194531d1e5ULL, 0x79ac809fa4de758eULL, 0x9241855e62f4585dULL,
       0x6d566132424cf533ULL, 0xf9ece0858d54d7e9ULL, 0x0bbdca9fabaa1184ULL,
       0x8f5f9801cb38fc91ULL, 0x22d23d6b217e8010ULL},
      {0x0941324ff13147b4ULL, 0x59d01317703d8533ULL, 0x07dab1ef55fe6b90ULL,
       0xc43a30def1cb9157ULL, 0xa41ac3c3a492c8aaULL, 0x71607bdb648a9fd0ULL,
       0x76f2883506f1a741ULL, 0x0941324ff13147b4ULL}};
  for (unsigned i = 0; i < 2; i++) {
    const auto disc = std::to_string(i + 1), id = std::to_string(i);
    const std::string name = i ? "deemed" : "worship";
    const auto file = "Sup" + disc + "Hymns/" + name + ".HC";
    const auto path =
        (test.reference ? "T:/" : "::/Home/Supplemental/") + file + ".Z";
    if (test.reference) {
      const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
      Check(media, "Missing supplemental reference media directory");
      ChangeDVD(vm, fs::path(media) / ("TOS_Supplemental" + disc + ".ISO.C"));
      test.enter_setup("DskChg('T');");
    }
    const auto expected = FileRead("Home/Supplemental/" + file);
    test.cmd("hi_src=FileRead(\"" + path + "\",&hi_len);");
    test.cmd("\"HYSRC" + id + R"( %X %X %X\n",hi_src,&hi_len,&hi_src;)");
    const auto src =
        test.addresses("HYSRC" + id + " ", {expected.size(), 8, 8});
    Check(ReadPhysical<1>(vm, src[1])[0] == expected.size() &&
              FileRead(CaptureGuestFile(vm, test.dir / (name + ".HC"), src[0],
                                        expected.size())) == expected,
          "Hymn source differs from the installed file");
    test.cmd("Free(hi_src);HymnBlend(\"" + path + "\"," + id + ");");
    const auto [pixels, times, depth] = test.addresses(
        "HYBLEND" + id + " ", {8 * size, 64, i ? 1 : 32 * size}, 1800);
    const auto data = FileRead(
        CaptureGuestFile(vm, test.dir / (name + ".raw"), pixels, 8 * size));
    std::vector<uint8_t> z;
    if (!i)
      z = FileRead(
          CaptureGuestFile(vm, test.dir / "worship.depth", depth, 32 * size));
    const auto us = ReadPhysical<8>(vm, times);
    for (unsigned f = 0; f < 8; f++) {
      uint64_t hash = 0;
      for (size_t j = 0; j < size; j++)
        hash = hash * 31 + data[f * size + j];
      if (!i)
        for (size_t j = 0; j < 4 * size; j++)
          hash = hash * 31 + z[f * 4 * size + j];
      std::cout << "Hymn " << name << " " << f << " " << std::hex << hash
                << std::dec << " in us " << us[f] << std::endl;
      Check(hash == stock[i][f],
            (file + " differs at frame " + std::to_string(f)).c_str());
    }
    test.cmd("Free(hi_pixels);Free(hi_depth);");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}

static void VerifyHymnSprites(CCharacterGraphicsTest &test)
{
  test.cmd("U8 *spr_file;I64 spr_len;");
  for (std::string name : {"SpritePut", "SpritePutExt"}) {
    const auto path = "Demo/Graphics/" + name + ".HC";
    const auto expected = FileRead(path);
    const auto marker = "HY" + name + " ";
    test.cmd("spr_file=FileRead(\"::/" + path + ".Z\",&spr_len);");
    test.cmd("\"" + marker + R"(%X %X %X\n",spr_file,&spr_len,&spr_file;)");
    const auto fields = test.addresses(marker, {expected.size(), 8, 8});
    const auto size = ReadPhysical<1>(test.vm, fields[1])[0];
    Check(size == expected.size(), "Sprite demo length differs");
    const auto file = test.dir / (name + ".HC");
    Check(FileRead(CaptureGuestFile(test.vm, file, fields[0], size)) ==
              expected,
          "Sprite demo bytes differ");
    test.cmd("Free(spr_file);");
  }
}

static void VerifyHymnDraw(CCharacterGraphicsTest &test)
{
  test.upload(fs::absolute("Linux/Fixtures/HymnDrawProbe.HC"), true, true,
              true);
  const std::string root = test.reference ? "B:/" : "::/Home/Supplemental/";
  constexpr uint64_t stock[][4]{{0x194194638E56DE06, 0x2CE0418CF5B16E75,
                                 0x8CA6A71ED6E66E31, 0x78355816C2A5778E},
                                {0x0FC109E678A34436, 0xF65812BBD1A47017,
                                 0x2E38248627190AEA, 0x35618996A0219B3B}};
  unsigned index = 0;
  for (std::string name : {"abiding", "mightest"}) {
    const auto id = std::to_string(++index);
    test.cmd("HymnDraw(\"" + root + "Sup1Hymns/" + name + ".HC.Z\"," + id +
             ");");
    constexpr size_t size = 640 * 480;
    const auto [pixels, frames, note] =
        test.addresses("HYDRAW" + id + " ", {4 * size, 8, 8}, 1000);
    Check(ReadPhysical<1>(test.vm, frames)[0] == 4 &&
              ReadPhysical<1>(test.vm, note)[0],
          "Hymn preview did not draw or left the speaker on");
    auto data = FileRead(CaptureGuestFile(test.vm, test.dir / (name + ".raw"),
                                          pixels, 4 * size));
    test.cmd("Free(hy_pixels);");
    std::cout << name << " frames";
    for (unsigned frame = 0; frame < 4; frame++) {
      uint64_t hash = 0;
      for (size_t i = 0; i < size; i++)
        hash = hash * 31 + data.at(frame * size + i);
      std::cout << " " << std::hex << hash << std::dec;
      Check(hash == stock[index - 1][frame],
            "Hymn drawing differs from TempleOS");
    }
    std::cout << std::endl;
  }
}

static void VerifySupplementalHymns(CCharacterGraphicsTest &test,
                                    const fs::path &boot)
{
  auto &vm = test.vm;
  vm.ResetDeadline(420s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd(R"(ExeFile("::/Apps/Psalmody/JukeBox.HC.Z");)");
  test.cmd(
      R"("Preview loaded %d\n",!!HashFind("SingleSong",Fs->hash_table,HTT_FUN);)");
  test.wait_text("Preview loaded 1");
  test.upload(fs::absolute("Linux/Fixtures/SupplementalHymnsProbe.HC"), true,
              true, true);
  constexpr struct
  {
    unsigned count;
    uint64_t hash;
  } stock[]{{120, 0x14CD1909267DE14F},
            {50, 0x000AD2F211C74DE0},
            {2, 0x59042BD4795E9B9B}};
  if (test.reference) {
    // Restore the boot volume for battlehymnsolo's external sprite.
    test.enter_setup("CBlkDev *hbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.enter_setup("hbd->max_blk=4095;BlkDevAdd(hbd,,0,1);Drv('B');");
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media,
          "Set UNHOLYOS_SUPPLEMENTAL_MEDIA to the original disc directory");
    for (unsigned i = 1; i <= 3; i++) {
      const auto disc = std::to_string(i);
      const auto folder = "Sup" + disc + "Hymns";
      ChangeDVD(vm, fs::path(media) / ("TOS_Supplemental" + disc + ".ISO.C"));
      test.enter_setup("DskChg('T');Drv('B');");
      test.enter_setup("DirMk(\"B:/" + folder + "\");");
      test.cmd("\"Copied " + disc + " %d\\n\",CopyTree(\"T:/" + folder +
               "\",\"B:/" + folder + "\");");
      // CopyTree2 starts its count at one for each directory it visits.
      test.wait_text("Copied " + disc + " " +
                     std::to_string(stock[i - 1].count + 1));
    }
    ChangeDVD(vm, boot);
    test.enter_setup("DskChg('T');Drv('B');");
  }
  VerifyHymnSprites(test);
  VerifyHymnDraw(test);
  for (unsigned i = 1; i <= 3; i++) {
    const auto disc = std::to_string(i);
    const auto folder = "Sup" + disc + "Hymns";
    const std::string root = test.reference ? "B:/" : "::/Home/Supplemental/";
    test.cmd("HymnDisc(\"" + root + folder + "/*.HC.Z\"," + disc + ");");
    const auto [records, count, errors] =
        test.addresses("HYMN" + disc + " ", {4096, 8, 8}, 4200);
    const auto size = ReadPhysical<1>(vm, count)[0],
               bad = ReadPhysical<1>(vm, errors)[0];
    std::cout << folder << " previews " << size << " errors " << bad
              << std::endl;
    Check(size == stock[i - 1].count, "Invalid hymn count");
    const auto data = FileRead(
        CaptureGuestFile(vm, test.dir / (folder + ".bin"), records, 32 * size));
    std::map<std::string, uint8_t> songs;
    for (size_t j = 0; j < size; j++) {
      const auto row = data.begin() + 32 * j;
      const auto end = std::find(row, row + 30, 0);
      Check(end != row + 30 && end != row, "Invalid hymn filename");
      const std::string name(row, end);
      if (row[30] != 1 || !row[31])
        throw std::runtime_error("No preview for " + folder + "/" + name);
      Check(songs.emplace(name, row[31]).second, "Duplicate hymn preview");
    }
    uint64_t hash = 0;
    for (const auto &[name, note] : songs) {
      for (auto ch : name)
        hash = hash * 31 + uint8_t(ch);
      hash = hash * 31 + note;
    }
    std::cout << folder << " " << std::hex << hash << std::dec << std::endl;
    Check(!bad && hash == stock[i - 1].hash,
          "Hymn playback or cleanup differs from TempleOS");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
