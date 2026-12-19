// Inspect Terry A. Davis's KMain.HC startup state without restarting Adam.
U0 MainInitProbe()
{
  U0 (*globals)(),(*graphics)(),(*timers)(),(*main_entry)();
  I64 bits=0,i;
  CTask *idle=Gs->idle_task;
  globals=&SysGlblsInit;
  graphics=&SysGrInit;
  timers=&TimersInit;
  main_entry=&KMain;
  if (globals && graphics && timers && main_entry &&
      globals!=graphics && graphics!=timers && timers!=main_entry) bits|=1;
  if (!StrCmp(blkdev.dft_iso_filename,"::/Tmp/CDDVD.ISO") &&
      !StrCmp(blkdev.dft_iso_c_filename,"::/Tmp/CDDVD.ISO.C") &&
      !StrCmp(blkdev.tmp_filename,"~/Tmp.DD.Z")) bits|=2;
  if (idle && idle->cur_dv==blkdev.let_to_drv[*blkdev.home_dir-'A'] &&
      !StrCmp(idle->cur_dir,"/Home")) bits|=4;
  if (text.font && text.aux_font && text.raw_scrn_image &&
      text.cols==80 && text.rows==60) bits|=8;
  if (text.vga_alias==dev.uncached_alias+0xA0000 &&
      text.vga_text_alias==dev.uncached_alias+0xB8000) bits|=16;
  for (i=2;i<14 && text.border_chars[i]==i;i++);
  if (i==14) bits|=32;
  if (cnts.jiffies && (!cnts.HPET_freq ||
      cnts.HPET_kHz_freq==cnts.HPET_freq/1000)) bits|=64;
  "Main init %X DONE\n",bits;
}

MainInitProbe;
