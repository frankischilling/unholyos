// Scan tables and first matches from Terry A. Davis's Kernel/SerialDev/Keyboard.HC.
U0 KeyTablesProbe()
{
  U8 *n=NORMAL_KEY_SCAN_DECODE_TABLE,*s=SHIFT_KEY_SCAN_DECODE_TABLE,
     *c=CTRL_KEY_SCAN_DECODE_TABLE,*map=scan_code_map,*num=num_lock_map;
  I64 i,bits=0;
  U64 h=1;
  U8 old=n[2],old_shift=s[79],old_ctrl=c[0];
  if (s==n+80 && c==s+80)
    bits|=1;
  for (i=0;i<80;i++) {
    h=h*131+n[i];
    h=h*131+s[i];
    h=h*131+c[i];
    if (ScanCode2Char(i)!=n[i] || ScanCode2Char(i|SCF_SHIFT)!=s[i] ||
          ScanCode2Char(i|SCF_CTRL)!=c[i])
      break;
  }
  if (i==80)
    bits|=2;
  for (i=0;i<256;i++) {
    h=h*131+map[i];
    h=h*131+num[i];
  }
  if (map[0x36]==SC_SHIFT && !num[0x36] && num[SC_HOME]==8 &&
        map[0x9C]==SC_ENTER && num[0x9C]==SC_ENTER &&
        !map[0xDB] && !num[0xDB] && map[0xDC]==SC_GUI && num[0xDC]==SC_GUI)
    bits|=4;
  n[2]='a';
  if (ScanCode2Char(2)=='a' && Char2ScanCode('a')==2 && Char2ScanCode('1')==(SCF_CTRL|2))
    bits|=8;
  n[2]=old;
  if (Char2ScanCode('1')==2 && Char2ScanCode('a')==0x1E)
    bits|=16;
  s[79]=0xFE;
  c[0]=0xFE;
  if (Char2ScanCode(0xFE)==(SCF_SHIFT|79) &&
        Char2ScanCode(0xFE,SCF_CTRL)==SCF_CTRL &&
        ScanCode2Char(79|SCF_SHIFT)==0xFE && ScanCode2Char(SCF_CTRL)==0xFE)
    bits|=32;
  s[79]=old_shift;
  if (Char2ScanCode(0xFE)==SCF_CTRL && !Char2ScanCode(0x1FE))
    bits|=64;
  c[0]=old_ctrl;
  "Key tables %X %X DONE\n",bits,h;
}

KeyTablesProbe;
