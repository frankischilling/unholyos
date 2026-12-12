#pragma once

static void VerifyODESteps(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/ODEStepsProbe.HC"), true, true,
              true);
  CBootSymbols symbols{};
  if (!test.reference) {
    // The window manager calls the kernel directly. The other four
    // entries must resolve through the names inherited from Adam.
    symbols = ReadBootSymbols(vm);
    test.cmd("os_update=" + std::to_string(symbols.exports.at("ODEsUpdate")) +
             ";");
  }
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
    Check(window[1] == symbols.exports.at("ODEsUpdate") &&
              window[2] == symbols.exports.at("ODECallDerivative") &&
              code[0] == symbols.exports.at("ODEOneStep") &&
              code[1] == symbols.exports.at("ODERK4OneStep") &&
              code[2] == symbols.exports.at("ODERK5OneStep"),
          "Unexpected native ODE entry point");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
