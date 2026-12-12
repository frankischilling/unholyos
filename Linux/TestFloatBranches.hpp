#pragma once

static void VerifyFloatBranches(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(210s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *fbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("fbd->max_blk=511;BlkDevAdd(fbd,,0,1);Drv('B');");
  test.upload(fs::absolute("Linux/Fixtures/FloatBranchesProbe.HC"), false,
              false, true);
  test.enter_setup(R"(FileWrite("FB.HC",cgprobe,StrLen(cgprobe));)");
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
            {"FBLiteral", 39, 0xA470E50454A6312A}};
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
  test.cmd(R"("FB source %X\n",_FloatBranches;)");
  test.wait_text("FB source FFFF");
  test.cmd(R"("FB compile %d\n",Cmp("FB.HC",,"FB.BIN");)");
  test.wait_text("FB compile 0");
  test.enter_setup(R"(Load("FB.BIN",LDF_SILENT);)");
  test.enter_setup("_extern _FloatBranches I64 FBLoaded();");
  test.cmd(R"("FB module %X\n",FBLoaded;)");
  test.wait_text("FB module FFFF");
  std::cout << "Float branches matched in source and module code\n";
}
