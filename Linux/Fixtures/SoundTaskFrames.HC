// Check the task and heap callbacks in Terry A. Davis's Adam/ASnd.HC.
CTask *sef_owner,*sef_child;
I64 sef_n,sef_k,sef_size[7],sef_mute[7],sef_pc[7][9];
U8 *sef_data;

U0 SefNew(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==sef_owner && sef_n<2)
    j=sef_n++;
  else if (Fs==sef_child) {
    if (sef_size[5]) j=6;
    else if (sef_k<3) j=2+sef_k++;
    else return;
  } else return;
  bp=*bp;
  if (!ChkPtr(bp+3)) return;
  if (!j && !bp[3]) sef_data=p;
  sef_size[j]=bp[2];
  sef_mute[j]=music.mute(U8);
  for (i=0;i<9;i++) sef_pc[j][i]=Caller(i+1);
}

U0 SefDrop(U8 *p)
{
  I64 i;
  if (p && p==sef_data && Fs==sef_child) {
    sef_size[5]++;
    sef_mute[5]=music.mute(U8);
    for (i=0;i<5;i++) sef_pc[5][i]=Caller(i+1);
  }
}

Bool SefSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (!sef_size[j]) return FALSE;
  h=FunSegFind(sef_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

I64 SefTry(I64 type,Bool interrupt)
{
  I64 sp,bits=0,duration=30;
  F64 stop;
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*name="Noise";
  CSoundEffectFrame *ns;
  CHashFun *cb=HashFind("SoundEffectEndTaskCB",Fs->hash_table,HTT_FUN);
  CSndData *head=&scrncast.snd_head,*last=head->last,*ev;
  Bool done=FALSE;
  if (interrupt) duration=5000;
  if (type==SE_SWEEP) name="Sweep";
  sef_owner=Fs;
  sef_child=NULL;
  sef_data=NULL;
  sef_n=sef_k=0;
  MemSet(sef_size,0,sizeof(sef_size));
  MemSet(sef_pc,0,sizeof(sef_pc));
  music.mute(U8)=254;
  scrncast.record=interrupt;
  sp=GetRSP;
  PUSHFD
  CLI
  ext[EXT_HEAPLOG_MALLOC]=&SefNew;
  ext[EXT_HEAPLOG_FREE]=&SefDrop;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  if (type==SE_SWEEP)
    sef_child=Sweep(duration,24.9,25.2);
  else
    sef_child=Noise(duration,24.9,25.2);
  POPFD
  sp=GetRSP-sp;
  stop=tS+2.0;
  while (TaskValidate(sef_child) && tS<stop) {
    if (interrupt && sef_child->task_end_cb && Bt(&sef_child->task_flags,TASKf_IDLE)) {
      ns=FramePtr("CSoundEffectFrame",sef_child);
      done=ns && ns==sef_data && ns->type==type && ns->ona1==24 && ns->ona2==25 &&
           ns->duration==5.0 && cb && sef_child->task_end_cb==cb->exe_addr;
      break;
    }
    Yield;
  }
  if (TaskValidate(sef_child)) Kill(sef_child);
  else if (!interrupt) done=TRUE;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  ext[EXT_HEAPLOG_FREE]=f;
  scrncast.record=FALSE;
  if (done && !sp && !TaskValidate(sef_child) && music.mute(U8)==254 && !scrncast.ona)
    bits|=1;
  if (sef_size[0]==sizeof(CSoundEffectFrame) && sef_mute[0]==254 && sef_mute[1]==255 &&
      SefSite(0,0,"MAlloc") && SefSite(0,1,name) &&
      SefSite(1,1,"CAlloc") && SefSite(1,2,"Spawn") && SefSite(1,3,name))
    bits|=2;
  if (sef_size[2]==sizeof(CHashGeneric) && sef_size[3]==18 &&
      SefSite(2,2,"HashGenericAdd") && SefSite(2,3,"FramePtrAdd") &&
      SefSite(2,4,"SoundEffectTask") && SefSite(3,1,"StrNew"))
    bits|=4;
  if (sef_size[5]==1 && sef_mute[5]==255 && SefSite(5,0,"Free") &&
      SefSite(5,1,"SoundEffectEndTaskCB") && (interrupt || !sef_pc[5][2]))
    bits|=8;
  if (interrupt) {
    if (sef_size[4]==sizeof(CSndData) && sef_size[6]==sizeof(CSndData) &&
        sef_mute[4]==255 && sef_mute[6]==254 && SefSite(4,3,"Snd") &&
        SefSite(4,4,"SoundEffectTask") && SefSite(6,3,"Snd") &&
        SefSite(6,4,"SndTaskEndCB") && SefSite(6,5,"SoundEffectEndTaskCB"))
      bits|=16;
    if (SefSite(5,2,"SleepUntil") && SefSite(5,3,"Sleep") &&
        SefSite(5,4,"SoundEffectTask") && SefSite(6,6,"SleepUntil") &&
        SefSite(6,7,"Sleep") && SefSite(6,8,"SoundEffectTask"))
      bits|=32;
  }
  while (head->last!=last) {
    ev=head->last;
    QueRem(ev);
    Free(ev);
  }
  return bits;
}

U0 SoundTaskFrames()
{
  I64 a,b,c,d,m=music.mute(U8),r=scrncast.record(U8),u=scrncast.just_audio(U8);
  Bool muted=Mute(FALSE),dbg=DbgMode(FALSE);
  scrncast.just_audio=TRUE;
  a=SefTry(SE_NOISE,FALSE);
  b=SefTry(SE_SWEEP,FALSE);
  c=SefTry(SE_NOISE,TRUE);
  d=SefTry(SE_SWEEP,TRUE);
  scrncast.just_audio(U8)=u;
  scrncast.record(U8)=r;
  music.mute(U8)=m;
  Mute(muted);
  DbgMode(dbg);
  "Sound frames %X %X %X %X DONE\n",a,b,c,d;
}

SoundTaskFrames;
