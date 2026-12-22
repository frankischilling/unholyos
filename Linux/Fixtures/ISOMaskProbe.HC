// Exercise the FilesFind call in Terry A. Davis's Adam/Opt/Boot/DskISO9660.HC.
I64 ISOMaskProbe()
{
  I64 bits=0;
  U8 *dst="B:/Preserve.ISO",*buf;
  I64 size;
  Bool quiet;
  if (!FileWrite(dst,"saved",5)) return 0;
  quiet=Silent;
  try
    ISO9660ISO(dst,"?:/Bad/*");
  catch {
    if (Fs->except_ch=='Drv') bits|=1;
    Fs->catch_except=TRUE;
  }
  try
    ISO9660ISO(dst,"?:/Bad/*","+p");
  catch {
    if (Fs->except_ch=='FUF') bits|=2;
    Fs->catch_except=TRUE;
  }
  Silent(quiet);
  buf=FileRead(dst,&size);
  if (buf && size==5 && !MemCmp(buf,"saved",5)) bits|=4;
  Free(buf);
  return bits;
}

"ISO masks %X DONE\n",ISOMaskProbe;
