// Drive Terry A. Davis's Ctrl+R sprite editor from a DolDoc window.
U8 *sprite_menu_body=NULL;
I64 sprite_menu_size=0;

U0 SpriteMenuProbe(I64 run_num)
{
  U8 initial[12];
  I32 pt[2];
  CDoc *doc=DocNew;
  CDocEntry *entry;
  I64 count=0;

  DocPrint(doc,"Sprite resource probe\n");
  if (run_num!=3) {
    initial[0]=SPT_COLOR;
    initial[1]=RED;
    initial[2]=SPT_PT;
    pt[0]=4;
    pt[1]=6;
    MemCpy(initial+3,pt,sizeof(pt));
    initial[11]=SPT_END;
    entry=DocSprite(doc,initial,"$$SP,\"<Probe>\",BI=%d$$");
    doc->cur_entry=entry;
    doc->cur_col=0;
  }
  DocEd(doc,DOF_DONT_HOME);
  DocUnlock(doc);
  Free(sprite_menu_body);
  sprite_menu_body=NULL;
  sprite_menu_size=0;
  for (entry=doc->head.next;entry!=doc;entry=entry->next)
    if (entry->type_u8==DOCT_SPRITE && entry->bin_data) {
      count++;
      sprite_menu_size=entry->bin_data->size;
      sprite_menu_body=MAllocIdent(entry->bin_data->data);
    }
  DocDel(doc);
  "SPMENU%d %d %d\n",run_num,count,sprite_menu_size;
  "SPMENUB%d %X %X %X\n",run_num,sprite_menu_body,&sprite_menu_size,sprite_menu_body;
}
