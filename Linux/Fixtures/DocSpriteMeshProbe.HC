// Exercise the mesh preview from Terry A. Davis's Adam/DolDoc/DocRecalc.HC.
U8 *doc_mesh_pixels;

U0 DocMeshRender(CDoc *doc,CDC *dc,I64 phase,I64 frame)
{
  CDC *saved_dc=gr.dc2;
  I64 saved_freq=cnts.HPET_freq,saved_initial=cnts.HPET_initial;
  DCFill(dc,TRANSPARENT);
  doc->flags|=DOCF_DO_FULL_REFRESH;
  Seed(0x12345678);
  PUSHFD
  CLI
  gr.dc2=dc;
  // The HPET ratio holds the rotation at phase/8 to raster precision.
  cnts.HPET_initial=-(phase*0x100000000000000);
  cnts.HPET_freq=0x800000000000000;
  DocRecalc(doc,RECALCt_TO_SCRN);
  cnts.HPET_freq=saved_freq;
  cnts.HPET_initial=saved_initial;
  gr.dc2=saved_dc;
  POPFD
  Seed;
  MemCpy(doc_mesh_pixels+frame*64*64,dc->body,64*64);
}

I64 DocMeshPixels(I64 frame)
{
  I64 i,res=0;
  U8 *p=doc_mesh_pixels+frame*64*64;
  for (i=0;i<64*64;i++)
    res+=p[i]!=TRANSPARENT;
  return res;
}

U0 DocSpriteMeshProbe()
{
  U8 *front=CAlloc(96),*back=CAlloc(96);
  CSpriteMeshU8s *mesh=front;
  CSpritePtMeshU8s *shift=back;
  CD3I32 p[3];
  CMeshTri tri;
  CDoc *doc=DocNew,*far_doc=DocNew;
  CDC *dc=DCNew(64,64);
  I64 bytes=64*64,count0,count1,count2,checks=0;
  doc_mesh_pixels=MAlloc(5*bytes);
  p[0].x=3; p[0].y=4; p[0].z=0;
  p[1].x=21; p[1].y=5; p[1].z=1;
  p[2].x=8; p[2].y=23; p[2].z=3;
  tri.nums[0]=0; tri.nums[1]=2; tri.nums[2]=1;
  mesh->type=SPT_MESH;
  mesh->vertex_cnt=3; mesh->tri_cnt=1;
  MemCpy(mesh->u,p,sizeof(p));
  tri.color=RED;
  MemCpy(mesh->u+sizeof(p),&tri,sizeof(tri));
  shift->type=SPT_SHIFTABLE_MESH;
  shift->z=16;
  shift->vertex_cnt=3; shift->tri_cnt=1;
  MemCpy(shift->u,p,sizeof(p));
  tri.color=BLUE;
  MemCpy(shift->u+sizeof(p),&tri,sizeof(tri));

  DocPrint(doc,"\n\n    ");
  DocSprite(doc,front);
  DocMeshRender(doc,dc,1,0);
  DocMeshRender(doc,dc,3,1);
  DocPrint(far_doc,"\n\n    ");
  DocSprite(far_doc,back);
  DocMeshRender(far_doc,dc,1,2);
  DocSprite(doc,back);
  DocMeshRender(doc,dc,1,3);
  DocMeshRender(doc,dc,1,4);

  count0=DocMeshPixels(0);
  count1=DocMeshPixels(1);
  count2=DocMeshPixels(2);
  if (count0 && count1 && MemCmp(doc_mesh_pixels,doc_mesh_pixels+bytes,bytes))
    checks|=1;
  if (count0==count2 && MemCmp(doc_mesh_pixels,doc_mesh_pixels+2*bytes,bytes))
    checks|=2;
  if (!MemCmp(doc_mesh_pixels,doc_mesh_pixels+3*bytes,bytes))
    checks|=4;
  if (!MemCmp(doc_mesh_pixels,doc_mesh_pixels+4*bytes,bytes))
    checks|=8;
  DocDel(doc);
  DocDel(far_doc);
  DCDel(dc);
  Free(front);
  Free(back);
  "DOCMESH %X %d %d %d\n",checks,count0,count1,count2;
  "DMPIX %X %X %X\n",doc_mesh_pixels,doc_mesh_pixels,doc_mesh_pixels;
}

DocSpriteMeshProbe;
