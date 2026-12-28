// Follow the output calls in Terry A. Davis's Compiler/CExcept.HC
// and Kernel/StrPrint.HC through separate key and string callbacks.
CTask *diag_owner;
I64 diag_keys,diag_puts;
U8 diag_key[64],diag_msg[512],diag_warn[512],diag_error[512];

Bool DiagKey(I64 ch,I64 sc)
{
  if (Fs!=diag_owner) return FALSE;
  if (!sc && diag_keys<63) {
    diag_key[diag_keys++]=ch;
    diag_key[diag_keys]=0;
  }
  return TRUE;
}

Bool DiagString(U8 *s)
{
  if (Fs!=diag_owner) return FALSE;
  diag_puts++;
  if (StrLen(s)<sizeof(diag_msg)) {
    StrCpy(diag_msg,s);
    if (StrMatch("ERROR:",s)) StrCpy(diag_error,s);
    if (StrMatch("WARNING:",s)) StrCpy(diag_warn,s);
  }
  return TRUE;
}

U0 DiagRound(CCmpCtrl *cc)
{
  LexWarn(cc,"Check 100%% ");
}

U0 DiagFail(CCmpCtrl *cc)
{
  LexExcept(cc,"Stop 100%% ");
}

Bool DiagFrame(U8 *pc,U8 *entry)
{
  I64 offset;
  return FunSegFind(pc,&offset) && offset>0 && pc-offset==entry;
}

extern U0 UndefinedExtern();
extern U0 DiagUnresolved(I64 a,I64 b);

U0 DiagMiss(Bool direct)
{
  if (direct)
    UndefinedExtern;
  else
    DiagUnresolved(6,7);
}

Bool DiagMissing(Bool direct)
{
  Bool okay=FALSE;
  try {
    DiagMiss(direct);
  } catch {
    Fs->catch_except=TRUE;
    okay=Fs->except_ch=='UndefExt' &&
         DiagFrame(Fs->except_callers[0],&UndefinedExtern) &&
         DiagFrame(Fs->except_callers[1],&DiagMiss) &&
         DiagFrame(Fs->except_callers[2],&DiagMissing);
  }
  return okay;
}

U0 DiagOutputProbe()
{
  I64 bits=0;
  Bool raw=Raw(ON);
  U8 *src="42 + 7\r\nnext";
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF,"Diag.HC");
  CKeyDevEntry *hook;
  Lex(cc);
  diag_owner=Fs;
  diag_keys=diag_puts=0;
  *diag_warn=*diag_key=*diag_msg=0;
  hook=KeyDevAdd(&DiagKey,&DiagString,0x20000000);
  LexPutLine(cc,src);
  if (!StrCmp(diag_key,"42 + 7\n") && !diag_puts) bits|=1;
  diag_keys=diag_puts=0;
  LexPutToken(cc);
  if (!StrCmp(diag_key,"\"") && diag_puts==2 &&
      !StrCmp(diag_msg,"\" ")) bits|=2;
  Lex(cc);
  diag_keys=diag_puts=0;
  LexPutToken(cc);
  if (!StrCmp(diag_key,"\"+") && diag_puts==1) bits|=4;
  diag_keys=diag_puts=0;
  PrintErr("Test %X\n",42);
  if (!diag_keys && diag_puts==1 &&
      StrMatch("$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ Test 2A\n",diag_msg)) bits|=8;
  diag_keys=diag_puts=0;
  PrintWarn("Test %s\n","ok");
  if (!diag_keys && diag_puts==1 &&
      StrMatch("$$RED$$$$BK,1$$WARNING:$$FG$$$$BK,0$$ Test ok\n",diag_msg)) bits|=16;
  diag_keys=diag_puts=0;
  *diag_warn=0;
  DiagRound(cc);
  if (cc->warning_cnt==1 && !StrCmp(diag_key,"\"+42 + 7\n")) bits|=32;
  if (StrMatch("WARNING:$$FG$$$$BK,0$$ Check 100% ",diag_warn)) bits|=64;
  if (StrMatch("LexWarn",diag_warn) && StrMatch("DiagRound",diag_warn) &&
      StrMatch("DiagOutputProbe",diag_warn)) bits|=128;
  diag_keys=diag_puts=0;
  try {
    Define("ST_DIAG_MISSING");
  } catch {
    if (Fs->except_ch=='UndefDef' && !diag_keys && diag_puts==1 &&
        !StrCmp(diag_msg,"$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ Undefined Define: 'ST_DIAG_MISSING'.\n"))
      bits|=256;
    Fs->catch_except=TRUE;
  }
  diag_keys=diag_puts=0;
  *diag_error=0;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'a',0,0);
  try {
    DiagFail(cc);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1 &&
        !StrCmp(diag_key,"\"+42 + 7\n")) bits|=512;
    if (StrMatch("DiagFail",diag_error) && StrMatch("DiagOutputProbe",diag_error) &&
        StrMatch("ERROR:$$FG$$$$BK,0$$ Stop 100% ",diag_error)) bits|=1024;
    if (!ScanMsg(,,1<<MSG_KEY_DOWN)) bits|=2048;
    if (DiagFrame(Fs->except_callers[0],&LexExcept)) bits|=4096;
    if (DiagFrame(Fs->except_callers[1],&DiagFail)) bits|=8192;
    if (DiagFrame(Fs->except_callers[2],&DiagOutputProbe)) bits|=16384;
    Fs->catch_except=TRUE;
  }
  if (DiagMissing(TRUE)) bits|=32768;
  if (DiagMissing(FALSE)) bits|=65536;
  KeyDevRem(hook);
  diag_owner=NULL;
  Raw(raw);
  CmpCtrlDel(cc);
  "Diagnostic output %X DONE\n",bits;
}
DiagOutputProbe;
