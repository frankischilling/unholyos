#ifjit
Bool AdamSpriteTypes()
{
  CHashClass *cls=HashFind("CSprite",Fs->hash_table,HTT_CLASS);
  U8 *path=SrcFileName(&GrInit1,64);
  Bool res=path && StrMatch("/Adam/Gr/GrInitA.HC",path) &&
      cls && cls->src_link && StrMatch("/Adam/Gr/Gr.HH",cls->src_link) &&
      sizeof(CSprite)==45 && offset(CSprite.start)==16 &&
      offset(CSprite.pwhas)==16 && offset(CSpritePtWHU8s.u)==17 &&
      sizeof(CQueMeshTri)==32 && offset(CQueMeshTri.start)==16;
  Free(path);
  return res;
}

Bool AdamSpriteLists()
{
  return DefineCnt("ST_SPRITE_ELEM_TYPES")==30 &&
      DefineCnt("ST_SPRITE_ELEM_CODES")==30 &&
      !StrCmp(DefineSub(SPT_ROTATED_RECT,"ST_SPRITE_ELEM_TYPES"),"Rotated Rect") &&
      !StrCmp(DefineSub(SPT_ROTATED_RECT,"ST_SPRITE_ELEM_CODES"),"Rect") &&
      !StrCmp(DefineSub(SPT_SHIFTABLE_MESH,"ST_SPRITE_ELEM_CODES"),"Mesh");
}

Bool AdamSpriteBitMap()
{
  U8 src[4],dst[8];
  src[0]=1;
  src[1]=2;
  src[2]=4;
  src[3]=8;
  return GrBitMap4ToBitMap8(dst,src,4,4)==dst+8 &&
      dst[0]==1 && dst[1]==2 && dst[2]==TRANSPARENT && dst[3]==8 &&
      !dst[4] && !dst[5] && !dst[6] && !dst[7];
}

Bool AdamSpriteSettings()
{
  CSprite head,col,thick,shift;
  CColorROPU32 color;
  I64 t,xx,yy,size;
  U8 *packed;
  Bool res;
  QueInit(&head);
  QueIns(&col,head.last);
  QueIns(&thick,head.last);
  QueIns(&shift,head.last);
  col.type=SPT_COLOR;
  col.c.color=RED;
  thick.type=SPT_THICK;
  thick.t.thick=7;
  shift.type=SPT_SHIFT;
  shift.p.x1=-3;
  shift.p.y1=4;
  res=SpriteSetSettings(NULL,&head,3,10,20,&color,&t,&xx,&yy)==&head &&
      color==RED && t==7 && xx==-3 && yy==4;
  packed=SpriteQue2Sprite(&head,&size);
  res=res && packed && size==17 && packed[0]==SPT_COLOR &&
      packed[2]==SPT_THICK && packed[7]==SPT_SHIFT && !packed[16];
  Free(packed);
  return res;
}

Bool AdamGraphicsGlobals()
{
  CHashClass *cls=HashFind("CGrGlbls",Fs->hash_table,HTT_CLASS);
  CHashGlblVar *sym=HashFind("gr",Fs->hash_table,HTT_GLBL_VAR);
  return cls && cls->src_link && StrMatch("/Adam/Gr/GrGlbls.HC",cls->src_link) &&
      sym && sym->src_link && StrMatch("/Adam/Gr/GrGlbls.HC",sym->src_link) &&
      sizeof(CGrGlbls)==10507 && offset(CGrGlbls.sprite_hash)==80 &&
      offset(CGrGlbls.vga_text_cache)==104 && offset(CGrGlbls.circle_hi)==6312 &&
      GR_WIDTH==640 && GR_HEIGHT==480 && TEXT_ROWS==text.rows && TEXT_COLS==text.cols &&
      SPHT_ELEM_CODE==1 && GR_PEN_BRUSHES_NUM==64 && GR_SCRN_ZOOM_MAX==8 &&
      gr.text_base && gr.dc && gr.dc2 && gr.sprite_hash && gr.vga_text_cache;
}

"Adam graphics %d %d %d %d %d DONE\n",AdamSpriteTypes,AdamSpriteLists,
                                    AdamSpriteBitMap,AdamSpriteSettings,
                                    AdamGraphicsGlobals;
#else
public U32 *AdamGraphicsTextBase()
{
  if (offset(CGrGlbls.text_base)==64 && TEXT_ROWS==text.rows)
    return gr.text_base;
  return NULL;
}
#endif
