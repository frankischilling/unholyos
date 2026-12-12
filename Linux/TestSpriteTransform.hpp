#pragma once

static void VerifySpriteTransform(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/SpriteNativeProbe.HC"), true, true,
              true);
  test.upload(fs::absolute("Linux/Fixtures/SpriteTransformProbe.HC"), true,
              true, true);
  test.cmd("    XfRun;");
  constexpr size_t group = 16 * 12 * sizeof(uint64_t), bytes = 16 * 1280;
  // One group for each record type, two stream cases, three larger
  // workloads, then eight pairs of transformed sprites and framebuffers.
  constexpr uint64_t stock[]{
      0x9507953fcfafbb70ULL, 0x87c873970f29c952ULL, 0x7beafce9d4bc37bdULL,
      0x3e300a4d6516a710ULL, 0xa42dab4b71c568ffULL, 0xddaf36fb96886190ULL,
      0x5d703427ff0e0fd0ULL, 0x83b237fe0f12b17dULL, 0xd00ed64ec9ef1b1cULL,
      0xdc0d7685dd0f5144ULL, 0xbee6c353af2b8204ULL, 0x3c1bd27c54809240ULL,
      0x4f7c0907c54ca2b1ULL, 0x8825dbbb2ebb8a36ULL, 0x863ca89dde66c05aULL,
      0x1919668501961d88ULL, 0xf282aaf6a7c81e3dULL, 0x2e0104cba447c15aULL,
      0x3380e60e942cd2e7ULL, 0xfc0ba329b19a7bb1ULL, 0x6afb14065c0ef32eULL,
      0x289a87ceecb90ab3ULL, 0xefe09e3da1f2c658ULL, 0x2f08ed91a3281920ULL,
      0xa7581a28e2251009ULL, 0xba40ee9549a4a2a1ULL, 0x42cabdafe9bb94a1ULL,
      0x692abd658f6a44e2ULL, 0x37784dff1962ebedULL, 0x58046531060ca4acULL,
      0x45fe7778ba5e37a1ULL, 0x0399b90e9b870183ULL, 0x0ccfcbb8c9396e4fULL,
      0x7a29b60bbd34df5cULL, 0xca34704265731dcbULL, 0x202fbde7906c24d8ULL,
      0x96b6d09f82096cbbULL, 0x0fadbd8f5082175dULL, 0xe702acba089c067aULL,
      0xf18aadf6d8ec2c4dULL, 0x2456190033983507ULL, 0x3e0217e20c7dcf78ULL,
      0xf4bff9c156a713a8ULL};
  auto check = [&](const Bytes &a, size_t na, const Bytes &b, size_t nb,
                   size_t index, size_t count) {
    for (size_t i = 0; i < count; i++) {
      uint64_t hash = 0;
      for (size_t j = 0; j < na; j++)
        hash = hash * 31 + a[i * na + j];
      for (size_t j = 0; j < nb; j++)
        hash = hash * 31 + b[i * nb + j];
      Check(hash == stock[index + i],
            ("Sprite transform differs in group " + std::to_string(index + i))
                .c_str());
    }
  };
  const auto [values, packed, times] =
      test.addresses("XFDATA ", {35 * group, 35 * bytes, 72}, 3600);
  const auto data = FileRead(
      CaptureGuestFile(vm, test.dir / "transform.bin", values, 35 * group));
  const auto streams = FileRead(
      CaptureGuestFile(vm, test.dir / "transform.raw", packed, 35 * bytes));
  check(data, group, streams, bytes, 0, 35);
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Transform batch in us, path " << us[0] << " " << us[1] << " "
            << us[2] << ", splines " << us[3] << " " << us[4] << " " << us[5]
            << ", ellipses " << us[6] << " " << us[7] << " " << us[8]
            << std::endl;
  if (test.reference) {
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media, "Missing supplemental reference media directory");
    ChangeDVD(vm, fs::path(media) / "TOS_Supplemental2.ISO.C");
    test.enter_setup("DskChg('T');");
  }
  const std::string root = test.reference ? "T:/" : "::/Home/Supplemental/";
  const std::string file = "Sup2Hymns/deemed.HC";
  const auto expected = FileRead("Home/Supplemental/" + file);
  test.cmd("XfHymn(\"" + root + file + ".Z\");");
  constexpr size_t area = 640 * 480;
  const auto [source, edited, pixels] =
      test.addresses("XFHYMN ", {expected.size(), 8 * bytes, 8 * area}, 2400);
  Check(FileRead(CaptureGuestFile(vm, test.dir / "deemed.HC", source,
                                  expected.size())) == expected,
        "deemed.HC differs from the installed source");
  const auto saved = FileRead(
      CaptureGuestFile(vm, test.dir / "deemed.bin", edited, 8 * bytes));
  const auto frames =
      FileRead(CaptureGuestFile(vm, test.dir / "deemed.raw", pixels, 8 * area));
  check(saved, bytes, frames, area, 35, 8);
  std::cout << "Transform matched 512 cases and eight deemed.HC frames"
            << std::endl;
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
