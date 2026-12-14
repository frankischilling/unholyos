I64 palette_probe_focus,palette_probe_resets,palette_probe_flush,
    palette_probe_valid,palette_probe_locks,palette_probe_linked;

U0 PaletteProbeExitTask()
{
  Fs->win_inhibit&=~WIF_SELF_FOCUS;
  WinFocus(Fs);
  palette_probe_focus=(palette_probe_focus<<1)+(sys_focus_task==Fs);
  GrPaletteColorSet(RED,0);
}

U0 PaletteProbeReset()
{
  palette_probe_resets++;
  palette_probe_valid=TaskValidate(Fs);
  palette_probe_locks=Bt(&Fs->task_flags,TASKf_TASK_LOCK)+
    2*Bt(&Fs->srv_ctrl.flags,JOBCf_LOCKED);
  palette_probe_linked=Fs->next_sibling_task->last_sibling_task==Fs;
  PaletteSetStd;
}

U0 PaletteProbeFlushTask(U8 *raw)
{
  Fs->win_inhibit&=~WIF_SELF_FOCUS;
  WinFocus(Fs);
  Raw(raw!=NULL);
  // Observe the next flush request from task exit.
  LBtr(&sys_semas[SEMA_FLUSH_VGA_IMAGE],0);
}

U0 PaletteProbeFlush()
{
  palette_probe_flush=Bt(&sys_semas[SEMA_FLUSH_VGA_IMAGE],0);
}

U0 PaletteProbeFocus()
{
  CBGR48 saved[COLORS_NUM],standard,custom,disabled;
  I64 normal_exit;
  U0 (*old_hook)();
  old_hook=fp_set_std_palette;
  CTask *focus=sys_focus_task;
  palette_probe_focus=0;
  palette_probe_resets=0;
  GrPaletteGet(saved);
  PaletteSetStd;
  DeathWait(Spawn(&PaletteProbeExitTask));
  standard=GrPaletteColorGet(RED);
  fp_set_std_palette=&PaletteProbeReset;
  DeathWait(Spawn(&PaletteProbeExitTask));
  custom=GrPaletteColorGet(RED);
  fp_set_std_palette=NULL;
  DeathWait(Spawn(&PaletteProbeExitTask));
  disabled=GrPaletteColorGet(RED);
  fp_set_std_palette=&PaletteProbeFlush;
  palette_probe_flush=-1;
  DeathWait(Spawn(&PaletteProbeFlushTask));
  normal_exit=palette_probe_flush;
  palette_probe_flush=-1;
  DeathWait(Spawn(&PaletteProbeFlushTask,1));
  fp_set_std_palette=old_hook;
  GrPaletteSet(saved);
  if (TaskValidate(focus)) WinFocus(focus);
  "palette focus exit %d %X %X %X %d\n",palette_probe_focus,
    standard,custom,disabled,palette_probe_resets;
  "palette exit teardown %d %d %d\n",palette_probe_valid,palette_probe_locks,
    palette_probe_linked;
  "palette exit flush %d %d\n",normal_exit,palette_probe_flush;
}

U0 PaletteProbe()
{
  CBGR48 saved[COLORS_NUM],colors[COLORS_NUM],value;
  I64 i,gray=0;
  PaletteProbeFocus;
  GrPaletteGet(saved);
  "palette tables %d %X %X %d %Z %Z\n",sizeof(CBGR48),
    gr_palette_std[BROWN],gr_palette_gray[LTGRAY],gr_rainbow_10[3],
    BROWN,"ST_COLORS",3,"ST_RAINBOW_10";
  "palette start %X %X %X\n",saved[BLACK],saved[BROWN],saved[WHITE];
  GrPaletteSet(gr_palette_gray);
  GrPaletteGet(colors);
  for (i=0;i<COLORS_NUM;i++)
    if (colors[i].b==colors[i].g && colors[i].g==colors[i].r)
      gray++;
  "palette gray %d %X\n",gray,colors[LTGRAY];

  value.b=0xCDEF;
  value.g=0x5678;
  value.r=0x1234;
  value.pad=0xABCD;
  GrPaletteColorSet(BLUE,value);
  value=GrPaletteColorGet(BLUE);
  "palette channels %X %X %X %X\n",value.b,value.g,value.r,value.pad;
  GrPaletteColorSet(WHITE,0xFFFFFFFF0000);
  "palette yellow %X\n",GrPaletteColorGet(WHITE);
  while (GetKey()!='p') {}
  GrPaletteSet(saved);
  "palette restored %X %X\n",GrPaletteColorGet(WHITE),GrPaletteColorGet(BLUE);
}
PaletteProbe;
