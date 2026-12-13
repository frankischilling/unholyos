// Count complete frames of Terry A. Davis's original graphics demo.
// Keep the clock for the pose separate from the elapsed-time measurement.
I64 tfr[2],tfs;
F64 tft;

F64 TankPoseTime()
{
  return tank_rendered/29.97002997;
}

U0 TStart()
{
  if (frame_profile)
    Prof(0);
  tfs=winmgr.updates;
  tft=tS;
}

U0 TEnd()
{
  tfr[0]=ToI64(1000000*(tS-tft));
  tfr[1]=winmgr.updates-tfs;
  if (frame_profile)
    LBtr(&pf_prof_active,0);
}

U0 TankRefresh()
{
  tank_refresh(1,TRUE);
  tank_rendered++;
  if (tank_rendered==8)
    TStart;
  if (tank_rendered==136)
    TEnd;
}

U0 RestoreFrameMacros()
{
  CHash *entry=HashSingleTableFind("Refresh",Fs->hash_table,HTT_DEFINE_STR);
  if (entry)
    "  TANKUNDEF %d\n",HashRemDel(entry,Fs->hash_table);
  entry=HashSingleTableFind("tS",Fs->hash_table,HTT_DEFINE_STR);
  if (entry)
    "  TANKTIMEUNDEF %d\n",HashRemDel(entry,Fs->hash_table);
}

"  TANKBENCH %X %X %X\n",tfr,&tank_rendered,Fs;
