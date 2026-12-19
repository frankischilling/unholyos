// Terry A. Davis's Kernel/SerialDev/Keyboard.HC. Use private input queues.
U0 ScanBuildProbe()
{
  CKbdStateGlbls saved;
  CFifoU8 *raw=FifoU8New(8);
  CFifoI64 *q=FifoI64New(8);
  U8 last=0,*stk=GetRSP;
  I64 flags=GetRFlags,pending,sc=0,msg,bits=0,mask=SCF_NEW_KEY;
  U64 *font=text.font,*aux=text.aux_font;
  U0 (*build)(U8,Bool,U8 *,I64 *),(*handle)();
  build=&KbdBuildSC;
  handle=&KbdHndlr;
  mask|=mask<<32;
  CLI
  MemCpy(&saved,&kbd,sizeof(saved));
  pending=sys_ctrl_alt_flags[0];
  sys_ctrl_alt_flags[0]=0;
  (*build)(SC_CTRL,TRUE,&last,&sc);
  (*build)(SC_ALT,TRUE,&last,&sc);
  if (last==SC_ALT && sc&SCF_CTRL && sc&SCF_ALT && sc&mask==mask) bits|=1;
  (*build)(SC_TAB,TRUE,&last,&sc);
  if (!(sc&mask) && kbd.last_down_scan_code==sc &&
      sys_ctrl_alt_flags[0]==1<<CTRL_ALT_TAB) bits|=2;
  sys_ctrl_alt_flags[0]=0;
  (*build)(SC_TAB,FALSE,&last,&sc);
  if (!(sc&mask) && !sys_ctrl_alt_flags[0]) bits|=4;
  (*build)(0x21,FALSE,&last,&sc);
  if (text.font==aux && text.aux_font==font && !(sc&mask)) bits|=8;
  text.font=font;
  text.aux_font=aux;
  sys_ctrl_alt_flags[0]=pending;
  sc=0;
  (*build)(0xE0,FALSE,&last,&sc);
  (*build)(0x48,FALSE,&last,&sc);
  if (last==0x48 && sc.u8[0]==SC_CURSOR_UP && sc.u8[4]==0xC8) bits|=16;
  kbd.fifo2=raw;
  kbd.scan_code_fifo=q;
  kbd.scan_code=kbd.cnt=0;
  FifoU8Ins(raw,0x36);
  (*handle)();
  if (FifoI64Rem(q,&msg) && msg==kbd.scan_code && !(msg&mask) &&
      msg.u8[0]==SC_SHIFT && msg.u8[4]==0x36 && Bt(kbd.down_bitmap,SC_SHIFT) &&
      Bt(kbd.down_bitmap2,0x36) && kbd.new_key_timestamp==kbd.timestamp) bits|=32;
  FifoU8Ins(raw,0xB6);
  (*handle)();
  if (FifoI64Rem(q,&msg) && msg&SCF_KEY_UP && !(msg&SCF_SHIFT) &&
      !Bt(kbd.down_bitmap,SC_SHIFT) && !Bt(kbd.down_bitmap2,0x36)) bits|=64;
  FifoU8Ins(raw,0xE0);
  FifoU8Ins(raw,0x48);
  (*handle)();
  if (kbd.cnt==3 && !FifoU8Cnt(raw) && FifoI64Rem(q,&msg) &&
      msg==kbd.last_down_scan_code && msg.u8[0]==SC_CURSOR_UP &&
      msg.u8[4]==0xC8 && GetRSP==stk && !(GetRFlags&0x200)) bits|=128;
  MemCpy(&kbd,&saved,sizeof(saved));
  SetRFlags(flags);
  FifoU8Del(raw);
  FifoI64Del(q);
  "Scan build %X DONE\n",bits;
}

ScanBuildProbe;
