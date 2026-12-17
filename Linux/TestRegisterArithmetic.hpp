#pragma once

static void VerifyRegisterArithmetic(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.setup_ram_disk("rbd", 'B', 511, "Drv('B');");
  test.upload(fs::absolute("Linux/Fixtures/RegisterArithmeticProbe.HC"), false,
              false, true);
  test.enter_setup(R"(FileWrite("Reg.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
  test.cmd("DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/RegisterLimits.HC"), false,false,true);
  test.enter_setup(R"(FileWrite("Limits.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
  test.enter_setup(R"(ExeFile("Limits.HC");)");
  test.enter_setup(R"("LIMITCODE %X %X %X\n",&RALow,&RAHigh,&RADirect;)");
  const auto first=test.addresses("LIMITCODE ",{37,37,37});
  test.enter_setup(R"("LIMITARGS %X %X %X\n",&RALowU,&RAHidden,&RAArg;)");
  const auto args=test.addresses("LIMITARGS ",{37,1,1});
  test.enter_setup(R"("Limit source %X\n",_RegisterLimits;)");
  test.wait_text("Limit source 1F");
  test.enter_setup(R"("REGCODE %X %X %X\n",&RAPair,&RAStore,&RAImmediate;)");
  const auto code = test.addresses("REGCODE ", {113, 62, 42});
  auto capture = [&](unsigned i, const char *name, size_t size) {
    Check(test.in_memory(code[i], size), "Invalid register probe address");
    return FileRead(CaptureGuestFile(test.vm, test.dir / name, code[i], size));
  };
  const auto pair = capture(0, "pair.bin", 113);
  const auto store = capture(1, "store.bin", 62);
  const auto imm = capture(2, "imm.bin", 42);
  auto contains = [](const Bytes &body, std::initializer_list<uint8_t> bytes) {
    return std::search(body.begin(), body.end(), bytes.begin(), bytes.end()) !=
           body.end();
  };
  // The stock RAPair has four 22-byte sequences. Only the relative
  // displacements to RAArg depend on where the compiler allocated it.
  auto target=[&](size_t at) {
    Check(pair[at]==0xE8,"Expected a near call to RAArg");
    return code[0]+at+5+int32_t(ReadLE(pair,at+1,4));
  };
  const auto leaf=target(16);
  Check(leaf==args[2],"Invalid RAArg target");
  // Both calls move with the JIT heap. Check their targets before
  // comparing the rest of each body with the original compiler's bytes.
  const std::array limits{first[0],first[1],first[2],args[0]};
  constexpr uint8_t conditions[]{0x4F,0x42,0x4C,0x47};
  for (unsigned i=0;i<limits.size();i++) {
    auto body=FileRead(CaptureGuestFile(test.vm,test.dir/("limit"+std::to_string(i)+".bin"),
                                        limits[i],37));
    for (unsigned at:{11U,20U}) {
      const auto called=limits[i]+at+5+int32_t(ReadLE(body,at+1,4));
      Check(called==(i==2 && at==20 ? args[1] : leaf),
            "Unexpected min/max argument call");
      std::fill_n(body.begin()+at+1,4,0);
    }
    const Bytes stock{0x55,0x48,0x8B,0xEC,0x56,0x48,0x8B,0x75,0x10,
                      0x6A,7,0xE8,0,0,0,0,0x4C,0x8B,0xC8,0x56,0xE8,0,0,0,0,
                      0x49,0x3B,0xC1,0x49,0x0F,conditions[i],0xC1,
                      0x5E,0x5D,0xC2,8,0};
    Check(body==stock,"Min/max argument registers differ from TempleOS");
  }
  Bytes expected{0x55,0x48,0x8B,0xEC,0x56,0x49,0x53,0x48,0x8B,0x75,0x18,
                 0x4C,0x8B,0x5D,0x10};
  constexpr uint8_t ops[][3]{{3,0x03,0x01},{7,0x23,0x29},{32,0x0B,0x31},{63,0x33,0x09}};
  auto call=[&] {
    const auto at=expected.size();
    Check(target(at)==leaf,"RAPair called a different leaf");
    expected.insert(expected.end(),pair.begin()+at,pair.begin()+at+5);
  };
  for (auto [arg,combine,update]:ops) {
    expected.push_back(0x56); // PUSH RSI
    call();
    expected.insert(expected.end(),{0x4C,0x8B,0xC8,0x6A,arg}); // MOV R9,RAX / PUSH imm8
    call();
    expected.insert(expected.end(),{0x49,combine,0xC1,0x49,update,0xC3});
  }
  expected.insert(expected.end(),{0x49,0x8B,0xC3,0x49,0x5B,0x5E,0x5D,0xC2,0x10,0});
  Check(pair==expected,"Register call results differ from TempleOS");
  Check(contains(store, {0x66, 0x42, 0x89, 0x04, 0x67}) &&
            contains(store, {0x89, 0x77, 4, 0x81, 0x47, 4, 0, 0, 0, 0}),
        "Expected a scaled word store and a truncated dword update");
  Check(contains(imm,
                 {0x33, 0xC0, 0xB0, 91, 0x49, 0xFF, 0xC6, 0x49, 0xFF, 0xCE}) &&
            contains(imm, {0x41, 0x0F, 0xBA, 0xEE, 8}),
        "Expected SetRAX, INC, DEC and BTS R14D,8");
  test.enter_setup(R"("Register source %X\n",_RegisterArithmetic;)");
  test.wait_text("Register source FFF");
  test.enter_setup(R"("Register compile %d\n",Cmp("Limits.HC",,"Reg.BIN");)");
  test.wait_text("Register compile 0");
  test.enter_setup(R"(Load("Reg.BIN",LDF_SILENT);)");
  test.enter_setup("_extern _RegisterArithmetic I64 RegLoaded();");
  test.enter_setup(R"("Register module %X\n",RegLoaded;)");
  test.wait_text("Register module FFF");
  test.enter_setup("_extern _RegisterLimits I64 LimitsLoaded();");
  test.enter_setup(R"("Limit module %X\n",LimitsLoaded;)");
  test.wait_text("Limit module 1F");
  std::cout << "Register arithmetic and min/max matched in source and module code\n";
}
