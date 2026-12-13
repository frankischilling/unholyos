#pragma once

static void VerifyODEWindow(CCharacterGraphicsTest &test,
                            const CBootSymbols &symbols)
{
  test.vm.ResetDeadline(120s);
  test.upload(fs::absolute("Linux/Fixtures/ODEWindowProbe.HC"), true, true,
              true);
  test.cmd("    OWRun;");
  constexpr size_t count = 16;
  const auto [checks, update, screen] =
      test.addresses("OWRESULT ", {count * 8, 1, 1}, 800);
  if (!test.reference)
    Check(update == symbols.exports.at("__unholyos_holyc.ODEsUpdateGuest") &&
              screen == symbols.exports.at("GrUpdateTaskODEs") &&
              update == ReadPhysical<1>(test.vm, symbols.exports.at("ode_update"))[0],
          "Adam and the screen use different ODE entry points");
  const auto data = FileRead(CaptureGuestFile(
      test.vm, test.dir / "update.bin", checks, count * 8));
  for (size_t i = 0; i < count; i++)
    Check(ReadLE(data, i * 8, 8) == 1,
          ("ODE window check " + std::to_string(i) + " failed").c_str());
  std::cout << "ODE window matched 16 declaration and update checks\n";
}

static void VerifyODEFind(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.upload(fs::absolute("Linux/Fixtures/ODEFindProbe.HC"), true, true,
              true);
  test.cmd("    OFDRun;");
  constexpr size_t bytes = 128 * 3 * 8;
  const auto [values, times, sum] =
      test.addresses("OFDRESULT ", {bytes, 40, 8}, 800);
  const auto data = FileRead(CaptureGuestFile(
      test.vm, test.dir / "find.bin", values, bytes));
  uint64_t hash = 0;
  for (auto byte : data)
    hash = hash * 31 + byte;
  const auto hits = ReadPhysical<1>(test.vm, sum)[0];
  Check(hash == 0x1ec5502bc28b6b4cULL && hits == 15205,
        "Mass or spring selection differs from stock");
  std::cout << "ODE nearest " << std::hex << hash << std::dec
            << " sum " << hits << " us";
  for (auto us : ReadPhysical<5>(test.vm, times))
    std::cout << " " << us;
  std::cout << std::endl;
}

static void VerifyODEForces(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/ODEForceProbe.HC"), true, true,
              true);
  test.cmd("    OFRun;");
  constexpr size_t bytes = 128 * 10 * 8;
  const auto [values, times, stack] =
      test.addresses("OFFORCE ", {bytes, 40, 8}, 1800);
  Check(ReadPhysical<1>(vm, stack)[0] == 1,
        "ODE changed the x87 stack or control word");
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "forces.bin", values, bytes));
  auto force = [&](size_t spring) {
    const size_t field = spring < 128 ? 6 : 8;
    return ReadLE(data, ((spring % 128) * 10 + field) * 8, 8);
  };
  // Zero stiffness and negative displacement yield -0.0. Only springs
  // with SSF_NO_COMPRESSION replace that value with positive zero.
  for (auto spring : {19, 38, 114})
    Check(force(spring) == 0x8000000000000000ULL, "Lost negative spring zero");
  for (auto spring : {57, 76, 152, 190})
    Check(!force(spring), "No-compression spring retained negative zero");
  uint64_t hash = 0;
  for (auto byte : data)
    hash = hash * 31 + byte;
  Check(hash == 0xcceb57a7a4968716ULL,
        "Spring forces or mass derivatives differ from stock");
  std::cout << "ODE forces " << std::hex << hash << std::dec << " us";
  for (auto us : ReadPhysical<5>(vm, times))
    std::cout << " " << us;
  std::cout << std::endl;
}

static void VerifyODEState(CCharacterGraphicsTest &test,
                           const CBootSymbols &symbols)
{
  auto &vm = test.vm;
  vm.ResetDeadline(240s);
  test.upload(fs::absolute("Linux/Fixtures/ODEStateProbe.HC"), true, true,
              true);
  test.cmd("    OSTRun;");
  constexpr size_t row = 160 * 8, size = row * 32;
  const auto [values, times, entry] =
      test.addresses("OSTATE ", {size, 40, 1}, 1800);
  if (!test.reference)
    Check(entry == symbols.exports.at("__unholyos_holyc.ODENewGuest"), "Unexpected ODENew entry");
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "state.bin", values, size));
  // The second half passes the same array as state and DstateDt.
  constexpr uint64_t stock[]{
      0x73c0af07338edacfULL, 0x7c049b86bde4558aULL, 0x9982b25b9fa2160aULL,
      0x98b48c981e8f75b5ULL, 0x8c82f4f4023744abULL, 0x3ae8ccf92fbff06aULL,
      0x69843c5890a75283ULL, 0x197cd31958575ec2ULL, 0xbf541cb92cc41cfeULL,
      0xfcf71b04cadfce47ULL, 0xc8e23ee2bb55ca6eULL, 0x751d65aadd15e23aULL,
      0x90ed00794dc3cc4aULL, 0xe8e895f7ff100a5fULL, 0xf51afef4bfd65d03ULL,
      0x28954a38bfd6487ULL,  0x8e10dc7220cdeb13ULL, 0x734251fda5177cd8ULL,
      0x608325d644751d99ULL, 0x18810cc2d6018f68ULL, 0xb8f9ed39be4b3fd2ULL,
      0x7fd2a5260fd9db07ULL, 0x4d62048d20fcdedULL,  0xa96af107b8de18feULL,
      0x3058caabc8c0ce87ULL, 0x427644237fc2c54cULL, 0x2df63058e8ba025cULL,
      0x3cc4c4e32e628807ULL, 0x9f211d45cb5c379cULL, 0xec47c7617a6d3d5cULL,
      0x97d8b6d0e1f89765ULL, 0x4664240dcf5db34aULL};
  static_assert(size == std::size(stock) * row);
  for (size_t i = 0; i < std::size(stock); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < row; j++)
      hash = hash * 31 + data[i * row + j];
    Check(hash == stock[i],
          ("ODE state differs in case " + std::to_string(i)).c_str());
  }
  std::cout << "ODE mass and spring batch in us";
  for (auto us : ReadPhysical<5>(vm, times))
    std::cout << " " << us;
  std::cout << std::endl;
  test.cmd("OSTRing;");
  constexpr size_t bytes = 64 * 6 * 8;
  const auto [ring, samples, springs] =
      test.addresses("OSRING ", {bytes, 40, 1}, 1800);
  if (!test.reference)
    Check(springs == symbols.exports.at("__unholyos_holyc.ODECalcSpringsGuest"),
          "Unexpected ODECalcSprings entry");
  uint64_t hash = 0;
  for (auto byte :
       FileRead(CaptureGuestFile(vm, test.dir / "ring.bin", ring, bytes)))
    hash = hash * 31 + byte;
  Check(hash == 0x97c22af3e64c2667ULL,
        "ODE spring ring derivatives differ from stock");
  std::cout << "ODE spring ring " << std::hex << hash << std::dec << " us";
  for (auto us : ReadPhysical<5>(vm, samples))
    std::cout << " " << us;
  std::cout << std::endl;
  test.cmd("OSTWorkers;");
  test.wait_text("ODE workers 1 DONE");
}

static void VerifyODESteps(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/ODEStepsProbe.HC"), true, true,
              true);
  CBootSymbols symbols{};
  if (!test.reference)
    symbols = ReadBootSymbols(vm);
  test.cmd("OSCheck;");
  const auto [values, times, calls] =
      test.addresses("OSDATA ", {4096, 24, 8}, 1200);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "steps.bin", values, 4096));
  constexpr uint64_t expected[] = {0x7a6547c82a2b76e7ULL, 0x5d3f4909247c8f27ULL,
                                   0xb31bb02a92ebac73ULL,
                                   0xe465cfc9af754cedULL};
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < 1024; j++)
      hash = hash * 31 + data[i * 1024 + j];
    std::cout << "ODE step " << i << " " << std::hex << hash << std::dec
              << std::endl;
    Check(hash == expected[i],
          ("ODE trace differs in case " + std::to_string(i)).c_str());
  }
  const auto us = ReadPhysical<3>(vm, times);
  const auto count = ReadPhysical<1>(vm, calls)[0];
  Check(count == 11, "RK5 failed to retry the initial step");
  std::cout << "ODE RK5 us " << us[0] << " " << us[1] << " " << us[2]
            << " adaptive callbacks " << count << std::endl;
  test.cmd(R"("OSWIN %X %X %X\n",os_window,os_update,&ODECallDerivative;)");
  const auto window = test.addresses("OSWIN ", {192, 1, 1});
  const auto trace =
      FileRead(CaptureGuestFile(vm, test.dir / "window.bin", window[0], 192));
  uint64_t sum = 0;
  for (auto byte : trace)
    sum = sum * 31 + byte;
  Check(sum == 0x86B91904EFF92563ULL,
        "ODEsUpdate first stage differs from stock");
  std::cout << "ODE scale " << std::hex << sum << std::dec << std::endl;
  test.cmd(R"("OSCODE %X %X %X\n",os_euler,os_four,os_five;)");
  const auto code = test.addresses("OSCODE ", {1, 1, 1});
  if (!test.reference) {
    Check(window[1] == symbols.exports.at("__unholyos_holyc.ODEsUpdateGuest") &&
              window[2] == symbols.exports.at("__unholyos_holyc.ODECallDerivativeGuest") &&
              code[0] == symbols.exports.at("__unholyos_holyc.ODEOneStepGuest") &&
              code[1] == symbols.exports.at("__unholyos_holyc.ODERK4OneStepGuest") &&
              code[2] == symbols.exports.at("__unholyos_holyc.ODERK5OneStepGuest"),
          "Unexpected native ODE entry point");
  }
  VerifyODEState(test, symbols);
  VerifyODEForces(test);
  VerifyODEWindow(test, symbols);
  VerifyODEFind(test);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
