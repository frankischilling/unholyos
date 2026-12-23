// Terry A. Davis's EdLinkCvt follows even an empty live source link.
U0 LinkLocalTarget() {}

U0 LinkLocalProbe()
{
  CHashFun *fun=HashFind("LinkLocalTarget",Fs->hash_table,HTT_FUN);
  U8 *link="MN:LinkLocalTarget",*save=fun->src_link,*tmp=blkdev.tmp_filename;
  U8 *file,*needle,*path;
  I64 i,num,bits=0;
  blkdev.tmp_filename="FF:B:/Local.HC,FindMe:7";
  fun->src_link=NULL;
  for (i=0;i<2;i++) {
    file=needle=NULL;
    num=0;
    if (EdLinkCvt(link,&file,&needle,&num)==LK_FILE_FIND &&
        file && !StrCmp(file,"B:/Local.HC") && needle &&
        !StrCmp(needle,"FindMe") && num==7)
      bits|=1<<i;
    Free(needle);
    Free(file);
    path=DocLinkFile(link);
    if (path && !StrCmp(path,"B:/Local.HC"))
      bits|=4<<i;
    Free(path);
    file=needle=link;
    num=77;
    if (EdLinkCvt(link,&file,&needle,&num,EDF_BAIL)==-1 &&
        !file && !needle && num==1)
      bits|=16<<i;
    fun->src_link="";
  }
  fun->src_link="DN:Example,3";
  if (EdLinkCvt(link,&file,&needle,&num)==LK_DEF && file &&
      !StrCmp(file,"Example") && !needle && num==3)
    bits|=64;
  Free(file);
  Free(needle);
  if (EdLinkCvt("MN:UndefinedLinkLocalTarget")==-1)
    bits|=128;
  fun->src_link=save;
  blkdev.tmp_filename=tmp;
  "Live links %X DONE\n",bits;
}
LinkLocalProbe;
