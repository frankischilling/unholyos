#pragma once

static void VerifyAssignmentAddress(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(300s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *abd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("abd->max_blk=511;BlkDevAdd(abd,,0,1);Drv('B');");
  test.upload(fs::absolute("Linux/Fixtures/AssignmentAddressProbe.HC"), false,
              false, true);
  test.enter_setup(R"(FileWrite("Addr.HC",cgprobe,StrLen(cgprobe));)");
  test.enter_setup(R"(ExeFile("Addr.HC");)");
  test.enter_setup(R"("Address source %X\n",_AssignmentAddress;)");
  test.wait_text("Address source 1FF");
  test.enter_setup(R"("Address compile %d\n",Cmp("Addr.HC",,"Addr.BIN");)");
  test.wait_text("Address compile 0");
  test.enter_setup(R"(Load("Addr.BIN",LDF_SILENT);)");
  test.enter_setup("_extern _AssignmentAddress I64 AddressLoaded();");
  test.enter_setup(R"("Address module %X\n",AddressLoaded;)");
  test.wait_text("Address module 1FF");
  test.enter_setup("Free(cgprobe);DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/RowOffsetsProbe.HC"), false, false,
              true);
  test.enter_setup(
      R"(FileWrite("Rows.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
  test.enter_setup(R"(ExeFile("Rows.HC");)");
  test.enter_setup(
      "I64 ro_source[16],ro_module[16];_RowOffsets(ro_source,1,3);");
  test.enter_setup(R"("Rows compile %d\n",Cmp("Rows.HC",,"Rows.BIN");)");
  test.wait_text("Rows compile 0");
  test.enter_setup(R"(Load("Rows.BIN",LDF_SILENT);)");
  test.enter_setup("_extern _RowOffsets U0 RowsLoaded(I64 *p,I64 i,I64 j);");
  test.enter_setup("RowsLoaded(ro_module,1,3);");
  test.enter_setup(R"("ROWADDR %X %X %X\n",ro_source,ro_module,&_RowOffsets;)");
  const auto addresses = test.addresses("ROWADDR ", {128, 128, 1});
  constexpr std::array<int64_t, 16> expected{3, 24, -3, 3, 24, 24, 24, 24,
                                             3, 24, 24, 3, 3,  6,  24, 24};
  for (auto a : {addresses[0], addresses[1]}) {
    const auto offsets = ReadPhysical<16>(test.vm, a);
    for (size_t i = 0; i < expected.size(); i++)
      Check(int64_t(offsets[i]) == expected[i],
            ("Row offset differs at index " + std::to_string(i)).c_str());
  }
  std::cout<<"Row offsets matched in source and module code\n";
  test.enter_setup("I64 bad_target=0;");
  test.enter_setup("(0+bad_target)=7;");
  test.wait_text("Invalid lval");
  test.enter_setup(R"("Unchanged %d\n",bad_target;)");
  test.wait_text("Unchanged 0");
  std::cout << "HolyC computed assignment addresses matched in source and "
               "module code\n";
}
