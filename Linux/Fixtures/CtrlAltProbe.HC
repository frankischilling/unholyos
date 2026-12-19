// Terry A. Davis's Kernel/KeyDev.HC and Kernel/Sched.HC.
U0 CtrlAltProbe()
{
  I64 bits=0,old,flags=GetRFlags;
  U8 *stk=GetRSP;
  U64 *font=text.font,*aux=text.aux_font;
  Bool mute=IsMute,debug;
  U0 (*del)(I64);
  del=&CtrlAltDel;
  if (keydev.fp_ctrl_alt_cbs[2]==&CtrlAltC &&
      keydev.fp_ctrl_alt_cbs[3]==&CtrlAltD &&
      keydev.fp_ctrl_alt_cbs[5]==&CtrlAltF &&
      keydev.fp_ctrl_alt_cbs[12]==&CtrlAltM &&
      keydev.fp_ctrl_alt_cbs[13]==&CtrlAltN &&
      keydev.fp_ctrl_alt_cbs[19]==&CtrlAltT &&
      keydev.fp_ctrl_alt_cbs[21]==&CtrlAltV &&
      keydev.fp_ctrl_alt_cbs[23]==&CtrlAltX) bits|=1;
  CLI
  // Restore the pending requests before allowing the scheduler to run.
  old=sys_ctrl_alt_flags[0];
  sys_ctrl_alt_flags[0]=0x4000;
  (*del)(0);
  if (sys_ctrl_alt_flags[0]==0x4001) bits|=2;
  (*keydev.fp_ctrl_alt_cbs[2])(0);
  if (sys_ctrl_alt_flags[0]==0x4003) bits|=4;
  (*keydev.fp_ctrl_alt_cbs[13])(0);
  if (sys_ctrl_alt_flags[0]==0x400B) bits|=8;
  (*keydev.fp_ctrl_alt_cbs[23])(0);
  (*keydev.fp_ctrl_alt_cbs[23])(0);
  if (sys_ctrl_alt_flags[0]==0x400F) bits|=16;
  sys_ctrl_alt_flags[0]=old;
  (*keydev.fp_ctrl_alt_cbs[5])(0);
  if (text.font==aux && text.aux_font==font) bits|=32;
  (*keydev.fp_ctrl_alt_cbs[5])(0);
  (*keydev.fp_ctrl_alt_cbs[12])(0);
  if (IsMute!=mute) bits|=64;
  (*keydev.fp_ctrl_alt_cbs[12])(0);
  debug=DbgMode(TRUE);
  (*keydev.fp_ctrl_alt_cbs[3])(0);
  DbgMode(debug);
  if (GetRSP==stk && !(GetRFlags&0x200) && text.font==font &&
      text.aux_font==aux && IsMute==mute && IsDbgMode==debug) bits|=128;
  SetRFlags(flags);
  "Control keys %X DONE\n",bits;
}

CtrlAltProbe;
