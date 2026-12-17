#pragma once

static void VerifyHomeSnippets(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd(R"(Ed("~/Snippets/README.DD");)");
  test.wait_text("UnholyOS Snippets");
  test.key("shift-esc");
  test.wait_text("T:/Home>");
  test.cmd(R"(ExeFile("~/Snippets/CompilerExamples/DefaultArgument.HC");)");
  test.wait_text_at_column("Default scale 21",1);
  test.wait_text_at_column("Explicit scale 14",1);
  test.cmd(R"(ExeFile("~/Snippets/CompilerExamples/FunctionPointer.HC");)");
  test.wait_text_at_column("Indirect result 36",1);
  test.cmd(R"(ExeFile("~/Snippets/CompilerExamples/FormattedOutput.HC");)");
  test.wait_text_at_column("Hex 2A decimal 42",1);
  test.cmd(R"(ExeFile("~/Snippets/Stretch.HC");)");
  test.wait_text("EFI stretch unavailable.");
  test.cmd(R"(#include "~/Snippets/Mac.HC")");
  test.cmd(R"("Offline %d %d %d\n",MacInfo('RAM'),WebCamPreview,MacDrive('USB');)");
  test.wait_text_at_column("Offline -1 -1 0",1);
  test.enter_setup("U8 *frame=CAlloc(MAC_FRAME_BYTES);");
  test.enter_setup("frame[0]=1;frame[1]=2;frame[2]=3;");
  test.cmd(R"("Pixel %X %d %d\n",WebCamRGB(frame,0,0),WebCamLuma(frame,0,0),WebCamRGB(frame,320,0);)");
  test.wait_text_at_column("Pixel 30201 2 -1",1);
  test.cmd(R"("Read %d %d\n",WebCamWait(frame,230400),WebCamWait(frame,10);)");
  test.wait_text_at_column("Read -1 -2",1);
  test.enter_setup("Free(frame);");
  test.enter_setup("I64 saved_input=fp_getstr2;");
  test.enter_setup(R"(AdamFile("~/Snippets/CdAlias.HC");)");
  test.enter_setup(R"(AdamFile("~/Snippets/DelAlias.HC");)");
  test.enter_setup(R"(AdamFile("~/Snippets/EdAlias.HC");)");

  test.enter_setup(R"(AdamFile("~/Snippets/Cal.HC");)");
  test.enter_setup(R"(AdamFile("~/Snippets/LsAlias.HC");)");
  test.enter_setup(R"(AdamFile("~/Snippets/ClearAlias.HC");)");

  // Exercise all six handlers with the last one still on top.
  test.cmd("clear");
  test.cmd("ls --help");
  test.wait_text("Usage: ls [-l] [path or mask]");
  test.cmd("cal --help");
  test.wait_text("Usage: cal [-m|-s] [-3|-y]");
  test.cmd("cd ~/Snippets");
  test.wait_text("T:/Home/Snippets>");
  test.cmd("Ed ?");
  test.wait_text("Usage: ed [path]");
  test.cmd("del");
  test.wait_text("Usage: del [-r] <path>");
  test.cmd("DocClear(,1);");
  test.cmd("cd");
  test.wait_text("T:/Home>");

  test.setup_ram_disk("sdisk", 'B', 8191);
  test.enter_setup("frame=CAlloc(MAC_FRAME_BYTES);");
  test.cmd(R"("Saved %d\n",WebCamSave("B:/Test.BMP",frame,MAC_FRAME_BYTES);)");
  test.wait_text_at_column("Saved 1",1);
  test.cmd(R"("Existing %d\n",WebCamSave("B:/Test.BMP",frame,MAC_FRAME_BYTES);)");
  test.wait_text_at_column("Existing 0",1);
  test.enter_setup("Free(frame);");
  test.enter_setup(R"(FileWrite("B:/Scratch.TXT","Alias editor probe",18);)");
  test.cmd(R"("Scratch exists %d\n",!!FileFind("B:/Scratch.TXT");)");
  test.wait_text_at_column("Scratch exists 1",1);
  test.cmd("DocClear(,1);");
  test.cmd("ed B:/Scratch.TXT");
  test.wait_text_at_column("Alias editor probe",1);
  test.snapshot("editor");
  test.key("shift-esc");
  test.wait_text("T:/Home>");
  test.cmd("del B:/Scratch.TXT");
  test.cmd(R"("Scratch removed %d\n",!FileFind("B:/Scratch.TXT");)");
  test.wait_text_at_column("Scratch removed 1",1);
  test.enter_setup("ClearAliasOff;LsAliasOff;CalOff;");
  test.enter_setup("EdAliasOff;DelAliasOff;CdAliasOff;");
  test.cmd(R"("Input restored %d\n",fp_getstr2==saved_input;)");
  test.wait_text_at_column("Input restored 1",1);
  test.snapshot("aliases");
  test.enter_setup(R"(#include "~/Snippets/FileManager/FileManager.HC")");
  test.enter_setup(R"(#include "~/Snippets/FileManager/Tests.HC")");
  test.cmd(R"("Manager result %d\n",FileManagerTest;)");
  test.wait_text_at_column("Manager result 0",1);
  test.snapshot("manager");
  std::cout<<"Home snippets opened the catalog and ran compiler examples, aliases and file manager tests\n";
}
