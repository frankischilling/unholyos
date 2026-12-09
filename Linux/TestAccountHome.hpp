#pragma once

static void VerifyAccountHome(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  if (!test.reference) {
    test.wait_text("Install onto hard drive (y or n)?");
    test.key("n");
    test.wait_text("Install onto hard drive (y or n)? NO");
  }
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload("Linux/Fixtures/AccountHomeProbe.HC",true);
  else
    test.cmd(R"(ExeFile2("::/AccountHomeProbe.HC");)");
  const auto screen=test.visible(test.wait_text("Account Home 3F 42 DONE"));
  std::ofstream(test.dir/"account-home.txt")<<screen;
  test.snapshot("account-home");
  std::cout<<"The account MakeHome started two user tasks and loaded its TOS commands (42)\n";
}
