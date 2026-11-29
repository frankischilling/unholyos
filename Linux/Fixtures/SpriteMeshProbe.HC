I64 mesh_calls,mesh_winding;
U8 *mesh_probe_pixels;

U0 MeshProbeLighting(CDC *dc,CD3I32 *p1,CD3I32 *p2,CD3I32 *p3,
      CColorROPU32 color)
{
  mesh_calls++;
  mesh_winding=mesh_winding*5+(p1->x+p2->y+p3->z);
  dc->color=color;
}

U0 MeshProbeTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  *x=2 * *x+dc->x;
  *y=*y+dc->y;
  *z=*z+dc->z;
}

I64 MeshProbePixels(CDC *dc,I64 frame)
{
  I64 i,bytes=dc->width_internal*dc->height,h=0;
  MemCpy(mesh_probe_pixels+frame*bytes,dc->body,bytes);
  for (i=0;i<bytes;i++)
    h=(h*31+dc->body[i])&0xFFFFFFFF;
  return h;
}

U0 SpriteMeshProbe()
{
  CD3I32 p[3];
  CMeshTri t;
  U8 *list=CAlloc(128);
  CSpriteMeshU8s *mesh=list;
  CSpritePtMeshU8s *shift=list;
  CDC *dc=DCNew(80,32);
  I64 n,a,b,c,d,e,calls,winding,bytes,ok=0;
  mesh_calls=0;
  mesh_winding=0;
  mesh_probe_pixels=MAlloc(5*80*32);
  p[0].x=3;
  p[0].y=3;
  p[0].z=0;
  p[1].x=13;
  p[1].y=5;
  p[1].z=0;
  p[2].x=6;
  p[2].y=13;
  p[2].z=0;
  t.color=RED;
  t.nums[0]=0;
  t.nums[1]=1;
  t.nums[2]=2;
  dc->lighting=&MeshProbeLighting;
  DCFill(dc,WHITE);
  dc->color=BLUE;
  n=Gr3Mesh(dc,3,p,1,&t);
  a=MeshProbePixels(dc,0);
  if (dc->color==BLUE && mesh_calls==1)
    ok|=1;

  DCFill(dc,WHITE);
  DCSymmetrySet(dc,40,0,40,1);
  dc->flags|=DCF_SYMMETRY|DCF_JUST_MIRROR;
  Gr3Mesh(dc,3,p,1,&t);
  b=MeshProbePixels(dc,1);
  if (dc->color==BLUE && mesh_calls==2)
    ok|=2;
  dc->flags&=~(DCF_SYMMETRY|DCF_JUST_MIRROR);

  DCFill(dc,WHITE);
  mesh->type=SPT_MESH;
  mesh->vertex_cnt=3;
  mesh->tri_cnt=1;
  MemCpy(mesh->u,p,sizeof(p));
  MemCpy(mesh->u+sizeof(p),&t,sizeof(t));
  bytes=sizeof(CSpriteMeshU8s)+sizeof(p)+sizeof(t);
  list[bytes]=SPT_END;
  Sprite3(dc,0,0,0,list);
  c=MeshProbePixels(dc,2);
  if (c==a && SpriteSize(list)==bytes+1 &&
      sprite_elem_base_sizes[SPT_MESH]==sizeof(CSpriteMeshU8s) &&
      mesh->u==list+sizeof(CSpriteMeshU8s) && sizeof(CMeshTri)==16)
    ok|=4;

  DCFill(dc,WHITE);
  shift->type=SPT_SHIFTABLE_MESH;
  shift->x=9;
  shift->y=6;
  shift->z=3;
  shift->vertex_cnt=3;
  shift->tri_cnt=1;
  MemCpy(shift->u,p,sizeof(p));
  MemCpy(shift->u+sizeof(p),&t,sizeof(t));
  bytes=sizeof(CSpritePtMeshU8s)+sizeof(p)+sizeof(t);
  list[bytes]=SPT_END;
  Sprite3(dc,4,2,1,list,TRUE);
  d=MeshProbePixels(dc,3);
  if (SpriteSize(list)==bytes+1 && shift->u==list+sizeof(CSpritePtMeshU8s) &&
      sprite_elem_base_sizes[SPT_SHIFTABLE_MESH]==sizeof(CSpritePtMeshU8s))
    ok|=8;

  DCFill(dc,WHITE);
  dc->transform=&MeshProbeTransform;
  dc->x=5;
  dc->y=4;
  dc->z=3;
  dc->flags|=DCF_TRANSFORMATION;
  Sprite3(dc,4,2,1,list);
  e=MeshProbePixels(dc,4);
  if (dc->x==5 && dc->y==4 && dc->z==3 &&
      dc->flags&DCF_TRANSFORMATION && dc->color==BLUE)
    ok|=16;
  calls=mesh_calls;
  winding=mesh_winding;
  " MESH %d %d %d %d %X\n",ok,n,calls,winding,a;
  " BODY %X %X %X %X\n",b,c,d,e;
  Free(list);
  DCDel(dc);
}

SpriteMeshProbe;
