I64 dcid_seen=0,dcid_transform=0,dcid_lighting=0,dcid_call=0;

U0 DCIdDraw(CTask *task,CDC *dc)
{
  I64 x=3,y=4,z=5;
  if (!dcid_seen) {
    dcid_transform=dc->transform==&DCTransform;
    dcid_lighting=dc->lighting==&DCLighting;
    dc->x=17; dc->y=-8; dc->z=2;
    (*dc->transform)(dc,&x,&y,&z);
    dcid_call=x==20 && y==-4 && z==7;
    dcid_seen=1;
  }
}

U0 DCIdProbe()
{
  CDC *dc=DCNew(13,5),*alias=DCAlias(dc);
  I64 i;
  WinMax;
  AutoComplete(0);
  "DCID new %d %d\n",dc->transform==&DCTransform,dc->lighting==&DCLighting;
  "DCID alias %d %d\n",alias->transform==&DCTransform,alias->lighting==&DCLighting;
  "DCID screen %d %d\n",gr.dc2->transform==&DCTransform,gr.dc2->lighting==&DCLighting;
  Fs->draw_it=&DCIdDraw;
  for (i=0;i<60 && !dcid_seen;i++)
    Refresh(2,TRUE);
  Fs->draw_it=NULL;
  "DCID seen %d transform %d lighting %d call %d\n",dcid_seen,dcid_transform,dcid_lighting,dcid_call;
  "DCID DONE\n";
  DCDel(alias);
  DCDel(dc);
}
DCIdProbe;
