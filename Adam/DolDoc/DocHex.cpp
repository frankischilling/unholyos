#include "DolDoc.hpp"
#include "../Gr/GrGlbls.hpp"

constexpr int HEX_ADDRESS_COLS=9;
static constexpr char hex_digits[]="0123456789ABCDEF";

static int64_t HexClamp(int64_t value,int64_t low,int64_t high)
{
  if (value<low)
    return low;
  return value>high?high:value;
}

static int64_t HexWidth(const CDocEntry &entry)
{
  return HexClamp(entry.hex_ed_width,0,INT32_MAX);
}

static bool HexExternal(const CDocEntry &entry)
{
  return (entry.base.de_flags&(DOCEF_DEREF_DATA|DOCEF_REMALLOC_DATA))==DOCEF_DEREF_DATA;
}

static uintptr_t HexAddress(const CDocEntry &entry)
{
  return HexExternal(entry)?reinterpret_cast<uintptr_t>(entry.data):
                            reinterpret_cast<uintptr_t>(&entry.data);
}

static void DocHexFindRow(const CDoc &doc,CDocHexResult &res,int64_t x,
                          int64_t y,int64_t start,int64_t width,int64_t count)
{
  const auto pos=int64_t(doc.x)-x;
  const __int128 dy=int64_t(doc.y)-y;
  auto cell=[&](int64_t at,int64_t col) {
    const __int128 dx=pos-at;
    const unsigned __int128 distance=(dx*dx+dy*dy)*64;
    if (distance<res.distance) {
      res.distance=distance;
      res.col=start*3+col;
    }
  };
  cell(HexClamp(pos,0,HEX_ADDRESS_COLS-1),0);
  auto hex=HexClamp(pos-HEX_ADDRESS_COLS,0,count*3-2);
  if (hex%3==2)
    hex--;
  cell(HEX_ADDRESS_COLS+hex,hex/3*2+hex%3);
  const auto ascii=HexClamp(pos-HEX_ADDRESS_COLS-width*3,0,count-1);
  cell(HEX_ADDRESS_COLS+width*3+ascii,count*2+ascii);
}

static void DocHexDrawRow(CTask *task,const CDocEntry &entry,int64_t x,int64_t y,
                          int64_t start,int64_t width,int64_t count,uint32_t attr,
                          bool border)
{
  // Clip once using the same window, border and screen bounds as TextChar.
  x+=task->win_left+(task->scroll_x>>3);
  y+=task->win_top+(task->scroll_y>>3);
  if (y<task->win_top-border || y>task->win_bottom+border ||
      y<0 || y>=TEXT_ROWS)
    return;
  const auto left=HexClamp(task->win_left-border,0,TEXT_COLS)-x;
  const auto right=HexClamp(task->win_right+border,-1,TEXT_COLS-1)-x;
  const auto ascii_x=HEX_ADDRESS_COLS+width*3;
  if (left>right || right<0 || left>=ascii_x+count)
    return;
  auto *row=gr.text_base+y*TEXT_COLS;
  const bool external=HexExternal(entry);
  const int64_t readable=external?entry.len:sizeof(entry.data);
  const auto *buf=external?static_cast<const uint8_t *>(entry.data):
                           reinterpret_cast<const uint8_t *>(&entry.data);
  auto read=[&](int64_t i) {
    return i<readable?buf[i]:0;
  };
  auto put=[&](int64_t col,uint8_t ch) {
    row[x+col]=attr|ch;
  };
  const uint32_t address=(entry.base.de_flags&DOCEF_ZERO_BASED)?
      start:reinterpret_cast<uintptr_t>(buf)+start;
  for (int64_t col=HexClamp(left,0,HEX_ADDRESS_COLS);col<HEX_ADDRESS_COLS && col<=right;col++)
    put(col,col==HEX_ADDRESS_COLS-1?' ':hex_digits[(address>>((7-col)*4))&15]);
  if (right>=HEX_ADDRESS_COLS) {
    const auto first=HexClamp((left-HEX_ADDRESS_COLS)/3,0,count);
    const auto end=HexClamp((right-HEX_ADDRESS_COLS)/3+1,0,count);
    for (auto i=first;i<end;i++) {
      const auto ch=read(start+i);
      const auto col=HEX_ADDRESS_COLS+i*3;
      if (col>=left)
        put(col,hex_digits[ch>>4]);
      if (col+1>=left && col+1<=right)
        put(col+1,hex_digits[ch&15]);
    }
  }
  const auto first_ascii=HexClamp(left-ascii_x,0,count);
  const auto end_ascii=HexClamp(right-ascii_x+1,0,count);
  for (auto i=first_ascii;i<end_ascii;i++) {
    const auto ch=read(start+i);
    put(ascii_x+i,(char_bmp_displayable[ch/32]&(uint32_t{1}<<(ch&31)))?ch:'.');
  }
}

extern "C" CDocHexResult DocRecalcHexCpp(CDoc *doc,CDocEntry *entry,
                                        int32_t x,int32_t y,uint32_t attr,
                                        bool draw,bool find)
{
  CDocHexResult res{INT64_MAX,0,0};
  entry->base.max_col=0;
  const auto width=HexWidth(*entry);
  const int64_t len=entry->len;
  if (width<=0 || len<=0)
    return res;
  const int64_t rows=(len-1)/width+1;
  res.rows=rows;
  entry->base.max_col=HexClamp(len*3,0,UINT32_MAX);
  if (find) {
    // All full rows have the same shape. The shorter last row can have a different nearest cell.
    if (rows>1) {
      const auto row=HexClamp(int64_t(doc->y)-y,0,rows-2);
      DocHexFindRow(*doc,res,x,y+row,row*width,width,width);
    }
    DocHexFindRow(*doc,res,x,y+rows-1,(rows-1)*width,width,len-(rows-1)*width);
  }
  if (draw) {
    auto *task=doc->win_task;
    const bool border=(entry->base.de_flags&DOCEF_BORDER_PLOT) &&
                      !(task->display_flags&DISPLAYF_NO_BORDER);
    const int64_t row0=int64_t(y)-doc->top_line_num;
    const auto scroll=task->scroll_y>>3;
    const auto first=HexClamp(-int64_t(border)-row0-scroll,0,rows);
    const auto end=HexClamp(task->win_height+border-row0-scroll,0,rows);
    const int64_t col=int64_t(x)-doc->line_start_col;
    for (auto row=first;row<end;row++) {
      const auto start=row*width;
      const auto count=HexClamp(len-start,0,width);
      DocHexDrawRow(task,*entry,col,row0+row,start,width,count,attr,border);
    }
  }
  return res;
}

extern "C" void DocHexXYCpp(CDoc *doc)
{
  const auto &entry=*reinterpret_cast<const CDocEntry *>(doc->cur_entry);
  const auto width=HexWidth(entry);
  auto col=doc->cur_col;
  doc->x=entry.base.x;
  doc->y=entry.base.y;
  if (width<=0 || col<0)
    return;
  doc->y+=col/(width*3);
  col%=width*3;
  doc->x+=HEX_ADDRESS_COLS+(col<width*2?col/2*3+(col&1):width*3+col-width*2);
}

extern "C" void EdHexInsCpp(CDoc *doc,uint8_t ch)
{
  auto &entry=*reinterpret_cast<CDocEntry *>(doc->cur_entry);
  const auto width=HexWidth(entry);
  if (width<=0 || doc->cur_col<0)
    return;
  const auto col=doc->cur_col%(width*3);
  const auto start=doc->cur_col/(width*3)*width;
  const bool ascii=col>=width*2;
  const auto i=start+(ascii?col-width*2:col/2);
  if (i>=entry.len || (!HexExternal(entry) && i>=int64_t(sizeof(entry.data))))
    return;
  auto *p=reinterpret_cast<void *>(HexAddress(entry)+i);
  if (!ascii) {
    int nibble=int(ch)-'0';
    if (nibble>9) {
      nibble=int(ch&~32)-'A'+10;
      if (nibble<10 || nibble>15)
        return;
    }
    const unsigned shift=col&1?0:4;
    uint8_t old;
    MemCpy(&old,p,1);
    ch=(old&~(15u<<shift))|(uint32_t(nibble)<<shift);
  }
  MemCpy(p,&ch,1);
  doc->cur_col++;
}

static void DocHexPrint(uint8_t *buf,int64_t cnt,const char *fmt)
{
  auto *doc=DocPut();
  if (!doc)
    return;
  const bool unlock=DocLock(*doc);
  const uint64_t args[]{uint64_t(cnt)};
  auto *entry=DocPrintCpp(doc,fmt,1,args);
  if (entry && entry->Type()==DOCT_HEX_ED) {
    reinterpret_cast<CDocEntry *>(entry)->data=buf;
    doc->cur_entry=entry->next;
    DocRecalc(*doc);
  }
  if (unlock)
    DocUnlock(*doc);
}

extern "C" void DocDmCpp(uint8_t *buf,int64_t cnt)
{
  DocHexPrint(buf,cnt,"$HX-Z,%d,16$");
}

extern "C" void DocDCpp(uint8_t *buf,int64_t cnt)
{
  DocHexPrint(buf,cnt,"$HX,%d,16$");
}
