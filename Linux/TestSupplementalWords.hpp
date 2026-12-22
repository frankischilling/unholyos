#pragma once

static void VerifySupplementalWords(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(0);");
  test.setup_ram_disk("word_bd",'B',511);
  if (test.reference) {
    const auto source=fs::absolute("Home/Supplemental/Sup1Words/HappyWords.TXT");
    test.enter_setup(R"(DirMk("B:/Sup1");DirMk("B:/Sup1/Sup1Words");HomeSet("B:/");)");
    test.upload(source,false,false);
    test.enter_setup(R"(U8 *happy_file="B:/Sup1/Sup1Words/HappyWords.TXT";)");
    test.cmd("\"Saved %d DONE\\n\",!!FileWrite(happy_file,cgprobe,"+
                     std::to_string(fs::file_size(source))+");Free(cgprobe);");
    test.wait_text("Saved 1 DONE");
  }
  test.upload(fs::absolute("Linux/Fixtures/WordMaskProbe.HC"),true,true,true);
  test.wait_text("Happy words 702 94E7A26027A48FDA");
  test.wait_text("Word masks 3F DONE");
  test.snapshot("word-masks");
  std::cout<<"GodInit preserved 702 HappyWords entries after a failed search\n";
}
