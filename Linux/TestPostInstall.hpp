#pragma once

static void WaitPostInstallStart(CCharacterGraphicsTest &test,bool staff,bool bundled=false)
{
  test.wait_text("Host VM:");
  test.key("shift-esc");
  const auto screen=test.visible(test.wait_text("PRESS A KEY"));
  const auto title=staff?"Complete TOS install from TOS_Staff.ISO":
                         "Complete TOS install from TOS_Distro.ISO";
  Check(screen.find(title)!=std::string::npos,"Wrong post-install title");
  for (int i=1;i<=3;i++)
    Check((screen.find("Download TOS_Supplemental"+std::to_string(i)+".ISO.C")!=
              std::string::npos)!=bundled,"Unexpected supplemental DVD instructions");
  if (bundled)
    Check(screen.find("All three supplemental discs are installed.")!=std::string::npos,
          "Missing bundled supplemental status");
}

static void DeclinePostInstallExtras(CCharacterGraphicsTest &test)
{
  test.key("spc");
  for (int i=1;i<=3;i++) {
    const auto image="TOS_Supplemental"+std::to_string(i)+".ISO.C";
    test.wait([&](const auto &cells) {
      const auto screen=test.visible(cells);
      return screen.find("change ide1-cd0 /home/tad/Downloads/"+image)!=
                 std::string::npos && screen.find("PRESS A KEY")!=std::string::npos;
    },"Missing supplemental DVD change prompt");
    test.key("shift-esc");
  }
  test.wait_text("the distro ISO's");
  test.key("n");
  test.wait_text("Reboot (y or n)?");
  test.key("n");
}

static void VerifyPostInstall(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload("Linux/Fixtures/PostInstallProbe.HC",true);
  else
    test.cmd(R"(ExeFile2("::/PostInstallProbe.HC");)");

  if (!test.reference) {
    test.cmd("PostInstallProbe(TRUE,TRUE);");
    WaitPostInstallStart(test,true,true);
    test.key("spc");
    test.wait_text("the distro ISO's");
    test.key("n");
    test.wait_text("Reboot (y or n)?");
    test.key("n");
    test.wait_text("Post install 33 DONE");
  }

  const auto begin=[&](bool staff) {
    test.cmd(staff?"PostInstallProbe(TRUE);":"PostInstallProbe(FALSE);");
    WaitPostInstallStart(test,staff);
  };
  begin(false);
  test.key("shift-esc");
  test.wait_text("Post install 31 DONE");
  begin(true);
  DeclinePostInstallExtras(test);
  test.wait_text("Post install 33 DONE");
  begin(false);
  DeclinePostInstallExtras(test);
  test.wait_text("Post install 3B DONE");
  test.snapshot("post-install");
  std::cout<<"Post-install commands matched prompts, account copy, deferred boot, and window restoration\n";
}
