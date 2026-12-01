// Drive Terry A. Davis's Ctrl+R sprite editor from a DolDoc window.
U8 *sprite_menu_body=NULL;
I64 sprite_menu_size=0,sprite_menu_x=0,sprite_menu_y=0;

U0 SpriteOriginQueueProbe()
{
  CDoc *doc=DocNew;
  CSprite *head,*elem;
  U8 *initial,*expected,*actual;
  I64 initial_size=0,expected_size=0,actual_size=0,i;
  Bool okay=FALSE,sel=TRUE;

  DocPrint(doc,"Pt{(11,12)}; Shift{(2,3)}; Pt{(2147483647,-2147483648)};\n"
    "Line{(1,2),(3,4)}; PolyLine{(1,2),(3,4)}; PolyPt{(5,6),7};\n"
    "BSpline2{(1,2,3),(4,5,6),FALSE};\n"
    "Mesh{FALSE,(1,2,3),(4,5,6),(7,8,9):(RED,0,1,2)};\n"
    "Mesh{TRUE,(1,2,3):(1,2,3),(4,5,6),(7,8,9):(RED,0,1,2)};");
  initial=Code2Sprite(doc,&initial_size);
  DocDel(doc);
  doc=DocNew;
  DocPrint(doc,"Pt{(11,12)}; Shift{(2,3)}; Pt{(-2147483644,2147483641)};\n"
    "Line{(6,-5),(8,-3)}; PolyLine{(6,-5),(8,-3)}; PolyPt{(10,-1),7};\n"
    "BSpline2{(6,-5,12),(9,-2,15),FALSE};\n"
    "Mesh{FALSE,(6,-5,12),(9,-2,15),(12,1,18):(RED,0,1,2)};\n"
    "Mesh{TRUE,(6,-5,12):(1,2,3),(4,5,6),(7,8,9):(RED,0,1,2)};");
  expected=Code2Sprite(doc,&expected_size);
  if (initial && expected && initial_size==expected_size) {
    head=Sprite2SpriteQue(initial);
    for (elem=head->next->next;elem!=head;elem=elem->next)
      elem->type|=0x80;
    SpriteSetOrigin(head,5,-7,9);
    if (head->next->type&0x80)
      sel=FALSE;
    for (elem=head->next->next;elem!=head;elem=elem->next) {
      if (!(elem->type&0x80))
        sel=FALSE;
      elem->type&=0x7F;
    }
    actual=SpriteQue2Sprite(head,&actual_size);
    okay=sel && actual && actual_size==expected_size &&
          !MemCmp(actual,expected,actual_size);
    if (!okay && actual && actual_size==expected_size) {
      for (i=0;i<actual_size && actual[i]==expected[i];i++);
      if (i<actual_size)
        "SPODIFF %d %X %X\n",i,actual[i],expected[i];
    }
    Free(actual);
    QueDel(head);
    Free(head);
  }
  if (!okay)
    "SPOSTATS %d %d %d %d\n",initial_size,expected_size,actual_size,sel;
  Free(initial);
  Free(expected);
  DocDel(doc);
  "SPORIGIN ABI %d\n",okay;
}

U0 SpritePointOverlayProbe()
{
  CDC *dc=gr.dc;
  I64 elem_num=7;
  U8 end=SPT_END;
  "SPCTRLABI %d\n",SpriteSelUnselShiftPts(&end,0,0,&elem_num,2) && !elem_num;
  "SPCTRLPX %X %X %X\n",dc->body,&dc->width_internal,&dc->height;
}

U8 *sprite_transform_body=NULL;
I64 sprite_transform_size=0;

U0 SpriteTransformProbe(U8 *elems,I64 run_num)
{
  I64 r[16],scale=1<<32;
  Mat4x4IdentEqu(r);
  if (run_num==1) {
    r[0]=0; r[1]=-3*scale; r[3]=5*scale;
    r[4]=2*scale; r[5]=0; r[7]=-7*scale;
    r[10]=4*scale; r[11]=9*scale;
  } else {
    r[0]=-scale; r[1]=scale/2; r[2]=-scale/4;
    r[4]=scale/2; r[5]=3*scale/2; r[7]=scale/2;
    r[8]=scale/4; r[9]=-scale/2; r[11]=-scale;
  }
  Free(sprite_transform_body);
  sprite_transform_body=SpriteTransform(elems,r);
  sprite_transform_size=0;
  if (sprite_transform_body)
    sprite_transform_size=SpriteSize(sprite_transform_body);
  "SPTRANS%d %X %X %X\n",run_num,sprite_transform_body,
    &sprite_transform_size,elems;
}

U0 SpriteMenuProbe(I64 run_num)
{
  U8 initial[30],clip[10],*body=initial;
  I32 pt[2];
  CDoc *doc=DocNew,*shape;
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
    if (run_num==4) {
      initial[11]=SPT_SHIFT;
      pt[0]=3;
      pt[1]=5;
      MemCpy(initial+12,pt,sizeof(pt));
      initial[20]=SPT_PT;
      pt[0]=10;
      pt[1]=12;
      MemCpy(initial+21,pt,sizeof(pt));
      initial[29]=SPT_END;
      DocClear(sys_clip_doc);
      DocPrint(sys_clip_doc,"Ignore this entry\n");
      clip[0]=SPT_PT;
      clip[9]=SPT_END;
      pt[0]=20;
      pt[1]=21;
      MemCpy(clip+1,pt,sizeof(pt));
      DocSprite(sys_clip_doc,clip);
      pt[0]=30;
      pt[1]=31;
      MemCpy(clip+1,pt,sizeof(pt));
      DocSprite(sys_clip_doc,clip);
    }
    if (run_num>=5) {
      shape=DocNew;
      if (run_num==5)
        DocPrint(shape,"Color{RED}; Line{(16,24),(48,24)}; Pt{(90,40)}; "
                       "Ellipse{(116,72):(18,10),0};");
      else if (run_num==6)
        DocPrint(shape,"Color{RED}; Line{(16,24),(48,24)}; Pt{(90,40)};");
      else
        DocPrint(shape,"Color{RED}; Shift{(4,3)}; Pt{(10,12)};");
      body=Code2Sprite(shape);
      DocDel(shape);
    }
    entry=DocSprite(doc,body,"$$SP,\"<Probe>\",BI=%d$$");
    if (run_num>=5)
      Free(body);
    doc->cur_entry=entry;
    doc->cur_col=0;
    if (run_num>=4) {
      DocRecalc(doc);
      sprite_menu_x=Fs->pix_left+Fs->scroll_x+
        (entry->x+entry->max_col-doc->line_start_col)*FONT_WIDTH+(run_num==4)*3;
      sprite_menu_y=Fs->pix_top+Fs->scroll_y+
        (entry->y-doc->top_line_num)*FONT_HEIGHT+(run_num==4)*5;
    }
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
  if (run_num==4)
    DocClear(sys_clip_doc);
  "SPMENU%d %d %d\n",run_num,count,sprite_menu_size;
  "SPMENUB%d %X %X %X\n",run_num,sprite_menu_body,&sprite_menu_size,sprite_menu_body;
}
