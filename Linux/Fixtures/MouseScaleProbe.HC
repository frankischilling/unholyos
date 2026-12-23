// Exercise coordinate conversions from Terry A. Davis's Kernel/SerialDev/Mouse.HC.
// The caller supplies the MsHard declarations from MouseStateProbe.HC.
U0 MouseScaleProbe()
{
  CMsStateGlbls state;
  CMsHardStateGlbls hard,previous;
  CGridGlbls grid;
  I64 sc,i,j,n,freq,cw,edge=0,small,a=0,b=0,c=0,d=0,e=0,f=0,g=0,h=0;
  static I64 step[6]={0x3FB999999999999A,0x3FD3333333333333,0x3FE3333333333333,
                      0x3FF199999999999A,0x3FFC000000000000,0x4004000000000000};
  PUSHFD
  CLI
  sc=kbd.scan_code;
  cw=Fstcw;
  MemCpy(&state,&ms,sizeof(ms));
  MemCpy(&grid,&ms_grid,sizeof(grid));
  MemCpy(&hard,&ms_hard,sizeof(hard));
  MemCpy(&previous,&ms_hard_last,sizeof(previous));
  GridInit;
  ms.scale.x=ms.scale.y=ms_hard.scale.x=ms_hard.scale.y=1;
  ms.offset.x=ms.offset.y=0;
  for (i=0;i<6;i++) {
    ms_grid.z=step[i](F64);
    ms_grid.z_speed=step[5-i](F64);
    ms_hard.scale.z=step[i](F64);
    for (j=-60;j<=60;j++) {
      n=j;
      if (j==60) n=0x20000000000001;
      if (j==-60) n=-0x20000000000001;
      ms.offset.z=-3;
      ms.scale.z=step[i](F64);
      ms_grid.snap=FALSE;
      MsUpdate(10,20,n,0,0);
      a=a*257+ms.presnap.z;
      MsSet(10,20,n,0,0);
      b=b*257+ms.presnap.z;
      ms_grid.snap=TRUE;
      ms.scale.z=1;
      ms.offset.z=0;
      ms_grid.z_offset=0.5;
      MsUpdate(10,20,n,0,0);
      c=c*257+ms.pos.z;
      ms_grid.z_offset=0;
      MsUpdate(10,20,n,0,0);
      d=d*257+ms.pos.z;
      MsHardSet(10,20,n,0,0);
      e=e*257+ms_hard.prescale.z;
      f=f*257+ms_hard.pos.z;
      ms_hard.prescale.z=n;
      MsHardSetPost;
      g=g*257+ms_hard.pos.z;
    }
  }
  ms_grid.z=0x3BF0000000000000(F64);
  MsUpdate(10,20,7,0,0);
  small=ms.pos.z;
  for (i=0;i<6;i++) {
    ms_grid.x=ms_grid.y=step[i](F64);
    ms.scale.x=ms.scale.y=step[5-i](F64);
    for (j=0;j<40;j++) {
      ms.offset.x=-7; ms.offset.y=11;
      ms_hard.prescale.x=780+j;
      ms_hard.prescale.y=-120-j;
      MsHardSetPost;
      edge=(edge*257+ms.offset.x)*257+ms.offset.y;
    }
  }
  // Keep the speed bits independent of the machine's TSC calibration.
  freq=cnts.time_stamp_freq;
  cnts.time_stamp_freq=0x20000000000001;
  ms_hard_last.pos.x=ms_hard_last.pos.y=0;
  for (j=1;j<=90;j++) {
    ms_hard.pos.x=j;
    ms_hard.pos.y=j+7;
    ms_hard.timestamp=0x20000000000000+j;
    ms_hard_last.timestamp=0;
    MsHardSpeedSet;
    h=h*257+ms_hard.speed(I64);
  }
  cnts.time_stamp_freq=freq;
  cw^=Fstcw;
  MemCpy(&ms_hard,&hard,sizeof(hard));
  MemCpy(&ms_hard_last,&previous,sizeof(previous));
  MemCpy(&ms,&state,sizeof(ms));
  MemCpy(&ms_grid,&grid,sizeof(grid));
  kbd.scan_code=sc;
  POPFD
  "Scale %016X %016X\n",a,b;
  "Snap %016X %016X\n",c,d;
  "Hard %016X %016X %016X\n",e,f,g;
  "Edge %016X %d %X\n",edge,small,cw;
  "Speed %016X DONE\n",h;
}

MouseScaleProbe;
