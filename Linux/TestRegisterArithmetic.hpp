#pragma once

static void VerifyRegisterArithmetic(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *rbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("rbd->max_blk=511;BlkDevAdd(rbd,,0,1);Drv('B');");
  test.upload(fs::absolute("Linux/Fixtures/RegisterArithmeticProbe.HC"), false,
              false, true);
  test.enter_setup(R"(FileWrite("Reg.HC",cgprobe,StrLen(cgprobe));)");
  test.enter_setup(R"(ExeFile("Reg.HC");)");
  test.enter_setup(R"("REGCODE %X %X %X\n",&RAPair,&RAStore,&RAImmediate;)");
  const auto code = test.addresses("REGCODE ", {112, 62, 42});
  auto capture = [&](unsigned i, const char *name, size_t size) {
    Check(test.in_memory(code[i], size), "Invalid register probe address");
    return FileRead(CaptureGuestFile(test.vm, test.dir / name, code[i], size));
  };
  const auto pair = capture(0, "pair.bin", test.reference ? 113 : 161);
  const auto store = capture(1, "store.bin", 62);
  const auto imm = capture(2, "imm.bin", 42);
  auto contains = [](const Bytes &body, std::initializer_list<uint8_t> bytes) {
    return std::search(body.begin(), body.end(), bytes.begin(), bytes.end()) !=
           body.end();
  };
  // Both calls return in RAX. Combine the saved result in R9, then update R11.
  Check(contains(pair, {0x49, 0x03, 0xC1, 0x49, 0x01, 0xC3}) &&
            contains(pair, {0x49, 0x23, 0xC1, 0x49, 0x29, 0xC3}) &&
            contains(pair, {0x49, 0x0B, 0xC1, 0x49, 0x31, 0xC3}) &&
            contains(pair, {0x49, 0x33, 0xC1, 0x49, 0x09, 0xC3}),
        "Register call results differ from TempleOS");
  Check(contains(store, {0x66, 0x42, 0x89, 0x04, 0x67}) &&
            contains(store, {0x89, 0x77, 4, 0x81, 0x47, 4, 0, 0, 0, 0}),
        "Expected a scaled word store and a truncated dword update");
  Check(contains(imm,
                 {0x33, 0xC0, 0xB0, 91, 0x49, 0xFF, 0xC6, 0x49, 0xFF, 0xCE}) &&
            contains(imm, {0x41, 0x0F, 0xBA, 0xEE, 8}),
        "Expected SetRAX, INC, DEC and BTS R14D,8");
  test.enter_setup(R"("Register source %X\n",_RegisterArithmetic;)");
  test.wait_text("Register source FFF");
  test.enter_setup(R"("Register compile %d\n",Cmp("Reg.HC",,"Reg.BIN");)");
  test.wait_text("Register compile 0");
  test.enter_setup(R"(Load("Reg.BIN",LDF_SILENT);)");
  test.enter_setup("_extern _RegisterArithmetic I64 RegLoaded();");
  test.enter_setup(R"("Register module %X\n",RegLoaded;)");
  test.wait_text("Register module FFF");
  std::cout << "Register arithmetic matched in source and module code\n";
}
