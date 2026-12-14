// Compare the keyboard-device callbacks used by ScanKey, GetKey and
// GetChar in Terry A. Davis's Kernel/SerialDev/Message.HC.
CTask *echo_owner;
I64 echo_keys,echo_strings,echo_ch,echo_sc;
U8 echo_buf[32];

Bool CharEchoKey(I64 ch,I64 sc)
{
  if (Fs!=echo_owner) return FALSE;
  echo_keys++;
  echo_ch=ch;
  echo_sc=sc;
  return TRUE;
}

Bool CharEchoString(U8 *st)
{
  if (Fs!=echo_owner) return FALSE;
  echo_strings++;
  *echo_buf=0;
  if (StrLen(st)<sizeof(echo_buf)) StrCpy(echo_buf,st);
  return TRUE;
}

U0 CharEchoProbe()
{
  I64 ch,sc,bits=0;
  CKeyDevEntry *hook;
  FlushMsgs;
  echo_owner=Fs;
  echo_keys=echo_strings=0;
  hook=KeyDevAdd(&CharEchoKey,&CharEchoString,0x20000000);
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'s',0x1F,0);
  if (ScanKey(&ch,&sc,TRUE) && ch=='s' && sc==0x1F &&
      echo_keys==1 && echo_ch==ch && echo_sc==sc && !echo_strings) bits|=1;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,0,SC_F1,0);
  if (!GetKey(&sc,TRUE) && sc==SC_F1 && echo_keys==2 &&
      !echo_ch && echo_sc==sc && !echo_strings) bits|=2;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,0,SC_F1,0);
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'x',0x2D,0);
  if (GetChar(&sc)=='x' && sc==0x2D) bits|=4;
  if (echo_keys==2 && echo_strings==1 &&
      !StrCmp(echo_buf,"$$PT$$x$$FG$$")) bits|=8;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'y',0x15,0);
  if (GetChar(&sc,FALSE)=='y' && sc==0x15 && echo_keys==2 &&
      echo_strings==1) bits|=16;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'z',0x2C,0);
  if (GetChar=='z' && echo_strings==2 && echo_keys==2 &&
      !StrCmp(echo_buf,"$$PT$$z$$FG$$")) bits|=32;
  KeyDevRem(hook);
  echo_owner=NULL;
  "Character echo %X %d %d DONE\n",bits,echo_keys,echo_strings;
}
CharEchoProbe;
