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

struct [[gnu::packed]] CEdSong
{
  char tag[512],song[512];
};

struct [[gnu::packed]] CEdHtmlCode
{
  char tag[512];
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
static_assert(sizeof(CEdPageSetting1)==513 && offsetof(CEdPageSetting1,winrel)==512);
static_assert(sizeof(CEdCursorMovement)==1033 && offsetof(CEdCursorMovement,right_exp)==512 &&
              offsetof(CEdCursorMovement,left_x)==1024 && offsetof(CEdCursorMovement,quote)==1032);
static_assert(sizeof(CEdTree)==521 && offsetof(CEdTree,indent)==512 &&
              offsetof(CEdTree,collapsed)==520);
