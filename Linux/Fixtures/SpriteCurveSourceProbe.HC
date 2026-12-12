// Sprite3 now points to the same adapter as the system export.
// Compare the adapter with the body Adam compiled from Terry A. Davis's
// GrSpritePlot.HC, using the raster checks from SpriteCurvesProbe.HC.
U0 SpriteCurveSourceProbe()
{
  CHashFun *fun=HashFind("Sprite3",adam_task->hash_table,HTT_FUN);
  CHash *entry=HashFind("Sprite3",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 source,checks=0,i;
  static I64 frames[11]={0,0,5,5,-1,-2,-2,6,7,8,8};
  static I64 x[11]={3,3,0,3,9,3,3,-16,3,35,-11};
  static I64 y[11]={2,2,0,2,7,2,2,-18,2,21,-17};
  static I32 poly[9]={4,-3,4,25,22,42,9,61,31};
  CDC *dc=DCNew(80,64);
  U8 *copy=MAlloc(80*64),list[96];
  CSpritePtStr *ps=list;
  if (entry && HashVal(entry)==&Sprite3 && fun && fun->dbg_info &&
      (source=fun->dbg_info->body[0]) && source!=&Sprite3) {
    DCMat4x4Set(dc,dc->r);
    dc->x=5; dc->y=2;
    for (i=0;i<11;i++) {
      if (frames[i]==-1) {
        list[0]=SPT_POLYLINE;
        MemCpy(list+1,poly,sizeof(poly));
        list[1+sizeof(poly)]=SPT_END;
      } else if (frames[i]==-2) {
        ps->type=SPT_TEXT;
        ps->x1=4; ps->y1=8;
        StrCpy(ps->st,"%d$SX,2$Z\nA\tB");
        ps->st[StrLen(ps->st)+1]=SPT_END;
      } else
        CurveProbePack(list,frames[i]);
      if (SpriteRasterCompare(dc,list,copy,source,x[i],y[i],
                              i==1 || i==3 || i==6 || i==8 || i==10))
        checks|=1<<i;
    }
  }
  Free(copy);
  DCDel(dc);
  "SOURCECURVES %X\n",checks;
}

SpriteCurveSourceProbe;
