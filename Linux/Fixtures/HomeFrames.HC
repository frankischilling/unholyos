// Terry A. Davis's HomeSys.HC and Adam/Ctrls/CtrlsA.HC.
// Record the return addresses in the new task. Look up names only after
// restoring both heap callbacks.
CTask *hf_task;
I64 hf_pc[2048][7],hf_n,hf_views,hf_bits;
U8 *hf_addr[2048];
Bool hf_ctrl;

U0 HfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==hf_task && hf_n<2048) {
    bp=*bp;
    // DocType copies the original FILEMASK_TXT in 38 bytes including the NUL.
    if (hf_ctrl || bp[2]==sizeof(CDoc) || bp[2]==sizeof(CCtrl) ||
        bp[2]==38 || bp[2]==sizeof(CDirContext)) {
      j=hf_n++;
      hf_addr[j]=p;
      for (i=0;i<7;i++) hf_pc[j][i]=Caller(i+1);
    }
  }
}

U0 HfFree(U8 *p)
{
  I64 i,j;
  if (Fs==hf_task && hf_ctrl && hf_n<2048) {
    j=hf_n++;
    hf_addr[j]=p;
    for (i=0;i<7;i++) hf_pc[j][i]=Caller(i+1);
  }
}

Bool HfSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=hf_n) return FALSE;
  h=FunSegFind(hf_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

U0 HfTask(I64 user)
{
  CCtrl *c,*h,*v;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  I64 sp=GetRSP;
  Fs->win_inhibit=WIG_USER_TASK_DFT;
  WinHorz(4,54);
  WinVert(6,35);
  hf_task=Fs;
  hf_n=hf_bits=0;
  hf_ctrl=FALSE;
  hf_views=-1;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&HfAlloc;
    ext[EXT_HEAPLOG_FREE]=&HfFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    if (user)
      UserStartUp;
    else
      SrvStartUp;
    if (Fs->put_doc && Fs->display_doc==Fs->put_doc && Fs->border_doc &&
        Fs->cur_menu && Bt(&Fs->display_flags,DISPLAYf_SHOW)) hf_bits|=1;
    if (Fs->win_left==4 && Fs->win_right==54 && Fs->win_top==6 &&
        Fs->win_bottom==35) hf_bits|=2;
    h=CtrlFindUnique(Fs,CTRLT_WIN_HSCROLL);
    v=CtrlFindUnique(Fs,CTRLT_WIN_VSCROLL);
    hf_views=hf_n;
    hf_ctrl=TRUE;
    WinScrollsInit(Fs);
    if (h && v && h->next==v && h->state==&Fs->horz_scroll &&
        v->state==&Fs->vert_scroll && hf_n==hf_views) hf_bits|=4;
    c=ViewAnglesNew;
    if (c && c==ViewAnglesNew(Fs) && c->win_task==Fs && c->state)
      hf_bits|=8;
    ViewAnglesDel;
    ViewAnglesDel(Fs);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  hf_task=NULL;
  if (sp==GetRSP && !CtrlFindUnique(Fs,CTRLT_VIEWING_ANGLES)) hf_bits|=16;
}

I64 HfRun(I64 user,U8 *name)
{
  CTask *child;
  I64 i,j,cnt=0;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  child=Spawn(&HfTask,user,"Home hook",-1,Fs);
  if (!child) return 0;
  while (TaskValidate(child)) Yield;
  j=hf_views;
  if (j<0 || hf_n>=2048) return 0;
  if (HfSite(0,2,"DocNew") && HfSite(0,3,"DocTermNew") &&
      HfSite(0,4,name) && HfSite(0,5,"HfTask")) hf_bits|=32;
  for (i=0;i<j;i++) {
    if (HfSite(i,2,"WinScrollsInit") && HfSite(i,3,"DocTermNew") &&
        HfSite(i,4,name) && HfSite(i,5,"HfTask")) cnt++;
    if (HfSite(i,2,"DocType") && HfSite(i,3,"Type") && HfSite(i,4,name) &&
        HfSite(i,5,"HfTask"))
      hf_bits|=64;
    if (HfSite(i,3,"FilesFind") && HfSite(i,4,"Dir") && HfSite(i,5,name) &&
        HfSite(i,6,"HfTask"))
      hf_bits|=128;
  }
  if (cnt==2) hf_bits|=256;
  if (hf_n==j+4 && hf_addr[j]==hf_addr[j+2] && hf_addr[j+1]==hf_addr[j+3] &&
      HfSite(j,1,"CAlloc") && HfSite(j,2,"ViewAnglesNew") &&
      HfSite(j+1,2,"ViewAnglesNew") && HfSite(j+2,1,"ViewAnglesDel") &&
      HfSite(j+3,1,"ViewAnglesDel")) hf_bits|=512;
  return hf_bits;
}

U0 HomeFrames()
{
  I64 srv=HfRun(0,"SrvStartUp"),user=HfRun(1,"UserStartUp");
  "Home frames %X %X DONE\n",srv,user;
}

HomeFrames;
