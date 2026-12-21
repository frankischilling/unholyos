#pragma once

static void VerifyElijah(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd(R"(ExeFile("::/Apps/Elijah/Run.HC");)");
  test.wait_text("ELIJAH-1.5M",450);
  test.wait_text("User>");
  test.cmd("/simd avx2");
  test.wait_text("AVX2 unavailable");
  test.cmd("/len 8");
  test.wait_text("[max_toks=8]");
  test.cmd("/temp 0");
  test.wait_text("[temp=0.00]");
  test.cmd("What is love?");
  test.wait_text("God> the word of ");
  test.wait_text("ctx=34/2048");
  test.cmd("/quit");
  test.wait_text("[shutdown clean]");
  test.cmd(R"("Elijah returned to HolyC %d\n",6*7;)");
  test.wait_text("Elijah returned to HolyC 42");
  test.snapshot("elijah-terminal");
  std::cout << "Elijah loaded the bundled model, generated a reply and returned to HolyC\n";
}
