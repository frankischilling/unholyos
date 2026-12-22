#pragma once

static void VerifyBMPCodecs(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.type("WinMax;AutoComplete(0);", false);
  test.key("ret");
  if (test.reference) {
    const char *source = std::getenv("UNHOLYOS_TEMPLEOS_SOURCE");
    Check(source, "Set UNHOLYOS_TEMPLEOS_SOURCE to the pinned checkout");
    test.upload(fs::path(source) / "Adam/Opt/Utils/FileBMP.HC", true, true,
                true);
    test.enter_setup(R"("BMP funcs %d DONE\n",!!&BMPRead;)");
    test.wait_text("BMP funcs 1 DONE");
  }
  test.upload(fs::absolute("Linux/Fixtures/BMPMaskProbe.HC"),true,true,true);
  test.wait_text("BMP mask 767244 DONE");
  test.upload(fs::absolute("Linux/Fixtures/BMPCodecsProbe.HC"), true, true,
              true);
  const auto fields = test.addresses("CODECS ", {192, 96, 32}, 2000);
  const auto result = ReadPhysical<24>(test.vm, fields[0]);
  const auto times = ReadPhysical<12>(test.vm, fields[1]);
  const auto checks = ReadPhysical<4>(test.vm, fields[2]);
  // Captured with Terry A. Davis's Adam/Opt/Utils/FileBMP.HC loaded on
  // TempleOS. Each decoded hash includes row padding and the final DC color.
  constexpr std::array<uint64_t, 24> stock{
      0xBD809EAA95D0EF8D, 0x0B97AAAA78288E0A, 0x784CAE8BC4862B24,
      0xBABB6CE899278885, 0x278D6B24E4446BDA, 0xE4CDC11936475888,
      0x8140D3DDCF713EF8, 0x18E2E44B8AC71E8D, 0xE5778530B3FAD916,
      0x22150ED351510F56, 0xDAC20F66B59A5695, 0xE37DD18F5C407462,
      0x786D372DD2967BAC, 0xDDCADA0B21797A25, 0x481323B567F9B9F9,
      0x73D40D3B4DEFF2B9, 0x119947FA27199227, 0xA386BA8B30F39B13,
      0xE56042F9C445E3C3, 0xCD397474902FA3C7, 0x7DFE65EB67AAA009,
      0x7DFE65EB67AAA009, 0x0BFB0458580FD809, 0x24894DED1A31D1A5};
  Check(checks[0] == 134, "BMPWrite chose the wrong encoding or file size");
  Check(!checks[1], "BMP benchmark write or repeated read failed");
  // The first high nibble reaches the bitmap. The second only sets color.
  constexpr uint64_t first_pixel = 852891037441; // 31^8
  Check(checks[2] == 10 * first_pixel + 8,
        "Clipped RLE pair differs from TempleOS");
  Check(checks[3] == first_pixel, "BMPRead ignored a zero data offset");
  const char *cases[]{"BMP4To",
                      "BMPRLE4To",
                      "BMP24To",
                      "RLE singleton",
                      "clipped RLE",
                      "32-bit",
                      "32-bit dither",
                      "4-bit",
                      "MS Paint",
                      "edited MS Paint",
                      "BMPPaletteNew",
                      "nearest colors",
                      "24-bit width 5",
                      "width 5 dither",
                      "24-bit width 6",
                      "width 6 dither",
                      "24-bit width 7",
                      "width 7 dither",
                      "BMP24Color",
                      "BMP24Color dither",
                      "packed",
                      "RLE4",
                      "BGR",
                      "BGR dither"};
  static_assert(std::size(cases) == stock.size());
  for (unsigned i = 0; i < stock.size(); i++) {
    if (result[i] != stock[i])
      throw std::runtime_error(std::string(cases[i]) +
                               " differs from TempleOS");
    if (i >= 20) {
      std::cout << "BMPRead " << cases[i] << " us";
      for (unsigned j = 0; j < 3; j++)
        std::cout << ' ' << times[(i - 20) * 3 + j];
      std::cout << '\n';
    }
  }
  if (test.reference) {
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media,
          "Set UNHOLYOS_SUPPLEMENTAL_MEDIA to the original disc directory");
    test.enter_setup("Drv('B');");
    ChangeDVD(test.vm, fs::path(media) / "TOS_Supplemental1.ISO.C");
    test.enter_setup(R"(DskChg('T');Cd("T:/Sup1Graphics");)");
  } else
    test.enter_setup(R"(Cd("T:/Home/Supplemental/Sup1Graphics");)");
  test.enter_setup("BCDisc;");
  const auto media = test.addresses("BCMEDIA ", {40, 40, 40}, 1000);
  const auto width = ReadPhysical<5>(test.vm, media[0]);
  const auto height = ReadPhysical<5>(test.vm, media[1]);
  const auto images = ReadPhysical<5>(test.vm, media[2]);
  constexpr struct
  {
    const char *name;
    uint64_t width, height, hash;
  } files[]{{"Logo128x152", 128, 152, 0x5D3A58604B60DEDA},
            {"TOSTheme", 640, 472, 0xA9A10609A344B6AE},
            {"A10", 221, 207, 0x42690241E5D094CB},
            {"Cafe", 481, 599, 0xE76FFDB09A7EBEF3},
            {"Elephants", 299, 135, 0xED43E115FE5979D5}};
  for (unsigned i = 0; i < std::size(files); i++) {
    const auto &file = files[i];
    if (width[i] != file.width || height[i] != file.height ||
        images[i] != file.hash)
      throw std::runtime_error(std::string(file.name) +
                               ".BMP differs from TempleOS");
  }
  std::cout << "BMPRead matched all five Sup1Graphics bitmaps\n";
}
