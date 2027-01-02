// Follow the live score through two silent passes of Adam/ASnd.HC's CurSongTask.
I64 sft_n,sft_release,sft_args,sft_plays[4][6],sft_size[4];

U0 SftNew(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  no_warn p;
  if (Fs!=music.cur_song_task || sft_n>=4) return;
  j=sft_n++;
  for (i=0;i<6;i++) {
    if (!ChkPtr(bp)) return;
    bp=*bp;
    if (!ChkPtr(bp+3)) return;
    sft_plays[j][i]=Caller(i+1);
    if (!i) sft_size[j]=bp[2];
    if (i==4 && bp[2]==music.cur_song && !bp[3]) sft_args|=1<<j;
  }
}

U0 SftFree(U8 *p)
{
  if (Fs==music.cur_song_task && p && sft_n<4) sft_release++;
}

Bool SftSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=sft_n) return FALSE;
  h=FunSegFind(sft_plays[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

U0 SongTaskFrames()
{
  CMusicGlbls save;
  I64 j,bits=0,sp;
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  Bool r=scrncast.record,u=scrncast.just_audio,m=Mute(FALSE),b=DbgMode(FALSE);
  CSndData *head=&scrncast.snd_head,*last=head->last,*ev;
  F64 stop;
  MemCpy(&save,&music,sizeof(CMusicGlbls));
  sft_n=sft_args=sft_release=0;
  music.mute=0;
  scrncast.just_audio=TRUE;
  WinFocus(Fs);
  DocClear(,TRUE);
  scrncast.record=TRUE;
  ext[EXT_HEAPLOG_MALLOC]=&SftNew;
  ext[EXT_HEAPLOG_FREE]=&SftFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  sp=GetRSP;
  DocPrint(DocPut,"$$SO,\"Silent\",A=\"eR\"$$");
  stop=tS+2;
  while (tS<stop && sft_n<4) Sleep(2);
  if (sft_n==4 && music.cur_song && !StrCmp(music.cur_song,"eR") &&
      TaskValidate(music.cur_song_task)) bits|=1;
  DocClear(,TRUE);
  stop=tS+2;
  while ((music.cur_song || music.cur_song_task) && tS<stop) Sleep(5);
  sp=GetRSP-sp;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  ext[EXT_HEAPLOG_FREE]=f;
  scrncast.record=r;
  if (!sp && !music.cur_song && !music.cur_song_task && !scrncast.ona) bits|=2;
  while (head->last!=last) {
    ev=head->last;
    QueRem(ev);
    Free(ev);
  }
  MemCpy(&music,&save,sizeof(CMusicGlbls));
  scrncast.just_audio=u;
  Mute(m);
  DbgMode(b);
  if (sft_args==15 && !sft_release) bits|=4;
  for (j=0;j<4;j++)
    if (sft_size[j]==sizeof(CSndData) && SftSite(j,0,"MAlloc") &&
        SftSite(j,3,"Snd") && SftSite(j,4,"Play") && SftSite(j,5,"CurSongTask"))
      bits|=8<<j;
  "Song task frames %X DONE\n",bits;
}

SongTaskFrames;
