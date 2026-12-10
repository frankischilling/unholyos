#pragma once

static void VerifySpyDemo(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("U0 SpyIdle(I64){while(TRUE) Sleep(1000);}");
  test.cmd(R"(CTask *spy_worker=Spawn(&SpyIdle,0,"Spy worker");)");
  const std::string path=test.reference ? "T:/Demo/Spy.HC.Z" : "T:/Demo/Spy.HC";
  test.cmd("ExeFile(\""+path+"\");\"Spy returned %d\\n\",6*7;");
  const std::regex worker(R"(Task:([0-9A-F]+): *Spy worker)");
  std::string screen;
  std::smatch match;
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return screen.find("Task Addr:")!=screen.npos &&
        std::regex_search(screen,match,worker);
  },"Spy did not list the worker task");
  const auto address="0x"+match[1].str();
  const auto select=[&](std::string_view view) {
    test.type(address);
    test.key("ret");
    test.wait_text("StkRep");
    test.wait_text("CallerRep");
    test.type(view);
    test.key("ret");
  };
  select("1");
  const auto stack=test.visible(test.wait_text("PRESS A KEY"));
  Check(stack.find("[RSP+0000]")!=stack.npos &&
        stack.find("[RSP+00F8]")!=stack.npos,
        "Spy did not show the full 32-word stack window");
  test.snapshot("spy-stack");
  test.key("spc");
  test.wait_text("Task Addr:");
  select("2");
  const auto calls=test.visible(test.wait_text("PRESS A KEY"));
  Check(calls.find("CallerRep:")!=calls.npos && calls.find("SpyIdle")!=calls.npos,
        "Spy did not show the worker's HolyC call frame");
  test.snapshot("spy-caller");
  test.key("spc");
  test.wait_text("Task Addr:");
  test.type("0");
  test.key("ret");
  test.wait_text("Spy returned 42");
  test.cmd("Kill(spy_worker);");
  std::cout<<"Spy displayed the stack and caller report for a live HolyC task\n";
}
