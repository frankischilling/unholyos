#pragma once

static void VerifyBitmapNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(270s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/BitmapNativeProbe.HC"), true, true,
              true);
  // BitmapPlanes writes two of twelve words. BitmapCase also leaves
  // optional fields untouched. The reference hashes include zero padding.
  test.cmd("MemSet(bmp_data,0,sizeof(bmp_data));BitmapRun;");
  // Each hash covers the 32 records from this group on the pinned guest.
  constexpr struct
  {
    const char *name;
    uint64_t hash;
  } expected[]{{"one plane", 0x003ba7030d7a5b57ULL},
               {"four planes", 0xf97fef4638ef4aebULL},
               {"one plane in place", 0x77944e32b24ff473ULL},
               {"four planes in place", 0x86993f5eef84e58dULL},
               {"one plane before source", 0xdc79a2d1bb22fbd7ULL},
               {"four planes before source", 0x36882bd65ecf2f96ULL},
               {"one plane after source", 0xaaea7f3f133b2b05ULL},
               {"four planes after source", 0xbed73dd9c640d864ULL},
               {"plot and peek", 0xbb344d44f311c1ffULL},
               {"rectangle", 0x8fa6d7994ebe2bdaULL},
               {"fill rays", 0x231558a149005e3cULL},
               {"dithered boundary", 0x992cb7efeb33229dULL},
               {"window fill rays", 0x86ea02bbdb73b7eeULL},
               {"window rectangle", 0xef7b9ffbc8ee815cULL},
               {"extract", 0x0329e37846d3e24eULL},
               {"padded difference", 0xae63e31866f9e0fcULL},
               {"transparent copy", 0x4d7086e593947f43ULL},
               {"transparent XOR", 0xfe9c327184cdfc48ULL},
               {"transparent mono", 0x417f23a7f99ff6dbULL},
               {"transparent collision", 0x5d6e28d811fd032eULL},
               {"opaque copy", 0xc0ee1b67df93149aULL},
               {"opaque XOR", 0x52942f441ceef73bULL},
               {"opaque mono", 0xa7a2a52d7a111884ULL},
               {"opaque collision", 0xd5a8e535cae22436ULL}};
  constexpr size_t group = 32 * 12 * sizeof(uint64_t),
                   size = group * std::size(expected);
  const auto [values, times, pixels] =
      test.addresses("BITMAPDATA ", {size, 120, 4096}, 2200);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "bitmap.bin", values, size));
  const auto planes =
      FileRead(CaptureGuestFile(vm, test.dir / "planes.bin", pixels, 4096));
  for (unsigned i = 0; i < 256; i++)
    for (unsigned b = 0; b < 8; b++) {
      const auto color = ((i >> b) & 1) | (((i * 13 >> b) & 1) << 1) |
                         ((((i ^ 0x63) >> b) & 1) << 2) |
                         ((((i * 29 + 3) >> b) & 1) << 3);
      Check(planes[i * 8 + b] == ((i >> b) & 1 ? 255 : 0),
            "Monochrome bit order changed");
      Check(planes[2048 + i * 8 + b] == (color == 7 ? 255 : color),
            "Four-plane expansion or transparency changed");
    }
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == expected[i].hash,
          (std::string("Bitmap mismatch in ") + expected[i].name).c_str());
  }
  const auto us = ReadPhysical<15>(vm, times);
  std::cout << "Bitmap 8 passes at 640x480 in us, one plane " << us[0] << " "
            << us[1] << " " << us[2] << ", four planes " << us[3] << " "
            << us[4] << " " << us[5] << ", rectangles " << us[6] << " " << us[7]
            << " " << us[8] << std::endl;
  std::cout << "Bitmap 8 XOR blits in us, transparent " << us[9] << " "
            << us[10] << " " << us[11] << ", opaque " << us[12] << " " << us[13]
            << " " << us[14] << std::endl;
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
