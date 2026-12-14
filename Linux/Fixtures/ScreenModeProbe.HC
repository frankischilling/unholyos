U16 *mode_video=CAlloc(9600);
U8 *mode_old_video;
U32 mode_level;
U8 mode_step=0;
U0 (*mode_old_hook)(CDC *dc);

U0 ModeHook(CDC *dc)
{
  if (dc) {
    gr.text_base[1500]=0x2E58;
    gr.text_base[1501]=0x30002E58;
    gr.text_base[1502]=0x10002E58;
    LBtr(&sys_run_level,RLf_VGA);
    VGAFlush;
  }
}

U0 TryMode()
{
  mode_level=sys_run_level;
  mode_old_video=text.vga_text_alias;
  mode_old_hook=gr.fp_final_scrn_update;
  text.vga_text_alias=mode_video(U8 *);
  gr.fp_final_scrn_update=&ModeHook;
  Refresh(1,TRUE);
  sys_run_level=mode_level;
  gr.fp_final_scrn_update=mode_old_hook;
  text.vga_text_alias=mode_old_video;
  VGAFlush;
  mode_step=2;
}

"MODE %X %X %X\n",mode_video+1500,&mode_step,&sys_run_level;
