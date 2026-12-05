U32 fixed_close[3]=3,7,11};
U32 fixed_plain[2]=13,17;
U32 fixed_open[2]={23,29;
U32 fixed_balanced[2]={31,37};
U32 fixed_matrix[2][2]={{41,43},{47,53}};
CColorROPU32 fixed_palette[2]=LTPURPLE,BLUE};
U32 fixed_following=59;

U0 FixedArrayInitProbe()
{
  I64 checks=0;
  if (fixed_close[0]==3 && fixed_close[1]==7 && fixed_close[2]==11)
    checks|=1;
  if (fixed_plain[0]==13 && fixed_plain[1]==17)
    checks|=2;
  if (fixed_open[0]==23 && fixed_open[1]==29)
    checks|=4;
  if (fixed_balanced[0]==31 && fixed_balanced[1]==37)
    checks|=8;
  if (fixed_matrix[0][0]==41 && fixed_matrix[0][1]==43 &&
      fixed_matrix[1][0]==47 && fixed_matrix[1][1]==53)
    checks|=16;
  if (fixed_palette[0].c0.color==LTPURPLE && fixed_palette[1].c0.color==BLUE)
    checks|=32;
  if (fixed_following==59)
    checks|=64;
  "Fixed array init %X DONE\n",checks;
}

FixedArrayInitProbe;
