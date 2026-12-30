// Terry A. Davis's FileMgr.HC chains the previous screen update directly.
I64 fm_chain_pc[2];

U0 FMChainThrow(CDC *dc)
{
  fm_chain_pc[0]=Caller(1);
  fm_chain_pc[1]=Caller(2);
  if (dc) throw('FMBadDC');
  throw('FMChain');
}

Bool FMChainSite(I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (!fm_chain_pc[i]) return FALSE;
  h=FunSegFind(fm_chain_pc[i],&off);
  return h && off>0 && !StrCmp(h->str,name);
}

U0 FileMgrChain()
{
  U8 *save=fm_ms_str,*sp=GetRSP;
  U0 (*previous)(CDC *dc);
  I64 bits=0;
  previous=fp_old_final_scrn_update;
  fm_ms_str=NULL;
  fp_old_final_scrn_update=&FMChainThrow;
  try {
    FMFinalScrnUpdate(NULL);
  } catch {
    if (Fs->except_ch=='FMChain') bits|=1;
    Fs->catch_except=TRUE;
  }
  fp_old_final_scrn_update=previous;
  fm_ms_str=save;
  if (sp==GetRSP) bits|=2;
  if (FMChainSite(0,"FMFinalScrnUpdate")) bits|=4;
  if (FMChainSite(1,"FileMgrChain")) bits|=8;
  "File manager chain %X DONE\n",bits;
}

FileMgrChain;
