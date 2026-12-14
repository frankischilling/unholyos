#pragma once

#include <stddef.h>
#include <stdint.h>

// DocWidgetWiz.HC gives the link forms the same field layout.
struct [[gnu::packed]] CEdFileLink
{
  char tag[512],file[512];
  int64_t book;
  char aux[512];
  int64_t num;
  char html_link[512];
  uint8_t pop_up,quote,hide;
};

static_assert(sizeof(CEdFileLink)==2067 && offsetof(CEdFileLink,file)==512 &&
              offsetof(CEdFileLink,book)==1024 && offsetof(CEdFileLink,aux)==1032 &&
              offsetof(CEdFileLink,num)==1544 && offsetof(CEdFileLink,html_link)==1552 &&
              offsetof(CEdFileLink,pop_up)==2064 && offsetof(CEdFileLink,hide)==2066);

struct [[gnu::packed]] CEdText
{
  char tag[512];
  uint8_t left_x,center_x,right_x,margin_rel,blink,invert,underline,tree,collapsed;
  char scroll_x[512],shift_x[512],shift_y[512],define_str[512],html_link[512];
};

struct [[gnu::packed]] CEdPageSetting1
{
  char val[512];
  uint8_t winrel;
};

struct [[gnu::packed]] CEdCursorMovement
{
  char left_exp[512],right_exp[512];
  uint8_t left_x,center_x,right_x,margin_rel,top_y,center_y,bottom_y,page_rel,quote;
};

struct [[gnu::packed]] CEdDataNum
{
  char fmt_str[512];
  int64_t len;
  uint8_t term,remalloc,refresh,update;
};

struct [[gnu::packed]] CEdSong
{
  char tag[512],song[512];
};

struct [[gnu::packed]] CEdHtmlCode
{
  char tag[512];
};

struct [[gnu::packed]] CEdMacroMenu
{
  char tag[512],left_macro[512],left_exp[512];
  uint8_t popup,left_is_in_str,left_x,center_x,right_x,margin_rel,blink,invert,underline,escape;
  char scroll_x[512],shift_x[512],shift_y[512];
};

struct [[gnu::packed]] CEdBttn
{
  char tag[512];
  uint8_t popup,left_x,center_x,right_x,margin_rel,escape;
  char left_macro[512];
  uint8_t left_is_in_str;
  char left_exp[512];
  uint8_t quote;
};

struct [[gnu::packed]] CEdCheckBox
{
  char tag[512];
  uint8_t refresh;
  int64_t type;
};

struct [[gnu::packed]] CEdLst
{
  char tag[512],define_str[512];
  uint8_t refresh;
  int64_t type;
};

struct [[gnu::packed]] CEdHexEd
{
  int64_t cnt,cols;
  uint8_t zero,refresh;
};

struct [[gnu::packed]] CEdBin
{
  char tag[512];
  int64_t bin_num;
  char bin_ptr_link_file[512];
  int64_t bin_ptr_link_bin_num;
  char bin_ptr_link_tag[512];
};

struct [[gnu::packed]] CEdMacroSprite
{
  char tag[512],exp[512];
  uint8_t escape,popup,is_in_str;
};

struct [[gnu::packed]] CEdTree
{
  char tag[512];
  int64_t indent;
  uint8_t collapsed;
};

static_assert(sizeof(CEdText)==3081 && offsetof(CEdText,left_x)==512 &&
              offsetof(CEdText,scroll_x)==521 && offsetof(CEdText,shift_x)==1033 &&
              offsetof(CEdText,shift_y)==1545 && offsetof(CEdText,define_str)==2057 &&
              offsetof(CEdText,html_link)==2569);
static_assert(sizeof(CEdSong)==1024 && offsetof(CEdSong,song)==512);
static_assert(sizeof(CEdHtmlCode)==512);
static_assert(sizeof(CEdMacroMenu)==3082 && offsetof(CEdMacroMenu,left_macro)==512 &&
              offsetof(CEdMacroMenu,left_exp)==1024 && offsetof(CEdMacroMenu,popup)==1536 &&
              offsetof(CEdMacroMenu,scroll_x)==1546 && offsetof(CEdMacroMenu,shift_y)==2570);
static_assert(sizeof(CEdBttn)==1544 && offsetof(CEdBttn,left_macro)==518 &&
              offsetof(CEdBttn,left_is_in_str)==1030 && offsetof(CEdBttn,left_exp)==1031 &&
              offsetof(CEdBttn,quote)==1543);
static_assert(sizeof(CEdCheckBox)==521 && offsetof(CEdCheckBox,type)==513);
static_assert(sizeof(CEdLst)==1033 && offsetof(CEdLst,define_str)==512 && offsetof(CEdLst,type)==1025);
static_assert(sizeof(CEdHexEd)==18 && offsetof(CEdHexEd,cols)==8 && offsetof(CEdHexEd,zero)==16);
static_assert(sizeof(CEdBin)==1552 && offsetof(CEdBin,bin_num)==512 &&
              offsetof(CEdBin,bin_ptr_link_file)==520 && offsetof(CEdBin,bin_ptr_link_bin_num)==1032 &&
              offsetof(CEdBin,bin_ptr_link_tag)==1040);
static_assert(sizeof(CEdMacroSprite)==1027 && offsetof(CEdMacroSprite,exp)==512 &&
              offsetof(CEdMacroSprite,escape)==1024 && offsetof(CEdMacroSprite,is_in_str)==1026);
static_assert(sizeof(CEdPageSetting1)==513 && offsetof(CEdPageSetting1,winrel)==512);
static_assert(sizeof(CEdCursorMovement)==1033 && offsetof(CEdCursorMovement,right_exp)==512 &&
              offsetof(CEdCursorMovement,left_x)==1024 && offsetof(CEdCursorMovement,quote)==1032);
static_assert(sizeof(CEdDataNum)==524 && offsetof(CEdDataNum,len)==512 &&
              offsetof(CEdDataNum,term)==520 && offsetof(CEdDataNum,update)==523);
static_assert(sizeof(CEdTree)==521 && offsetof(CEdTree,indent)==512 &&
              offsetof(CEdTree,collapsed)==520);
