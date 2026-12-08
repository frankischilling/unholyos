#assert FUf_DIFF==1
#assert FUF_DIFF==(1<<FUf_DIFF)

U8 *diff_a="B:/DIFFA/Test.HC",*diff_b="B:/DIFFB/Test.HC",
   *diff_old="Anchor\nold one\nMiddle\nold two\nEnd\n",
   *diff_new="Anchor\nnew one\nMiddle\nnew two\nExtra\nEnd\n";
I64 diff_flags;
Bool diff_res;

U0 FileDiffWrite()
{
  FileWrite(diff_a,diff_old,StrLen(diff_old),Str2Date("01/01/2024"));
}

Bool FileDiffBytes(U8 *name,U8 *expected)
{
  I64 size=0;
  U8 *data=FileRead(name,&size);
  Bool okay=data && size==StrLen(expected) && !MemCmp(data,expected,size);
  Free(data);
  return okay;
}

U0 FileDiffSetup()
{
  CBlkDev *ram;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  DirMk("B:/DIFFA");
  DirMk("B:/DIFFB");
  FileDiffWrite;
  FileWrite(diff_b,diff_new,StrLen(diff_new),Str2Date("01/01/2025"));
  FileWrite("B:/DIFFB/Only.HC","abc\n",4,Str2Date("01/01/2024"));
  diff_flags=DF_MODIFIED;
  diff_res=Diff(diff_a,diff_a,&diff_flags);
  "Diff setup %d\n",FileDiffBytes(diff_a,diff_old) &&
      FileDiffBytes(diff_b,diff_new) && !diff_res && !diff_flags;
}

U0 FileDiffRun()
{
  diff_res=Diff(diff_a,diff_b,&diff_flags);
  "Diff result %d %X %d %d\n",diff_res,diff_flags,
      FileDiffBytes(diff_a,diff_old),FileDiffBytes(diff_a,diff_new);
}

U0 FileDiffMerge()
{
  Merge("B:/DIFFA/*","B:/DIFFB/*","+d");
  "Merge result %d %d\n",FileDiffBytes(diff_a,diff_new),
      FileDiffBytes(diff_b,diff_new);
}

U0 FileDiffReports()
{
  "New files\n";
  NewFiles("B:/DIFFB/*",Str2Date("01/01/2024"));
  "Zip report\n";
  ZipRep("B:/DIFFB/*");
  "Reports done\n";
}

U0 FileDiffBins()
{
  U8 buf[20];
  I64 flags=0;
  Bool same,different;
  MemSet(buf,0,sizeof(buf));
  buf[0]='A';
  buf[1]=10;
  buf[3]=1;
  buf[11]=1;
  buf[15]=1;
  buf[19]=42;
  FileWrite("B:/DIFFA/Bin.DD",buf,sizeof(buf));
  buf[19]=43;
  FileWrite("B:/DIFFB/Bin.DD",buf,sizeof(buf));
  same=!Diff("B:/DIFFA/Bin.DD","B:/DIFFA/Bin.DD");
  different=Diff("B:/DIFFA/Bin.DD","B:/DIFFB/Bin.DD",&flags);
  "Binary result %d %d %X\n",same,different,flags;
}

FileDiffSetup;
