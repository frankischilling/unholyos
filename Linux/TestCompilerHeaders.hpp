#pragma once

static void VerifyCompilerHeaders(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.setup_ram_disk("hdrbd",'B',511,"Drv('B');");
  test.upload_file("Linux/Fixtures/CompilerHeadersProbe.PRJ","Test.PRJ");
  test.upload_file("Linux/Fixtures/IntrinsicProbe.HC","Test.HC");
  test.enter_setup(R"(DocClear(,1);"Headers %d DONE\n",Cmp("Test.PRJ",,"Test.BIN.Z");)");
  auto screen=test.visible(test.wait_text("Headers 0 DONE",900));
  // DocRead can return an empty document for a missing include.
  Check(screen.find("File not found")==std::string::npos &&
        screen.find("ERROR:")==std::string::npos,
        "HolyC header diagnostics during compilation");
  test.enter_setup(R"("Loaded %d DONE\n",!!Load("Test.BIN.Z",LDF_SILENT);)");
  screen=test.visible(test.wait_text("Loaded 1 DONE",600));
  Check(screen.find("Intrinsic FFF 4433221122 DONE")!=std::string::npos,
        "Unexpected result after loading the project compiled with the original headers");
  test.snapshot("compiler-headers");
  std::cout<<"Compiled and ran a HolyC project with the five startup headers\n";
}
