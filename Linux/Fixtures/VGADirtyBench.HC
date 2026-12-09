U0 VGADirtyBench()
{
  I64 sample,i,p,times[5];
  F64 start;
  U64 *words=gr.dc1->body;
  Bool suspended;

  WinMax;
  AutoComplete(0);
  ms.show=FALSE;
  Refresh;
  suspended=Suspend(sys_winmgr_task);
  GrUpdateVGAGraphics;
  for (sample=0;sample<5;sample++) {
    start=tS;
    for (i=0;i<2000;i++) {
      // Change a different word near row 80 in each graphics plane.
      for (p=0;p<4;p++)
        Btc(words+802+(GR_WIDTH*GR_HEIGHT/64+10)*p,2);
      GrUpdateVGAGraphics;
    }
    times[sample]=ToI64((tS-start)*1000000);
  }
  Suspend(sys_winmgr_task,suspended);
  for (sample=0;sample<5;sample++)
    "Dirty VGA %d us\n",times[sample];
  "Dirty VGA done\n";
}

VGADirtyBench;
