U64 FloodSpanHash(CDC *dc)
{
  I64 i;
  U64 h=0xCBF29CE484222325;
  for (i=0;i<dc->width_internal*dc->height;i++)
    h=(h^dc->body[i])*0x100000001B3;
  return h;
}

U0 FloodSpanBench()
{
  CDC *dc=DCNew(637,128);
  I64 mode,i,n,total;
  F64 start,elapsed;
  for (mode=0;mode<4;mode++) {
    elapsed=0; total=0;
    Seed(12345);
    for (i=0;i<40;i++) {
      DCFill(dc,BLACK);
      dc->color=WHITE;
      GrRect(dc,5,5,625,118);
      if (mode==0)
        dc->color=RED;
      else if (mode==1)
        dc->color=ROPF_DITHER|(BLUE<<16)|RED;
      else if (mode==2) {
        dc->color=ROPF_PROBABILITY_DITHER|(GREEN<<16)|RED;
        dc->dither_probability_u16=21845;
      } else {
        dc->color=BLUE;
        GrRect(dc,19,23,42,29);
        dc->color=BLACK;
      }
      start=tS;
      n=GrFloodFill(dc,25,25,mode==3);
      elapsed+=tS-start;
      total+=n;
    }
    "Flood %d %d %016X %X %d us\n",mode,total,FloodSpanHash(dc),
      Fs->rand_seed,ToI64(elapsed*1000000);
  }
  DCDel(dc);
  "Flood benchmark DONE\n";
}

FloodSpanBench;
