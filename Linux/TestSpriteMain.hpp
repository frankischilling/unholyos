#pragma once

static void VerifySpriteMain(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  auto source = FileRead("Adam/Gr/SpriteMain.HC");
  if (test.reference) {
    // Byte positions from cmp -l against the DVD. LexGetChar reads these as
    // spaces.
    for (size_t pos : {2056,  2057,  2138,  2291,  2292,  2930, 2931,  3023,
                       3024,  3116,  3117,  3209,  3210,  3299, 24793, 24794,
                       26585, 26586, 26631, 26632, 27081, 27082}) {
      Check(source.at(pos - 1) == ' ', "SpriteMain spacing changed");
      source[pos - 1] = CH_SHIFT_SPACE;
    }
  }
  test.cmd(
      R"hc(I64 sm_len;U8 *sm_src=FileRead("::/Adam/Gr/SpriteMain.HC",&sm_len);)hc");
  test.cmd(R"hc("SMSOURCE %X %X %X\n",sm_src,&sm_len,sm_src;)hc");
  const auto src =
      test.addresses("SMSOURCE ", {source.size(), 8, source.size()});
  Check(src[0] == src[2] && ReadPhysical<1>(vm, src[1])[0] == source.size() &&
            FileRead(CaptureGuestFile(vm, test.dir / "SpriteMain.HC", src[0],
                                      source.size())) == source,
        "Unexpected guest SpriteMain.HC bytes");
  test.cmd("Free(sm_src);");
  test.upload(fs::absolute("Linux/Fixtures/SpriteMainProbe.HC"), true, true,
              true);
  test.cmd("    SmRun;");
  constexpr size_t count = 64, size = 16384, area = 64 * 48;
  const auto [values, pixels, times] =
      test.addresses("SMDATA ", {count * size, count * area, 40}, 3600);
  const auto records = FileRead(
      CaptureGuestFile(vm, test.dir / "strokes.bin", values, count * size));
  const auto frames = FileRead(
      CaptureGuestFile(vm, test.dir / "strokes.raw", pixels, count * area));
  const auto us = ReadPhysical<5>(vm, times);
  std::cout << "Freehand 32768 steps in us";
  for (auto t : us)
    std::cout << " " << t;
  std::cout << std::endl;
  // Each hash covers one packed record, the pen state and all 3,072 pixels.
  constexpr uint64_t stock[count]{
      0x927d045835c3f095ULL, 0x37e837dfc77a4288ULL, 0xbdbed6235ec37b76ULL,
      0xabafdfd569879336ULL, 0x63bbb08d79a80e56ULL, 0xc7421fc309b66fb1ULL,
      0xf46f79c5c9f48aabULL, 0xf46f79c5c9f48aabULL, 0xc2d68ba68a1c800eULL,
      0xe82e3648cb617e66ULL, 0xf009ebf1879e0754ULL, 0xf009ebf1879e0754ULL,
      0x5e37a6f3935d9dffULL, 0x1b02811e82894968ULL, 0x6b90fc9102045126ULL,
      0x6b90fc9102045126ULL, 0xb296be0e0c244a0bULL, 0x66a27a1f49145005ULL,
      0xb3507fa45a3d1331ULL, 0x47cdfe4082d36fb3ULL, 0x62505b62d6a3df3eULL,
      0x7973094162529499ULL, 0xfdb03d90ea3072d7ULL, 0x631872ec183624cULL,
      0x4ebf6f65ff27b468ULL, 0xa205c92012b431eeULL, 0x4cf9ef57801201bcULL,
      0x4292ad2e5f85201ULL,  0x8404695644b7829dULL, 0x8404695644b7829dULL,
      0xbfe248803bb40760ULL, 0x7b32849631a17931ULL, 0x8404695644b7829dULL,
      0x8404695644b7829dULL, 0x987dff2d8750806fULL, 0xac5bf2893fa20190ULL,
      0x8404695644b7829dULL, 0x8404695644b7829dULL, 0x987dff2d8750806fULL,
      0xe855768ba15b886fULL, 0x8404695644b7829dULL, 0x8404695644b7829dULL,
      0x987dff2d8750806fULL, 0x244efa8e03150f4eULL, 0x8404695644b7829dULL,
      0x8404695644b7829dULL, 0x987dff2d8750806fULL, 0x60487e9064ce962dULL,
      0x76b03ed1bd34d578ULL, 0x698321c2ddf0d21eULL, 0x764d3a517070ecd5ULL,
      0xae425df52b9e3db5ULL, 0x35d03baed7957c7ULL,  0x4271a4bdf49079ddULL,
      0x6a2e1473e2ecc62bULL, 0x6310f3062eb984beULL, 0xcd4ff199f68fb45fULL,
      0x80addbe3b624dbe4ULL, 0x7aa3c009fd7c4f1dULL, 0x2ddba78eadd9eb66ULL,
      0x9c0b2f0fb6286d5dULL, 0xd69b4ec99fa6f5e6ULL, 0xf89e2e086cb98819ULL,
      0x3d7f23ae87eee6a3ULL};
  for (size_t i = 0; i < count; ++i) {
    uint64_t hash = 0;
    for (size_t j = 0; j < size; ++j)
      hash = hash * 31 + records[i * size + j];
    for (size_t j = 0; j < area; ++j)
      hash = hash * 31 + frames[i * area + j];
    auto expected=stock[i];
#ifdef UNHOLYOS_HEAP_DEBUG
    // Only the two longest strokes use whole pages. For the same three
    // and 25 pages, the debug header takes 48 bytes instead of 16.
    // MSize changes from 1496 to 1464 and from 12760 to 12728.
    if (!test.reference && i>=62) {
      constexpr uint64_t debug[]{0x656fa7e8affc6c39ULL,0xaa509d8ecb31cac3ULL};
      expected=debug[i-62];
    }
#endif
    Check(hash == expected,
          ("SpriteMain differs at stroke " + std::to_string(i)).c_str());
  }
  test.cmd(R"hc("SMOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)hc");
  const auto mouse = test.addresses("SMOUSE ", {16, 1, 1});
  auto choose = [&](std::string_view label) {
    test.click_cell(test.visible(test.wait_text(label)).find(label), mouse);
  };
  test.cmd("SmMenu(0);");
  test.wait_text("Sprite BitMap Menu");
  choose("+] Sprite Main Menu");
  test.wait_text("SMIMAGE 0 1 1 12 13 5 6 4");
  test.wait_text("SMMENU 0 OK");
  test.cmd("SmMenu(1);");
  test.wait_text("Sprite BitMap Menu");
  choose("Abort Sprite");
  test.wait_text("SMIMAGE 1 -1 1 8 10 5 6 4");
  test.wait_text("SMMENU 1 OK");
  test.cmd("SmMenu(2);");
  test.wait_text("Enter text and press <ESC>.");
  test.type("a%b");
  test.key("esc");
  test.wait(
      [&](const CCharacterGraphicsTest::Cells &cells) {
        return test.visible(cells).find("Enter text and press <ESC>.") ==
               std::string::npos;
      },
      "The text entry window did not close");
  test.move_pointer(123, 135, mouse, 0);
  test.pointer_button(true, mouse);
  test.pointer_button(false, mouse);
  test.wait_text("SMMENU 2 OK");
  std::cout
      << "SpriteMain matched 64 strokes, bitmap bounds and text insertion\n";
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
