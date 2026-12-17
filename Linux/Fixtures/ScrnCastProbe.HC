// Kernel/KMisc.HC toggles bit zero and Snd reads the whole byte.
Bool CastLink(U8 *name,I64 type,U8 *idx,U8 *source,Bool visible=TRUE)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,type);
  return sym && sym->idx && !StrCmp(sym->idx,idx) &&
      sym->src_link && StrMatch(source,sym->src_link) &&
      !!(sym->type&HTF_PUBLIC)==visible;
}

U0 ScrnCastProbe()
{
  I64 bits=0;
  CSndData *head=&scrncast.snd_head,*last=head->last,*event;
  Bool mute=Mute(FALSE),dbg=DbgMode(FALSE);
  U8 *fmt,*capture="ScrnCast;Cmd Line (Typically)",*audio="ScrnCast;Snd/AU Files";
  if (!ScrnCast(TRUE,TRUE,"B:/First%X.GR") && scrncast.record==1 &&
      !StrCmp(scrncast.print_fmt,"B:/First%X.GR"))
    bits|=1;
  fmt=scrncast.print_fmt;
  if (ScrnCast(TRUE,TRUE,"B:/Second%X.GR")==TRUE && !scrncast.record &&
      scrncast.print_fmt==fmt)
    bits|=2;
  scrncast.record(U8)=0xA0;
  if (!ScrnCast(TRUE,0x82,"B:/Third%X.GR") && scrncast.record(U8)==0xA1 &&
      !StrCmp(scrncast.print_fmt,"B:/Third%X.GR"))
    bits|=4;
  if (scrncast.just_audio(U8)==0x82)
    bits|=8;
  if (ScrnCast(FALSE,TRUE)==TRUE && scrncast.record(U8)==0xA0)
    bits|=16;
  event=head->last;
  Snd(60);
  if (head->last!=event && event->next->ona==60 && scrncast.ona==60)
    bits|=32;
  scrncast.record=FALSE;
  Snd;
  while (head->last!=last) {
    event=head->last;
    QueRem(event);
    Free(event);
  }
  DbgMode(dbg);
  Mute(mute);
  if (CastLink("ScrnCast",HTT_FUN,capture,"/Kernel/KMisc.HC.Z,206") &&
      CastLink("scrncast",HTT_GLBL_VAR,capture,"/Kernel/KGlbls.HC.Z,29"))
    bits|=64;
  if (CastLink("CAUData",HTT_CLASS,audio,"/Kernel/KernelA.HH,3775") &&
      CastLink("CSndData",HTT_CLASS,audio,"/Kernel/KernelA.HH,3781",FALSE) &&
      CastLink("CScrnCastGlbls",HTT_CLASS,audio,"/Kernel/KernelA.HH,3788"))
    bits|=128;
  if (CastLink("Ona2Freq",HTT_FUN,"Snd","/Kernel/KMisc.HC.Z,163") &&
      CastLink("Freq2Ona",HTT_FUN,"Snd","/Kernel/KMisc.HC.Z,171") &&
      CastLink("Snd",HTT_FUN,"Snd","/Kernel/KMisc.HC.Z,179") &&
      CastLink("SndRst",HTT_FUN,"Snd","/Kernel/KMisc.HC.Z,225") &&
      CastLink("Beep",HTT_FUN,"Snd","/Kernel/KMisc.HC.Z,237") &&
      CastLink("Mute",HTT_FUN,"Snd","/Kernel/KMisc.HC.Z,251") &&
      CastLink("IsMute",HTT_FUN,"Snd","/Kernel/KMisc.HC.Z,265"))
    bits|=256;
  "Capture flags %X DONE\n",bits;
}
ScrnCastProbe;
