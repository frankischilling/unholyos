// Character and scan code definitions from Terry A. Davis's Kernel/KernelA.HH.
U8 doc_scan_codes[30]={SC_BACKSPACE,SC_CAPS,SC_NUM,SC_SCROLL,SC_CURSOR_UP,
        SC_CURSOR_DOWN,SC_CURSOR_LEFT,SC_CURSOR_RIGHT,SC_PAGE_UP,SC_PAGE_DOWN,
        SC_HOME,SC_END,SC_INS,SC_DELETE,SC_F1,SC_F2,SC_F3,SC_F4,SC_F5,SC_F6,
        SC_F7,SC_F8,SC_F9,SC_F10,SC_F11,SC_F12,SC_GUI,SC_PRTSCRN1,SC_PRTSCRN2,0};

Bool DocScanNames()
{
  I64 i;
  U8 *codes=doc_scan_codes;
  U8 *names="BACKSPACE\0CAPS\0NUM\0SCROLL\0UP\0DOWN\0LEFT\0RIGHT\0"
            "PAGE_UP\0PAGE_DOWN\0HOME\0END\0INS\0DELETE\0"
            "F1\0F2\0F3\0F4\0F5\0F6\0F7\0F8\0F9\0F10\0F11\0F12\0"
            "WINDOWS\0PRTSCRN1\0PRTSCRN2\0";
  U8 *s,*t;
  Bool ok=TRUE;
  for (i=0;i<sizeof(doc_scan_codes);i++) {
    s=ScanCode2KeyName(codes[i]);
    if (StrCmp(s,names))
      ok=FALSE;
    Free(s);
    s=ScanCode2KeyName(codes[i]|SCF_CTRL|SCF_ALT|SCF_SHIFT|SCF_NO_SHIFT);
    t=MStrPrint("CTRL ALT SHIFT       %s",names);
    if (StrCmp(s,t))
      ok=FALSE;
    Free(s);
    Free(t);
    names+=StrLen(names)+1;
  }
  return ok;
}

U0 DocScanCodeProbe()
{
  I64 checks=0,sc=SCF_E0_PREFIX|SCF_NEW_KEY|SCF_DELETE|SC_DELETE;
  if (SC_ENTER==0x1C && SC_PAUSE==0x61 && SC_PRTSCRN2==0xB7 &&
        SC_F8==0x42 && SC_F9==0x43 && SC_F11==0x57 && SC_F12==0x58)
    checks|=1;
  if (Bt(&sc,SCf_DELETE) && Bt(&sc,SCf_E0_PREFIX) && Btr(&sc,SCf_NEW_KEY) &&
        sc==0x400D3 && SCF_INS==0x80000)
    checks|=2;
  if (SCF_KEY_DESC==0x80000000 && SCF_NO_SHIFT==0x40000000 &&
        SCf_SHIFT==9 && SCf_CTRL==10 && SCf_ALT==11)
    checks|=4;
  if (!StrCmp(Define("CH_SPACE"),"0x20") &&
        !StrCmp(Define("SCF_CTRL"),"(1<<SCf_CTRL)") &&
        !StrCmp(Define("SC_ENTER"),"0x1C"))
    checks|=8;
  if (CH_CTRLJ=='\n' && CH_CTRLI=='\t' && CH_SPACE==' ' &&
        CH_CTRLE==CH_CURSOR && CH_CTRLH==CH_BACKSPACE)
    checks|=16;
  if (DocScanNames)
    checks|=32;
  "Scan codes %X DONE\n",checks;
}

DocScanCodeProbe;
