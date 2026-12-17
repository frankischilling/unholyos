#pragma once

inline void CCharacterGraphicsTest::RunDocUndo()
{
  cmd("WinMax;0;");
  cmd("CDoc *du=DocNew;du->flags=DOCF_ALLOW_UNDO;0;");
  cmd(R"(DocPrint(du,"abcd");0;)");
  cmd("du->undo_head.time_stamp=I64_MIN;0;");
  cmd("DocEd(du);0;");
  wait_text("abcd   ");
  wait_text("Undo:000");

  key("right");
  key("x");
  wait_text("axbcd  ");
  wait_text("Undo:001");
  snapshot("undo-snapshot");

  key("alt-backspace");
  wait_text("abcd   ");
  wait_text("Undo:000");
  snapshot("undo-restored");

  key("y");
  wait_text("aybcd  ");
  key("shift-esc");
  wait_text(prompt);
  if (!reference) {
    enter_setup(R"(ExeFile("::/DocUndoProbe.HC");)");
    wait_text("Doc undo 1F");
  }
  if (reference)
    upload("Linux/Fixtures/DocUndoApiProbe.HC",true);
  else
    enter_setup(R"(ExeFile("::/DocUndoApiProbe.HC");)");
  wait_text("Undo API FF border FF DONE");
  if (reference)
    upload("Linux/Fixtures/DocPage.HC",true);
  else
    enter_setup(R"(ExeFile("::/DocPage.HC");)");
  wait_text("Doc page 7FF");
  std::cout << "Document paging, selection and undo passed\n";
}
