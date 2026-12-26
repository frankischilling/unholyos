// Compare the four callers printed by Terry A. Davis's StrPrint.HC::PrintErr.
CTask *read_call_owner;
U8 read_call_text[384];
I64 read_call_count;

Bool ReadCallText(U8 *s)
{
  if (Fs!=read_call_owner) return FALSE;
  if (StrMatch("ERROR:",s)) {
    read_call_count++;
    if (StrLen(s)<sizeof(read_call_text))
      StrCpy(read_call_text,s);
  }
  return TRUE;
}

Bool ReadCallMatch(U8 *callers,U8 *name="B:/CallMiss.HC")
{
  U8 *msg=MStrPrint("%s%sFile not found: \"%s\".\n",callers,
                    "$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ ",name);
  Bool match=!StrCmp(msg,read_call_text);
  Free(msg);
  *read_call_text=0;
  return match;
}

I64 ReadInner()
{
  I64 bits=0;
  U8 *name="B:/CallMiss.HC";
  Free(FileRead(name));
  if (ReadCallMatch("&FileRead &ReadInner &ReadParent &ReadOuter ")) bits|=1;
  DocDel(DocRead(name));
  if (ReadCallMatch("&FileRead &DocRead &ReadInner &ReadParent ")) bits|=2;
  DocType(,name);
  if (ReadCallMatch("&FileRead &DocRead &DocType &ReadInner ")) bits|=4;
  Type(name);
  if (ReadCallMatch("&FileRead &DocRead &DocType &Type ")) bits|=8;
  Free(DocLineRead(name,1));
  if (ReadCallMatch("&FileRead &DocRead &DocLineRead &ReadInner ")) bits|=16;
  ExePrint("#include \"B:/CallMiss.HC\"\n");
  if (ReadCallMatch("&FileRead LexDocRead &LexAttachDoc &Lex ")) bits|=32;
  ExePrint("asm { BINFILE \"B:/CallMiss\"; }\n");
  if (ReadCallMatch("&FileRead PrsBinFile PrsAsmBlk PrsStmt ",
        "B:/CallMiss.BIN")) bits|=64;
  DCDel(BMPRead(name));
  if (ReadCallMatch("&FileRead &BMPRead &ReadInner &ReadParent ")) bits|=512;
  try DocBMP(,name);
  catch {
    if (Fs->except_ch=='OutMem' &&
        ReadCallMatch("&FileRead &BMPRead &DocBMP &ReadInner ")) bits|=1024;
    Fs->catch_except=TRUE;
  }
  DCDel(GRRead("B:/CallMiss"));
  if (ReadCallMatch("&FileRead &GRRead &ReadInner &ReadParent ",
        "B:/CallMiss.GR.Z")) bits|=2048;
  try DocGR(,"B:/CallMiss");
  catch {
    if (Fs->except_ch=='OutMem' &&
        ReadCallMatch("&FileRead &GRRead &DocGR &ReadInner ",
              "B:/CallMiss.GR.Z")) bits|=4096;
    Fs->catch_except=TRUE;
  }
  try DocType(,"B:/CallMiss.GR.Z");
  catch {
    if (Fs->except_ch=='OutMem' &&
        ReadCallMatch("&FileRead &GRRead &DocGR &DocType ",
              "B:/CallMiss.GR.Z")) bits|=8192;
    Fs->catch_except=TRUE;
  }
  try Free(DC2Sprite(NULL));
  catch {
    if (Fs->except_ch=='OutMem') bits|=16384;
    Fs->catch_except=TRUE;
  }
  if (!GRScrnCaptureRead("B:/CallMiss") &&
      ReadCallMatch("&FileRead &GRRead &GRScrnCaptureRead &ReadInner ",
            "B:/CallMiss.GR.Z")) bits|=32768;
  Free(DocLineWrite(name,1,"Created"));
  if (ReadCallMatch("&FileRead &DocRead &DocLineWrite &ReadInner ")) bits|=128;
  return bits;
}

I64 ReadParent()
{
  I64 bits=ReadInner;
  if (read_call_count==14) bits|=256;
  return bits;
}

U0 ReadOuter()
{
  CKeyDevEntry *hook;
  Bool raw;
  I64 bits=0;
  if (Let2Drv('B')->bd->type!=BDT_RAM || FileFind("B:/CallMiss.HC")) throw('Drv');
  if (FileFind("B:/CallMiss.GR.Z") || FileFind("B:/CallMiss.BIN")) throw('File');
  raw=Raw(ON);
  read_call_owner=Fs;
  read_call_count=0;
  *read_call_text=0;
  hook=KeyDevAdd(NULL,&ReadCallText,0x20000000);
  try
    bits=ReadParent;
  catch
    Fs->catch_except=TRUE;
  KeyDevRem(hook);
  read_call_owner=NULL;
  Raw(raw);
  if (FileFind("B:/CallMiss.HC")) Del("B:/CallMiss.HC",,,FALSE);
  "Read callers %X DONE\n",bits;
}

ReadOuter;
