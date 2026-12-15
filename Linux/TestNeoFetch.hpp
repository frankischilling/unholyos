#pragma once

static void VerifyNeoFetch(CCharacterGraphicsTest &test)
{
  const auto source=fs::path("Apps/NeoFetch/NeoFetch.HC");
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  if (test.reference)
    test.upload(source,true);
  else
    test.cmd(R"(ExeFile("::/Apps/NeoFetch/NeoFetch.HC");)");
  const auto screen=test.visible(test.wait_text("Boot     T:/"));
  Check(screen.find(test.reference ? "OS       TempleOS x86-64" :
                                      "OS       UnholyOS x86-64")!=std::string::npos,
        "NeoFetch reported the wrong operating system");
  for (const auto *field : {"Version  5.030", "CPU      ", "Cores    1",
                            "Uptime   ", "Heap     ", "MiB", "Terminal "}) {
    const auto message=std::string("NeoFetch output is missing ")+field;
    Check(screen.find(field)!=std::string::npos,
          message.c_str());
  }
  test.cmd(R"("NeoFetch result %d\n",6*7;)");
  test.wait_text("NeoFetch result 42");
  test.snapshot("neofetch-terminal");
  std::cout << "NeoFetch printed the system summary and returned to HolyC\n";
}
