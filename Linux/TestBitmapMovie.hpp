#pragma once

static void VerifyBitmapMovie(CCharacterGraphicsTest &test)
{
  test.upload(fs::absolute("Linux/Fixtures/BitmapMovieProbe.HC"), true, true,
              true);
  test.cmd("    BitmapMovie;");
  const auto [records, frames, sizes] =
      test.addresses("PATCHDATA ", {48, 32, 32}, 1800);
  auto &vm = test.vm;
  Check(ReadPhysical<6>(vm, records) ==
            std::array<uint64_t, 6>{9, 4, 21, 9, 4, 1},
        "Wrong difference bounds, frame count or source retention");
  const auto addr = ReadPhysical<4>(vm, frames);
  const auto lengths = ReadPhysical<4>(vm, sizes);
  for (unsigned frame = 0; frame < 4; frame++) {
    const auto name = "frame-" + std::to_string(frame) + ".bmp";
    constexpr size_t bytes = 118 + 640 * 480 / 2;
    Check(lengths[frame] == bytes && test.in_memory(addr[frame], bytes),
          "Invalid movie frame extent");
    const auto bmp =
        FileRead(CaptureGuestFile(vm, test.dir / name, addr[frame], bytes));
    Check(ReadLE(bmp, 2, 4) == bytes && ReadLE(bmp, 10, 4) == 118 &&
              ReadLE(bmp, 18, 4) == 640 && ReadLE(bmp, 22, 4) == 480 &&
              ReadLE(bmp, 28, 2) == 4 && !ReadLE(bmp, 30, 4),
          "Expected a packed 640 by 480 four-bit movie frame");

    for (int y = 0; y < 480; y++)
      for (int x = 0; x < 640; x++) {
        int expected = (x + 3 * y) & 15;
        if (frame && x >= 9 && x <= 29 && y >= 4 && y <= 12 && (x + y) % 5)
          expected ^= 7;
        if (frame >= 2 && x < 10 && y >= 477) {
          const int i = (y - 477) * 16 + x + 3;
          if (i % 4)
            expected = i % 15;
        }
        if (frame >= 3 && x >= 631 && y < 5) {
          const int i = (y + 2) * 16 + x - 631;
          if (i % 4)
            expected = i % 15;
        }
        const auto pair = bmp[118 + (479 - y) * 320 + x / 2];
        if (((x & 1) ? pair & 15 : pair >> 4) != expected)
          throw std::runtime_error(name + " differs at " + std::to_string(x) +
                                   ", " + std::to_string(y));
      }
  }
  std::cout << "Movie matched 1,228,800 pixels across four frames\n";
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
