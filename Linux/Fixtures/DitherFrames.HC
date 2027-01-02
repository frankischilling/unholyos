// Exercise DrawIt and DitherColor2 in Terry A. Davis's Adam/DolDoc/DocGr.HC.
I64 DgfCheck(CDC *dc,CDoc *doc,CHashGeneric *f,I64 y0,I64 wide)
{
  I64 x,y,k,sp,n,err=0,bits=0;
  doc->max_x=wide;
  doc->max_y=2;
  WinHorz(2,33);
  WinVert(4,30);
  MemSet(dc->body,66,176*192);
  n=f->use_cnt;
  sp=GetRSP;
  DrawIt(Fs,dc);
  sp=GetRSP-sp;
  if (!sp && f->use_cnt-n==289 && dc->color==0x40FF00FF) bits|=1;
  if (Fs->win_left==2 && Fs->win_top==4 &&
      Fs->win_right==2+MaxI64(wide,22) && Fs->win_bottom==28) bits|=2;
  for (y=0;y<192;y++)
    for (x=0;x<176;x++) {
      k=66;
      if (y0<=y<y0+170 && x<170) {
        if ((x^y)&1) k=x/10;
        else k=(y-y0)/10;
        if (k==16) k=TRANSPARENT;
      }
      if (dc->body[y*176+x]!=k) err++;
    }
  if (!err) bits|=4;
  return bits;
}

I64 DgfDraw()
{
  I64 bits,l=Fs->win_left,r=Fs->win_right,t=Fs->win_top,b=Fs->win_bottom;
  CDC *dc=DCNew(176,192);
  CDoc *doc=DocNew,*old=Fs->put_doc;
  CHashGeneric *f=FramePtrAdd("DitherFrame",16);
  Fs->put_doc=doc;
  bits=DgfCheck(dc,doc,f,16,29);
  if (FramePtrSet("DitherFrame",3)==16) bits|=8;
  bits|=DgfCheck(dc,doc,f,3,1)<<4;
  if (FramePtrDel("DitherFrame")==3) bits|=128;
  Fs->put_doc=old;
  WinHorz(l,r);
  WinVert(t,b);
  DocDel(doc);
  DCDel(dc);
  return bits;
}

I64 dgf_mode,dgf_sent,dgf_y;
U0 DgfPick(CTask *owner)
{
  CTask *p=owner;
  CDoc *d;
  I64 i,y,key=CH_SHIFT_ESC;
  for (i=0;i<500;i++) {
    if (dgf_mode>1) p=owner->popup_task;
    if (TaskValidate(p)) {
      if (dgf_mode==2 || dgf_mode==3) {
        if (Bt(&p->task_flags,TASKf_AWAITING_MSG) &&
            (d=DocDisplay(p)) && d->desc=='Form') {
          if (dgf_mode==2) key=CH_ESC;
          dgf_sent++;
          TaskMsg(p,NULL,MSG_KEY_DOWN,key,1,0);
          return;
        }
      } else if (p->draw_it==&DrawIt && (y=FramePtr("DitherFrame",p))) {
        dgf_sent++;
        dgf_y=y;
        if (dgf_mode==1) {
          TaskMsg(p,NULL,MSG_KEY_DOWN,key,1,0);
          TaskMsg(p,NULL,MSG_KEY_UP,0,1,0);
          TaskMsg(p,NULL,MSG_KEY_UP,key,1,0);
        } else {
          TaskMsg(p,NULL,MSG_MS_L_DOWN,0,0,0);
          TaskMsg(p,NULL,MSG_MS_L_UP,170,y+2,0);
          TaskMsg(p,NULL,MSG_MS_L_DOWN,1,1,0);
          TaskMsg(p,NULL,MSG_MS_L_UP,164,y+39,0);
        }
        return;
      }
    }
    Sleep(10);
  }
  if (!TaskValidate(p)) p=owner;
  TaskMsg(p,NULL,MSG_KEY_DOWN,key,1,0);
  TaskMsg(p,NULL,MSG_KEY_UP,key,1,0);
}

I64 dgf_cnt,dgf_len[40];
U8 *dgf_pc[40][7];
CTask *dgf_owner;

U0 DgfNew(U8 *)
{
  I64 i,*bp=GetRBP,j=dgf_cnt;
  if (Fs!=dgf_owner || j>=40) return;
  bp=*bp;
  dgf_len[j]=bp[2];
  for (i=0;i<7;i++) dgf_pc[j][i]=Caller(i+1);
  dgf_cnt++;
}

Bool DgfSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=dgf_cnt) return FALSE;
  h=FunSegFind(dgf_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(name,h->str);
}

Bool DgfTry(I64 m)
{
  I64 i,sp,mat[16],expected=0x40FF0003;
  I64 noreg val=-123,err=0;
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*d=Fs->draw_it;
  CDoc *old=Fs->put_doc,*doc=DocNew;
  CTask *w;
  Bool ok,raw=Raw(FALSE);
  dgf_mode=m;
  dgf_sent=dgf_y=dgf_cnt=0;
  dgf_owner=Fs;
  MemSet(mat,0xA5,128);
  Fs->put_doc=doc;
  if (!(w=Spawn(&DgfPick,Fs,"Choose",,Fs))) {
    dgf_owner=NULL;
    Fs->put_doc=old;
    DocDel(doc);
    Raw(raw);
    return FALSE;
  }
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&DgfNew;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    if (m<2)
      val=DitherColor2("Dither 100%\n");
    else if (m<4)
      val=PopUpTransform(mat);
    else
      val=PopUpColorDither("Dither 100%\n");
  } catch {
    Fs->catch_except=TRUE;
    err=Fs->except_ch;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  sp=GetRSP-sp;
  while (TaskValidate(w)) Yield;
  dgf_owner=NULL;
  Fs->put_doc=old;
  Raw(raw);
  ok=!sp && !err && dgf_sent==1 && d==Fs->draw_it && !FramePtr("DitherFrame");
  if (m<2) {
    if (m) expected=-1;
    if (dgf_y!=16 || doc->max_y!=1 || FlushMsgs || val!=expected) ok=FALSE;
    for (i=0;i<dgf_cnt;i++)
      if (dgf_len[i]==sizeof(CHashGeneric) && DgfSite(i,3,"FramePtrAdd")) break;
    ok=ok && i<dgf_cnt && DgfSite(i,2,"HashGenericAdd") &&
       DgfSite(i,4,"DitherColor2") && DgfSite(i,5,"DgfTry") &&
       DgfSite(i+2,2,"SettingsPush") && DgfSite(i+2,3,"DitherColor2");
  } else if (m<4) {
    ok=ok && val==(m==2) && dgf_len[0]==72 && DgfSite(0,1,"PopUpTransform") &&
       DgfSite(0,2,"DgfTry") && DgfSite(1,2,"PopUpPrint") &&
       DgfSite(1,3,"PopUpForm") && DgfSite(1,4,"PopUpTransform");
    for (i=0;i<16;i++)
      if (m==2) {
        if (mat[i]!=GR_SCALE*!(i%5)) ok=FALSE;
      } else if (mat[i]!=0xA5A5A5A5A5A5A5A5) ok=FALSE;
  } else
    ok=ok && dgf_y==16 && val==0x40FF0003 && DgfSite(0,2,"Spawn") &&
       DgfSite(0,3,"PopUp") && DgfSite(0,4,"PopUpColorDither") && DgfSite(0,5,"DgfTry");
  DocDel(doc);
  return ok;
}

U0 DgfRun(I64 *out)
{
  I64 i,bits=DgfDraw;
  for (i=0;i<5;i++)
    if (DgfTry(i)) Bts(&bits,8+i);
  *out=bits;
}

U0 DitherFrames()
{
  I64 bits=0;
  CTask *worker=Spawn(&DgfRun,&bits,"Graphics dialogs",-1,Fs);
  while (TaskValidate(worker)) {
    LBts(&Fs->task_flags,TASKf_IDLE);
    Yield;
    LBtr(&Fs->task_flags,TASKf_IDLE);
    JobsHndlr(GetRFlags);
  }
  "\nDither frames %X DONE\n",bits;
}

DitherFrames;
