// Terry A. Davis's Adam/Opt/Utils/FileBMP.HC, GR2BMPLst.
// TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c
U0 BMPMaskProbe()
{
  Bool old=Silent;
  I64 err=0;
  try {
    GR2BMPLst("?:/Bad/*");
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Silent(old);
  "BMP mask %X DONE\n",err;
}
BMPMaskProbe;
