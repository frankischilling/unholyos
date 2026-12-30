// The final callback in Terry A. Davis's GrScrn.HC runs on an on-top alias.
CTask *sf_owner;
CDC *sf_alias;
I64 sf_pc[2],sf_bits,sf_throw,sf_freed;

U0 SFRelease(U8 *p)
{
  if (Fs==sf_owner && p==sf_alias) sf_freed++;
}

U0 SFFinal(CDC *dc)
{
  if (Fs!=sf_owner) return;
  sf_alias=dc;
  sf_pc[0]=Caller(1);
  sf_pc[1]=Caller(2);
  if (dc!=gr.dc2 && dc->alias==gr.dc2 && dc->body==gr.dc2->body &&
      dc->flags&DCF_ON_TOP && dc->flags&DCF_ALIAS &&
      dc->win_task==Fs && dc->mem_task==Fs) sf_bits|=1;
  ext[EXT_HEAPLOG_MALLOC]=NULL;
  ext[EXT_HEAPLOG_FREE]=&SFRelease;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  if (sf_throw) throw('ScrnEnd');
}

Bool SFSite(I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (!sf_pc[i]) return FALSE;
  h=FunSegFind(sf_pc[i],&off);
  return h && off>0 && !StrCmp(h->str,name);
}

U0 ScreenFrames()
{
  U0 (*old)(CDC *dc);
  U8 *sp=GetRSP,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  sf_bits=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    old=gr.fp_final_scrn_update;
    sf_owner=Fs;
    gr.fp_final_scrn_update=&SFFinal;
    for (sf_throw=0;sf_throw<=1;sf_throw++) {
      sf_alias=NULL;
      sf_freed=0;
      try {
        GrUpdateScrn;
        if (!sf_throw && sf_freed==1) sf_bits|=2;
      } catch {
        if (sf_throw && Fs->except_ch=='ScrnEnd') sf_bits|=4;
        Fs->catch_except=TRUE;
      }
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      ext[EXT_HEAPLOG_MALLOC]=m;
      ext[EXT_HEAPLOG_FREE]=f;
      if (sf_throw && sf_alias && !sf_freed) {
        sf_bits|=8;
        DCDel(sf_alias);
      }
      if (SFSite(0,"GrUpdateScrn") && SFSite(1,"ScreenFrames"))
        sf_bits|=16<<sf_throw;
    }
    gr.fp_final_scrn_update=old;
    sf_owner=NULL;
  }
  POPFD
  if (sp==GetRSP) sf_bits|=64;
  "Screen frames %X DONE\n",sf_bits;
}

ScreenFrames;
