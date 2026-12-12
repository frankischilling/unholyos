F64 ro_global[3][32];

public U0 _RowOffsets(I64i *out,I64i i,I64i j)
{
  I64i a,b,c;
  F64 rows[3][32],*p;
  U16i cube[3][4][16];
  a=rows[i];
  b=ro_global[i];
  c=cube[i][1];
  p=rows[i];
  out[0]=rows[i]+j;
  out[1]=rows[i]+24;
  out[2]=rows[i]-j;
  out[3]=j+rows[i];
  out[4]=&rows[i][j];
  out[5]=p+j;
  out[6]=&rows[i][0]+j;
  out[7]=rows[i](F64 *)+j;
  out[8]=ro_global[i]+j;
  out[9]=ro_global[i]+24;
  out[10]=&ro_global[i][j];
  out[11]=ro_global[1]+j;
  out[12]=cube[i][1]+j;
  out[13]=&cube[i][1][j];
  out[14]=rows+j;
  out[15]=ro_global+j;
  for (i=0;i<8;i++) out[i]-=a;
  for (i=8;i<12;i++) out[i]-=b;
  for (i=12;i<14;i++) out[i]-=c;
  a=rows;
  b=ro_global;
  out[14]-=a;
  out[15]-=b;
}
