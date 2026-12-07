#pragma once

static void VerifyScreenModeHook(CCharacterGraphicsTest &test)
{
  test.enter_setup("U16 *mode_video=CAlloc(9600);");
  test.enter_setup("U8 *mode_old_video;U32 mode_level;U8 mode_step;");
  test.enter_setup("U0 (*mode_old_hook)(CDC *dc);");
  test.cmd("U0 ModeHook(CDC *dc){if(dc){gr.text_base[1500]=0x2E58;"
           "LBtr(&sys_run_level,RLf_VGA);VGAFlush;}}");
  test.cmd(R"("MODEADDR %X %X %X\n",mode_video+1500,&mode_step,&sys_run_level;)");
  const auto fields=test.addresses("MODEADDR ",{2,1,4});
  const auto level=uint32_t(ReadPhysical<1>(test.vm,fields[2])[0]);
  test.cmd("mode_level=sys_run_level;mode_old_video=text.vga_text_alias;"
           "mode_old_hook=gr.fp_final_scrn_update;text.vga_text_alias=mode_video(U8 *);"
           "gr.fp_final_scrn_update=&ModeHook;Refresh(1,TRUE);"
           "sys_run_level=mode_level;gr.fp_final_scrn_update=mode_old_hook;"
           "text.vga_text_alias=mode_old_video;VGAFlush;mode_step=2;");
  test.wait([&](const auto &) {
    return (ReadPhysical<1>(test.vm,fields[1])[0]&0xFF)==2;
  },"The final screen hook did not restore the original run level");
  Check(uint32_t(ReadPhysical<1>(test.vm,fields[2])[0])==level,
        "Run level changed after restoring the final screen hook");
  const auto pixel=ReadPhysical<1>(test.vm,fields[0])[0]&0xFFFF;
  if (pixel!=0x2E58)
    throw std::runtime_error("The final screen hook missed the text marker (received "+
                             std::to_string(pixel)+")");
  std::cout << "The final screen hook switched to text presentation within the frame\n";
}

static void VerifyTextForeground(CCharacterGraphicsTest &test)
{
  EnterGraphicsDemo(test);
  test.cmd("PaletteSetStd;DocClear(,1);MemSet(gr.dc->body,255,640*480);");
  test.cmd("U32 *fg=CAlloc(320);text.font[1]=1;");
  test.cmd("fg[17]=0x03FF0401;fg[22]=0x80002E01;fg[26]=0x60002E01;");
  test.cmd("fg[30]=0x10001C01;fg[40]=0x03E00B01;fg[48]=0x000F0901;");
  test.enter_setup("U0 FgEdge(){gr.text_base[4798]=0x00070A01;}");
  test.enter_setup("U0 FgDraw(CDC *dc){MemCpy(gr.text_base+1600,fg,320);FgEdge;}");
  test.cmd(R"("Foreground fixture %d\n",fg[17]==0x03FF0401;)");
  test.wait_text("Foreground fixture 1");
  test.enter_setup("U0 (*fg_hook)(CDC *dc)=gr.fp_final_scrn_update;");
  test.enter_setup("gr.fp_final_scrn_update=&FgDraw;");
  test.cmd("gr.pan_text_x=1;");

  const auto pixel=[](const Bytes &rgb,unsigned x,unsigned y,unsigned color) {
    const auto &wanted=vga_colors[color];
    return std::equal(wanted.begin(),wanted.end(),rgb.begin()+(640*y+x)*3);
  };
  test.wait([&](const auto &) {
    const auto rgb=CaptureDemoVGA(test,"glyph-carry");
    return pixel(rgb,136,192,RED) && pixel(rgb,136,160,BLACK);
  },"Panned glyph did not carry into the stock destination",65);

  unsigned blink_colors=0;
  test.wait([&](const auto &) {
    const auto rgb=CaptureDemoVGA(test,"glyph-attributes");
    if (!pixel(rgb,177,160,YELLOW) || !pixel(rgb,184,167,YELLOW) ||
        !pixel(rgb,209,160,LTPURPLE) || !pixel(rgb,321,159,LTCYAN) ||
        !pixel(rgb,368,160,LTBLUE) ||
        !pixel(rgb,632,472,BLACK))
      return false;
    if (pixel(rgb,241,160,LTRED) && pixel(rgb,242,160,BLUE))
      blink_colors|=1;
    if (pixel(rgb,241,160,BLUE) && pixel(rgb,242,160,LTRED))
      blink_colors|=2;
    return blink_colors==3;
  },"Panned text attributes or the shifted clipping boundary differed",75);
  std::cout << "VGA text matched glyph displacement, clipping and attributes\n";
  test.cmd("gr.fp_final_scrn_update=fg_hook;gr.pan_text_x=0;DocClear(,1);");
  VerifyScreenModeHook(test);
}
