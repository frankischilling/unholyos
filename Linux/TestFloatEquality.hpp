#pragma once

static void VerifyFloatEquality(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *febd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("febd->max_blk=511;BlkDevAdd(febd,,0,1);Drv('B');");
  if (test.reference) {
    test.upload(fs::absolute("Linux/Fixtures/FloatEqualityProbe.HC"),false,false);
    test.enter_setup(R"(FileWrite("FE.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
  } else {
    test.enter_setup(R"(I64 fecopy=Copy("T:/Linux/Fixtures/FloatEqualityProbe.HC","FE.HC");)");
    test.enter_setup(R"("FE copy %d\n",fecopy;)");
    test.wait_text("FE copy 1");
  }
  test.enter_setup(R"(ExeFile("FE.HC");)");
  auto result=[&](const char *phase,std::string_view cmd) {
    test.enter_setup(cmd);
    std::smatch match;
    std::string screen;
    const std::regex pattern(std::string("FE ")+phase+" ([0-9A-F]+) DONE");
    test.wait([&](const auto &cells) {
      screen=test.visible(cells);
      return std::regex_search(screen,match,pattern);
    },"Missing floating equality result");
    const auto mask=std::stoull(match[1].str(),nullptr,16);
    std::cout<<"Floating equality "<<phase<<' '<<std::hex<<mask<<std::dec<<std::endl;
    return mask;
  };
  const auto jit=result("JIT",R"("FE JIT %X DONE\n",FEProbe;)");
  test.enter_setup(R"("FE compile %d\n",Cmp("FE.HC",,"FE.BIN");)");
  test.wait_text("FE compile 0");
  test.enter_setup(R"(Load("FE.BIN",LDF_SILENT);)");
  const auto aot=result("AOT",R"("FE AOT %X DONE\n",CallExtStr("FEProbe");)");
  test.snapshot("float-equality");
  Check(jit==0x3FF && aot==0x3FF,"HolyC floating equality differs from TempleOS");
}
