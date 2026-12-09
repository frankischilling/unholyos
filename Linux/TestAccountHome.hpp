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
  test.cmd(R"(I64 ah=HashFind("TOSBootHDIns",Fs->hash_table,HTT_FUN)!=NULL;)");
  test.cmd(R"(ah+=2*(HashFind("TOSRegen",Fs->hash_table,HTT_FUN)!=NULL);)");
  test.cmd("ah+=4*(user1 && user2 && user1!=user2);");
  test.cmd(R"(ah+=8*(HashFind("TOSStdIns",Fs->hash_table,HTT_FUN)!=NULL);)");
  test.cmd(R"(ah+=16*(Define("TOS_DVD_CFG")!=NULL);)");
  test.cmd("I64 *ahdup=doldoc.type_flags_chk_dup;");
  test.cmd("ah+=32*(doldoc.hash && Bt(ahdup,DOCT_LEFT_MARGIN));");
  test.cmd(R"("Account Home %X %d %s\n",ah,6*7,"DONE";)");
  const auto screen=test.visible(test.wait_text("Account Home 3F 42 DONE"));
  std::ofstream(test.dir/"account-home.txt")<<screen;
  test.snapshot("account-home");
  std::cout<<"The account MakeHome started two user tasks and loaded its TOS commands (42)\n";
}
