// MakeBoot has already published the DVD labels. Check the duplicate
// diagnostic, then let the original BootDVD.HC supply its own addresses.
U0 DVDInstallerFresh()
{
  CHash *labels[12];
  U8 *p="BDVD_START\0BDVD_BLK_LO\0BDVD_BLK_HI\0BDVD_BLK_CNT\0"
        "BDVD_SHIFT_BLKS\0BDVD_PROGRESS_STEP\0BDVD_PROGRESS_VAL\0"
        "BDVD_PUT_CHAR\0BDVD_RET\0BDVD_PUTS\0BDVD_MAIN\0BDVD_END";
  I64 i;
  Bool rejected=FALSE;
  for (i=0;i<12;i++) {
    labels[i]=HashFind(p,Fs->hash_table,HTT_EXPORT_SYS_SYM);
    if (!labels[i] || labels[i]->type!=(HTT_EXPORT_SYS_SYM|HTF_IMM))
      return;
    p+=StrLen(p)+1;
  }
  try
    ExePutS2("asm { BDVD_START:: NOP }",,CCF_CMD_LINE);
  catch {
    rejected=Fs->except_ch=='Compiler';
    Fs->catch_except=TRUE;
  }
  if (!rejected) return;
  for (i=0;i<12;i++) labels[i]->type=HTT_INVALID;
  try
    ExeFile2("::/DVDInstallerProbe.HC",CCF_CMD_LINE);
  catch {
    for (i=0;i<12;i++) labels[i]->type=HTT_EXPORT_SYS_SYM|HTF_IMM;
    throw;
  }
  for (i=0;i<12;i++) labels[i]->type=HTT_EXPORT_SYS_SYM|HTF_IMM;
}
DVDInstallerFresh;
