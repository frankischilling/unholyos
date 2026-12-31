#pragma once

static void VerifyFontEditor(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"(CBlkDev *fd=BlkDevNextFreeSlot('A',BDT_RAM);)");
  test.enter_setup(R"(fd->max_blk=131071;)");
  test.enter_setup(R"("Font RAM disk %d\n",BlkDevAdd(fd,I64_MIN,FALSE,TRUE);)");
  test.wait_text("Font RAM disk 1");
  test.enter_setup(R"("POINTER %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("POINTER ",{16,1,1});
  test.enter_setup(R"("FONT %X %X %X\n",text.font,Fs,&winmgr.updates;)");
  const auto [font,task,updates]=test.addresses("FONT ",{256*8,sizeof(CTask),8});
  const auto draw=task+offsetof(CTask,draw_it);
  const auto old_draw=ReadPhysical<1>(vm,draw)[0];
  const auto glyph=font+uint64_t('a')*8;
  const auto original=ReadPhysical<1>(vm,glyph)[0];
  Check(!(original&1),"FontEd fixture expects a blank first pixel in 'a'");

  test.enter_setup(test.reference ? R"(ExeFile("FontEd.HC.Z");)" :
                                    R"(ExeFile("FontEd.HC");)");
  test.wait_text("Press <CTRL-ALT-f> to Toggle Aux Font.");
  Check(ReadPhysical<1>(vm,draw)[0]!=old_draw,"FontEd did not install its draw callback");
  const auto left=ReadPhysical<1>(vm,task+offsetof(CTask,pix_left))[0];
  const auto top=ReadPhysical<1>(vm,task+offsetof(CTask,pix_top))[0];
  const auto x=left+18*8+4,y=top+4*8+4;
  Check(x<640 && y<480,"FontEd enlarged glyph is outside VGA");
  test.key("a");
  // Glyph zero and 'a' both start with a blank pixel. Wait for DrawIt to
  // highlight the intended cell in either half of the blink cycle.
  const auto selected=(top/8+2+'a'/16)*80+left/8+'a'%16;
  test.wait([&](const auto &cells) {
    if (selected>=cells.size()) return false;
    const auto ch=cells[selected]&0xFFFF;
    return ch==('a'|(YELLOW<<8)|(BLUE<<12)) || ch==('a'|(BLUE<<8)|(YELLOW<<12));
  },"FontEd did not select 'a'");

  const auto check_pixel=[&](const char *name,uint64_t bits,unsigned color) {
    const auto start=ReadPhysical<1>(vm,updates)[0];
    const auto offset=(y*640+x)*3;
    const auto &rgb=vga_colors[color];
    const auto error=std::string(name)+" did not show the expected glyph and enlarged pixel";
    test.wait([&](const auto &) {
      if (ReadPhysical<1>(vm,updates)[0]==start || ReadPhysical<1>(vm,glyph)[0]!=bits)
        return false;
      const auto screen=CaptureDemoVGA(test,name);
      return std::equal(rgb.begin(),rgb.end(),screen.begin()+offset);
    },error.c_str(),60);
  };
  check_pixel("font-before",original,BLUE);
  test.click_pixel(x,y,mouse);
  check_pixel("font-painted",original|1,YELLOW);

  test.key("ctrl-a");
  test.wait_text("FileName:");
  test.type("A:/CANCEL.HC");
  test.key("shift-esc");
  test.wait_text("Press <CTRL-ALT-f> to Toggle Aux Font.");
  test.key("ctrl-a");
  test.wait_text("FileName:");
  test.type("A:/FONTED.HC");
  test.key("esc");
  test.wait_text("Press <CTRL-ALT-f> to Toggle Aux Font.");

  test.click_pixel(x,y,mouse,true);
  check_pixel("font-erased",original,BLUE);

  test.key("shift-esc");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,draw)[0]==old_draw;
  },"FontEd did not restore the draw callback");
  test.enter_setup(R"("Cancelled save %d\n",FileFind("A:/CANCEL.HC");)");
  test.wait_text("Cancelled save 0");
  test.enter_setup(R"(I64 font_n; U8 *font_save=FileRead("A:/FONTED.HC",&font_n);)");
  test.enter_setup(R"("FONTFILE %X %X %X\n",font_save,&font_n,Fs;)");
  const auto addresses=test.addresses("FONTFILE ",{1,8,1});
  const auto file=addresses[0],size=addresses[1];
  const auto count=ReadPhysical<1>(vm,size)[0];
  Check(count>=256*20 && count<16*1024 && test.in_memory(file,count),
        "FontEd saved an invalid font source file");
  const auto saved=CaptureCompilerMemory(vm,test.dir/"font-output.bin",file,count);
  const std::string_view text(reinterpret_cast<const char *>(saved.data()),saved.size());
  std::ostringstream edited;
  edited << "0x" << std::hex << std::uppercase << std::setfill('0')
         << std::setw(16) << (original|1) << ",//a";
  Check(std::ranges::count(text,'\n')==256 &&
        text.find(edited.str())!=std::string_view::npos,
        "FontEd did not save 256 glyphs with the edited value");
  std::cout << "FontEd painted, saved and erased a VGA glyph and returned to the prompt\n";
}
