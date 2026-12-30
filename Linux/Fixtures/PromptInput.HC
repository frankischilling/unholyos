// Observe the entry points in Terry A. Davis's Kernel/SerialDev/Message.HC,
// Compiler/CMisc.HC, Compiler/Lex.HC and Adam/DolDoc/DocGet.HC.
extern U8 *CmdLinePmt();

CTask *pi_owner;
Bool pi_pass;
I64 pi_n,pi_ch[48],pi_sc[48],pi_flags[48];
U8 *pi_pc[48][8],*pi_reply,*pi_text[48];

Bool PiKey(I64 ch,I64 sc)
{
  I64 i,j;
  if (Fs!=pi_owner || pi_n>=48) return FALSE;
  j=pi_n++;
  pi_ch[j]=ch;
  pi_sc[j]=sc;
  for (i=0;i<8;i++) pi_pc[j][i]=Caller(i);
  return !pi_pass;
}

Bool PiString(U8 *st)
{
  I64 i,j;
  if (Fs!=pi_owner || pi_n>=48) return FALSE;
  j=pi_n++;
  pi_ch[j]=-1;
  pi_text[j]=StrNew(st);
  for (i=0;i<8;i++) pi_pc[j][i]=Caller(i);
  return !pi_pass;
}

U8 *PiReply(I64 flags)
{
  I64 i,j;
  if (Fs==pi_owner && pi_n<48) {
    j=pi_n++;
    pi_ch[j]=-2;
    pi_sc[j]=flags;
    pi_flags[j]=Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT);
    for (i=0;i<8;i++) pi_pc[j][i]=Caller(i);
  }
  return StrNew(pi_reply);
}

Bool PiTrail(I64 j,I64 ch,I64 sc,U8 *path,Bool pmt=FALSE)
{
  CHash *h;
  I64 i=0,off;
  U8 line[128],name[32];
  if (j>=pi_n || pi_ch[j]!=ch) return FALSE;
  if (ch!=-1 && pi_sc[j]!=sc) return FALSE;
  if (ch==-2 && pi_flags[j]!=pmt) return FALSE;
  StrCpy(line,path);
  if (pi_pass)
    CatPrint(line," PiReadLines");
  else
    CatPrint(line," PromptInput");
  while (*line) {
    if (i>=8) return FALSE;
    StrFirstRem(line," ",name);
    h=FunSegFind(pi_pc[j][i++],&off);
    if (!h || off<=0 || !h->str || StrCmp(h->str,name)) return FALSE;
  }
  return TRUE;
}

I64 PiCallers()
{
  I64 i,bits=0;
  U8 *s="q\x08W\n";
  if (PiTrail(0,'s',0x1F,"PiKey PutKey ScanKey") &&
      PiTrail(1,0,SC_F1,"PiKey PutKey GetKey") &&
      PiTrail(2,-1,0,"PiString PutS Print GetChar") &&
      !StrCmp(pi_text[2],"$$PT$$x$$FG$$")) bits|=1;
  if (PiTrail(3,-1,0,"PiString PutS Print GetStr") &&
      !StrCmp(pi_text[3],"Test DEF") &&
      PiTrail(4,-2,5,"PiReply GetStr") &&
      PiTrail(5,-2,0,"PiReply GetStr GetS")) bits|=2;
  for (i=0;i<4;i++)
    if (!PiTrail(i+6,s[i],0,"PiKey PutKey PutChars GetS")) break;
  if (i==4) bits|=4;
  if (PiTrail(10,-1,0,"PiString PutS Print CmdLinePmt") &&
      StrMatch("ans=0x0000002A=42",pi_text[10]) &&
      PiTrail(11,-1,0,"PiString PutS Print CmdLinePmt") &&
      PiTrail(12,'>',0,"PiKey PutKey PutChars CmdLinePmt") &&
      PiTrail(13,-2,GSF_SHIFT_ESC_EXIT,"PiReply GetStr CmdLinePmt",TRUE)) bits|=8;
  if (PiTrail(14,-1,0,"PiString PutS Print CmdLinePmt LexGetChar") &&
      PiTrail(15,'>',0,"PiKey PutKey PutChars CmdLinePmt LexGetChar") &&
      PiTrail(16,-2,GSF_SHIFT_ESC_EXIT,"PiReply GetStr CmdLinePmt LexGetChar",TRUE))
    bits|=16;
  if (PiTrail(17,-1,0,"PiString PutS Print CmdLinePmt LexGetChar Lex") &&
      PiTrail(18,'>',0,"PiKey PutKey PutChars CmdLinePmt LexGetChar Lex") &&
      PiTrail(19,-2,GSF_SHIFT_ESC_EXIT,"PiReply GetStr CmdLinePmt LexGetChar Lex",TRUE))
    bits|=32;
  if (PiTrail(20,-1,0,"PiString PutS Print GetI64") &&
      PiTrail(21,-2,0,"PiReply GetStr GetI64") && !StrCmp(pi_text[20],"42") &&
      PiTrail(22,-1,0,"PiString PutS Print GetF64") &&
      PiTrail(23,-2,0,"PiReply GetStr GetF64") && StrMatch("42",pi_text[22]) &&
      PiTrail(24,-1,0,"PiString PutS Print GetDate") &&
      PiTrail(25,-2,0,"PiReply GetStr GetDate") && !StrCmp(pi_text[24],"42 42"))
    bits|=64;
  if (PiTrail(26,-1,0,"PiString PutS Print CmdLinePmt LexGetChar") &&
      PiTrail(27,'>',0,"PiKey PutKey PutChars CmdLinePmt LexGetChar") &&
      PiTrail(28,-2,GSF_SHIFT_ESC_EXIT,"PiReply GetStr CmdLinePmt LexGetChar",TRUE))
    bits|=128;
  return bits;
}

Bool PiReadLines(I64 k)
{
  CDoc *saved=DocPut,*doc=DocNew;
  CKeyDevEntry *hook;
  Bool raw=Raw(FALSE),ok=TRUE,locked;
  I64 i,flags=0,sc,sp=GetRSP;
  I64 scans[6];
  U8 *s,*keys,*expected;
  Fs->put_doc=doc;
  pi_n=0;
  pi_owner=Fs;
  pi_pass=TRUE;
  hook=KeyDevAdd(&PiKey,&PiString,0x20000000);
  if (k>=4) DocLock(doc);
  switch (k) {
    case 0: case 4:
      keys="aB\n";
      expected="aB";
      break;
    case 1: case 5:
      flags=GSF_WITH_NEW_LINE;
      keys="q\n\nz\x1B";
      expected="q\n\nz";
      break;
    case 2: case 6:
      keys="\x1C";
      expected="";
      break;
    case 3:
      keys="k\nm\n";
      expected="m";
      break;
  }
  for (i=0;keys[i];i++) {
    sc=0;
    if (keys[i]==CH_ESC) sc=SC_ESC;
    if (keys[i]==CH_SHIFT_ESC) sc=SC_ESC|SCF_SHIFT;
    if (k==3 && i==1) sc=SCF_CTRL|SCF_SHIFT;
    scans[i]=sc;
    Msg(MSG_KEY_DOWN,keys[i],sc);
  }
  s=GetStr(,,flags);
  locked=doc->owning_task==Fs;
  KeyDevRem(hook);
  pi_owner=NULL;
  DocUnlock(doc);
  Fs->put_doc=saved;
  Raw(raw);
  if (locked!=(k==6) || StrCmp(s,expected) || pi_n!=i+2) ok=FALSE;
  if (!PiTrail(0,-1,0,"PiString PutS Print DocGetStr2 GetStr") ||
      StrCmp(pi_text[0],"$PT$") ||
      !PiTrail(i+1,-1,0,"PiString PutS Print DocGetStr2 GetStr") ||
      StrCmp(pi_text[i+1],"$PT$$FG$$BG$")) ok=FALSE;
  for (i=0;keys[i];i++) {
    if (!PiTrail(i+1,keys[i],scans[i],"PiKey PutKey GetKey DocGetKey DocGetStr2 GetStr"))
      ok=FALSE;
  }
  for (i=0;i<pi_n;i++)
    if (pi_ch[i]==-1) Free(pi_text[i]);
  pi_pass=FALSE;
  Free(s);
  DocDel(doc);
  return ok && sp==GetRSP;
}

U0 PromptInput()
{
  I64 i,sc,ch,bits=0,lines=0,callers,stack=GetRSP,cb=fp_getstr2,saved=Fs->answer;
  Bool raw=Raw(OFF),new_ans=Fs->new_answer;
  I64 type=Fs->answer_type;
  CKeyDevEntry *hook;
  CCmpCtrl *cc;
  U8 buf[6],*s;
  FlushMsgs;
  pi_owner=Fs;
  pi_pass=FALSE;
  pi_n=0;
  hook=KeyDevAdd(&PiKey,&PiString,0x20000000);
  fp_getstr2=&PiReply;
  Msg(MSG_KEY_DOWN,'s',0x1F);
  if (ScanKey(&ch,&sc,TRUE) && ch=='s' && sc==0x1F) bits|=1;
  Msg(MSG_KEY_DOWN,0,SC_F1);
  if (!GetKey(&sc,TRUE) && sc==SC_F1) bits|=2;
  Msg(MSG_KEY_DOWN,0,SC_F1);
  Msg(MSG_KEY_DOWN,'x',0x2D);
  if (GetChar(&sc)=='x' && sc==0x2D) bits|=4;
  pi_reply="";
  s=GetStr("Test %s","DEF",5);
  if (!StrCmp(s,"DEF")) bits|=8;
  Free(s);
  pi_reply="123456789";
  if (GetS(buf,6)==5 && !StrCmp(buf,"12345")) bits|=16;
  Msg(MSG_KEY_DOWN,CH_BACKSPACE,0x0E);
  Msg(MSG_KEY_DOWN,'q',0x10);
  Msg(MSG_KEY_DOWN,CH_BACKSPACE,0x0E);
  Msg(MSG_KEY_DOWN,'W',0x11);
  Msg(MSG_KEY_DOWN,'z',0x2C);
  Msg(MSG_KEY_DOWN,'\n',0x1C);
  if (GetS(buf,2,FALSE)==1 && !StrCmp(buf,"W")) bits|=32;
  pi_reply="42;  \t";
  Fs->new_answer=TRUE;
  Fs->answer_type=RT_I64;
  Fs->answer=42;
  s=CmdLinePmt;
  if (!StrCmp(s,"42;;\n") && !Fs->new_answer &&
      !Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT)) bits|=64;
  Free(s);
  pi_reply="?";
  cc=CmpCtrlNew(NULL,CCF_PMT|CCF_QUESTION_HELP);
  if (LexGetChar(cc)=='H' && cc->pmt_line==1 &&
      !StrCmp(cc->cur_buf_ptr,"elp;;\n")) bits|=128;
  CmpCtrlDel(cc);
  cc=CmpCtrlNew(NULL,CCF_PMT|CCF_QUESTION_HELP);
  if (Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"Help")) bits|=256;
  CmpCtrlDel(cc);
  pi_reply="";
  if (GetI64("%d",42)==42) bits|=512;
  if (GetF64("%g",42.0)==42.0) bits|=1024;
  if (GetDate("%d %d",42)==42) bits|=2048;
  pi_reply="\nX";
  cc=CmpCtrlNew(NULL,CCF_PMT|CCF_QUESTION_HELP);
  if (LexGetChar(cc)=='\n' && cc->pmt_line==1 && LexGetChar(cc)=='X')
    bits|=4096;
  CmpCtrlDel(cc);
  fp_getstr2=cb;
  KeyDevRem(hook);
  pi_owner=NULL;
  Fs->answer=saved;
  Fs->new_answer=new_ans;
  Fs->answer_type=type;
  Raw(raw);
  if (GetRSP==stack && pi_n==29) bits|=8192;
  callers=PiCallers;
  for (i=0;i<pi_n;i++)
    if (pi_ch[i]==-1) Free(pi_text[i]);
  for (i=0;i<7;i++)
    if (PiReadLines(i)) Bts(&lines,i);
  "Prompt input %X %X %X DONE\n",bits,callers,lines;
}

PromptInput;
