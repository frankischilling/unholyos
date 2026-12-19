// Exercise the byte arguments and grid calculations in Terry A. Davis's
// Kernel/SerialDev/Mouse.HC with keyboard modifiers already held.
U0 MouseButtonsProbe()
{
  CMsStateGlbls state;
  CMsHardStateGlbls hard,previous;
  CGridGlbls grid;
  I64 sc,base=0x1234567800A0C02A,a,b,c,d,x,y,z,gx,gy,gz,kept,buttons,mask;
  PUSHFD
  CLI
  sc=kbd.scan_code;
  MemCpy(&state,&ms,sizeof(ms));
  MemCpy(&grid,&ms_grid,sizeof(grid));
  MemCpy(&hard,&ms_hard,sizeof(hard));
  MemCpy(&previous,&ms_hard_last,sizeof(previous));
  GridInit;
  kbd.scan_code=base;
  ms.scale.x=1.5; ms.scale.y=0.75; ms.scale.z=1.25;
  ms.offset.x=5; ms.offset.y=-3; ms.offset.z=2;
  MsUpdate(11,15,-7,2,255);
  a=ms.lb(U8)+(ms.rb(U8)<<8);
  b=kbd.scan_code^base;
  x=ms.presnap.x; y=ms.presnap.y; z=ms.presnap.z;
  ms_grid.snap=TRUE;
  ms_grid.x=3.5; ms_grid.y=2.5; ms_grid.z=2.5;
  ms_grid.x_offset=0.75; ms_grid.y_offset=1.25; ms_grid.z_offset=-0.75;
  MsUpdate(11,15,-7,256,-1);
  c=ms.lb(U8)+(ms.rb(U8)<<8);
  d=kbd.scan_code^base;
  gx=ms.pos.x; gy=ms.pos.y; gz=ms.pos.z;
  MsSet(51,62,0,-1,2);
  kept=ms.lb(U8)+(ms.rb(U8)<<8);
  buttons=ms_hard.bttns[0]+(ms_hard.bttns[1]<<8);
  MsSet(51,62,0,TRUE,FALSE);
  mask=kbd.scan_code^base;
  MemCpy(&ms_hard,&hard,sizeof(hard));
  MemCpy(&ms_hard_last,&previous,sizeof(previous));
  MemCpy(&ms,&state,sizeof(ms));
  MemCpy(&ms_grid,&grid,sizeof(grid));
  kbd.scan_code=sc;
  POPFD
  "Mouse bytes %X %X %X %X\n",a,b,c,d;
  "Mouse set %X %X %X\n",kept,buttons,mask;
  "Mouse grid %d %d %d %d %d %d DONE\n",x,y,z,gx,gy,gz;
}
MouseButtonsProbe;
