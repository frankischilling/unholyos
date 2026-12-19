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

// Forward Ctrl-Alt-D only when the IRQ interrupted the DbgDemo loop.
U8 *dbg_entry;
CTask *dbg_owner=Fs;
I64 dbg_hit=0;
U0 (*dbg_key)(I64)=keydev.fp_ctrl_alt_cbs[3];

U0 DbgDemoKey(I64 sc)
{
  U8 *ip=*keydev.ctrl_alt_ret_addr;
  if (Fs==dbg_owner && dbg_entry<=ip && ip<dbg_entry+256) {
    dbg_key(sc);
    dbg_hit=*ip==0xCC;
  }
}

U0 DbgDemoArm(U8 *entry)
{
  dbg_entry=entry;
  keydev.fp_ctrl_alt_cbs[3]=&DbgDemoKey;
  "DBGDMCODE %X %X %X\n",dbg_entry,&text.raw_flags,&dbg_hit;
}

I64 dbg_install_attempts,dbg_mouse_ready;

U0 DbgMouseReady(I64)
{
  while (!IsDbgMode || IsSingleUser) Yield;
  dbg_mouse_ready=1;
  ms_hard.install_attempts=dbg_install_attempts;
}

U0 DbgMouseArm()
{
  dbg_install_attempts=ms_hard.install_attempts;
  dbg_mouse_ready=0;
  "DBGENTRY %X %X %X\n",&dbg_mouse_ready,&ms_hard.install_attempts,sys_semas;
}
