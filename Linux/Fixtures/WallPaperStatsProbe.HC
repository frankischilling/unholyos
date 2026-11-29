_extern SYS_CODE_BP CBlkPool *WallpaperCodePool;
_extern SYS_DATA_BP CBlkPool *WallpaperDataPool;

U0 WallPaperStatsProbe()
{
  I64 bits=0,start,plain,ticks;
  Bool blink_default,blink_custom,blink_zero;
  if (sizeof(CCmpGlbls)==536 && offset(CCmpGlbls.compiled_lines)==528)
    bits|=1;
  if (sys_code_bp && &sys_code_bp==&WallpaperCodePool &&
      sys_code_bp->alloced_u8s>=sys_code_bp->used_u8s &&
      sys_code_bp->used_u8s>0)
    bits|=2;
  if (&sys_data_bp==&WallpaperDataPool && (!sys_data_bp ||
      sys_data_bp->alloced_u8s>=sys_data_bp->used_u8s))
    bits|=4;
  start=cmp.compiled_lines;
  ExePutS2("1+2;");
  plain=cmp.compiled_lines-start;
  start=cmp.compiled_lines;
  ExePutS2("1\n+\n2;");
  if (cmp.compiled_lines-start-plain==2)
    bits|=8;
  PUSHFD
  CLI
  ticks=cnts.jiffies;
  blink_default=Blink;
  blink_custom=Blink(7.25);
  blink_zero=Blink(0);
  POPFD
  if (blink_default==(ToI64(ticks*5.0/JIFFY_FREQ)&1) &&
      blink_custom==(ToI64(ticks*14.5/JIFFY_FREQ)&1) && !blink_zero)
    bits|=16;
  "Wallpaper stats %X\n",bits;
  "Wallpaper stats done\n";
}

WallPaperStatsProbe;
