#pragma once

static void VerifyAdamHeap(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.setup_ram_disk("ahbd", 'B', 511, "Drv('B');");
  test.upload(fs::absolute("Linux/Fixtures/AdamHeapProbe.HC"), false, false,
              true);
  test.enter_setup(
      R"(FileWrite("AH.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
  test.enter_setup(R"(ExeFile("AH.HC");)");
  test.cmd(R"(DocClear;"AH source %X\n",AdamHeapProbe;)");
  const auto screen = test.visible(test.wait_text("AH source FFFFFF"));
  Check(screen.find("Task can't HeapRep on self.") != std::string::npos &&
            screen.find("028:00000078") != std::string::npos &&
            screen.find("123, 456,") != std::string::npos,
        "HeapRep changed the bucket total, free-list order or self warning");
  test.upload(fs::absolute("Linux/Fixtures/HeapDebugProbe.HC"),false,false,true);
  test.enter_setup(R"(FileWrite("HD.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
  test.cmd(R"(DocClear;ExeFile("HD.HC");)");
#ifdef UNHOLYOS_HEAP_DEBUG
  const bool debug=!test.reference;
#else
  const bool debug=false;
#endif
  const auto *result=debug?"Heap headers 1 48 40 7FFF DONE":"Heap headers 0 16 16 7FFF DONE";
  test.wait_text(result);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Adam heap and character output FFFFFF\n"<<result<<'\n';
}
