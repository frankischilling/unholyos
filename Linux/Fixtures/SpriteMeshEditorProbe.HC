I64 mesh_n;
U8 *mesh_out=NULL;

U0 SpriteMeshEditorProbe(Bool create=FALSE)
{
  CDoc *shape=DocNew,*doc=DocNew;
  CDocEntry *entry;
  U8 *body;

  if (!create)
    DocPrint(shape,"Mesh{FALSE,(5,10,0),(15,10,0),(5,20,0):(RED,0,1,2)};");
  DocPrint(shape,"Pt{(1,1)};");
  body=Code2Sprite(shape);
  DocDel(shape);
  DocPrint(doc,"Sprite mesh probe\n");
  doc->cur_entry=DocSprite(doc,body,"$$SP,\"<Mesh>\",BI=%d$$");
  doc->cur_col=0;
  Free(body);
  DocEd(doc,DOF_DONT_HOME);
  DocUnlock(doc);
  Free(mesh_out);
  mesh_out=NULL;
  mesh_n=0;
  for (entry=doc->head.next;entry!=doc;entry=entry->next)
    if (entry->type_u8==DOCT_SPRITE && entry->bin_data) {
      mesh_n=entry->bin_data->size;
      mesh_out=MAllocIdent(entry->bin_data->data);
    }
  DocDel(doc);
  "MOUT %X %X %X\n",mesh_out,&mesh_n,mesh_out;
}
