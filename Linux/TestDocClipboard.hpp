#pragma once

inline void CCharacterGraphicsTest::RunDocClipboard()
{
  cmd("WinMax;ClipDel;0;");
  cmd(R"(CDoc *cb=DocNew;DocPrint(cb,"abcdef");DocTop(cb);DocEd(cb);)");
  wait_text("abcdef  ");
  key("shift-right");
  key("shift-right");
  key("ctrl-insert");
  key("end");
  key("shift-insert");
  wait_text("abcdefab  ");
  key("shift-left");
  key("shift-left");
  key("shift-delete");
  wait_text("abcdef  ");
  key("ctrl-v");
  wait_text("abcdefab  ");
  snapshot("clipboard-pasted");
  key("esc");
  wait_text("T:/Home>");
  cmd(R"hc(DocRst(cb,1);if(cb->head.next==cb)"CLR %X\n",1;0;)hc");
  wait_text("CLR 1");
  std::cout << "Clipboard shortcuts selected, copied, cut and pasted text\n";
}

inline void CCharacterGraphicsTest::RunRevFile()
{
  cmd("WinMax;0;");
  cmd("I64 rn;U8 *rp;0;");
  cmd(R"("RVP %X %X %X\n",&rp,&rn,&rn;0;)");
  const auto result = addresses("RVP ");
  cmd("CBlkDev *rbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  cmd("rbd->max_blk=4095;BlkDevAdd(rbd,,0,1);");
  cmd(R"(HomeSet("B:/");)");
  cmd(R"(ExeFile2("::/Demo/RevFileDemo/Rev");0;)");
  enter_setup(R"(rp=FileRead("~/DemoPoemFwd.DD.Z",&rn);0;)");
  uint64_t data = 0;
  wait([&](const Cells &) { return (data = ReadPhysical<1>(vm, result[0])[0]); },
       "Rev.HC did not create the reversed poem");
  const auto size = ReadPhysical<1>(vm, result[1])[0];
  Check(size && size < 4096 && in_memory(data, size), "Invalid reversed poem");
  const auto output = dir / "reversed-poem.dd";
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
             std::to_string(data) + R"(,"size":)" + std::to_string(size) +
             R"(,"filename":")" + output.string() + R"("}})");

  const auto bytes = FileRead("Demo/RevFileDemo/DemoPoemBwd.DD");
  std::vector<std::string> lines;
  std::string line;
  for (auto ch : bytes) {
    if (ch == '\n') {
      lines.push_back(line);
      line.clear();
    } else if (ch != '\r') {
      line += char(ch);
    }
  }
  Check(line.empty() && lines.size() == 42, "Unexpected original poem layout");
  constexpr uint8_t dol_doc_cursor = 0x05;
  std::vector<uint8_t> expected;
  for (auto it = lines.rbegin(); it != lines.rend(); ++it) {
    if (it == lines.rbegin() + 1)
      expected.push_back(dol_doc_cursor);
    expected.insert(expected.end(), it->begin(), it->end());
    expected.push_back('\n');
  }
  Check(FileRead(output) == expected,
        "Rev.HC output differed from the 42 reversed lines and saved cursor");
  std::cout << "Original Rev.HC reversed all 42 lines and saved the cursor before the byline\n";
}
