U0 MovieBMPProbe()
{
  CDC *dc=DCNew(8,4),*final;
  I64 first,second,frames;
  Bool pixels,deleted;
  DirMk("B:/MOV");
  dc->cdt(I64)=1000;
  MemSet(dc->body,RED,32);
  first=GRWrite("B:/MOV/1000.GR.Z",dc)>0;
  dc->x0=16;
  MemSet(dc->body,BLUE,32);
  second=GRWrite("B:/MOV/36D6.GR.Z",dc)>0;
  DCDel(dc);
  frames=GR2BMPLst("B:/MOV/*.GR.Z","+d","B:/MOV/F%d.BMP.Z",10.0);
  final=BMPRead("B:/MOV/F2.BMP.Z");
  pixels=final&&final->width==640&&final->height==480&&
      final->body[0]==RED&&final->body[16]==BLUE;
  deleted=!FileFind("B:/MOV/1000.GR.Z")&&!FileFind("B:/MOV/36D6.GR.Z")&&
      !FileFind("B:/MOV/F3.BMP.Z");
  if (final) DCDel(final);
  "        MOVIE RESULT %d %d %d %d %d DONE\n",frames,first,second,pixels,deleted;
}
MovieBMPProbe;
