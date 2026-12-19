// CLine is local to Terry A. Davis's Kernel/EdLite.HC.
class CProbeLine
{
  CProbeLine *next,*last;
  U8 *line;
};

U0 DebugInputProbe()
{
  CProbeLine head,line;
  U0 (*update)(CProbeLine *,CProbeLine *,I64,I64),(*help)();
  U8 *(*read)(I64),*s,*stk=GetRSP;
  I64 bits=0,col=text.raw_col,flags=text.raw_flags;
  Bool raw=Raw(ON);
  update=&EdLiteUpdate;
  help=&DbgHelp;
  read=&SysGetStr2;
  PostMsg(Fs,MSG_KEY_DOWN,'a',0);
  PostMsg(Fs,MSG_KEY_DOWN,'x',0);
  PostMsg(Fs,MSG_KEY_DOWN,CH_BACKSPACE,0);
  PostMsg(Fs,MSG_KEY_DOWN,'b',0);
  PostMsg(Fs,MSG_KEY_DOWN,'\n',0);
  s=(*read)(-1);
  if (s && !StrCmp(s,"ab")) bits|=1;
  Free(s);
  PostMsg(Fs,MSG_KEY_DOWN,'\n',0);
  s=(*read)(0);
  if (s && !*s) bits|=2;
  Free(s);
  head.next=head.last=&line;
  line.next=line.last=&head;
  line.line="a\tbc";
  (*update)(&head,&line,2,0);
  // char_bmp_displayable excludes 0x7F, so the cursor stays at the tab stop.
  if (text.raw_col==8) bits|=4;
  (*update)(&head,&line,3,8);
  if (text.raw_col==1) bits|=8;
  text.raw_col=0;
  (*help)();
  if (text.raw_col==34*text.cols) bits|=16;
  text.raw_col=col;
  text.raw_flags=flags;
  Raw(raw);
  if (GetRSP==stk && IsRaw==raw) bits|=32;
  "Debug input %X DONE\n",bits;
}

DebugInputProbe;
