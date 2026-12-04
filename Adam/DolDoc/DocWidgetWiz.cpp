#include "DolDoc.hpp"
#include "DocWidgetWiz.hpp"
#include "../../Compiler/CompilerA.hpp"

extern "C" uint64_t WizDocForm(uint8_t *data, const char *name, int64_t flags,
                               const char *header, const char *footer);
extern "C" int64_t WizPopUpColor(const char *header,uint8_t allow_transparent,uint8_t allow_dft);
extern "C" uint64_t WizPopUpOk(const char *header,const char *footer);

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

struct CWidgetChoice { const char *name; int64_t type; };

template <size_t N>
static int64_t PopUpWidgetMenu(const char *title,const CWidgetChoice (&widgets)[N])
{
  auto *doc=DocNewCpp(nullptr,nullptr);
  if (!doc)
    return DOCM_CANCEL;
  const uint64_t heading=reinterpret_cast<uintptr_t>(title);
  DocPrintCpp(doc,"$PURPLE$$TX+CX,\"%s\"$\n\n$LTBLUE$",1,&heading);
  for (const auto &widget : widgets) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(widget.name),uint64_t(widget.type)};
    DocPrintCpp(doc,"$MU,\"%s\",LE=%d$\n",2,args);
  }
  DocPrintCpp(doc,ctrl_L_footer,0,nullptr);
  const auto res=PopUpMenuCpp(doc,0);
  DocDelCpp(doc);
  return res;
}

static int64_t PopUpColorType()
{
  constexpr CWidgetChoice types[]{
    {"Foreground",DOCT_FOREGROUND}, {"Background",DOCT_BACKGROUND},
    {"Default Foreground",DOCT_DFT_FOREGROUND}, {"Default Background",DOCT_DFT_BACKGROUND},
  };
  return PopUpWidgetMenu("Color Type Menu",types);
}

static int64_t PopUpPageSettingType()
{
  constexpr CWidgetChoice types[]{
    {"Page Length",DOCT_PAGE_LEN}, {"Page Header",DOCT_HEADER}, {"Page Footer",DOCT_FOOTER},
    {"Left Margin",DOCT_LEFT_MARGIN}, {"Right Margin",DOCT_RIGHT_MARGIN},
  };
  return PopUpWidgetMenu("Page Setting Menu",types);
}

static void EdInsColor(CDoc *doc)
{
  const auto type=PopUpColorType();
  if (type<0)
    return;
  const auto col=WizPopUpColor(nullptr,false,true);
  const uint64_t args[]{uint64_t(type),reinterpret_cast<uintptr_t>("ST_DOC_CMDS"),uint64_t(col)};
  if (col==DOC_DFT)
    DocPrintCpp(doc,"$%Z$",2,args);
  else if (col>=0)
    DocPrintCpp(doc,"$%Z,%d$",3,args);
}

static void EdInsPageSetting(CDoc *doc)
{
  const auto type=PopUpPageSettingType();
  if (type<0)
    return;
  auto *e=reinterpret_cast<CEdPageSetting1 *>(CAlloc(sizeof(CEdPageSetting1),CurrentTask()->data_heap));
  if (!e)
    return;
  const char *form=type==DOCT_RIGHT_MARGIN || type==DOCT_PAGE_LEN ? "CEdPageSetting2" : "CEdPageSetting1";
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),form,0,nullptr,nullptr)) {
    const char *value=*e->val ? e->val : "0";
    const uint64_t args[]{uint64_t(type),reinterpret_cast<uintptr_t>("ST_DOC_CMDS"),
                         reinterpret_cast<uintptr_t>(value)};
    if (e->winrel)
      DocPrintCpp(doc,"$%Z+WR,%s$",3,args);
    else if (*e->val)
      DocPrintCpp(doc,"$%Z,%s$",3,args);
    else
      DocPrintCpp(doc,"$%Z$",2,args);
  }
  Free(e);
}

constexpr int64_t WIZ_HIGHLIGHT_ON=DOCT_ERROR+1,WIZ_HIGHLIGHT_OFF=DOCT_ERROR+2;

static int64_t PopUpWidgetType()
{
  constexpr CWidgetChoice widgets[]{
    {"Link",DOCT_LINK}, {"Text",DOCT_TEXT}, {"Tree Branch",DOCT_TREE},
    {"Color",DOCT_FOREGROUND}, {"Page Settings",DOCT_PAGE_LEN},
    {"Cursor Movement",DOCT_CURSOR_MOVEMENT}, {"Macro",DOCT_MACRO},
    {"Bttn",DOCT_BTTN}, {"Check Box",DOCT_CHECK_BOX}, {"List",DOCT_LST},
    {"Menu Val",DOCT_MENU_VAL}, {"Data",DOCT_DATA}, {"Hex Edit",DOCT_HEX_ED},
    {"Syntax Highlight ON",WIZ_HIGHLIGHT_ON}, {"Syntax Highlight OFF",WIZ_HIGHLIGHT_OFF},
    {"HTML",DOCT_HTML_CODE}, {"Song",DOCT_SONG},
  };
  return PopUpWidgetMenu("Text Widgets Menu",widgets);
}

struct CWidgetOption { uint8_t enabled; const char *text; };

template <size_t N>
static void WidgetOptions(char *end,const CWidgetOption (&options)[N])
{
  for (const auto &opt : options)
    if (opt.enabled) {
      const auto size=StrLen(opt.text);
      MemCpy(end,opt.text,size);
      end+=size;
    }
  *end=0;
}

static void EdInsText(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdText *>(CAlloc(sizeof(CEdText),CurrentTask()->data_heap));
  if (!e)
    return;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdText",0,nullptr,ctrl_L_footer)) {
    const CWidgetOption options[]{
      {e->left_x,"+LX"}, {e->center_x,"+CX"}, {e->right_x,"+RX"},
      {e->margin_rel,"+MRX"}, {e->blink,"+BK"}, {e->invert,"+IV"},
      {e->underline,"+UL"},
      {e->tree,"+TR"}, {e->collapsed,"+C"},
    };
    char flags[32];
    WidgetOptions(flags,options);
    const uint64_t tag=reinterpret_cast<uintptr_t>(e->tag);
    const uint64_t define=reinterpret_cast<uintptr_t>(e->define_str);
    const uint64_t html=reinterpret_cast<uintptr_t>(e->html_link);
    auto *tag_text=MStrPrintCpp("%q",1,&tag);
    auto *define_text=*e->define_str?MStrPrintCpp("%q",1,&define):nullptr;
    auto *html_text=*e->html_link?MStrPrintCpp("%q",1,&html):nullptr;
    if (tag_text && (!*e->define_str || define_text) && (!*e->html_link || html_text)) {
      const uint64_t args[]{reinterpret_cast<uintptr_t>(flags),
        reinterpret_cast<uintptr_t>(tag_text),
        reinterpret_cast<uintptr_t>(*e->shift_x?",SX=":""),reinterpret_cast<uintptr_t>(e->shift_x),
        reinterpret_cast<uintptr_t>(*e->shift_y?",SY=":""),reinterpret_cast<uintptr_t>(e->shift_y),
        reinterpret_cast<uintptr_t>(*e->scroll_x?",SCX=":""),reinterpret_cast<uintptr_t>(e->scroll_x),
        reinterpret_cast<uintptr_t>(define_text?",D=\"":""),
        reinterpret_cast<uintptr_t>(define_text?define_text:""),
        reinterpret_cast<uintptr_t>(define_text?"\"":""),
        reinterpret_cast<uintptr_t>(html_text?",HTML=\"":""),
        reinterpret_cast<uintptr_t>(html_text?html_text:""),
        reinterpret_cast<uintptr_t>(html_text?"\"":"")};
      DocPrintCpp(doc,"$TX%s,\"%$Q\"%s%s%s%s%s%s%s%$Q%s%s%$Q%s$",14,args);
    }
    Free(tag_text);
    Free(define_text);
    Free(html_text);
  }
  Free(e);
}

static void EdInsSong(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdSong *>(CAlloc(sizeof(CEdSong),CurrentTask()->data_heap));
  if (!e)
    return;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdSong",0,nullptr,ctrl_L_footer)) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(e->tag),reinterpret_cast<uintptr_t>(e->song)};
    DocPrintCpp(doc,"$SO,\"%$Q\",A=\"%s\"$",2,args);
  }
  Free(e);
}

static void EdInsHtml(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdHtmlCode *>(CAlloc(sizeof(CEdHtmlCode),CurrentTask()->data_heap));
  if (!e)
    return;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdHtmlCode",0,nullptr,ctrl_L_footer)) {
    const uint64_t arg=reinterpret_cast<uintptr_t>(e->tag);
    DocPrintCpp(doc,"$HC,\"%$Q\"$",1,&arg);
  }
  Free(e);
}

static char *WidgetQuotedField(const char *prefix,const char *text,bool quote)
{
  const uint64_t arg=reinterpret_cast<uintptr_t>(text);
  auto *encoded=MStrPrintCpp("%q",1,&arg);
  if (!encoded)
    return nullptr;
  const auto mark=reinterpret_cast<uintptr_t>(quote?"\\\"":"\"");
  const uint64_t args[]{reinterpret_cast<uintptr_t>(prefix),mark,
    reinterpret_cast<uintptr_t>(encoded),mark};
  auto *field=MStrPrintCpp("%s%s%$Q%s",4,args);
  Free(encoded);
  return field;
}

static void EdInsAction(CDoc *doc,const char *command,const char *flags,
                        const char *tag,const char *left_macro,const char *left_exp,
                        const char *shift_x,const char *shift_y,const char *scroll_x,bool quote)
{
  auto *label=*tag?WidgetQuotedField(",",tag,quote):nullptr;
  auto *macro=*left_macro?WidgetQuotedField(",LM=",left_macro,quote):nullptr;
  if ((!*tag || label) && (!*left_macro || macro)) {
    const auto mark=reinterpret_cast<uintptr_t>(quote?"$$":"$");
    const uint64_t args[]{mark,reinterpret_cast<uintptr_t>(command),
      reinterpret_cast<uintptr_t>(flags),reinterpret_cast<uintptr_t>(label?label:""),
      reinterpret_cast<uintptr_t>(*left_exp?",LE=":""),reinterpret_cast<uintptr_t>(left_exp),
      reinterpret_cast<uintptr_t>(macro?macro:""),
      reinterpret_cast<uintptr_t>(*shift_x?",SX=":""),reinterpret_cast<uintptr_t>(shift_x),
      reinterpret_cast<uintptr_t>(*shift_y?",SY=":""),reinterpret_cast<uintptr_t>(shift_y),
      reinterpret_cast<uintptr_t>(*scroll_x?",SCX=":""),reinterpret_cast<uintptr_t>(scroll_x),mark};
    DocPrintCpp(doc,"%s%s%s%s%s%s%s%s%s%s%s%s%s%s",14,args);
  }
  Free(label);
  Free(macro);
}

static void EdInsMacroMenu(CDoc *doc,bool is_macro)
{
  auto *e=reinterpret_cast<CEdMacroMenu *>(CAlloc(sizeof(CEdMacroMenu),CurrentTask()->data_heap));
  if (!e)
    return;
  e->underline=e->escape=true;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdMacroMenu",0,nullptr,ctrl_L_footer) &&
      (*e->tag || is_macro)) {
    const CWidgetOption options[]{
      {e->popup,"+PU-X"}, {e->left_x,"+LX"}, {e->center_x,"+CX"}, {e->right_x,"+RX"},
      {e->margin_rel,"+MRX"}, {e->blink,"+BK"}, {e->invert,"+IV"}, {!e->underline,"-UL"},
      {!e->escape,"-X"}, {e->left_is_in_str,"+LIS"},
    };
    char flags[40];
    WidgetOptions(flags,options);
    EdInsAction(doc,is_macro?"MA":"MU",flags,e->tag,e->left_macro,e->left_exp,
                e->shift_x,e->shift_y,e->scroll_x,false);
  }
  Free(e);
}

static void EdInsBttn(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdBttn *>(CAlloc(sizeof(CEdBttn),CurrentTask()->data_heap));
  if (!e)
    return;
  e->escape=true;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdBttn",0,nullptr,ctrl_L_footer) && *e->tag) {
    const CWidgetOption options[]{
      {e->popup,"+PU-X"}, {e->left_x,"+LX"}, {e->center_x,"+CX"}, {e->right_x,"+RX"},
      {e->margin_rel,"+MRX"}, {!e->escape,"-X"}, {e->left_is_in_str,"+LIS"},
    };
    char flags[32];
    WidgetOptions(flags,options);
    EdInsAction(doc,"BT",flags,e->tag,e->left_macro,e->left_exp,"","","",e->quote);
  }
  Free(e);
}

static void EdInsCursorMovement(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdCursorMovement *>(CAlloc(sizeof(CEdCursorMovement),CurrentTask()->data_heap));
  if (!e)
    return;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdCursorMovement",0,nullptr,ctrl_L_footer)) {
    const CWidgetOption options[]{
      {e->left_x,"+LX"}, {e->center_x,"+CX"}, {e->right_x,"+RX"}, {e->margin_rel,"+MRX"},
      {e->top_y,"+TY"}, {e->center_y,"+CY"}, {e->bottom_y,"+BY"}, {e->page_rel,"+PRY"},
      {!*e->left_exp,"-LE"}, {!*e->right_exp,"-RE"},
    };
    char flags[40];
    WidgetOptions(flags,options);
    const auto quote=reinterpret_cast<uintptr_t>(e->quote?"$":"");
    const uint64_t args[]{quote,reinterpret_cast<uintptr_t>(flags),
      reinterpret_cast<uintptr_t>(*e->left_exp?",LE=":""),reinterpret_cast<uintptr_t>(e->left_exp),
      reinterpret_cast<uintptr_t>(*e->right_exp?",RE=":""),reinterpret_cast<uintptr_t>(e->right_exp),quote};
    DocPrintCpp(doc,"%s$CM%s%s%s%s%s$%s",7,args);
  }
  Free(e);
}

static void EdInsQuoted(CDoc *doc,const char *fmt,int64_t argc,const uint64_t *argv)
{
  const bool unlock=DocLock(*doc);
  auto *anchor=doc->cur_entry;
  auto *before=anchor->last;
  DocPrintCpp(doc,fmt,argc,argv);
  auto *last=doc->cur_entry->last;
  // The reference types quoted widget markup and leaves the caret after it.
  if (last!=anchor && last!=before && last->Type()==DOCT_TEXT) {
    doc->cur_entry=last;
    doc->cur_col=last->max_col;
  }
  if (unlock)
    DocUnlock(*doc);
}

static void EdInsData(CDoc *doc)
{
  constexpr int64_t DOCE_LEN_DFT=64,RT_F32=12,RT_UF32=13;
  const auto selected=PopUpPickDefineSubCpp("ST_NATURAL_TYPES");
  if (selected<0)
    return;
  auto *e=reinterpret_cast<CEdDataNum *>(CAlloc(sizeof(CEdDataNum),CurrentTask()->data_heap));
  if (!e)
    return;
  e->term=true;
  e->len=DOCE_LEN_DFT;
  auto type=selected+RT_I8;
  const bool string=type==RT_UF32;
  if (string)
    type=RT_I64;
  else if (type==RT_F32)
    type=RT_F64;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),string?"CEdDataStr":"CEdDataNum",0,nullptr,
                 ctrl_L_footer)) {
    const CWidgetOption options[]{
      {string && e->remalloc,"+M"}, {string && !e->remalloc,"-P"},
      {!e->term && !e->remalloc,"-TRM"}, {e->refresh,"+RD"}, {e->update,"+UD"},
    };
    char flags[24];
    WidgetOptions(flags,options);
    const char *name=type==RT_I64?nullptr:DefineSubCpp(type,"ST_RAW_TYPES");
    auto *text=WidgetQuotedField(",A=",e->fmt_str,true);
    if (text) {
      const uint64_t head=reinterpret_cast<uintptr_t>(flags);
      const uint64_t payload=reinterpret_cast<uintptr_t>(text);
      if (e->remalloc) {
        const uint64_t args[]{head,payload};
        EdInsQuoted(doc,"$$DA%s%s$$",2,args);
      } else {
        const uint64_t rt=reinterpret_cast<uintptr_t>(name?",RT=":"");
        const uint64_t raw=reinterpret_cast<uintptr_t>(name?name:"");
        if (e->len==DOCE_LEN_DFT) {
          const uint64_t args[]{head,rt,raw,payload};
          EdInsQuoted(doc,"$$DA%s%s%s%s$$",4,args);
        } else {
          const uint64_t args[]{head,uint64_t(e->len),rt,raw,payload};
          EdInsQuoted(doc,"$$DA%s,LEN=%d%s%s%s$$",5,args);
        }
      }
    }
    Free(text);
  }
  Free(e);
}

static void EdInsCheckBox(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdCheckBox *>(CAlloc(sizeof(CEdCheckBox),CurrentTask()->data_heap));
  if (!e)
    return;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdCheckBox",0,nullptr,ctrl_L_footer)) {
    const auto type=e->type+RT_I8;
    const char *name=type==RT_I8?nullptr:DefineSubCpp(type,"ST_RAW_TYPES");
    auto *tag=WidgetQuotedField(",",e->tag,true);
    if (tag) {
      const uint64_t args[]{reinterpret_cast<uintptr_t>(e->refresh?"+RD":""),
        reinterpret_cast<uintptr_t>(name?",RT=":""),reinterpret_cast<uintptr_t>(name?name:""),
        reinterpret_cast<uintptr_t>(tag)};
      EdInsQuoted(doc,"$$CB%s%s%s%s$$",4,args);
    }
    Free(tag);
  }
  Free(e);
}

static void EdInsLst(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdLst *>(CAlloc(sizeof(CEdLst),CurrentTask()->data_heap));
  if (!e)
    return;
  e->type=RT_I64-RT_I8;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdLst",0,nullptr,ctrl_L_footer)) {
    const auto type=e->type+RT_I8;
    const char *name=type==RT_I64?nullptr:DefineSubCpp(type,"ST_RAW_TYPES");
    auto *tag=*e->tag?WidgetQuotedField(",",e->tag,true):nullptr;
    auto *list=WidgetQuotedField(",D=",e->define_str,true);
    if ((!*e->tag || tag) && list) {
      const uint64_t args[]{reinterpret_cast<uintptr_t>(e->refresh?"+RD":""),
        reinterpret_cast<uintptr_t>(name?",RT=":""),reinterpret_cast<uintptr_t>(name?name:""),
        reinterpret_cast<uintptr_t>(tag?tag:""),reinterpret_cast<uintptr_t>(list)};
      EdInsQuoted(doc,"$$LS%s%s%s%s%s$$",5,args);
    }
    Free(tag);
    Free(list);
  }
  Free(e);
}

static void EdInsHexEd(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdHexEd *>(CAlloc(sizeof(CEdHexEd),CurrentTask()->data_heap));
  if (!e)
    return;
  e->cnt=128;
  e->cols=4;
  e->zero=true;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdHexEd",0,nullptr,ctrl_L_footer)) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(e->zero?"":"-Z"),
      reinterpret_cast<uintptr_t>(e->refresh?"+RD":""),uint64_t(e->cnt),uint64_t(e->cols)};
    EdInsQuoted(doc,"$$HX%s%s,%d,%d$$",4,args);
  }
  Free(e);
}

static void EdInsBin(CDoc *doc,int64_t bin_num,int64_t type)
{
  if (!doc)
    return;
  auto *heap=CurrentTask()->data_heap;
  auto *e=reinterpret_cast<CEdBin *>(CAlloc(sizeof(CEdBin),heap));
  if (!e)
    return;
  const uint64_t num=bin_num;
  if (auto *tag=MStrPrintCpp("<%d>",1,&num)) {
    MemCpy(e->tag,tag,StrLen(tag)+1);
    Free(tag);
  }
  e->bin_num=bin_num;
  e->bin_ptr_link_bin_num=1;
  constexpr char header[]="Note: Normally, you enter no file,\n"
      "just a bin num.  If You enter a\n"
      "file, enter a file bin num or a file\n"
      "bin tag.\n\n";
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdBin",0,header,ctrl_L_footer)) {
    const uint64_t args[]{uint64_t(type),reinterpret_cast<uintptr_t>("ST_DOC_CMDS"),
      reinterpret_cast<uintptr_t>(e->tag),uint64_t(e->bin_num),
      reinterpret_cast<uintptr_t>(e->bin_ptr_link_file),
      *e->bin_ptr_link_tag?reinterpret_cast<uintptr_t>(e->bin_ptr_link_tag):uint64_t(e->bin_ptr_link_bin_num)};
    if (*e->bin_ptr_link_file) {
      const char *fmt=*e->bin_ptr_link_tag?"$%Z,\"%$Q\",BI=%d,BP=\"%s,%s\"$":
                                           "$%Z,\"%$Q\",BI=%d,BP=\"%s,%d\"$";
      DocPrintCpp(doc,fmt,6,args);
    } else {
      const bool unlock=DocLock(*doc);
      const bool exists=e->bin_num>=0 && uint64_t(e->bin_num)<=UINT32_MAX &&
                        DocBinFindNum(*doc,uint32_t(e->bin_num));
      if (exists)
        DocPrintCpp(doc,"$%Z,\"%$Q\",BI=%d$",4,args);
      if (unlock)
        DocUnlock(*doc);
      if (!exists)
        WizPopUpOk("Invalid Binary Num",nullptr);
    }
  }
  Free(e);
}

static void EdInsTree(CDoc *doc)
{
  auto *e=reinterpret_cast<CEdTree *>(CAlloc(sizeof(CEdTree),CurrentTask()->data_heap));
  if (!e)
    return;
  e->collapsed=true;
  e->indent=2;
  if (WizDocForm(reinterpret_cast<uint8_t *>(e),"CEdTree",0,nullptr,ctrl_L_footer)) {
    const uint64_t tag=reinterpret_cast<uintptr_t>(e->tag);
    auto *text=MStrPrintCpp("%q",1,&tag);
    if (text) {
      const uint64_t args[]{reinterpret_cast<uintptr_t>(e->collapsed?"":"-C"),
        reinterpret_cast<uintptr_t>(text),uint64_t(e->indent),0-uint64_t(e->indent)};
      const bool unlock=DocLock(*doc);
      const auto flags=doc->flags;
      doc->flags|=DOCF_NO_CURSOR;
      DocPrintCpp(doc,"$TR%s,\"%$Q\"$\n$ID,%d$*\n$ID,%d$",4,args);
      DocRecalc(*doc);
      doc->flags=flags;
      if (unlock)
        DocUnlock(*doc);
    }
    Free(text);
  }
  Free(e);
}

extern "C" void EdInsWidgetWizCpp(CDoc *doc)
{
  switch (PopUpWidgetType()) {
    case DOCT_FOREGROUND:
      EdInsColor(doc);
      break;
    case DOCT_PAGE_LEN:
      EdInsPageSetting(doc);
      break;
    case DOCT_LINK:
      EdInsLink(doc);
      break;
    case DOCT_TEXT:
      EdInsText(doc);
      break;
    case DOCT_TREE:
      EdInsTree(doc);
      break;
    case DOCT_MACRO:
      EdInsMacroMenu(doc,true);
      break;
    case DOCT_MENU_VAL:
      EdInsMacroMenu(doc,false);
      break;
    case DOCT_CURSOR_MOVEMENT:
      EdInsCursorMovement(doc);
      break;
    case DOCT_BTTN:
      EdInsBttn(doc);
      break;
    case DOCT_DATA:
      EdInsData(doc);
      break;
    case DOCT_CHECK_BOX:
      EdInsCheckBox(doc);
      break;
    case DOCT_LST:
      EdInsLst(doc);
      break;
    case DOCT_HEX_ED:
      EdInsHexEd(doc);
      break;
    case DOCT_SONG:
      EdInsSong(doc);
      break;
    case WIZ_HIGHLIGHT_ON:
      DocPrintCpp(doc,"$HL,1$",0,nullptr);
      break;
    case WIZ_HIGHLIGHT_OFF:
      DocPrintCpp(doc,"$HL,0$",0,nullptr);
      break;
    case DOCT_HTML_CODE:
      EdInsHtml(doc);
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

static char *EdSpriteLink(bool *pop_up,char **html_link)
{
  char *tag=nullptr,*link=nullptr,*res=nullptr;
  bool quote=false;
  const auto type=PopUpLinkType(false);
  if (type>=0 && GetLink(type,&tag,&link,pop_up,&quote,html_link)) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(tag),reinterpret_cast<uintptr_t>(link)};
    res=MStrPrintCpp("\"%$Q\",A=\"%$Q\"",2,args);
  }
  Free(tag);
  Free(link);
  return res;
}

static char *EdSpriteFormat(const char *flags,const char *tag,const char *html_link,
                            int64_t bin_num,bool defer_num)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(flags),reinterpret_cast<uintptr_t>(tag),
                       reinterpret_cast<uintptr_t>(html_link),uint64_t(bin_num)};
  if (!defer_num) {
    if (html_link)
      return MStrPrintCpp("$SP%s,%s,HTML=\"%$Q\",BI=%d$",4,args);
    const uint64_t plain[]{args[0],args[1],args[3]};
    return MStrPrintCpp("$SP%s,%s,BI=%d$",3,plain);
  }
  auto *prefix=html_link?MStrPrintCpp("$SP%s,%s,HTML=\"%$Q\"",3,args):
                         MStrPrintCpp("$SP%s,%s",2,args);
  if (!prefix)
    return nullptr;
  constexpr char suffix[]=",BI=%d$";
  size_t size=sizeof(suffix);
  for (auto *p=prefix; *p; p++)
    size+=1+(*p=='%');
  auto *fmt=reinterpret_cast<char *>(MAlloc(size,CurrentTask()->data_heap));
  if (fmt) {
    auto *out=fmt;
    // DocSprite supplies the binary number in a second formatting pass.
    for (auto *p=prefix; *p; p++) {
      if (*p=='%')
        *out++='%';
      *out++=*p;
    }
    MemCpy(out,suffix,sizeof(suffix));
  }
  Free(prefix);
  return fmt;
}

static char *EdSprite(int64_t bin_num,bool defer_num)
{
  enum { EST_SPRITE,EST_SPRITE_PTR,EST_DUP_SPRITE,EST_SPRITE_SIZE,
         EST_SPRITE_MACRO,EST_SPRITE_MENU,EST_SPRITE_LINK };
  const auto type=PopUpSpriteType();
  if (type==EST_SPRITE) {
    const uint64_t args[]{uint64_t(bin_num),uint64_t(bin_num)};
    return defer_num?MStrPrintCpp("$SP,\"<%d>\",BI=%%d$",1,args):
                     MStrPrintCpp("$SP,\"<%d>\",BI=%d$",2,args);
  }
  if (type==EST_SPRITE_PTR || type==EST_DUP_SPRITE || type==EST_SPRITE_SIZE) {
    const auto command=type==EST_SPRITE_PTR?DOCT_INS_BIN:
                       type==EST_SPRITE_SIZE?DOCT_INS_BIN_SIZE:DOCT_SPRITE;
    EdInsBin(DocPut(),bin_num-1,command);
    return nullptr;
  }
  char flags[24],*tag=nullptr,*html_link=nullptr;
  if (type==EST_SPRITE_LINK) {
    bool pop_up=false;
    tag=EdSpriteLink(&pop_up,&html_link);
    const CWidgetOption options[]{{true,"+L"},{pop_up,"+PU"}};
    WidgetOptions(flags,options);
  } else if (type==EST_SPRITE_MACRO || type==EST_SPRITE_MENU) {
    auto *e=reinterpret_cast<CEdMacroSprite *>(CAlloc(sizeof(CEdMacroSprite),CurrentTask()->data_heap));
    if (!e)
      return nullptr;
    e->escape=true;
    const bool macro=type==EST_SPRITE_MACRO;
    if (WizDocForm(reinterpret_cast<uint8_t *>(e),macro?"CEdMacroSprite":"CEdMenuSprite",0,
                   nullptr,ctrl_L_footer)) {
      const CWidgetOption options[]{{macro,"+UL"},{macro && e->is_in_str,"+LIS"},
        {macro && e->popup,"+PU"},{e->escape,"+X"}};
      WidgetOptions(flags,options);
      const uint64_t args[]{reinterpret_cast<uintptr_t>(e->tag),reinterpret_cast<uintptr_t>(e->exp)};
      if (macro) {
        auto *text=MStrPrintCpp("%q",1,args+1);
        if (text) {
          const uint64_t encoded[]{args[0],reinterpret_cast<uintptr_t>(text)};
          tag=MStrPrintCpp("\"%$Q\",LM=\"%$Q\"",2,encoded);
          Free(text);
        }
      } else
        tag=MStrPrintCpp("\"%$Q\",LE=%s",2,args);
    }
    Free(e);
  }
  auto *res=tag?EdSpriteFormat(flags,tag,html_link,bin_num,defer_num):nullptr;
  Free(tag);
  Free(html_link);
  return res;
}

extern "C" char *EdSpriteCpp(int64_t bin_num)
{
  return EdSprite(bin_num,true);
}

extern "C" char *EdSpriteFixedCpp(int64_t bin_num)
{
  return EdSprite(bin_num,false);
}
