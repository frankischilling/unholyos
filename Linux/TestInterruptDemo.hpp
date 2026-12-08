#pragma once

static void VerifyInterruptDemo(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("U8 *id_previous=IntEntryGet(I_USER);");
  test.cmd(R"hc(ExeFile("T:/Demo/Lectures/InterruptDemo.HC");)hc");
  const std::regex cycles(R"(Interrupt Cycles: +([0-9]+\.[0-9]{5}))");
  const std::regex calls(R"(Call +Cycles: +([0-9]+\.[0-9]{5}))");
  const auto terminal=test.visible(test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    return std::regex_search(screen,cycles) && std::regex_search(screen,calls);
  },"InterruptDemo.HC did not report both cycle measurements",1000));
  std::smatch interrupt,call;
  std::regex_search(terminal,interrupt,cycles);
  std::regex_search(terminal,call,calls);
  Check(std::stod(interrupt[1])>0 && std::stod(call[1])>0,
        "InterruptDemo.HC reported a nonpositive cycle count");
  test.cmd(R"hc("IDT initial %d\n",IntEntryGet(I_USER)==id_previous;)hc");
  test.wait_text("IDT initial 1");

  test.enter_setup("IntEntrySet(I_USER,F_UNARY_MINUS_INT,IDTET_TRAP);");
  test.enter_setup("F64 iv;");
  constexpr auto report=R"hc("ID %X %X\n",UnaryMinusInt(iv)(I64),UnaryMinusCall(iv)(I64);)hc";
  test.enter_setup("*(&iv)(I64 *)=0x3FF4000000000000;");
  test.cmd(report);
  test.wait_text("ID BFF4000000000000 BFF4000000000000");
  test.enter_setup("*(&iv)(I64 *)=0xC004000000000000;");
  test.cmd(report);
  test.wait_text("ID 4004000000000000 4004000000000000");
  test.enter_setup("iv=0;");
  test.cmd(report);
  test.wait_text("ID 8000000000000000 8000000000000000");
  test.enter_setup("*(&iv)(I64 *)=0x8000000000000000;");
  test.cmd(report);
  test.wait_text("ID 0 0");
  test.enter_setup("*(&iv)(I64 *)=1;");
  test.cmd(report);
  test.wait_text("ID 8000000000000001 8000000000000001");
  test.cmd("IntEntrySet(I_USER,id_previous,IDTET_IRQ);");
  test.cmd(R"hc("IDT restored %d\n",IntEntryGet(I_USER)==id_previous;)hc");
  const auto result=test.visible(test.wait_text("IDT restored 1"));
  std::ofstream(test.dir/"interrupt-demo.txt") << terminal << result;
  std::cout << "InterruptDemo.HC measured " << interrupt[1] << " cycles per interrupt and "
            << call[1] << " per call and matched x87 sign changes\n";
}
