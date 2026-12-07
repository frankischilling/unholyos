U8 *sca_ticks;
I64 sca_ticks_size;

Bool SCAShift(F64 dt,F64 event,F64 first)
{
  CSndData head,*sample=CAlloc(sizeof(CSndData));
  Bool kept;
  QueInit(&head);
  head.tS=first;
  sample->tS=event;
  QueIns(sample,&head);
  SndShift(&head,dt);
  kept=head.next!=&head;
  if (kept) {
    QueRem(sample);
    Free(sample);
  }
  return kept;
}

U0 SCATicks()
{
  CSndData head,samples[4];
  I64 i,origin=0x123456789ABC,bytes,tail;
  static I64 times[4]={0x3EF518077F8AAA56,0x3EF518077F8AAA57,
      0xBEF518077F8AAA56,0xBEF518077F8AAA57};
  U8 *first,*last;

  QueInit(&head);
  head.tS=0;
  head.ona=0;
  // These bit patterns straddle one CDate tick.
  for (i=0;i<4;i++) {
    samples[i].tS=times[i](F64);
    samples[i].ona=60+i;
    QueIns(&samples[i],head.last);
  }
  if (AUWrite("B:/SCATicks.AU",&head,origin(CDate *),0)!=45)
    return;
  first=FileRead("B:/SCATicks.AU",&bytes);

  QueInit(&head);
  head.tS=times[0](F64);
  head.ona=-3;
  // Subtracting 2^-70 changes the extended value but rounds back to times[0].
  if (AUWrite("B:/SCABias.AU",&head,origin(CDate *),
      0x3B90000000000000(F64))!=9) {
    Free(first);
    return;
  }
  last=FileRead("B:/SCABias.AU",&tail);
  if (first && bytes==45 && last && tail==9) {
    sca_ticks=MAlloc(54);
    MemCpy(sca_ticks,first,45);
    MemCpy(sca_ticks+45,last,9);
    sca_ticks_size=54;
  }
  Free(first);
  Free(last);
  "SC shift %d %d DONE\n",SCAShift(0x8000000000000000(F64),9,10),
      SCAShift(1,0x7FF8000000000042(F64),0);
  "SC audio %d DONE\n",sca_ticks_size;
}

SCATicks;
