#pragma once

static void VerifyFloatBranches(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(300s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.setup_ram_disk("fbd", 'B', 511, "Drv('B');");
  // Transfer, interpret and compile the four fixtures together.
  const auto source = test.dir / "FloatBranches.HC";
  {
    std::ofstream file(source, std::ios::binary);
    file.exceptions(std::ios::badbit | std::ios::failbit);
    for (auto name : {"FloatBranchesProbe.HC", "FloatStepsProbe.HC",
                      "FloatChainProbe.HC", "FloatChainX87.HC"})
      file << std::ifstream(fs::path("Linux/Fixtures") / name, std::ios::binary).rdbuf() << '\n';
    file.close();
  }
  test.upload(source, false, false, true);
  test.enter_setup(R"(FileWrite("FB.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
  test.enter_setup(R"(ExeFile("FB.HC");)");
  // Compare the complete functions through RET, including the trailing
  // binary64 constants in FBLimit and FBInteger.
  constexpr struct
  {
    const char *name;
    size_t size;
    uint64_t hash;
  } stock[]{{"FBCmp", 30, 0x8AC93484112BA916},
            {"FBCopy", 26, 0xE2BD7D64289C1712},
            {"FBStep", 26, 0x14B624CFBC07C51B},
            {"FBLimit", 56, 0x239496C2CB141DC9},
            {"FBInteger", 41, 0x505C3288510D3730},
            {"FBLiteral", 39, 0xA470E50454A6312A},
            {"FSFrame", 28, 0x700870DD4DF04BC9},
            {"FSReg", 33, 0x317D2E1607FE9096},
            {"FSOld", 39, 0x7D60E0DD8C534312},
            {"FSImplicit", 40, 0x86286695AD1A5357},
            {"FSDecrement", 42, 0x40B6FAECC1FA8FDF},
            {"FSIncrement", 47, 0x9A631385A72A0800}};
  for (unsigned i = 0; i < std::size(stock); i += 3) {
    const auto marker = "FBCODE" + std::to_string(i) + " ";
    test.cmd("\"" + marker + "%X %X %X\\n\",&" + stock[i].name + ",&" +
             stock[i + 1].name + ",&" + stock[i + 2].name + ";");
    const auto code = test.addresses(
        marker, {stock[i].size, stock[i + 1].size, stock[i + 2].size});
    for (unsigned k = 0; k < 3; k++) {
      const auto &[name, size, expected] = stock[i + k];
      const auto file = test.dir / (std::string(name) + ".bin");
      uint64_t sum = 0;
      for (auto b : FileRead(CaptureGuestFile(test.vm, file, code[k], size)))
        sum = sum * 31 + b;
      if (sum != expected)
        throw std::runtime_error(std::string(name) +
                                 " code differs from TempleOS");
    }
  }
  test.enter_setup(R"("FB source %X %X\n",_FloatBranches,_FloatSteps;)");
  test.wait_text("FB source FFFF 1FFFF");
  test.enter_setup("F64 fc_src[16],fc_mod[16],fc_chip[4];");
  test.enter_setup("_FloatChain(fc_src,-1.2,3.7,2.3);FCX87(fc_chip,-1.2,3.7,2.3);");
  test.cmd(R"("FB compile %d\n",Cmp("FB.HC",,"FB.BIN");)");
  test.wait_text("FB compile 0");
  test.enter_setup(R"(Load("FB.BIN",LDF_SILENT);)");
  test.enter_setup("_extern _FloatBranches I64 FBLoaded();");
  test.enter_setup("_extern _FloatSteps I64 FSLoaded();");
  test.enter_setup(R"("FB module %X %X\n",FBLoaded,FSLoaded;)");
  test.wait_text("FB module FFFF 1FFFF");
  std::cout << "Float branches matched in source and module code\n";
  test.enter_setup(
      "_extern _FloatChain U0 FCLoaded(F64 *p,F64 a,F64 b,F64 c);");
  test.enter_setup("FCLoaded(fc_mod,-1.2,3.7,2.3);");
  test.cmd(R"("FCCODE %X %X %X\n",fc_src,fc_mod,fc_chip;)");
  const auto addr = test.addresses("FCCODE ", {128, 128, 32});
  constexpr std::array<uint64_t, 16> expected{
      0x4019000000000000ULL, 0x4033b6ae7d566cf6ULL, 0x3fbaed7cba3ff40aULL,
      0x40154fdf3b645a1fULL, 0x40146e2eb1c432c9ULL, 0x40a304c2978d4fdeULL,
      0x401af5c28f5c28f7ULL, 0x3fe7deca084d7deeULL, 0x4038028f5c28f5c4ULL,
      0x4002147ae147ae14ULL, 0x4019000000000000ULL, 0x3fe7deca084d7deeULL,
      0xbffb7d8c334da3f3ULL, 0xbfe7151d68d41953ULL, 0x40020ec020391d4dULL,
      0xbffd7b69ed0cc6ceULL};
  // FPTAN and FPATAN can round differently across CPUs. KVM runs the
  // host instructions. TCG must also reproduce the recorded DVD bits.
  const auto chip = ReadPhysical<4>(test.vm, addr[2]);
  const auto src = ReadPhysical<16>(test.vm, addr[0]);
  const auto mod = ReadPhysical<16>(test.vm, addr[1]);
  const bool kvm = test.vm.KvmEnabled();
  for (size_t i = 0; i < expected.size(); i++) {
    const auto bits = i < 12 ? expected[i] : chip[i - 12];
    if (src[i] != bits || mod[i] != bits || (!kvm && bits != expected[i])) {
      std::ostringstream error;
      error << "Floating expression differs at index " << i << std::hex
            << ", source " << src[i] << ", module " << mod[i]
            << ", expected " << bits;
      if (!kvm)
        error << ", TCG DVD " << expected[i];
      throw std::runtime_error(error.str());
    }
  }
  std::cout
      << "All 16 floating expressions matched in source and module code\n";
}
