#pragma once

static void VerifyWindowOverlays(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/WindowOverlaysProbe.HC"), true, true,
              true);
  test.cmd("    OverlayRun;");
  const auto output = test.visible(test.wait(
      [&](const auto &cells) {
        const auto screen = test.visible(cells);
        return screen.find("OVERLAYRESULT ") != screen.npos ||
               screen.find("Except:Compiler") != screen.npos;
      },
      "Window overlay probe did not finish", 800));
  if (output.find("Except:Compiler") != output.npos) {
    test.cmd("U8 *dout;I64 dsz;");
    throw std::runtime_error(test.save_diagnostic("window-overlays-error.txt"));
  }
  constexpr size_t frame = 640 * 480;
  constexpr const char *names[]{"DrawProgressBars", "DrawWinGrid",
                                "DrawMs",           "WinFinalUpdate",
                                "WinMsUpdate",      "WinOnTopWindows"};
  const auto [values, entries, pixels] = test.addresses(
      "OVERLAYRESULT ",
      {28 * 8, sizeof(uint64_t) * std::size(names), 4 * frame}, 1600);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "checks.bin", values, 28 * 8));
  const auto raster = FileRead(
      CaptureGuestFile(vm, test.dir / "overlays.bin", pixels, 4 * frame));
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    const auto code = ReadPhysical<std::size(names)>(vm, entries);
    for (size_t i = 0; i < std::size(names); i++)
      Check(code[i] == symbols.exports.at(names[i]),
            (std::string("Unexpected window entry for ") + names[i]).c_str());
  }
  constexpr auto expected = [] {
    std::array<uint64_t, 28> values{};
    values.fill(1);
    values[0] = 0x1ff;
    values[2] = 0x1f4;
    values[3] = 0x1f2;
    values[8] = 0xaa554c41;
    values[9] = 0xaa553341;
    values[13] = 0x3fee666666666668ULL;
    values[15] = 0x3fece147ae147ae4ULL;
    values[17] = 2;
    values[20] = 0x1f2;
    values[24] = 0x3f847ae147ae147cULL;
    values[25] = 0x3fefae147ae147b0ULL;
    values[26] = 0x3fd0000000000001ULL;
    values[27] = values[13];
    return values;
  }();
  for (size_t i = 0; i < expected.size(); i++) {
    const auto value = ReadLE(data, 8 * i, 8);
    Check(value == expected[i], ("Window state check " + std::to_string(i) +
                                 " returned " + std::to_string(value))
                                    .c_str());
  }
  // Stock DVD, in order of capture by OverlayRasters.
  constexpr uint64_t hashes[]{0x5f6d02682dff338fULL, 0x662e59b40a70cca6ULL,
                              0xc4263e6c59fce525ULL, 0x5f6d02682dff338fULL};
  for (size_t i = 0; i < std::size(hashes); i++) {
    uint64_t hash = 14695981039346656037ULL;
    for (size_t j = i * frame; j < (i + 1) * frame; j++)
      hash = (hash ^ raster[j]) * 1099511628211ULL;
    Check(hash == hashes[i], ("Window overlay " + std::to_string(i) +
                              " differs from the stock DVD")
                                 .c_str());
  }
  test.cmd("Free(overlay_pixels);6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Window overlays matched 28 values and four stock rasters\n";
}
