#pragma once

static void VerifyAssignmentAddress(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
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
  test.enter_setup("I64 bad_target=0;");
  test.enter_setup("(0+bad_target)=7;");
  test.wait_text("Invalid lval");
  test.enter_setup(R"("Unchanged %d\n",bad_target;)");
  test.wait_text("Unchanged 0");
  std::cout << "HolyC computed assignment addresses matched in source and "
               "module code\n";
}
