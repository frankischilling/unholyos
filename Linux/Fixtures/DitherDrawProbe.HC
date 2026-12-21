// MakeAdam loads SpriteMesh.HC before DocGr.HC. Both define DrawIt.
U0 DitherDrawProbe()
{
  CHashFun *picker=HashFind("DrawIt",Fs->hash_table,HTT_FUN),
           *mesh=HashFind("DrawIt",Fs->hash_table,HTT_FUN,2);
  CDC *dc;
  I64 mask=0;
  if (picker && mesh && picker->exe_addr!=mesh->exe_addr &&
      StrMatch("DocGr.HC",picker->src_link) && StrMatch("SpriteMesh.HC",mesh->src_link))
    mask|=1;
  if (mask && picker->exe_addr==&DrawIt) {
    mask|=2;
    dc=DCNew(170,180);
    DCFill(dc,WHITE);
    FramePtrAdd("DitherFrame",4);
    DrawIt(Fs,dc);
    FramePtrDel("DitherFrame");
    if (GrPeek(dc,0,3)==WHITE && GrPeek(dc,0,4)==BLACK && GrPeek(dc,10,14)==BLUE)
      mask|=4;
    if (GrPeek(dc,10,24)+GrPeek(dc,11,24)==BLUE+GREEN &&
        GrPeek(dc,10,24)!=GrPeek(dc,11,24))
      mask|=8;
    DCDel(dc);
    WinMax;
  }
  "Dither draw %X DONE\n",mask;
}
DitherDrawProbe;
