// Check the calls made by Play and MusicSettingsRst in Terry A. Davis's Adam/ASnd.HC.
CTask *sfp_owner;
I64 sfp_len,sfp_size[10],sfp_pc[10][11];
U0 SfpRecord(I64 size)
{
  I64 i,j=sfp_len++;
  if (j<10) {
    sfp_size[j]=size;
    for (i=0;i<11;i++) sfp_pc[j][i]=Caller(i+2);
  }
}

U0 SfpNew(U8 *p)
{
  I64 *bp=GetRBP;
  no_warn p;
  bp=*bp;
  if (Fs==sfp_owner && ChkPtr(bp+3)) SfpRecord(bp[2]);
}

U0 SfpFree(U8 *p)
{
  if (Fs==sfp_owner && p) SfpRecord(-1);
}

Bool SfpSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=sfp_len) return FALSE;
  h=FunSegFind(sfp_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

U0 SfpCheck()
{
  CMusicGlbls save;
  I64 j,sp,bits=0,n=0;
  CDoc *d=DocNew,*old=Fs->put_doc;
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*s;
  Bool r=scrncast.record,u=scrncast.just_audio,m=Mute(FALSE),b=DbgMode(FALSE);
  Bool raw=Raw(FALSE),silent=Silent(FALSE);
  CSndData *head=&scrncast.snd_head,*last=head->last,*ev;
  MemCpy(&save,&music,sizeof(CMusicGlbls));
  sfp_len=0;
  sfp_owner=Fs;
  Fs->put_doc=d;
  music.mute=0;
  scrncast.just_audio=TRUE;
  PUSHFD
  CLI
  scrncast.record=TRUE;
  ext[EXT_HEAPLOG_MALLOC]=&SfpNew;
  ext[EXT_HEAPLOG_FREE]=&SfpFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  sp=GetRSP;
  MusicSettingsRst;
  music.note_len=0.0;
  Play("R","Pause");
  Play("(R"," ");
  sp=GetRSP-sp;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  ext[EXT_HEAPLOG_FREE]=f;
  scrncast.record=r;
  POPFD
  Fs->put_doc=old;
  Silent(silent);
  Raw(raw);
  s=DocSave(d);
  if (s && !StrNCmp(s,"Pause",5) && s[5]==CH_CURSOR && s[6]==CH_CURSOR && !s[7] &&
      !sp && music.play_note_num==1 && music.note_len==0.0 && sfp_len==10) bits|=1;
  Free(s);
  DocDel(d);
  while (head->last!=last) {
    ev=head->last;
    if (!ev->ona) n++;
    QueRem(ev);
    Free(ev);
  }
  MemCpy(&music,&save,sizeof(CMusicGlbls));
  scrncast.just_audio=u;
  Mute(m);
  DbgMode(b);
  if (n==4 && sfp_size[0]==sizeof(CSndData) && SfpSite(0,3,"Snd") &&
      SfpSite(0,4,"SndRst") && SfpSite(0,5,"MusicSettingsRst")) bits|=2;
  if (sfp_size[1]==144 && SfpSite(1,1,"StrPrintJoin") && SfpSite(1,2,"Print") &&
      SfpSite(1,3,"Play") && SfpSite(2,3,"KDDocPutS") &&
      SfpSite(2,4,"PutS") && SfpSite(2,6,"Play")) bits|=4;
  if (sfp_size[3]==sizeof(CDocEntryBase) && sfp_size[4]==6 &&
      SfpSite(3,2,"DocEntryNewBase") && SfpSite(3,8,"Play") &&
      SfpSite(4,1,"DocEntryNewTag") && SfpSite(4,6,"Play")) bits|=8;
  if (sfp_size[5]==-1 && sfp_size[6]==-1 && SfpSite(5,0,"Free") &&
      SfpSite(5,1,"DocPrintPartial") && SfpSite(6,1,"Print") &&
      SfpSite(6,2,"Play")) bits|=16;
  for (j=7;j<10;j++)
    if (sfp_size[j]==sizeof(CSndData) && SfpSite(j,2,"ACAlloc") &&
        SfpSite(j,3,"Snd") && SfpSite(j,4,"Play") && SfpSite(j,5,"SfpCheck"))
      bits|=32<<(j-7);
  "Playback frames %X DONE\n",bits;
}

SfpCheck;
