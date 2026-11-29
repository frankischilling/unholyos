#include "CtrlsBttn.hpp"
#include "../Gr/GrExt.hpp"
#include "../../Kernel/KernelB.hpp"

constexpr int64_t FONT_WIDTH = 8, FONT_HEIGHT = 8;

extern "C" void DrawCtrlBttnHC(), LeftClickCtrlBttnHC();

extern "C" void DrawCtrlBttnCpp(CDC *dc, CCtrl *c)
{
  auto *s = static_cast<CCtrlBttnState *>(c->state);
  auto width = c->right - c->left + 1, height = c->bottom - c->top + 1;

  dc->color = {{BLACK, 0}, {0, 0}};
  GrRectCpp(dc, c->left, c->top, width, height);
  auto *st = LstSub(s->state, s->state_texts);
  if (!st)
    st = s->state_texts;
  dc->color = s->state_colors[s->state];
  int64_t l = StrLen(st);
  GrRectCpp(dc, c->left + BTTN_BORDER, c->top + BTTN_BORDER,
            width - BTTN_BORDER * 2, height - BTTN_BORDER * 2);
  dc->color.c0.color ^= WHITE;
  dc->color.c1.color ^= WHITE;
  uint64_t arg = reinterpret_cast<uintptr_t>(st);
  GrPrintCpp(dc, (c->left + c->right + 1 - l * FONT_WIDTH) >> 1,
             (c->top + c->bottom + 1 - FONT_HEIGHT) >> 1, "%s", 1, &arg);
}

extern "C" void LeftClickCtrlBttnCpp(CCtrl *c, int64_t, int64_t, bool down)
{
  auto *s = static_cast<CCtrlBttnState *>(c->state);
  if (down) {
    s->state++;
    if (s->state == s->num_states)
      s->state = 0;
  }
}

extern "C" CCtrl *CtrlBttnNewCpp(int64_t x, int64_t y, int64_t width,
                                 int64_t height, int64_t num_states,
                                 const char *state_texts,
                                 const CColorROPU32 *state_colors,
                                 CCtrlBttnState *_s)
{
  if (width < 0) {
    int64_t l = 1;
    for (int64_t i = 0; i < num_states; i++)
      if (auto *st = LstSub(i, state_texts)) {
        int64_t j = StrLen(st);
        if (j > l)
          l = j;
      }
    width = BTTN_BORDER * 4 + l * FONT_WIDTH;
  }
  if (height < 0)
    height = BTTN_BORDER * 4 + FONT_HEIGHT;

  auto *task = CurrentTask();
  auto *res = reinterpret_cast<CCtrl *>(CAlloc(sizeof(CCtrl), task->data_heap));
  if (!res)
    return nullptr;
  auto *s = _s;
  if (s) {
    MemSet(s, 0, sizeof(CCtrlBttnState));
  } else {
    s = reinterpret_cast<CCtrlBttnState *>(
        CAlloc(sizeof(CCtrlBttnState), task->data_heap));
    if (!s) {
      Free(res);
      return nullptr;
    }
    s->flags = BTF_DONT_FREE;
  }
  s->num_states = num_states;
  s->state_texts = state_texts;
  s->state_colors = state_colors;
  res->win_task = task;
  res->flags = CTRLF_SHOW;
  res->type = CTRLT_GENERIC;
  res->state = s;
  res->draw_it = reinterpret_cast<uintptr_t>(DrawCtrlBttnHC);
  res->left_click = reinterpret_cast<uintptr_t>(LeftClickCtrlBttnHC);
  res->left = x;
  res->top = y;
  res->right = int64_t(uint64_t(x) + width - 1);
  res->bottom = int64_t(uint64_t(y) + height - 1);
  QueIns(*res, *task->last_ctrl);
  return res;
}

extern "C" void CtrlBttnDelCpp(CCtrl *c)
{
  QueRem(*c);
  // TempleOS tests the control flags here. BTF_DONT_FREE shares CTRLF_SHOW.
  if (!(c->flags & BTF_DONT_FREE))
    Free(c->state);
  Free(c);
}
