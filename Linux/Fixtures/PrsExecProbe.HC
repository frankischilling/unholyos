// Nested execution through Terry A. Davis's Compiler/CMain.HC entry points.
I64 PxText()
{
  CCmpCtrl *old=Fs->last_cc;
  I64 res=0;
  I64 noreg cell=0;
  if (ExePutS("1;2;6*7;")==42 && Fs->answer==42 && Fs->answer_type==RT_I64) res|=1;
  if (ExePutS2("ExePrint(\"%d+%d;\",18,19);")==37 && Fs->answer==37) res|=2;
  if (ExePrint("ExePutS2(\"%d*%d;\");",5,6)==30) res|=4;
  if (ExePrint2("*0x%X(I64 *)=%d;",&cell,29)==29 && cell==29) res|=8;
  if (ExePutS("Fs->last_cc->opts;")==old->opts) res|=16;
  if (ExePrint("Fs->last_cc->last==0x%X;",old)) res|=32;
  if (ExePutS("Fs->last_cc->flags&CCF_DONT_FREE_BUF;")==CCF_DONT_FREE_BUF) res|=64;
  if (Fs->last_cc==old && old->next==&Fs->next_cc) res|=128;
  return res;
}

I64 PxFile()
{
  CCmpCtrl *old=Fs->last_cc;
  U8 *path="B:/PxCall.HC",*src;
  CBlkDev *bd;
  I64 res=0;
  I64 noreg cell=0;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  src=MStrPrint("*0x%X(I64 *)+=3;77;\n",&cell);
  if (FileWrite(path,src,StrLen(src))) res|=1;
  Free(src);
  if (ExeFile("B:/PxCall",CCF_JUST_LOAD)==TRUE && !cell) res|=2;
  if (ExeFile2(path,CCF_JUST_LOAD)==TRUE && !cell) res|=4;
  if (ExeFile(path)==77 && cell==3) res|=8;
  if (ExeFile2("B:/PxCall")==77 && cell==6) res|=16;
  src="I64 PxDigits(I64 a,I64 b,I64 c){return a*100+b*10+c;}\n";
  if (FileWrite(path,src,StrLen(src))) {
    if (RunFile("B:/PxCall",CCF_JUST_LOAD,3,1,4)==314) res|=32;
    if (RunFile2(path,,2,7,1)==271) res|=64;
  }
  Del(path,,,FALSE);
  if (Fs->last_cc==old && old->next==&Fs->next_cc) res|=128;
  return res;
}

U0 PrsExecProbe()
{
  CCmpCtrl *outer=CmpCtrlNew("",CCF_DONT_FREE_BUF);
  I64 res;
  QueIns(outer,Fs->last_cc);
  res=PxText;
  res|=PxFile<<8;
  QueRem(outer);
  CmpCtrlDel(outer);
  "Prs exec %X DONE\n",res;
}
PrsExecProbe;
