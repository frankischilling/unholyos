// Exercise Terry A. Davis's Code2Sprite with DolDoc source.
#define SPRITE_PARSE_N (3*4)
U8 *sprite_parse_body,*sprite_parse_again;
I64 sprite_parse_size,sprite_parse_again_size;

U0 SpriteParseProbe()
{
  CDoc *doc=DocNew,*out=DocNew,*errors=DocNew,*old_put=DocPut;
  U8 *buf,*message;
  I64 size,mask=0,first=-1;
  Bool has_message;
  DocPrint(doc,"// Sprite commands\n"
    "Color{RED}; Color{BROWN/LTBLUE}; Thick{3.75};\n"
    "PlanarSymmetry{(-5,5),(2,3)}; Transform{ON}; Transform{OFF};\n"
    "Shift{(SPRITE_PARSE_N,1-3)}; Pt{(-1.75,8)}; PolyPt{(1,2),01234567017};\n"
    "Line{(1,2),(3,4)}; PolyLine{(1,2),(3,4),(5,6)};\n"
    "Rect{(-4,5):(9,-2)}; Rect{(-4,5):(9,-2),-22.5};\n"
    "Circle{(8,9):5}; Ellipse{(1,3):(3,4),60}; Polygon{5,(1,3):(3,4),72};\n"
    "BSpline2{(1,2,3),(4,5,6),FALSE}; BSpline2{(1,2,3),(4,5,6),TRUE};\n"
    "BSpline3{(1,2,3),(4,5,6),FALSE}; BSpline3{(1,2,3),(4,5,6),TRUE};\n"
    "FloodFill{(1,2)}; FloodFill{(1,2),3>2};\n"
    "BitMap{(3,-4):(5,2),\n012af___\n0 \x1F" "bc___\n};\n"
    "Mesh{FALSE,(0,0,0),(2,0,0),(2,2,0),(0,2,0):(RED,0,1,2),(BLUE,0,2,3)};\n"
    "Mesh{TRUE,(-1,-2,3):(0,0,0),(2,0,0),(2,2,0):(BROWN/LTBLUE,0,1,2)};\n"
    "Arrow{(1,2),(3,4)}; Text{(2,3),\"Temple\" \"OS\"};\n"
    "TextBox{(2,3),\"Hello\\nWorld\"}; TextDiamond{(2,3),\"quoted \\\"text\\\"\"};\n");
  sprite_parse_body=Code2Sprite(doc,&sprite_parse_size);
  if (sprite_parse_body && sprite_parse_size==SpriteSize(sprite_parse_body)) {
    mask|=1;
    Sprite2Code(out,sprite_parse_body);
    sprite_parse_again=Code2Sprite(out,&sprite_parse_again_size);
    if (sprite_parse_again &&
        sprite_parse_again_size==SpriteSize(sprite_parse_again))
      mask|=2;
  }

  DocDel(doc);
  doc=DocNew;
  DocPrint(doc,"Pt{(1,2)}; NotASprite{(3,4)}; Pt{(5,6)};");
  size=42;
  Fs->put_doc=errors;
  "$$WW,1$$";
  buf=Code2Sprite(doc,&size);
  Fs->put_doc=old_put;
  message=DocSave(errors);
  if (buf && size)
    first=*buf;
  has_message=!!StrMatch("Expecting sprite element type name at",message);
  if (!buf && !size && has_message)
    mask|=4;
  else
    "SPERR %d %d %d %d\n",!!buf,size,first,has_message;
  Free(message);
  Free(buf);
  if (DocLock(doc)) {
    mask|=8;
    DocUnlock(doc);
  }
  DocRst(doc,TRUE);
  buf=Code2Sprite(doc,&size);
  if (buf && size==1 && !*buf)
    mask|=16;
  Free(buf);
  DocPrint(doc,"Pt");
  buf=Code2Sprite(doc);
  if (buf && !*buf)
    mask|=32;
  Free(buf);
  DocDel(errors);
  DocDel(out);
  DocDel(doc);
  "SPPARSE %X %d\n",mask,sprite_parse_size;
  "PARSEBUF %X %X %X\n",sprite_parse_body,sprite_parse_again,&sprite_parse_again_size;
}

SpriteParseProbe;
