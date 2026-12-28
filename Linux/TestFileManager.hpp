#pragma once

inline void CCharacterGraphicsTest::RunFileManager()
{
  vm.ResetDeadline(60s);
  if (reference)
    upload(fs::absolute("Linux/Fixtures/FileMgrTreeProbe.HC"), true);
  else
    enter_setup(R"(ExeFile2("::/Linux/Fixtures/FileMgrTreeProbe.HC");0;)");
  wait_text("File tree 1FF DONE");
  std::cout << "Verified File tree 1FF DONE, including the drag label callback\n";
  vm.ResetDeadline(210s);
  if (reference)
    upload(fs::absolute("Linux/Fixtures/FileMgrProbe.HC"), true);
  else
    enter_setup(R"(ExeFile2("::/Linux/Fixtures/FileMgrProbe.HC");0;)");
  wait_text("File picker ready");
  enter_setup(R"(Cd("B:/Pick");)");
  wait_text("B:/Pick>");

  // The file command also starts with the directory name. Wait for the
  // current input, its printed result and a fresh prompt before typing again.
  const auto finish_pick = [&](const std::string &value) {
    const auto input = "B:/Pick>\"" + value;
    wait([&](const Cells &cells) {
      const auto text = visible(cells);
      const auto pos = text.rfind("B:/Pick>");
      return pos != std::string::npos && text.find("press <ESC>") == std::string::npos &&
             text.compare(pos, input.size() + 1, input + " ") == 0;
    }, "Picker did not insert the selection at the current prompt");
    type("\\n\";");
    const auto command = input + "\\n\";";
    wait_text(command);
    key("ret");
    wait([&](const Cells &cells) {
      const auto text = visible(cells);
      const auto pos = text.find(command);
      if (pos == std::string::npos)
        return false;
      const auto result = text.find(value + " ", pos + command.size());
      return result != std::string::npos && text.find("B:/Pick>", result) != std::string::npos;
    }, "Picker command did not print the selection and return to the prompt");
  };

  type("\"");
  key("f4");
  wait_text("Pick file and press <ESC>");
  wait_text("Choice.HC");
  snapshot("picker-file");
  key("down");
  key("esc");
  finish_pick("B:/Pick/Choice.HC");

  type("\"");
  key("shift-f4");
  wait_text("Pick directory and press <ESC>");
  snapshot("picker-directory");
  key("esc");
  finish_pick("B:/Pick");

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
  std::array<uint64_t,3> tasks{};
  if (!reference)
    tasks={docs[2],ReadBootExport(vm,"sys_focus_task"),docs[2]+offsetof(CTask,popup_task)};
  const auto read_ptr = [&](uint64_t address) { return ReadPhysical<1>(vm, address)[0]; };
  const auto has_tag = [&](uint64_t entry, std::string_view name) {
    if (!in_memory(entry, sizeof(CDocEntryBase)))
      return false;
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
    const auto doc = read_ptr(docs[0]);
    return in_memory(doc, sizeof(CDoc)) ? read_ptr(doc + offsetof(CDoc, cur_entry)) : 0;
  };
  const auto selected = [&](std::string_view name) { return has_tag(current(), name); };
  const auto open_manager = [&] {
    enter_setup("FileMgr;0;");
    wait_text("File Manager");
  };
  const auto close_manager = [&] {
    // The directory tree stays visible behind confirmation dialogs.
    // FileMgr discards input while another task has focus. Its GetMsg
    // loop sets TASKF_IDLE while waiting for the next key or mouse event.
    wait([&](const Cells &cells) {
      const auto text=visible(cells);
      return text.find("File Manager")!=std::string::npos &&
             text.find("Format Drive 'B'?")==std::string::npos &&
             input_ready(tasks,false,TASKF_IDLE);
    }, "File Manager did not regain keyboard focus");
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
    // The popup can move after the first text frame. The terminal also
    // shows the name FMR_HELP behind the HELP button.
    const auto label=std::string(name)+" ";
    for (unsigned i=0;i<5;i++) {
      const auto cells=wait([&](const Cells &screen) {
        const auto text=visible(screen);
        return text.find("MOUNT ISO.C FILE")!=text.npos &&
               text.find(label)!=text.npos && input_ready(tasks,true,TASKF_IDLE);
      }, "The File Manager menu did not take focus");
      const auto at=visible(cells).find(label);
      const auto center=at+name.size()/2;
      move_pointer((center%81)*8+4,(center/81)*8+4,mouse);
      if (visible(capture()).compare(at,label.size(),label)==0) {
        pointer_button(true,mouse);
        pointer_button(false,mouse);
        return;
      }
    }
    throw std::runtime_error("Moving File Manager button "+std::string(name));
  };
  enter_setup("I64 fm_keys=0;");
  enter_setup("Bool FMWatch(I64 ch,I64 sc) {");
  enter_setup("if (!Fs->put_doc||Fs->put_doc->desc!='FileMan') return FALSE;");
  enter_setup("if (ch=='z') {fm_keys+=1;return TRUE;}");
  enter_setup("if (sc&SCF_ALT && sc.u8[0]==0x13) {fm_keys+=10;return TRUE;}");
  enter_setup("if (sc.u8[0]==SC_CURSOR_DOWN) fm_keys+=100;");
  enter_setup("return FALSE;}");
  enter_setup("CKeyDevEntry *fm_watch=KeyDevAdd(&FMWatch,NULL,0x20000000);");
  open_manager();
  key("z");
  key("alt-r");
  key("down");
  wait([&](const Cells &) { return selected("Choice.HC"); },
       "The key hook did not pass the arrow through to DolDoc");
  close_manager();
  enter_setup(R"(KeyDevRem(fm_watch);"FM keys %d\n",fm_keys;)");
  wait_text("FM keys 111");
  std::cout << "File Manager dispatched ordinary, Alt and cursor keys through PutKey\n";

  // PopUpFMRight builds a new document and evaluates its LE fields each time.
  enter_setup(R"(CHashDefineStr *fm_def=HashFind("FMR_HELP",Fs->hash_table,HTT_DEFINE_STR);)");
  enter_setup(R"(U8 *fm_saved=fm_def->data;I64 fm_choice;)");
  enter_setup(R"(fm_def->data="73";fm_choice=PopUpFMRight;)");
  choose_menu("HELP");
  wait([&](const Cells &cells) {
    const auto text=visible(cells);
    return text.find("MOUNT ISO.C FILE")==text.npos && text.find("B:/Pick>")!=text.npos &&
           input_ready(tasks,false,TASKF_IDLE);
  }, "The terminal did not regain focus after HELP");
  enter_setup("fm_def->data=fm_saved;");
  enter_setup(R"("FM result %d %d\n",fm_choice,FMR_HELP;)");
  wait_text("FM result 73 13");
  std::cout << "File Manager evaluated the live FMR_HELP definition and restored it\n";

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
           text.find("ChoicX.HC") != std::string::npos &&
           input_ready(tasks,false,TASKF_IDLE);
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

  enter_setup(R"("FMHOOK %X %X %X\n",&gr.fp_final_scrn_update,Fs,Fs;)");
  const auto hook = addresses("FMHOOK ");
  const auto old_hook = read_ptr(hook[0]);
  const auto drag = [&](std::string_view from, std::string_view to) {
    key("down");
    key("down");
    wait([&](const Cells &) { return selected(from); }, "The drag source is not selected");
    const auto locate = [&](std::string_view label) {
      const auto index = visible(wait_text(label)).find(label);
      move_pointer((index % 81) * 8 + 4, (index / 81) * 8 + 4, mouse);
    };
    locate(from);
    pointer_button(true, mouse);
    wait([&](const Cells &) { return read_ptr(hook[0]) != old_hook && selected(from); },
         "The dragged entry did not install its drawing callback");
    locate(to);
    snapshot("file-manager-drag");
    pointer_button(false, mouse);
    wait([&](const Cells &cells) {
      return read_ptr(hook[0]) == old_hook && selected(to) &&
             visible(cells).find("File Manager") != std::string::npos;
    }, "The drop did not restore the drawing callback");
  };
  enter_setup(R"(FileWrite("Move.HC",";",1);)");
  wait_text("B:/Pick>FileWrite");
  open_manager();
  drag("Move.HC", "Made");
  close_manager();
  enter_setup(R"("FM moved file %d\n",FileFind("B:/Pick/Made/Move.HC")==NULL;)");
  wait_text("FM moved file 0");
  enter_setup(R"("FM original file %d\n",FileFind("B:/Pick/Move.HC")==NULL;)");
  wait_text("FM original file 1");

  enter_setup(R"(DirMk("B:/Pick/Pack");FileWrite("Pack/Leaf.HC",";",1);)");
  wait_text("Make Directory:B:/Pick/Pack");
  open_manager();
  drag("Pack", "Made");
  close_manager();
  enter_setup(R"("FM moved tree %d\n",FileFind("B:/Pick/Made/Pack/Leaf.HC")==NULL;)");
  wait_text("FM moved tree 0");
  enter_setup(R"("FM original tree %d\n",IsDir("B:/Pick/Pack");)");
  wait_text("FM original tree 0");

  vm.ResetDeadline(90s);
  enter_setup("U8 *fm_old_iso=blkdev.dft_iso_c_filename;");
  enter_setup(R"(blkdev.dft_iso_c_filename=StrNew("B:/Pick/Media.ISO.C");)");
  open_manager();
  key("down");
  wait([&](const Cells &) { return selected("Made"); }, "The image source is not selected");
  key("ret");
  choose_menu("MAKE ISO.C (CD/DVD) FILE");
  wait_entry("Media.ISO.C");
  close_manager();
  enter_setup("Free(blkdev.dft_iso_c_filename);");
  enter_setup("blkdev.dft_iso_c_filename=fm_old_iso;");
  enter_setup(R"("FM image drive %c\n",DrvNextFreeLet('M');)");
  wait_text("FM image drive M");

  open_manager();
  key("down");
  key("down");
  wait([&](const Cells &) { return selected("Media.ISO.C"); }, "The image file is not selected");
  key("ret");
  choose_menu("MOUNT ISO.C FILE");
  wait_entry("M:/");
  close_manager();
  enter_setup(R"(I64 fm_len;U8 *fm_leaf=FileRead("M:/Pack/Leaf.HC",&fm_len);)");
  enter_setup(R"("FM mounted leaf %d\n",fm_leaf&&fm_len==1&&*fm_leaf==0x3B;)");
  wait_text("FM mounted leaf 1");
  enter_setup("Free(fm_leaf);");

  open_manager();
  key("down");
  key("down");
  key("down");
  wait([&](const Cells &) { return selected("M:/"); }, "The mounted image drive is not selected");
  key("ret");
  choose_menu("UNMOUNT");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("File Manager") != std::string::npos && text.find("M:/") == std::string::npos;
  }, "The mounted drive remained in File Manager");
  close_manager();
  enter_setup(R"("FM unmounted %d\n",Let2Drv('M',FALSE)==NULL;)");
  wait_text("FM unmounted 1");

  vm.ResetDeadline(80s);
  enter_setup("DocClear(,1);Dir;0;");
  click_cell(visible(wait_text("Directory of B:/Pick")).find("Directory of B:/Pick"),mouse);
  wait_text("Pick directory and press <ESC>");
  key("shift-esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("Pick directory and press <ESC>") == std::string::npos &&
           text.find("B:/Pick>") != std::string::npos;
  }, "The canceled Directory picker did not close");
  enter_setup("U8 *fm_cwd=DirCur;");
  enter_setup(R"("FM canceled cwd %s\n",fm_cwd;Free(fm_cwd);)");
  wait_text("FM canceled cwd B:/Pick");
  click_cell(visible(wait_text("Directory of B:/Pick")).find("Directory of B:/Pick"),mouse);
  wait_text("Pick directory and press <ESC>");
  key("down");
  key("esc");
  wait_text("Directory of B:/Pick/Made");
  wait_text("B:/Pick/Made>");
  std::cout << "File Manager opened its menu, created a directory, pasted and renamed a file, "
               "canceled a format, confirmed a deletion, dragged a file and directory, "
               "built, mounted, and unmounted a RedSea image, and changed directories\n";

  vm.ResetDeadline(80s);
  const auto wait_filename_return = [&] {
    wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find("FileName:") == std::string::npos &&
             text.find("B:/Pick/Made>") != std::string::npos &&
             input_ready(tasks, false, TASKF_IDLE);
    }, "The terminal did not regain keyboard focus after the filename form closed");
  };
  const auto edit_default_name = [&](char digit) {
    std::string label = "FileName:B:/Form0.TXT";
    const auto digit_at = label.find('0');
    const auto form = visible(wait_text(label));
    click_cell(form.find(label) + digit_at, mouse);
    key(std::string(1, digit));
    label[digit_at] = digit;
    wait_text(label);
    key("esc");
    wait_filename_return();
  };
  enter_setup(R"(U8 *typed=FileNameForm("B:/Form0.TXT");)");
  edit_default_name('1');
  enter_setup(R"("FN current %s\n",typed;Free(typed);)");
  wait_text("FN current B:/Form1.TXT");

  enter_setup(R"(typed=PopUpFileName("B:/Form0.TXT");)");
  edit_default_name('2');
  enter_setup(R"("FN popup %s\n",typed;Free(typed);)");
  wait_text("FN popup B:/Form2.TXT");

  enter_setup("DocClear(,1);typed=PopUpFileName;");
  wait([&](const Cells &cells) {
    return visible(cells).find("FileName:") != std::string::npos &&
           input_ready(tasks, true, TASKF_IDLE);
  }, "The filename popup did not take keyboard focus");
  key("shift-esc");
  wait_filename_return();
  enter_setup(R"("FN canceled %d\n",typed==NULL;)");
  wait_text("FN canceled 1");
  std::cout << "Filename forms returned both edited names and handled cancel\n";
}
