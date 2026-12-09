U0 AccountHomeProbe()
{
  I64 checks=0;
  if (HashFind("TOSBootHDIns",Fs->hash_table,HTT_FUN))
    checks|=1;
  if (HashFind("TOSRegen",Fs->hash_table,HTT_FUN))
    checks|=2;
  if (user1 && user2 && user1!=user2)
    checks|=4;
  if (HashFind("TOSStdIns",Fs->hash_table,HTT_FUN))
    checks|=8;
  if (Define("TOS_DVD_CFG"))
    checks|=16;
  if (doldoc.hash && Bt(doldoc.type_flags_chk_dup,DOCT_LEFT_MARGIN))
    checks|=32;
  "Account Home %X %d DONE\n",checks,6*7;
}

AccountHomeProbe;
