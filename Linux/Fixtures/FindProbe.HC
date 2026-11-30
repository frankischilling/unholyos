Bool FindBytes(U8 *filename,U8 *expected)
{
  I64 size;
  U8 *data=FileRead(filename,&size);
  Bool okay=data && size==StrLen(expected) && !MemCmp(data,expected,size);
  Free(data);
  return okay;
}

U0 FindProbe()
{
  U8 *root="B:/FindProbe/A.TXT",*sub="B:/FindProbe/Sub/A.TXT.Z",
     *skip="B:/FindProbe/Sub/A.BIN",*mask="B:/FindProbe/*";
  U8 *text="Needle preNeedle NeedlePost needle\nABAba\n",
     *nested="Needle needle\n";
  Bool old_silent;
  I64 bits=0;
  if (DirMk("B:/FindProbe") && DirMk("B:/FindProbe/Sub") &&
      FileWrite(root,text,StrLen(text)) && FileWrite(sub,nested,StrLen(nested)) &&
      FileWrite(skip,nested,StrLen(nested))) {
    old_silent=Silent(TRUE);
    if (Find("needle",mask)==6 && FileOcc("needle",mask)==4)
      bits|=1;
    if (Find("needle",root,"+lb")==3 && Find("needle",root,"+la")==3 &&
        Find("Needle",root,"-i+l")==1)
      bits|=2;
    if (Find("aba",root)==2)
      bits|=4;
    if (Find("needle",mask,"-r+a+l","LONG")==2 &&
        FindBytes(root,"LONG preNeedle NeedlePost LONG\nABAba\n") &&
        FindBytes(sub,nested))
      bits|=8;
    if (Find("needle",mask,"+a+l","")==2 && FindBytes(sub," \n") &&
        FindBytes(skip,nested))
      bits|=16;
    try {
      Find("needle",mask,"+p");
    } catch {
      if (Fs->except_ch=='FUF')
        bits|=32;
      Fs->catch_except=TRUE;
    }
    Silent(FALSE);
    if (FileOcc("LONG",root)==2 && !IsSilent)
      bits|=64;
    Silent(old_silent);
  }
  "File find checks %X\n",bits;
}

FindProbe;
