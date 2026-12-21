U0 TimerShortcut(I64)
{
}

U0 TimerCallbacks()
{
  I64 mask=0,first,last,key,latch,mouse,result;
  U8 *stamp,*event;
  first=GetTSC>>GOD_BAD_BITS;
  stamp=TimeStampCB(NULL,NULL,Fs);
  last=GetTSC>>GOD_BAD_BITS;
  if (stamp && first<=Str2I64(stamp,16)<=last) mask|=1;
  Free(stamp);
  key=kbd.timestamp;
  latch=kbd.new_key_timestamp;
  mouse=ms_hard.timestamp;
  kbd.timestamp=kbd.new_key_timestamp=ms_hard.timestamp=0x1ABCD0;
  event=KbdMsTimeCB(NULL,NULL,Fs);
  kbd.timestamp=key;
  kbd.new_key_timestamp=latch;
  ms_hard.timestamp=mouse;
  if (event && !StrCmp(event,"1ABCD")) mask|=2;
  Free(event);
  if (keydev.fp_ctrl_alt_cbs[1]==&CtrlAltB) mask|=4;
  CtrlAltCBSet('B',&TimerShortcut,"Temporary");
  DefineLoad("ST_BIBLE_LINES","1");
  BibleInit;
  if (keydev.fp_ctrl_alt_cbs[1]==&TimerShortcut) mask|=8;
  if (!StrCmp(Define("ST_BIBLE_LINES"),"100110") &&
      DefineCnt("ST_BIBLE_BOOK_LINES")==67 && DefineCnt("ST_BIBLE_BOOKS")==66)
    mask|=16;
  CtrlAltCBSet('B',&CtrlAltB,"Cmd /Bible");
  result=PopUpTimerOk("Direct timer OKAY\n","\nTimer footer\n");
  if (result==1) mask|=32;
  result=GodPick("Pick a timestamp");
  if (result && result<=GetTSC>>GOD_BAD_BITS) mask|=64;
  "Timer callbacks %X DONE\n",mask;
}

TimerCallbacks;
