#pragma once

static void VerifyHomeSnippets(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd(R"(ExeFile("~/Snippets/Stretch.HC");)");
  test.wait_text("EFI stretch unavailable.");
  test.enter_setup("I64 saved_input=fp_getstr2;");
  test.enter_setup(R"(AdamFile("~/Snippets/CdAlias.HC");)");
  test.enter_setup(R"(AdamFile("~/Snippets/DelAlias.HC");)");
  test.enter_setup(R"(AdamFile("~/Snippets/EdAlias.HC");)");

  // Exercise all three handlers with the last one still on top.
  test.cmd("cd ~/Snippets");
  test.wait_text("T:/Home/Snippets>");
  test.cmd("Ed ?");
  test.wait_text("Usage: ed [path]");
  test.cmd("del");
  test.wait_text("Usage: del [-r] <path>");
  test.cmd("DocClear(,1);");
  test.cmd("cd");
  test.wait_text("T:/Home>");

  test.setup_ram_disk("sdisk", 'B', 511);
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
  test.enter_setup("EdAliasOff;DelAliasOff;CdAliasOff;");
  test.cmd(R"("Input restored %d\n",fp_getstr2==saved_input;)");
  test.wait_text_at_column("Input restored 1",1);
  test.snapshot("aliases");
  std::cout<<"Home snippets changed directory, edited and removed a RAM file and restored input\n";
}
