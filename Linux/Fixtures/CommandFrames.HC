// Kernel/KTask.HC and Compiler/CMain.HC call through the same HolyC
// stack that Caller, KExcept and the debugger read.
Bool CmdSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(pc,&off);
  return sym && !StrCmp(sym->str,name);
}

I64 cmd_frame_bits,cmd_run_mode;
CCmpCtrl *cmd_frame_outer;

U0 CmdFrame(I64 mode)
{
  I64 i,*bp=GetRBP;
  U8 *pc[8],*code,*entry="ExePutS",*extra=NULL,*run=NULL;
  CCmpCtrl *cc=Fs->last_cc;
  for (i=0;i<8;i++) pc[i]=Caller(i);
  if (mode==1 || mode==3 || mode==5 || mode==7) entry="ExePutS2";
  switch (mode) {
    case 2: extra="ExePrint"; break;
    case 3: extra="ExePrint2"; break;
    case 4: extra="ExeFile"; break;
    case 5: extra="ExeFile2"; break;
    case 6: extra="ExeFile";run="RunFile"; break;
    case 7: extra="ExeFile2";run="RunFile2"; break;
    case 8: entry="ExeDoc"; break;
    case 9: extra="StreamExePrint"; break;
  }
  if (!CmdSite(pc[0],"CmdFrame") || bp[1]!=pc[1]) return;
  bp=*bp;
  if (!ChkPtr(bp) || bp[1]!=pc[2] || !CmdSite(pc[2],"ExeCmdLine")) return;
  code=bp[2];
  if (!code || pc[1]<code || pc[1]-code>128) return;
  bp=*bp;
  if (!ChkPtr(bp) || bp[1]!=pc[3] || bp[2]!=cc || !CmdSite(pc[3],entry)) return;
  i=4;
  if (extra && !CmdSite(pc[i++],extra)) return;
  if (run && !CmdSite(pc[i++],run)) return;
  if (mode!=9 && (!CmdSite(pc[i],"CmdFrames") || cc->last!=cmd_frame_outer)) return;
  try {
    throw('CmdFrame',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    for (i=1;i<8 && Fs->except_callers[i]==pc[i];i++);
    if (i==8 && CmdSite(Fs->except_callers[0],"CmdFrame"))
      cmd_frame_bits|=1<<mode;
  }
}

U0 CmdFrames()
{
  CDoc *doc=DocNew;
  U8 *file="B:/CmdFrame.HC",*src;
  CBlkDev *bd;
  cmd_frame_bits=0;
  cmd_frame_outer=Fs->last_cc;
  ExePutS("CmdFrame(0);");
  ExePutS2("CmdFrame(1);");
  ExePrint("CmdFrame(%d);",2);
  ExePrint2("CmdFrame(%d);",3);
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  src="CmdFrame(cmd_run_mode);\n";
  if (FileWrite(file,src,StrLen(src))) {
    cmd_run_mode=4;
    ExeFile(file);
    cmd_run_mode=5;
    ExeFile2(file);
    src="CmdFrame(cmd_run_mode);\nI64 CmdLast(I64 n){return n+1;}\n";
    if (FileWrite(file,src,StrLen(src))) {
      cmd_run_mode=6;
      if (RunFile(file,,41)==42) cmd_frame_bits|=1<<10;
      cmd_run_mode=7;
      if (RunFile2(file,,51)==52) cmd_frame_bits|=1<<11;
    }
    Del(file,,,FALSE);
  }
  DocPrint(doc,"CmdFrame(8);\n");
  ExeDoc(doc);
  DocDel(doc);
  ExePutS("#exe {StreamExePrint(\"CmdFrame(9);\");};");
  if (Fs->last_cc==cmd_frame_outer) cmd_frame_bits|=1<<12;
  "Command frames %X DONE\n",cmd_frame_bits;
}

CmdFrames;
