// Observe the existing final-screen hook without forcing a refresh.
#define SF_COUNT 91
CTask *sf_owner=Fs;
U0 (*sf_old_final)(CDC *dc);
U0 (*sf_old_draw)(CTask *task,CDC *dc)=Fs->draw_it;
I64 sf_mode,sf_count,sf_warm,sf_updates[SF_COUNT];
F64 sf_times[SF_COUNT],sf_starts[SF_COUNT];
Bool sf_profile;

U0 SFObserve(CDC *dc)
{
  if (sf_old_final)
    (*sf_old_final)(dc);
  if (!sf_mode || sf_count>=SF_COUNT ||
      sys_focus_task!=sf_owner || sf_owner->popup_task ||
      (sf_mode==1 && sf_owner->draw_it!=sf_old_draw) ||
      (sf_mode>=2 && sf_owner->draw_it==sf_old_draw) ||
      (sf_mode==3 && !Bt(kbd.down_bitmap,SC_SHIFT)))
    return;
  if (sf_warm<8) {
    sf_warm++;
    return;
  }
  if (!sf_count && sf_profile)
    Prof(0);
  sf_updates[sf_count]=winmgr.updates;
  sf_starts[sf_count]=winmgr.last_refresh_tS;
  sf_times[sf_count]=tS;
  if (sf_count==SF_COUNT-1 && sf_profile)
    LBtr(&pf_prof_active,0);
  sf_count++;
}

U0 SFArm(I64 mode,Bool profile)
{
  sf_mode=0;
  sf_warm=sf_count=0;
  sf_profile=profile;
  sf_mode=mode;
}

U0 SFDesktopText()
{
  I64 i;
  for (i=1;i<=40;i++)
    "Scheduled desktop row %02d  ABCDEFGHIJKLMNOPQRSTUVWXYZ  0123456789\n",i;
}

U0 SFRestore()
{
  sf_mode=0;
  gr.fp_final_scrn_update=sf_old_final;
}

sf_old_final=gr.fp_final_scrn_update;
gr.fp_final_scrn_update=&SFObserve;
