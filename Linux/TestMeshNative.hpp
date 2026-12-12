#pragma once

static void VerifyMeshNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/MeshNativeProbe.HC"), true, true,
              true);
  test.cmd("    MeshRun;");
  constexpr size_t group = 16 * 16 * sizeof(uint64_t), bytes = 16 * group;
  const auto [values, pixels, times] =
      test.addresses("MESHDATA ", {bytes, 8 * 128 * 96, 72}, 2200);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "mesh.bin", values, bytes));
  const auto frames = FileRead(
      CaptureGuestFile(vm, test.dir / "mesh.raw", pixels, 8 * 128 * 96));
  constexpr uint64_t stock[]{
      0xffcd00f2e894524bULL, 0x462ae90260d1235bULL, 0x98fe3759bfd940c0ULL,
      0xe39c32ecfd68dddeULL, 0xd2806ee268c4646bULL, 0xef3f7cfcc29bfd7bULL,
      0x24154ec390af07a6ULL, 0xd05189bc2e21ee74ULL, 0x75535937e35e29ceULL,
      0x144f100e9dd45704ULL, 0x4e61ee6e01f33937ULL, 0xd936fd5eea5e552aULL,
      0x7e8db6beb3a61a2aULL, 0x1d53a83c41d883bbULL, 0x0ce0d98eb13370f7ULL,
      0x7ae9bca9146dc0a4ULL};
  static_assert(std::size(stock) == bytes / group);
  for (size_t i = 0; i < std::size(stock); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    if (i < 8)
      for (size_t j = 0; j < 128 * 96; j++)
        hash = hash * 31 + frames[i * 128 * 96 + j];
    Check(hash == stock[i],
          ("Mesh results differ in group " + std::to_string(i)).c_str());
  }
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Model batch in us, load " << us[0] << " " << us[1] << " "
            << us[2] << ", save " << us[3] << " " << us[4] << " " << us[5]
            << ", cursor " << us[6] << " " << us[7] << " " << us[8]
            << std::endl;
  test.cmd("    ModelView;");
  constexpr size_t view_size = 16 * 12 * sizeof(uint64_t);
  const auto view = test.addresses("MODELVIEW ", {view_size, 1, 1});
  const auto matrices = FileRead(
      CaptureGuestFile(vm, test.dir / "mesh-view.bin", view[0], view_size));
  uint64_t view_hash = 0;
  for (auto byte : matrices)
    view_hash = view_hash * 31 + byte;
  std::cout << "Model view " << std::hex << view_hash << std::dec << std::endl;
  Check(view_hash == 0x7211a1f962a0c0b8ULL,
        "Mesh projection, zoom or grid snapping differs from TempleOS");
  test.cmd("I64 mh_len;U8 *mh_src,*mh_path;");
  constexpr size_t stride = 5 * 640 * 480;
  constexpr uint64_t transformed[]{0x19af590c3b3afd54ULL,
                                   0x89a93b54665d2758ULL};
  constexpr uint64_t hymn[2][4]{{0x1d27f5d36c1465f3ULL, 0x425eca058ecb3da2ULL,
                                 0xa8bbbc0b0a2f4983ULL, 0x673295f31cf62f41ULL},
                                {0xdb643d5842e36442ULL, 0x35afaee6ed7dae31ULL,
                                 0x683b36f4d3539fd2ULL, 0xa09463295064fce8ULL}};
  for (unsigned i = 0; i < 2; i++) {
    const auto id = std::to_string(i), disc = std::to_string(i + 1);
    const std::string name = i ? "internal" : "doing";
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
    test.cmd("mh_path=\"" + path + "\";");
    test.cmd("mh_src=FileRead(mh_path,&mh_len);");
    test.cmd("\"MHSRC" + id + R"( %X %X %X\n",mh_src,&mh_len,&mh_src;)");
    const auto src =
        test.addresses("MHSRC" + id + " ", {expected.size(), 8, 8});
    Check(ReadPhysical<1>(vm, src[1])[0] == expected.size() &&
              FileRead(CaptureGuestFile(vm, test.dir / (name + ".HC"), src[0],
                                        expected.size())) == expected,
          "Mesh hymn differs from the installed source");
    test.cmd("Free(mh_src);ModelHymn(mh_path," + id + ");");
    const auto [counts, saved, image] =
        test.addresses("MODELSONG" + id + " ", {48, 8192, 4 * stride}, 2400);
    const auto sizes = ReadPhysical<6>(vm, counts);
    Check(sizes[0] == 1 && sizes[1] == (i ? 852 : 1460),
          "Unexpected hymn mesh size");
    const auto meshes = FileRead(
        CaptureGuestFile(vm, test.dir / (name + ".bin"), saved, sizes[1]));
    const auto rendered = FileRead(
        CaptureGuestFile(vm, test.dir / (name + ".raw"), image, 4 * stride));
    uint64_t packed = sizes[0];
    for (auto byte : meshes)
      packed = packed * 31 + byte;
    Check(packed == transformed[i], "Edited hymn mesh differs from TempleOS");
    std::cout << "Model " << name << " " << sizes[1] << " bytes " << std::hex
              << packed << std::dec << std::endl;
    for (unsigned f = 0; f < 4; f++) {
      uint64_t hash = 0;
      for (size_t j = 0; j < stride; j++)
        hash = hash * 31 + rendered[f * stride + j];
      std::cout << "Model " << name << " " << f << " " << std::hex << hash
                << std::dec << " in us " << sizes[f + 2] << std::endl;
      Check(hash == hymn[i][f], "Hymn color or depth differs from TempleOS");
    }
    test.cmd("Free(model_frames);");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
