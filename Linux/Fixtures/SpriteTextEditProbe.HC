// Drive Terry A. Davis's SpriteEdText transaction and packed attachment update.
U8 *edit_sprite_body=NULL;
I64 edit_sprite_size;

U0 SpriteTextEditProbe(I64 run_num)
{
  U8 initial[12];
  I32 pt[2];
  CDoc *doc=DocNew,*old_put=DocPut;
  CDocEntry *entry;
  CSprite *head,*old_head;
  I64 count=2,checks=0;
  Bool changed;

  initial[0]=SPT_COLOR;
  initial[1]=RED;
  initial[2]=SPT_PT|0x80;
  pt[0]=4;
  pt[1]=6;
  MemCpy(initial+3,pt,sizeof(pt));
  initial[11]=SPT_END;
  entry=DocSprite(doc,initial);
  old_head=head=Sprite2SpriteQue(entry->bin_data->data);
  changed=SpriteEdText(&head,&count);
  if (DocPut==old_put)
    checks|=1;
  if (head->next->last==head && head->last->next==head)
    checks|=2;
  if (changed || head==old_head)
    checks|=4;
  Free(edit_sprite_body);
  edit_sprite_body=SpriteQue2Sprite(head,&edit_sprite_size);
  SpriteEdUpdate(doc,entry,head);
  if (entry->bin_data->size==edit_sprite_size &&
      !MemCmp(entry->bin_data->data,edit_sprite_body,edit_sprite_size))
    checks|=8;
  QueDel(head);
  Free(head);
  DocDel(doc);
  "EDIT%d %d %d %d\n",run_num,changed,count,checks;
  "EDITB%d %X %X %X\n",run_num,edit_sprite_body,&edit_sprite_size,edit_sprite_body;
}
