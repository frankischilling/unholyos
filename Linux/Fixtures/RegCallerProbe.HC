// Capture the four Caller names in Terry A. Davis's Kernel/StrPrint.HC
// before DolDoc interprets the source links and warning colors.
extern U0 UnusedExternWarning(CCmpCtrl *cc,CHashClass *c);
CTask *reg_caller_task;
U8 reg_caller_log[2048];
I64 reg_caller_cnt;

Bool RegCallerOut(U8 *s)
{
  if (Fs!=reg_caller_task) return FALSE;
  if (StrMatch("WARNING:",s)) {
    reg_caller_cnt++;
    if (StrLen(reg_caller_log)+StrLen(s)<sizeof(reg_caller_log))
      StrCpy(reg_caller_log+StrLen(reg_caller_log),s);
  }
  return TRUE;
}

U0 RegCallerDirect(CCmpCtrl *cc)
{
  UnusedExternWarning(cc,cmp.internal_types[RT_I64]);
}

U0 RegCallerOuter(CCmpCtrl *cc)
{
  RegCallerDirect(cc);
}

Bool RegCallerMatch(U8 *names,U8 *msg)
{
  U8 *st=MStrPrint("%s $$RED$$$$BK,1$$WARNING:$$FG$$$$BK,0$$ %s",names,msg);
  Bool ok=StrMatch(st,reg_caller_log)!=NULL;
  Free(st);
  return ok;
}

U0 RegCallerProbe()
{
  CKeyDevEntry *hook;
  CCmpCtrl *cc=CmpCtrlNew;
  Bool old=GetOption(OPTf_WARN_UNUSED_VAR),hdr=GetOption(OPTf_WARN_HEADER_MISMATCH);
  I64 bits=0;
  U8 *opt="OptPass3 COCCompile PrsFun PrsGlblVarLst",
     *join="PrsFunJoin PrsFun PrsGlblVarLst PrsStmt";
  Option(OPTf_WARN_UNUSED_VAR,TRUE);
  Option(OPTf_WARN_HEADER_MISMATCH,TRUE);
  *reg_caller_log=0;
  reg_caller_cnt=0;
  reg_caller_task=Fs;
  hook=KeyDevAdd(NULL,&RegCallerOut,0x20000000);
  ExePutS("I64 RCAddr(){I64 reg local=7;I64 *ptr=&local;return *ptr;}\n"
          "I64 RCDup(){I64 reg R15 a=7,reg R15 b=2;return a*10+b;}\n"
          "I64 RCByte(){U8 x=255;return ++x;}\n"
          "I64 RCUnused(){I64 spare;return 42;}\n"
          "extern I64 RCHeader(I64 arg);U0 RCHeader(){;}\n"
          "I64 RCMissing(){}\n"
          "U0 RCReturn(){return 1;}\n");
  RegCallerOuter(cc);
  KeyDevRem(hook);
  reg_caller_task=NULL;
  Option(OPTf_WARN_HEADER_MISMATCH,hdr);
  Option(OPTf_WARN_UNUSED_VAR,old);
  if (RegCallerMatch(opt,"Can't reg var\n $$LK,\"FL:")) bits|=1;
  if (RegCallerMatch(opt,"Reg in use\n $$LK,\"FL:")) bits|=2;
  if (RegCallerMatch(opt,"Using 64-bit reg var.\n $$LK,\"FL:")) bits|=4;
  if (RegCallerMatch("PrsFun PrsGlblVarLst PrsStmt &LexStmt2Bin","Unused var\n")) bits|=8;
  if (RegCallerMatch("UnusedExternWarning PrsFunJoin PrsFun PrsGlblVarLst",
      "Unused extern 'RCHeader'")) bits|=16;
  if (RegCallerMatch(join,"Fun Header return mismatch 'RCHeader'")) bits|=32;
  if (RegCallerMatch(join,"Fun header args mismatch 'RCHeader'")) bits|=64;
  if (RegCallerMatch("&LexWarn PrsFun PrsGlblVarLst PrsStmt",
      "Function should return val ")) bits|=128;
  if (RegCallerMatch("&LexWarn PrsStmt PrsStmt PrsFun",
      "Function should NOT return val ")) bits|=256;
  if (RegCallerMatch("&UnusedExternWarning &RegCallerDirect &RegCallerOuter &RegCallerProbe",
      "Unused extern '") && cc->warning_cnt==1) bits|=512;
  if (reg_caller_cnt==10) bits|=1024;
  if (StrMatch(",2\"$$ 'local' in 'RCAddr'",reg_caller_log) &&
      StrMatch(",3\"$$ 'b' in 'RCDup'",reg_caller_log) &&
      StrMatch(",4\"$$ 'x' in 'RCByte'",reg_caller_log) &&
      StrMatch(",5\"$$ 'spare' in 'RCUnused'",reg_caller_log)) bits|=2048;
  CmpCtrlDel(cc);
  "Reg requests %X DONE\n",bits;
}
RegCallerProbe;
