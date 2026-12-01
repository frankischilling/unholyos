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
