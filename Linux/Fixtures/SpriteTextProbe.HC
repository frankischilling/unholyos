U8 *text_buf;
I64 text_n;

I64 TextProbePack(CSpritePtStr *ps,I64 type,I64 x,I64 y,U8 *st)
{
  ps->type=type;
  ps->x1=x;
  ps->y1=y;
  StrCpy(ps->st,st);
  return sizeof(CSpritePtStr)+StrLen(st)+1;
}

U0 SpriteTextProbe()
{
  CDC *dc=DCNew(160,128);
  U8 *list=CAlloc(128);
  I64 frame,size,bytes=dc->width_internal*dc->height,ok=0,checks=0;
  I64 flags=dc->flags|DCF_TRANSFORMATION|DCF_SYMMETRY|DCF_JUST_MIRROR;
  dc->x=5;
  dc->y=7;
  dc->z=3;
  text_n=8;
  text_buf=MAlloc(text_n*bytes);
  for (frame=0;frame<text_n;frame++) {
    dc->flags=flags;
    DCFill(dc,WHITE);
    dc->color=BLUE;
    switch (frame) {
      case 0:
        ok=GrPutChar3(dc,3,5,17,'G') &&
            GrPrint3(dc,15,22,19,"C:%d %s",7,"T")==5 &&
            GrPrint3(dc,15,35,2,"zero")==4;
        break;
      case 1:
        ok=GrVPrint(dc,6,5,"%s","A$SX,2$B\nC\tD")==4 &&
            GrVPrint3(dc,65,8,6,"%s\n%c\t%s","V",'Y',"Z")==3;
        break;
      case 2:
        ok=GrTextBox3(dc,9,11,4,"A\tBOX\nROW") &&
            GrTextBox3(dc,15,83,4,"",4);
        break;
      case 3:
        ok=GrTextDiamond3(dc,72,53,5,"\tLINE \r\n\n T ",4) &&
            GrTextDiamond3(dc,124,99,8,"");
        break;
      case 4:
        ok=!GrTextBox3(dc,4,4,0,NULL) &&
            !GrTextDiamond3(dc,4,4,0,NULL);
        break;
      case 5:
        ok=TextProbePack(list,SPT_TEXT,10,13,"Packed\n%d")==19 &&
            sizeof(CSpritePt)==9 && sizeof(CSpritePtStr)==9;
        Sprite3(dc,4,5,9,list,TRUE);
        break;
      case 6:
        size=TextProbePack(list,SPT_TEXT_BOX,9,14,"Box\tY");
        size+=TextProbePack(list+size,SPT_TEXT,10,63,"NEXT");
        list[size]=SPT_END;
        ok=SpriteSize(list)==size+1;
        Sprite3(dc,4,5,0,list);
        break;
      case 7:
        size=TextProbePack(list,SPT_TEXT_DIAMOND,71,46," WIDE \n   X");
        list[size]=SPT_END;
        ok=SpriteSize(list)==size+1;
        Sprite3(dc,4,5,-3,list);
        break;
    }
    if (ok && dc->flags==flags && dc->color==BLUE)
      checks|=1<<frame;
    MemCpy(text_buf+frame*bytes,dc->body,bytes);
  }
  " GRTEXT %X %d %d\n",checks,frame,bytes;
  " TEXTBUF %X %X %X\n",text_buf,&text_n,&text_buf;
  DCDel(dc);
  Free(list);
}

SpriteTextProbe;
