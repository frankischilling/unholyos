#include "CtrlsSlider.hpp"
#include "../DolDoc/DolDoc.hpp"

extern "C" void TemplateCtrlSliderEmitCpp(CDoc *target, const CTemplateCS *m)
{
  auto &doc = *target;
  const auto print = [&](const char *fmt, auto... args) {
    const uint64_t argv[]{0, uint64_t(args)...};
    DocPrintCpp(&doc, fmt, sizeof...(args), argv + 1);
  };
  const auto *head =
      reinterpret_cast<const CTemplateCSSlider *>(&m->next_slider);
  const uint64_t count = m->num_sliders;
  const uint64_t global = reinterpret_cast<uintptr_t>(m->glbl_name);
  print("#define SLIDER_RANGE\t%d\n"
        "#define SLIDER_SPACING\t%d\n"
        "#define SLIDER_BORDER\t%d\n\n"
        "class CSliderState\n{\n",
        m->range, m->spacing, m->border);
  for (auto *slider = m->next_slider; slider != head; slider = slider->next)
    print("  I64 %s;\n", reinterpret_cast<uintptr_t>(slider->name));
  if (*m->glbl_name)
    print("} %s;\n", global);
  else
    print("};\n");

  print(R"(
U0 DrawCtrlSlider(CDC *dc,CCtrl *c)
{
  CSliderState *s=c->state;

  dc->color=LTRED;
  GrRect(dc, c->left,c->top,%d*SLIDER_SPACING+%d,SLIDER_SPACING*2+SLIDER_RANGE);
  dc->color=BLUE;
  GrRect(dc, c->left+SLIDER_BORDER,c->top+SLIDER_BORDER,
    %d*SLIDER_SPACING+%d-2*SLIDER_BORDER,SLIDER_SPACING*2
    +SLIDER_RANGE-2*SLIDER_BORDER);
  dc->color=BLACK;
)",
        count + 1, count, count + 1, count);
  for (uint64_t i = 0; i < count; i++)
    print(
        "  GrLine(dc,c->left+%d*SLIDER_SPACING+%d,c->top+SLIDER_SPACING,\n"
        "             "
        "c->left+%d*SLIDER_SPACING+%d,c->top+SLIDER_SPACING+SLIDER_RANGE-1);\n",
        i + 1, i, i + 1, i);
  print("  dc->color=LTRED;\n");
  for (auto *slider = m->next_slider; slider != head; slider = slider->next)
    print("  GrPrint(dc,c->left+%d*SLIDER_SPACING+%d-FONT_WIDTH/2,\n"
          "    c->top+SLIDER_SPACING+SLIDER_RANGE+3,\n"
          "    \"%%d\",s->%s*10/SLIDER_RANGE);\n",
          slider->num + 1, slider->num,
          reinterpret_cast<uintptr_t>(slider->name));
  for (auto *slider = m->next_slider; slider != head; slider = slider->next)
    print("  GrRect(dc,c->left+%d*SLIDER_SPACING+%d-3,"
          "c->top+SLIDER_SPACING+SLIDER_RANGE-1-s->%s-2,7,5);\n",
          slider->num + 1, slider->num,
          reinterpret_cast<uintptr_t>(slider->name));
  print("  dc->color=YELLOW;\n");
  for (auto *slider = m->next_slider; slider != head; slider = slider->next)
    print("  GrRect(dc,c->left+%d*SLIDER_SPACING+%d-2,"
          "c->top+SLIDER_SPACING+SLIDER_RANGE-1-s->%s-1,5,3);\n",
          slider->num + 1, slider->num,
          reinterpret_cast<uintptr_t>(slider->name));
  print(R"(}

U0 UpdateDerivedCtrlSlider(CCtrl *c)
{
  CSliderState *s=c->state;
  c->left=c->win_task->pix_width/2-(SLIDER_SPACING*3+2)/2;
  c->right=c->left+%d*SLIDER_SPACING+%d;
  c->top=c->win_task->pix_height/2-(SLIDER_SPACING*2+SLIDER_RANGE)/2;
  c->bottom=c->top+SLIDER_SPACING*2+SLIDER_RANGE;
)",
        count + 1, count);
  for (auto *slider = m->next_slider; slider != head; slider = slider->next) {
    const auto name = reinterpret_cast<uintptr_t>(slider->name);
    print("  s->%s=ClampI64(s->%s,0,SLIDER_RANGE-1);\n", name, name);
  }
  print(R"(}

U0 LeftClickSlider(CCtrl *c,I64 x,I64 y,Bool down)
{
  no_warn down;
  CSliderState *s=c->state;
)");
  for (auto *slider = m->next_slider; slider != head; slider = slider->next) {
    print(slider == m->next_slider ? "  " : "  else ");
    if (slider->next == head)
      print("\n");
    else
      print("if (x<c->left+%d*SLIDER_SPACING+%d+SLIDER_SPACING/2)\n",
            slider->num + 1, slider->num);
    print("    s->%s=SLIDER_RANGE-1-(y-(c->top+SLIDER_SPACING));\n",
          reinterpret_cast<uintptr_t>(slider->name));
  }
  print(R"(  if (c->update_derived_vals)
    (*c->update_derived_vals)(c);
}

CCtrl *SliderNew()
{
  CCtrl *c=CAlloc(sizeof(CCtrl));
  c->win_task=Fs;
  c->flags=CTRLF_SHOW|CTRLF_CAPTURE_LEFT_MS;
  c->type=CTRLT_GENERIC;
)");
  if (*m->glbl_name)
    print("  c->state=&%s;\n"
          "  MemSet(&%s,0,sizeof(CSliderState));\n",
          global, global);
  else
    print("  c->state=CAlloc(sizeof(CSliderState));\n");
  print(R"(  c->draw_it=&DrawCtrlSlider;
  c->left_click=&LeftClickSlider;
  c->update_derived_vals=&UpdateDerivedCtrlSlider;
  QueIns(c,Fs->last_ctrl);
  TaskDerivedValsUpdate;
  return c;
}

U0 SliderDel(CCtrl *c)
{
  QueRem(c);
)");
  if (!*m->glbl_name)
    print("  Free(c->state);\n");
  print("  Free(c);\n}\n");
}
