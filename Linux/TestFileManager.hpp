#pragma once

inline void CCharacterGraphicsTest::RunFileManager()
{
  if (reference)
    upload(fs::absolute("Linux/Fixtures/FileMgrProbe.HC"), true);
  else
    enter_setup(R"(ExeFile2("::/Linux/Fixtures/FileMgrProbe.HC");0;)");
  wait_text("File picker ready");
  enter_setup(R"(Cd("B:/Pick");)");
  wait_text("B:/Pick>");

  type("\"");
  key("f4");
  wait_text("Pick file and press <ESC>");
  wait_text("Choice.HC");
  snapshot("picker-file");
  key("down");
  key("esc");
  wait_text("\"B:/Pick/Choice.HC");
  cmd("\\n\";");
  wait_text("B:/Pick/Choice.HC ");

  type("\"");
  key("shift-f4");
  wait_text("Pick directory and press <ESC>");
  snapshot("picker-directory");
  key("esc");
  wait_text("B:/Pick>\"B:/Pick");
  cmd("\\n\";");
  wait_text("B:/Pick ");

  type("\"Cancel");
  key("f4");
  wait_text("Pick file and press <ESC>");
  key("shift-esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("Pick file and press <ESC>") == std::string::npos &&
           text.find("B:/Pick>\"Cancel") != std::string::npos;
  }, "Cancelling the picker did not restore the terminal input");
  cmd("OK\\n\";");
  wait_text("CancelOK ");
  std::cout << "F4 inserted a filename, Shift-F4 inserted a directory, and cancel kept the input\n";

  enter_setup(R"("FMMS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = addresses("FMMS ", {16, 1, 1});
  enter_setup(R"("FMDC %X %X %X\n",&Fs->put_doc,&sys_clip_doc,Fs;)");
  const auto docs = addresses("FMDC ");
  const auto read_ptr = [&](uint64_t address) { return ReadPhysical<1>(vm, address)[0]; };
  const auto has_tag = [&](uint64_t entry, std::string_view name) {
    const auto tag = read_ptr(entry + offsetof(CDocEntryBase, tag));
    if (!in_memory(tag, 16))
      return false;
    std::string text;
    for (auto ch : ReadPhysical<16>(vm, tag, 'b')) {
      if (!ch)
        break;
      text += char(ch);
    }
    return text.ends_with(name);
  };
  const auto current = [&] {
    return read_ptr(read_ptr(docs[0]) + offsetof(CDoc, cur_entry));
  };
  const auto selected = [&](std::string_view name) { return has_tag(current(), name); };
  const auto open_manager = [&] {
    enter_setup("FileMgr;0;");
    wait_text("File Manager");
  };
  const auto close_manager = [&] {
    key("shift-esc");
    wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find("File Manager") == std::string::npos &&
             text.find("B:/Pick>") != std::string::npos;
    }, "File Manager did not restore the working directory and prompt");
  };
  const auto wait_entry = [&](std::string_view name) {
    wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find("File Manager") != std::string::npos &&
             text.find("FileName:") == std::string::npos &&
             text.find(name) != std::string::npos;
    }, "The refreshed directory tree is missing the changed entry");
  };
  const auto choose_menu = [&](std::string_view name) {
    click_cell(visible(wait_text(name)).find(name), mouse);
  };
  open_manager();
  key("ret");
  wait_text("MOUNT ISO.C FILE");
  snapshot("file-manager-menu");
  choose_menu("MAKE DIRECTORY");
  wait_text("FileName:");
  type("Made");
  wait_text("FileName:Made");
  key("esc");
  wait_entry("Made");
  snapshot("file-manager-mkdir");
  close_manager();

  open_manager();
  key("down");
  key("down");
  wait([&](const Cells &) { return selected("Choice.HC"); }, "The source file is not selected");
  const auto source = current();
  wait([&](const Cells &) {
    const auto doc = read_ptr(docs[0]);
    return ReadPhysical<1>(vm, doc + offsetof(CDoc, y), 'w')[0] ==
           ReadPhysical<1>(vm, source + offsetof(CDocEntryBase, y), 'w')[0];
  }, "The source file caret has not been laid out");
  key("shift-down");
  wait([&](const Cells &) {
    return ReadPhysical<1>(vm, source + offsetof(CDocEntryBase, type), 'w')[0] & ATTRF_SEL;
  }, "Shift+Down did not mark the source file");
  key("ctrl-c");
  wait([&](const Cells &) {
    const auto clip = read_ptr(docs[1]);
    for (auto e = read_ptr(clip); e != clip; e = read_ptr(e))
      if (has_tag(e, "Choice.HC"))
        return true;
    return false;
  }, "The clipboard does not contain the source file");
  click_cell(visible(wait_text("Made")).find("Made"), mouse);
  wait([&](const Cells &) { return selected("Made"); }, "The destination directory is not selected");
  key("shift-insert");
  wait([&](const Cells &cells) {
    const auto clip = read_ptr(docs[1]);
    return read_ptr(clip) == clip && visible(cells).find("File Manager") != std::string::npos;
  }, "Paste did not refresh File Manager");
  close_manager();
  enter_setup(R"("FM paste missing %d\n",FileFind("B:/Pick/Made/Choice.HC")==NULL;)");
  wait_text("FM paste missing 0");

  open_manager();
  key("down");
  key("down");
  wait([&](const Cells &) { return selected("Choice.HC"); }, "The file to rename is not selected");
  const auto file = visible(wait_text("Choice.HC")).find("Choice.HC");
  click_pixel((file % 81) * 8 + 4, (file / 81) * 8 + 4, mouse, true);
  choose_menu("RENAME");
  constexpr std::string_view old_name = "FileName:Choice.HC";
  const auto rename = visible(wait_text(old_name));
  click_cell(rename.find(old_name) + old_name.find(".HC") - 1, mouse);
  key("shift-x");
  wait_text("FileName:ChoicX.HC");
  key("esc");
  wait_entry("ChoicX.HC");
  snapshot("file-manager-rename");
  close_manager();

  open_manager();
  key("ret");
  choose_menu("FORMAT");
  wait_text("Format Drive 'B'?");
  key("shift-esc");
  wait_entry("ChoicX.HC");
  close_manager();

  open_manager();
  key("down");
  key("down");
  key("delete");
  wait_text("Delete: B:/Pick/ChoicX.HC");
  key("shift-esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("Delete: B:/Pick/ChoicX.HC") == std::string::npos &&
           text.find("File Manager") != std::string::npos &&
           text.find("ChoicX.HC") != std::string::npos;
  }, "Cancelling the deletion did not keep the file");
  key("delete");
  wait_text("Delete: B:/Pick/ChoicX.HC");
  wait_text("OKAY");
  key("spc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("File Manager") != std::string::npos &&
           text.find("ChoicX.HC") == std::string::npos;
  }, "The deleted file remained in the directory tree");
  close_manager();
  enter_setup(R"("FM mkdir %d\n",IsDir("Made");)");
  wait_text("FM mkdir 1");
  enter_setup(R"("FM old %d\n",FileFind("Choice.HC")==NULL;)");
  wait_text("FM old 1");
  enter_setup(R"("FM deleted %d\n",FileFind("ChoicX.HC")==NULL;)");
  wait_text("FM deleted 1");
  snapshot("file-manager-after-delete");
  std::cout << "File Manager opened its menu, created a directory, pasted and renamed a file, "
               "canceled a format, and confirmed a deletion\n";
}
