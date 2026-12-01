#include "DolDoc.hpp"
#include "DocWidgetWiz.hpp"

extern "C" uint64_t WizDocForm(uint8_t *data, const char *name, int64_t flags,
                               const char *header, const char *footer);

static constexpr char ctrl_L_footer[]=
    "\n$MU-X+Q,\"Abort\",LE=DOCM_CANCEL$\n"
    "\n\n$LK+PU,\"Click for Help\",A=\"FI:::/Doc/Widget.DD\"$\n";

static int64_t PopUpLinkType(bool include_anchor)
{
  auto *doc=DocNewCpp(nullptr,nullptr);
  if (!doc)
    return DOCM_CANCEL;
  DocPrintCpp(doc,"$PURPLE$$TX+CX,\"Link Type Menu\"$\n"
      "\n$LTBLUE$$MU,\"To file\",LE=LK_FILE$\n"
      "$MU,\"To anchor in file\",LE=LK_FILE_ANCHOR$\n"
      "$MU,\"To str in file\",LE=LK_FILE_FIND$\n"
      "$MU,\"To line in file\",LE=LK_FILE_LINE$\n"
      "$MU,\"To man page\",LE=LK_MAN_PAGE$\n"
      "$MU,\"To plain-text file\",LE=LK_PLAIN$\n"
      "$MU,\"To str in plain-text file\",LE=LK_PLAIN_FIND$\n"
      "$MU,\"To line in plain-text file\",LE=LK_PLAIN_LINE$\n"
      "$MU,\"To Bible chapter line and verse\",LE=LK_BIBLE_FIND$\n"
      "$MU,\"To Dictionary Definition\",LE=LK_DEF$\n"
      "$MU,\"To Help Index\",LE=LK_HELP_INDEX$\n"
      "$MU,\"To Addr\",LE=LK_ADDR$\n",0,nullptr);
  if (include_anchor)
    DocPrintCpp(doc,"$MU,\"Place Anchor\",LE=LK_PLACE_ANCHOR$\n",0,nullptr);
  DocPrintCpp(doc,ctrl_L_footer,0,nullptr);
  const auto res=PopUpMenuCpp(doc,0);
  DocDelCpp(doc);
  return res;
}

static bool GetLink(int64_t type,char **tag,char **link,bool *pop_up,
                    bool *quote,char **html_link)
{
  constexpr const char *forms[]{
    "CEdFileLink", "CEdFileAnchorLink", "CEdFileFindLink", "CEdFileLineLink",
    "CEdManPageLink", "CEdFileLink", "CEdFileFindLink", "CEdFileLineLink",
    "CEdBibleLink", "CEdDefLink", "CEdManPageLink", "CEdAddrLink",
  };
  const char *form;
  if (type==LK_PLACE_ANCHOR)
    form="CEdPlaceAnchor";
  else if (type>=LK_FILE && type<=LK_ADDR)
    form=forms[type];
  else
    return false;

  auto *heap=CurrentTask()->data_heap;
  auto *e=reinterpret_cast<CEdFileLink *>(CAlloc(sizeof(CEdFileLink),heap));
  if (!e)
    return false;
  e->num=1;
  if (type==LK_ADDR)
    e->num=DFT_ADDR_LINK_BIN_SIZE;
  else if (type==LK_DEF)
    e->num=-1;
  const bool accepted=WizDocForm(reinterpret_cast<uint8_t *>(e),form,0,nullptr,
                                 ctrl_L_footer);
  if (accepted) {
    const uint64_t file=reinterpret_cast<uintptr_t>(e->file);
    const uint64_t aux=reinterpret_cast<uintptr_t>(e->aux);
    const uint64_t file_aux_num[]{file,aux,uint64_t(e->num)};
    const uint64_t file_num[]{file,uint64_t(e->num)};
    const uint64_t aux_num[]{aux,uint64_t(e->num)};
    const char *dft_tag=e->aux;
    switch (type) {
      case LK_FILE:
      case LK_PLAIN:
        dft_tag=e->file;
        *link=MStrPrintCpp(type==LK_FILE?"FI:%s":"PI:%s",1,&file);
        break;
      case LK_FILE_ANCHOR:
        *link=MStrPrintCpp("FA:%s,%s",2,file_aux_num);
        break;
      case LK_FILE_FIND:
        *link=e->num==1?MStrPrintCpp("FF:%s,%s",2,file_aux_num):
                         MStrPrintCpp("FF:%s,%s:%d",3,file_aux_num);
        break;
      case LK_PLAIN_FIND:
        *link=e->num==1?MStrPrintCpp("PF:%s,%s",2,file_aux_num):
                         MStrPrintCpp("PF:%s,%s:%d",3,file_aux_num);
        break;
      case LK_FILE_LINE:
      case LK_PLAIN_LINE:
        dft_tag=e->file;
        *link=MStrPrintCpp(type==LK_FILE_LINE?"FL:%s,%d":"PL:%s,%d",2,file_num);
        break;
      case LK_MAN_PAGE:
        *link=MStrPrintCpp("MN:%s",1,&aux);
        break;
      case LK_PLACE_ANCHOR:
        if (e->hide)
          dft_tag="";
        *link=StrNew(e->aux,heap);
        break;
      case LK_BIBLE_FIND: {
        const uint64_t args[]{uint64_t(e->book),
          reinterpret_cast<uintptr_t>("ST_BIBLE_BOOKS"),aux};
        if (!*e->tag)
          *tag=MStrPrintCpp("%Z,%s",3,args);
        *link=MStrPrintCpp("BF:%Z,%s",3,args);
        break;
      }
      case LK_DEF:
        *link=e->num<0?MStrPrintCpp("DN:%s",1,&aux):
                        MStrPrintCpp("DN:%s,%d",2,aux_num);
        break;
      case LK_HELP_INDEX:
        *link=MStrPrintCpp("HI:%s",1,&aux);
        break;
      case LK_ADDR:
        if (e->num==DFT_ADDR_LINK_BIN_SIZE)
          *link=MStrPrintCpp("AD:%s",1,&aux);
        else {
          if (!*e->tag)
            *tag=MStrPrintCpp("%s,%d",2,aux_num);
          *link=MStrPrintCpp("AD:%s,%d",2,aux_num);
        }
        break;
    }
    if (!*tag)
      *tag=StrNew(*e->tag?e->tag:dft_tag,heap);
    if (*e->html_link)
      *html_link=StrNew(e->html_link,heap);
    *pop_up=e->pop_up;
    *quote=e->quote;
  }
  Free(e);
  return accepted && *tag && *link;
}

static void EdInsLink(CDoc *doc)
{
  char *tag=nullptr,*link=nullptr,*html_link=nullptr,*st=nullptr;
  bool pop_up=false,quote=false;
  const auto type=PopUpLinkType(true);
  if (type>=0 && GetLink(type,&tag,&link,&pop_up,&quote,&html_link)) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(pop_up?"+PU":""),
      reinterpret_cast<uintptr_t>(tag),reinterpret_cast<uintptr_t>(link),
      reinterpret_cast<uintptr_t>(html_link)};
    if (type==LK_PLACE_ANCHOR)
      st=html_link?MStrPrintCpp("$AN,\"%$Q\",A=\"%$Q\",HTML=\"%$Q\"$",3,args+1):
                   MStrPrintCpp("$AN,\"%$Q\",A=\"%$Q\"$",2,args+1);
    else
      st=html_link?MStrPrintCpp("$LK%s,\"%$Q\",A=\"%$Q\",HTML=\"%$Q\"$",4,args):
                   MStrPrintCpp("$LK%s,\"%$Q\",A=\"%$Q\"$",3,args);
    if (st) {
      const uint64_t arg=reinterpret_cast<uintptr_t>(st);
      DocPrintCpp(doc,quote?"%$Q":"%s",1,&arg);
    }
  }
  Free(tag);
  Free(link);
  Free(html_link);
  Free(st);
}

constexpr int64_t WIZ_HIGHLIGHT_ON=DOCT_ERROR+1,WIZ_HIGHLIGHT_OFF=DOCT_ERROR+2;

static int64_t PopUpWidgetType()
{
  auto *doc=DocNewCpp(nullptr,nullptr);
  if (!doc)
    return DOCM_CANCEL;
  DocPrintCpp(doc,"$PURPLE$$TX+CX,\"Text Widgets Menu\"$\n\n$LTBLUE$",0,nullptr);
  const struct { const char *name; int64_t type; } widgets[]{
    {"Link",DOCT_LINK}, {"Text",DOCT_TEXT}, {"Tree Branch",DOCT_TREE},
    {"Color",DOCT_FOREGROUND}, {"Page Settings",DOCT_PAGE_LEN},
    {"Cursor Movement",DOCT_CURSOR_MOVEMENT}, {"Macro",DOCT_MACRO},
    {"Bttn",DOCT_BTTN}, {"Check Box",DOCT_CHECK_BOX}, {"List",DOCT_LST},
    {"Menu Val",DOCT_MENU_VAL}, {"Data",DOCT_DATA}, {"Hex Edit",DOCT_HEX_ED},
    {"Syntax Highlight ON",WIZ_HIGHLIGHT_ON}, {"Syntax Highlight OFF",WIZ_HIGHLIGHT_OFF},
    {"HTML",DOCT_HTML_CODE}, {"Song",DOCT_SONG},
  };
  for (const auto &widget : widgets) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(widget.name),uint64_t(widget.type)};
    DocPrintCpp(doc,"$MU,\"%s\",LE=%d$\n",2,args);
  }
  DocPrintCpp(doc,ctrl_L_footer,0,nullptr);
  const auto res=PopUpMenuCpp(doc,0);
  DocDelCpp(doc);
  return res;
}

extern "C" void EdInsWidgetWizCpp(CDoc *doc)
{
  switch (PopUpWidgetType()) {
    case DOCT_LINK:
      EdInsLink(doc);
      break;
    case WIZ_HIGHLIGHT_ON:
      DocPrintCpp(doc,"$HL,1$",0,nullptr);
      break;
    case WIZ_HIGHLIGHT_OFF:
      DocPrintCpp(doc,"$HL,0$",0,nullptr);
      break;
  }
}

static int64_t PopUpSpriteType()
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  DocPrintCpp(doc, "$PURPLE$$TX+CX,\"Graphic Sprite Resource Menu\"$\n"
                   "$LK+PU+CX,\"Click for Help\",A=\"FI:::/Doc/Resource.DD.Z\"$\n\n"
                   "$LTBLUE$$MU,\"Make Sprite\",LE=0$$FG$\t Start by making a sprite.\n"
                   "$LTBLUE$$MU,\"Ptr to Sprite\",LE=1$$FG$\t Insert pointer into src code.\n"
                   "$LTBLUE$$MU,\"Duplicate Sprite\",LE=2$$FG$ Make dup image for in a doc.\n"
                   "$LTBLUE$$MU,\"Sprite Size\",LE=3$$FG$\t Insert size of a sprite into src code.\n"
                   "$LTBLUE$$MU,\"Sprite Macro\",LE=4$$FG$\t Create icon with auto-text payload.\n"
                   "$LTBLUE$$MU,\"Sprite Menu Item\",LE=5$$FG$ Create icon with numeric payload.\n"
                   "$LTBLUE$$MU,\"Sprite Link\",LE=6$$FG$\t Create icon with link payload.\n\n"
                   "$LTBLUE$$MU,\"Abort\",LE=DOCM_CANCEL$\n\n", 0, nullptr);
  const auto res = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return res;
}

extern "C" char *EdSpriteCpp(int64_t bin_num)
{
  const uint64_t arg = bin_num;
  if (PopUpSpriteType() == 0)
    return MStrPrintCpp("$SP,\"<%d>\",BI=%%d$", 1, &arg);
  return nullptr;
}
