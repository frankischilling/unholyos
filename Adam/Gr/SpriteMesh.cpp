#include "SpriteMesh.hpp"
#include "../Ctrls/CtrlsA.hpp"
#include "SpriteBitMap.hpp"
#include "SpriteEd.hpp"

#include <bit>
#include <utility>

extern "C" decltype(CtrlFindUniqueCpp) MeshCtrlFindUnique;
extern "C" decltype(Mat4x4IdentNewCpp) MeshMat4x4IdentNew;
extern "C" decltype(Mat4x4RotXCpp) MeshMat4x4RotX;
extern "C" decltype(Mat4x4RotYCpp) MeshMat4x4RotY;
extern "C" decltype(Mat4x4RotZCpp) MeshMat4x4RotZ;
extern "C" int64_t *MeshMat4x4Scale(int64_t *m, uint64_t scale);
extern "C" decltype(CtrlInsideCpp) MeshCtrlInside;
extern "C" decltype(FramePtrCpp) MeshFramePtr;
extern "C" decltype(JobQueCpp) MeshJobQue;
extern "C" decltype(TaskDerivedValsUpdateCpp) MeshTaskDerivedValsUpdate;
extern "C" decltype(GridInitCpp) MeshGridInit;
extern "C" decltype(_YIELD) MeshYield;
extern "C" decltype(GrLineCpp) MeshGrLine;
extern "C" decltype(GrFillTri0Cpp) MeshGrFillTri0;
extern "C" decltype(DCDepthBufAllocCpp) MeshDCDepthBufAlloc;
extern "C" uint64_t MeshD3I32Norm(const CD3I32 *p);
extern "C" bool MeshGrCircle(CDC *dc, int64_t x, int64_t y, int64_t radius,
                             int64_t step, int64_t start, uint64_t length);
extern "C" int64_t MeshGrPrint(CDC *dc, uint64_t scale, int64_t x, int64_t y,
                               int64_t z);
extern "C" void MeshMPDrawItHC();
extern "C" void MeshQueuedDrawHC();
extern "C" decltype(CallHolyC4) MeshCallHolyC4;
extern "C" decltype(CallHolyC5) MeshCallHolyC5;
extern "C" void MeshDrawItHC(CTask *task, CDC *dc);
extern "C" void MeshDrawFrameHC();
extern "C" void MeshEditLoopHC();
extern "C" CMenu *MeshMenuPush(const char *src);
extern "C" void MeshMenuPop();
extern "C" CMenuEntry *MeshMenuEntryFind(CMenu *menu, const char *name);
extern "C" CCtrl *MeshViewAnglesNew(CTask *task);
extern "C" void MeshViewAnglesDel(CTask *task);
extern "C" decltype(WinBorderCpp) MeshWinBorder;
extern "C" decltype(FramePtrAddCpp) MeshFramePtrAdd;
extern "C" int64_t MeshFramePtrDel(const char *name, CTask *task);
extern "C" int64_t MeshPopUp2(const char *b1, int64_t n1, const char *b2,
                              int64_t n2, const char *header,
                              const char *footer);
extern "C" int64_t MeshPopUpColorLighting(const char *header);
extern "C" CTask *MeshNoise(int64_t ms, uint64_t lo, uint64_t hi);
extern "C" decltype(BeepCpp) MeshBeep;
extern "C" decltype(Freq2OnaCpp) MeshFreq2Ona;
extern "C" int64_t PopUpGetI64Cpp(const char *msg, int64_t dft, int64_t lo,
                                  int64_t hi);
extern "C" int64_t GetMsgCpp(int64_t *arg1, int64_t *arg2, uint64_t mask,
                             CTask *task);
extern "C" void RegOneTimePopUpCpp(int64_t flag_num, const char *msg);

struct alignas(8) CMeshEditor
{
  uint32_t pad;
  CMeshFrame e;
  uint8_t busy;
};

static_assert(
    (offsetof(CMeshEditor, e) + offsetof(CMeshFrame, mp_not_done_flags)) % 8 ==
    0);

extern "C" void MeshJobDone(uint8_t *flags, int64_t cpu_num);
extern "C" uint64_t MeshJobsPending(const uint8_t *flags);

static uint8_t *MeshMPFlags(CMeshFrame &e)
{
  return reinterpret_cast<uint8_t *>(&e) +
         offsetof(CMeshFrame, mp_not_done_flags);
}

class CMeshLock
{
public:
  CMeshLock(uint8_t &busy, bool wait) : busy_(busy)
  {
    if (wait)
      Lock();
    else
      locked_ = !__atomic_test_and_set(&busy_, __ATOMIC_ACQUIRE);
  }

  ~CMeshLock()
  {
    Unlock();
  }
  explicit operator bool() const
  {
    return locked_;
  }

  void Lock()
  {
    while (__atomic_test_and_set(&busy_, __ATOMIC_ACQUIRE))
      MeshYield();
    locked_ = true;
  }

  void Unlock()
  {
    if (locked_) {
      __atomic_clear(&busy_, __ATOMIC_RELEASE);
      locked_ = false;
    }
  }

  CMeshLock(const CMeshLock &) = delete;
  CMeshLock &operator=(const CMeshLock &) = delete;

private:
  uint8_t &busy_;
  bool locked_ = false;
};

CMeshEdVertex *MeshVertexNew(CMeshFrame &e, int64_t x, int64_t y, int64_t z)
{
  auto *tmpv = reinterpret_cast<CMeshEdVertex *>(
      CAlloc(sizeof(CMeshEdVertex), CurrentTask()->data_heap));
  if (tmpv) {
    tmpv->p = {int32_t(x), int32_t(y), int32_t(z)};
    QueIns(*tmpv, *e.vertex_head.last);
  }
  return tmpv;
}

CMeshEdTri *MeshTriNew(CMeshFrame &e, CColorROPU32 color, CMeshEdVertex *v1,
                       CMeshEdVertex *v2, CMeshEdVertex *v3)
{
  static uint64_t cpu_num;
  auto *tmpt = reinterpret_cast<CMeshEdTri *>(
      CAlloc(sizeof(CMeshEdTri), CurrentTask()->data_heap));
  if (tmpt) {
    const auto count = __atomic_load_n(&mp_cnt, __ATOMIC_ACQUIRE);
    tmpt->cpu_num = __atomic_fetch_add(&cpu_num, 1, __ATOMIC_RELAXED) % count;
    tmpt->mt.color = std::bit_cast<int32_t>(color);
    tmpt->t[0] = v1;
    tmpt->t[1] = v2;
    tmpt->t[2] = v3;
    QueIns(*tmpt, *e.tri_head.last);
  }
  return tmpt;
}

CMeshEdVertex *MeshVertexFindScrPt(CMeshFrame &e, int64_t x, int64_t y)
{
  CMeshEdVertex *res = nullptr;
  int64_t best_dd = INT64_MAX, best_dz = INT64_MAX;
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    if (tmpv->flags & VF_IGNORE)
      continue;
    const auto dx = uint64_t(x) - tmpv->pt.x, dy = uint64_t(y) - tmpv->pt.y;
    const auto dz0 = int64_t(uint64_t(e.ms_z) - tmpv->p.z);
    const auto dz = dz0 < 0 ? int64_t(-uint64_t(dz0)) : dz0;
    const auto dd = int64_t(dx * dx + dy * dy);
    if (dd < best_dd || (dd == best_dd && dz < best_dz)) {
      res = tmpv;
      best_dd = dd;
      best_dz = dz;
    }
  }
  return res;
}

CMeshEdVertex *MeshVertexFindNum(CMeshFrame &e, int64_t needle_num)
{
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    if (tmpv->num == needle_num)
      return tmpv;
  return nullptr;
}

void MeshTriDel(CMeshFrame &e, CMeshEdTri *tmpt)
{
  if (tmpt) {
    if (tmpt == e.cur_tri)
      e.cur_tri = nullptr;
    QueRem(*tmpt);
    Free(tmpt);
  }
}

void MeshVertexDel(CMeshFrame &e, CMeshEdVertex *tmpv)
{
  if (!tmpv)
    return;
  auto *tmpt = e.tri_head.next;
  while (tmpt != &e.tri_head) {
    auto *next = tmpt->next;
    if (tmpt->t[0] == tmpv || tmpt->t[1] == tmpv || tmpt->t[2] == tmpv)
      MeshTriDel(e, tmpt);
    tmpt = next;
  }
  if (tmpv == e.cur_vertex)
    e.cur_vertex = nullptr;
  if (tmpv == e.chain_pred)
    e.chain_pred = nullptr;
  QueRem(*tmpv);
  Free(tmpv);
}

void MeshFence(CMeshFrame &e)
{
  auto *start = e.chain_pred->next, *end = e.vertex_head.last;
  CMeshEdVertex *tmpv_last = nullptr, *tmpv1_last = nullptr;
  for (auto *tmpv = start;; tmpv = tmpv->next) {
    auto *tmpv1 = MeshVertexNew(e, tmpv->p.x, tmpv->p.y,
                                uint64_t(tmpv->p.z) + e.thickness);
    if (!tmpv1)
      return;
    if (tmpv_last) {
      MeshTriNew(e, e.cur_color, tmpv_last, tmpv, tmpv1);
      MeshTriNew(e, e.cur_color, tmpv1, tmpv1_last, tmpv_last);
    }
    tmpv_last = tmpv;
    tmpv1_last = tmpv1;
    if (tmpv == end)
      break;
  }
  if (e.closed) {
    MeshTriNew(e, e.cur_color, tmpv_last, start, end->next);
    MeshTriNew(e, e.cur_color, end->next, tmpv1_last, tmpv_last);
  }
}

void MeshPolygon(CMeshFrame &e, CMeshEdVertex *start, CMeshEdVertex *end,
                 bool rev)
{
  if (start != end) {
    for (auto *tmpv = start; tmpv->next != end; tmpv = tmpv->next)
      if (rev)
        MeshTriNew(e, e.cur_color, tmpv->next, tmpv, end);
      else
        MeshTriNew(e, e.cur_color, tmpv, tmpv->next, end);
  }
}

void MeshPrism(CMeshFrame &e)
{
  auto *start = e.chain_pred->next, *end = e.vertex_head.last;
  MeshFence(e);
  MeshPolygon(e, start, end, false);
  if (end->next != &e.vertex_head)
    MeshPolygon(e, end->next, e.vertex_head.last, true);
}

void MeshVertexSelAll(CMeshFrame &e, bool val)
{
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    tmpv->flags = (tmpv->flags & ~VF_SEL) | (val ? VF_SEL : 0);
}

void MeshTriSelAll(CMeshFrame &e, bool val)
{
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next)
    tmpt->flags = (tmpt->flags & ~TF_SEL) | (val ? TF_SEL : 0);
}

void MeshVertexIgnoreSet(CMeshFrame &e, bool val)
{
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    tmpv->flags &= ~VF_IGNORE;
    if (val && (tmpv->flags & VF_SEL))
      tmpv->flags |= VF_IGNORE;
  }
}

void MeshP0Capture(CMeshFrame &e)
{
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    tmpv->p0 = tmpv->p;
}

void MeshP0Offset(CMeshFrame &e, int64_t dx, int64_t dy, int64_t dz)
{
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    if (tmpv->flags & VF_SEL)
      tmpv->p = {int32_t(uint64_t(tmpv->p0.x) + dx),
                 int32_t(uint64_t(tmpv->p0.y) + dy),
                 int32_t(uint64_t(tmpv->p0.z) + dz)};
}

void MeshVertexSelRect(CMeshFrame &e, int64_t sel_mode, int64_t x1, int64_t x2,
                       int64_t y1, int64_t y2)
{
  if (x1 > x2)
    std::swap(x1, x2);
  if (y1 > y2)
    std::swap(y1, y2);
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    const auto &pt = tmpv->pt;
    if (x1 <= pt.x && pt.x <= x2 && y1 <= pt.y && pt.y <= y2) {
      if (sel_mode == SEL_MESH_AND)
        tmpv->flags &= ~VF_SEL;
      else
        tmpv->flags |= VF_SEL;
    } else if (sel_mode == SEL_MESH_EQU)
      tmpv->flags &= ~VF_SEL;
  }
}

void MeshTriSelRect(CMeshFrame &e, int64_t sel_mode, int64_t x1, int64_t x2,
                    int64_t y1, int64_t y2)
{
  if (x1 > x2)
    std::swap(x1, x2);
  if (y1 > y2)
    std::swap(y1, y2);
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next) {
    unsigned inside = 0;
    for (auto *tmpv : tmpt->t) {
      const auto &pt = tmpv->pt;
      inside += x1 <= pt.x && pt.x <= x2 && y1 <= pt.y && pt.y <= y2;
    }
    if (sel_mode == SEL_MESH_AND) {
      if (inside)
        tmpt->flags &= ~TF_SEL;
    } else if (inside == 3)
      tmpt->flags |= TF_SEL;
    else if (sel_mode == SEL_MESH_EQU)
      tmpt->flags &= ~TF_SEL;
  }
}

int64_t MeshSelCnt(CMeshFrame &e)
{
  int64_t res = 0;
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    res += (tmpv->flags & VF_SEL) != 0;
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next)
    res += (tmpt->flags & TF_SEL) != 0;
  return res;
}

void MeshSwapAxes(CMeshFrame &e, size_t o1, size_t o2)
{
  const bool all = !MeshSelCnt(e);
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    if (all || (tmpv->flags & VF_SEL)) {
      auto *p = reinterpret_cast<uint8_t *>(&tmpv->p);
      int32_t a;
      int32_t b;
      __builtin_memcpy(&a, p + o1, sizeof(a));
      __builtin_memcpy(&b, p + o2, sizeof(b));
      __builtin_memcpy(p + o1, &b, sizeof(b));
      __builtin_memcpy(p + o2, &a, sizeof(a));
    }
  }
}

void MeshInvertAxis(CMeshFrame &e, size_t o)
{
  const bool all = !MeshSelCnt(e);
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    if (all || (tmpv->flags & VF_SEL)) {
      auto *p = reinterpret_cast<uint8_t *>(&tmpv->p) + o;
      uint32_t a;
      __builtin_memcpy(&a, p, sizeof(a));
      a = -a;
      __builtin_memcpy(p, &a, sizeof(a));
    }
  }
}

void MeshTransformSel(CMeshFrame &e, const int64_t *r)
{
  const auto &grf = *SpriteEditorImports();
  const bool all = !MeshSelCnt(e);
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    if (all || (tmpv->flags & VF_SEL)) {
      int64_t x = tmpv->p.x, y = tmpv->p.y, z = tmpv->p.z;
      grf.Mat4x4MulXYZ(r, &x, &y, &z);
      tmpv->p = {int32_t(x), int32_t(y), int32_t(z)};
    }
}

extern "C" void MeshTransformSelCpp(CMeshFrame &e)
{
  int64_t r[16];
  if (SpriteEditorImports()->PopUpTransform(r))
    MeshTransformSel(e, r);
}

void MeshColorTris(CMeshFrame &e)
{
  const bool all = !MeshSelCnt(e);
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next)
    if (all || (tmpt->flags & TF_SEL))
      tmpt->mt.color = std::bit_cast<int32_t>(e.cur_color);
}

void MeshRevTris(CMeshFrame &e)
{
  const bool all = !MeshSelCnt(e);
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next)
    if (all || (tmpt->flags & TF_SEL))
      std::swap(tmpt->t[1], tmpt->t[2]);
}

void MeshRecalcCxCy(CTask *task, CMeshFrame &e)
{
  const auto x = task->pix_width / 2 - task->horz_scroll.pos;
  const auto y = task->pix_height / 2 - task->vert_scroll.pos;
  e.cx = x - x % e.cur_snap;
  e.cy = y - y % e.cur_snap;
}

void MeshCurSnap(CMeshFrame &e)
{
  if (!e.w2s)
    return;
  const auto &grf = *SpriteEditorImports();
  int64_t x1 = e.cur_snap << 16, y1 = 0, z1 = 0;
  int64_t x2 = 0, y2 = e.cur_snap << 16, z2 = 0;
  grf.Mat4x4MulXYZ(e.w2s, &x1, &y1, &z1);
  grf.Mat4x4MulXYZ(e.w2s, &x2, &y2, &z2);
  const auto x = (x1 > x2 ? x1 : x2) >> 16;
  const auto y = (y1 > y2 ? y1 : y2) >> 16;
  ms_grid.x = F64FromI64(x > 1 ? x : 1);
  ms_grid.y = F64FromI64(y > 1 ? y : 1);
  ms_grid.z = ms_grid.x < ms_grid.y ? ms_grid.x : ms_grid.y;
}

void MeshScaleZoom(CMeshFrame &e, uint64_t scale)
{
  auto *task = CurrentTask();
  const auto x =
      ms.pos.x - task->pix_left - task->scroll_x - task->pix_width / 2;
  const auto y =
      ms.pos.y - task->pix_top - task->scroll_y - task->pix_height / 2;
  const auto &grf = *SpriteEditorImports();
  const auto zoom = [&](int64_t pos, int64_t cursor) {
    const auto scaled = F64ToI64(F64MulBits(F64FromI64(pos), scale), 0x0C00);
    const auto shift =
        grf.F64Add(F64MulBits(scale, F64FromI64(cursor)), F64FromI64(-cursor));
    return F64ToI64(grf.F64Add(F64FromI64(scaled), shift), 0x0C00);
  };
  task->horz_scroll.pos = zoom(task->horz_scroll.pos, x);
  task->vert_scroll.pos = zoom(task->vert_scroll.pos, y);
  e.view_scale = F64MulBits(e.view_scale, scale);
  MeshRecalcCxCy(task, e);
  MeshCurSnap(e);
}

static void MPDrawIt(CMeshFrame &e, int64_t cpu_num)
{
  const auto &grf = *SpriteEditorImports();
  auto *dc = grf.DCAlias(e.dc, e.dc->win_task);
  if (!dc)
    return;
  auto *old_r = dc->r;
  dc->r = e.dc->r;
  dc->depth_buf = e.depth_buf;
  dc->ls = e.dc->ls;
  dc->x = e.dc->x;
  dc->y = e.dc->y;
  dc->z = e.dc->z;
  dc->flags |= DCF_TRANSFORMATION;
  const auto color = [&](uint32_t n) {
    dc->color = std::bit_cast<CColorROPU32>(n);
  };
  const auto line = [&](int64_t x1, int64_t y1, int64_t z1, int64_t x2,
                        int64_t y2, int64_t z2) {
    SpriteGrLine3(dc, x1, y1, z1, x2, y2, z2, 1, 0);
  };
  if (e.grid_on) {
    const auto count = __atomic_load_n(&mp_cnt, __ATOMIC_ACQUIRE);
    for (auto i = -500 + 25 * cpu_num; i <= 500; i += 25 * count) {
      if (i) {
        color(DKGRAY);
        line(i, -500, 0, i, 500, 0);
        color(LTGRAY);
        line(-500, i, 0, 500, i, 0);
      }
    }
  }
  if (!cpu_num) {
    color(RED);
    line(0, 0, 0, 0, 500, 0);
    color(ROPF_DITHER | RED);
    line(0, -500, 0, 0, 0, 0);
    color(YELLOW);
    line(0, 0, 0, 500, 0, 0);
    color(ROPF_DITHER | YELLOW);
    line(-500, 0, 0, 0, 0, 0);
    color(GREEN);
    line(0, 0, 0, 0, 0, 500);
    color(ROPF_DITHER | GREEN);
    line(0, 0, -500, 0, 0, 0);
  }
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next) {
    if (tmpt->cpu_num == cpu_num) {
      if (tmpt->flags & TF_SEL) {
        const bool blink = grf.Blink(std::bit_cast<uint64_t>(2.5));
        color(ROPF_DITHER |
              (blink ? (WHITE << 16) | RED : (RED << 16) | WHITE));
      } else
        MeshCallHolyC5(reinterpret_cast<uintptr_t>(dc->lighting),
                       reinterpret_cast<uintptr_t>(dc),
                       reinterpret_cast<uintptr_t>(&tmpt->t[0]->pt),
                       reinterpret_cast<uintptr_t>(&tmpt->t[1]->pt),
                       reinterpret_cast<uintptr_t>(&tmpt->t[2]->pt),
                       tmpt->mt.color);
      MeshGrFillTri0(dc, &tmpt->t[0]->pt, &tmpt->t[1]->pt, &tmpt->t[2]->pt);
    }
  }
  dc->r = old_r;
  dc->depth_buf = nullptr;
  grf.DCDel(dc);
}

extern "C" uint64_t MeshMPDrawItCpp(CMeshFrame *e)
{
  const auto cpu_num = CurrentCPU()->num;
  MPDrawIt(*e, cpu_num);
  MeshJobDone(MeshMPFlags(*e), cpu_num);
  return 1;
}

extern "C" void MeshQueuedDrawCpp(CMeshFrame *e)
{
  // A throwing lighting callback must not leave DrawIt waiting for this CPU.
  if (!CallHolyC1Checked(reinterpret_cast<uintptr_t>(MeshMPDrawItHC),
                         reinterpret_cast<uintptr_t>(e)))
    MeshJobDone(MeshMPFlags(*e), CurrentCPU()->num);
}

static int64_t *MeshW2S(CMeshFrame &e, CTask *task, const CViewAngles &s)
{
  auto *r = MeshMat4x4IdentNew(task);
  if (r) {
    MeshMat4x4Scale(r, e.view_scale);
    MeshMat4x4RotZ(r, s.az);
    MeshMat4x4RotY(r, s.ay);
    MeshMat4x4RotX(
        r, e.flip_y ? s.ax
                    : SpriteEditorImports()->F64Add(
                          s.ax, std::bit_cast<uint64_t>(3.141592653589793)));
  }
  return r;
}

static int64_t *MeshS2W(CMeshFrame &e, CTask *task, const CViewAngles &s)
{
  auto *r = MeshMat4x4IdentNew(task);
  if (r) {
    constexpr uint64_t sign = uint64_t{1} << 63;
    const auto &grf = *SpriteEditorImports();
    const auto ax =
        e.flip_y ? s.ax
                 : grf.F64Add(s.ax, std::bit_cast<uint64_t>(3.141592653589793));
    MeshMat4x4RotX(r, ax ^ sign);
    MeshMat4x4RotY(r, s.ay ^ sign);
    MeshMat4x4RotZ(r, s.az ^ sign);
    MeshMat4x4Scale(r, grf.F64Div(std::bit_cast<uint64_t>(1.0), e.view_scale));
  }
  return r;
}

extern "C" int64_t *MeshW2SCpp(CMeshFrame &e, CTask *task)
{
  auto *c = MeshCtrlFindUnique(task, CTRLT_VIEWING_ANGLES);
  return c ? MeshW2S(e, task, *reinterpret_cast<CViewAngles *>(c->state))
           : nullptr;
}

extern "C" int64_t *MeshS2WCpp(CMeshFrame &e, CTask *task)
{
  auto *c = MeshCtrlFindUnique(task, CTRLT_VIEWING_ANGLES);
  return c ? MeshS2W(e, task, *reinterpret_cast<CViewAngles *>(c->state))
           : nullptr;
}

int64_t *MeshSetW2S(CMeshFrame &e, CTask *task)
{
  auto *c = MeshCtrlFindUnique(task, CTRLT_VIEWING_ANGLES);
  if (!c)
    return nullptr;
  const auto &s = *reinterpret_cast<const CViewAngles *>(c->state);
  auto *w2s = MeshW2S(e, task, s);
  auto *s2w = MeshS2W(e, task, s);
  auto *r = reinterpret_cast<int64_t *>(
      MAlloc(16 * sizeof(int64_t), task->data_heap));
  if (!w2s || !s2w || !r) {
    Free(w2s);
    Free(s2w);
    Free(r);
    return nullptr;
  }
  Free(e.w2s);
  Free(e.s2w);
  e.w2s = w2s;
  e.s2w = s2w;
  MemCpy(r, w2s, 16 * sizeof(int64_t));
  return r;
}

void MeshCursorW(CMeshFrame &e, CTask *task, int64_t *_x, int64_t *_y,
                 int64_t *_z)
{
  const auto &grf = *SpriteEditorImports();
  const auto xc = uint64_t(ms.pos.x) - task->pix_left - task->scroll_x - e.cx;
  const auto yc = uint64_t(ms.pos.y) - task->pix_top - task->scroll_y - e.cy;
  uint64_t zc = 0;
  int64_t x = 0, y = 0, z = e.ms_z;
  if (e.w2s) {
    grf.Mat4x4MulXYZ(e.w2s, &x, &y, &z);
    for (unsigned i = 0; i < 128; ++i) {
      int64_t x_shadow = xc - x, y_shadow = yc - y, z_shadow = zc - z;
      grf.Mat4x4MulXYZ(e.s2w, &x_shadow, &y_shadow, &z_shadow);
      int64_t x2 = 0, y2 = 0, z2 = -uint64_t(z_shadow);
      grf.Mat4x4MulXYZ(e.w2s, &x2, &y2, &z2);
      const auto sq = uint64_t(x2) * x2 + uint64_t(y2) * y2 + uint64_t(z2) * z2;
      const auto dz = F64ToI64(grf.F64Sqrt(F64FromI64(sq)), 0);
      if (!z2 || !dz)
        break; // The next iteration would use the same three coordinates.
      zc += z2 > 0 ? uint64_t(dz) : -uint64_t(dz);
    }
    x = xc - x;
    y = yc - y;
    z = zc - z;
    grf.Mat4x4MulXYZ(e.s2w, &x, &y, &z);
  }
  *_x = x - x % e.cur_snap;
  *_y = y - y % e.cur_snap;
  *_z = e.ms_z - e.ms_z % e.cur_snap;
}

static CMeshEdVertex *sys_clip_vertex_head;
static CMeshEdTri *sys_clip_tri_head;
static uint8_t sys_clip_busy;

void MeshClipBind(CMeshEdVertex *vertices, CMeshEdTri *triangles)
{
  sys_clip_vertex_head=vertices;
  sys_clip_tri_head=triangles;
}

template <typename T> static void MeshClipQueDel(T &head)
{
  while (head.next != &head) {
    auto *node = head.next;
    QueRem(*node);
    Free(node);
  }
}

void MeshClipInit()
{
  CMeshLock lock(sys_clip_busy, true);
  QueInit(sys_clip_vertex_head->next, sys_clip_vertex_head->last);
  QueInit(sys_clip_tri_head->next, sys_clip_tri_head->last);
}

void MeshClipRst()
{
  CMeshLock lock(sys_clip_busy, true);
  MeshClipQueDel(*sys_clip_vertex_head);
  MeshClipQueDel(*sys_clip_tri_head);
}

template <typename T> static void MeshClipQueReplace(T &dest, T &copy)
{
  MeshClipQueDel(dest);
  if (copy.next != &copy) {
    dest.next = copy.next;
    dest.last = copy.last;
    dest.next->last = dest.last->next = &dest;
  }
}

bool MeshClipCopy(CMeshFrame &e)
{
  CMeshLock lock(sys_clip_busy, true);
  CMeshEdVertex vertex_head;
  CMeshEdTri tri_head;
  QueInit(vertex_head.next, vertex_head.last);
  QueInit(tri_head.next, tri_head.last);
  auto *heap = adam_task->data_heap;
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    tmpv->copy = nullptr;
    if (tmpv->flags & VF_SEL) {
      tmpv->copy = reinterpret_cast<CMeshEdVertex *>(
          CAlloc(sizeof(CMeshEdVertex), heap));
      if (!tmpv->copy)
        goto mc_failed;
      tmpv->copy->p = tmpv->p;
      QueIns(*tmpv->copy, *vertex_head.last);
    }
  }
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next) {
    auto *v1 = tmpt->t[0]->copy, *v2 = tmpt->t[1]->copy, *v3 = tmpt->t[2]->copy;
    if ((tmpt->flags & TF_SEL) && v1 && v2 && v3) {
      auto *copy =
          reinterpret_cast<CMeshEdTri *>(CAlloc(sizeof(CMeshEdTri), heap));
      if (!copy)
        goto mc_failed;
      copy->t[0] = v1;
      copy->t[1] = v2;
      copy->t[2] = v3;
      copy->mt.color = tmpt->mt.color;
      QueIns(*copy, *tri_head.last);
    }
  }
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    tmpv->flags =
        (tmpv->flags & ~(VF_COPIED | VF_SEL)) | (tmpv->copy ? VF_COPIED : 0);
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next) {
    const bool copied = (tmpt->flags & TF_SEL) && tmpt->t[0]->copy &&
                        tmpt->t[1]->copy && tmpt->t[2]->copy;
    tmpt->flags =
        (tmpt->flags & ~(TF_COPIED | TF_SEL)) | (copied ? TF_COPIED : 0);
  }
  MeshClipQueReplace(*sys_clip_tri_head, tri_head);
  MeshClipQueReplace(*sys_clip_vertex_head, vertex_head);
  return true;
mc_failed:
  MeshClipQueDel(tri_head);
  MeshClipQueDel(vertex_head);
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    tmpv->copy = nullptr;
  return false;
}

void MeshClipCut(CMeshFrame &e)
{
  if (!MeshClipCopy(e))
    return;
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head;) {
    auto *next = tmpt->next;
    if (tmpt->flags & TF_COPIED)
      MeshTriDel(e, tmpt);
    tmpt = next;
  }
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;) {
    auto *next = tmpv->next;
    if (tmpv->flags & VF_COPIED)
      MeshVertexDel(e, tmpv);
    tmpv = next;
  }
}

void MeshClipDel(CMeshFrame &e)
{
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head;) {
    auto *next = tmpt->next;
    if (tmpt->flags & TF_SEL)
      MeshTriDel(e, tmpt);
    tmpt = next;
  }
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;) {
    auto *next = tmpv->next;
    if (tmpv->flags & VF_SEL)
      MeshVertexDel(e, tmpv);
    tmpv = next;
  }
}

void MeshClipPaste(CMeshFrame &e)
{
  CMeshLock lock(sys_clip_busy, true);
  auto *last_v = e.vertex_head.last;
  auto *last_t = e.tri_head.last;
  for (auto *tmpv = sys_clip_vertex_head->next; tmpv != sys_clip_vertex_head;
       tmpv = tmpv->next) {
    tmpv->copy = MeshVertexNew(e, tmpv->p.x, tmpv->p.y, tmpv->p.z);
    if (!tmpv->copy)
      goto mp_failed;
  }
  for (auto *tmpt = sys_clip_tri_head->next; tmpt != sys_clip_tri_head;
       tmpt = tmpt->next) {
    auto *v1 = tmpt->t[0]->copy, *v2 = tmpt->t[1]->copy, *v3 = tmpt->t[2]->copy;
    if (!MeshTriNew(e, std::bit_cast<CColorROPU32>(tmpt->mt.color), v1, v2, v3))
      goto mp_failed;
  }
  MeshVertexSelAll(e, false);
  MeshTriSelAll(e, false);
  for (auto *tmpv = last_v->next; tmpv != &e.vertex_head; tmpv = tmpv->next)
    tmpv->flags |= VF_SEL;
  for (auto *tmpt = last_t->next; tmpt != &e.tri_head; tmpt = tmpt->next)
    tmpt->flags |= TF_SEL;
  return;
mp_failed:
  while (e.tri_head.last != last_t)
    MeshTriDel(e, e.tri_head.last);
  while (e.vertex_head.last != last_v)
    MeshVertexDel(e, e.vertex_head.last);
}

struct CMeshDraw
{
  CTask *task;
  CDC *dc;
  CMeshFrame *frame;
  uint64_t issued;
};

extern "C" void MeshDrawFrameCpp(CMeshDraw *request)
{
  auto *task = request->task;
  auto *dc = request->dc;
  auto *c = MeshCtrlFindUnique(task, CTRLT_VIEWING_ANGLES);
  if (!c)
    return;
  auto &e = *request->frame;
  constexpr int64_t MESH_WORKSPACE_SIZE = 4000;
  task->horz_scroll.min = -(MESH_WORKSPACE_SIZE - task->pix_width) / 2;
  task->horz_scroll.max = (MESH_WORKSPACE_SIZE - task->pix_width) / 2;
  task->vert_scroll.min = -(MESH_WORKSPACE_SIZE - task->pix_height) / 2;
  task->vert_scroll.max = (MESH_WORKSPACE_SIZE - task->pix_height) / 2;
  MeshTaskDerivedValsUpdate(task, true);
  MeshRecalcCxCy(task, e);

  auto *r = MeshSetW2S(e, task);
  if (!r)
    return;
  const auto &grf = *SpriteEditorImports();
  dc->flags |= DCF_TRANSFORMATION;
  Free(dc->r);
  grf.DCMat4x4Set(dc, r);
  dc->x = e.cx;
  dc->y = e.cy;
  dc->z = GR_Z_ALL;

  int64_t x, y, z;
  MeshCursorW(e, task, &x, &y, &z);
  dc->ls = {int32_t(x), int32_t(y), int32_t(z)};
  const auto norm = MeshD3I32Norm(&dc->ls);
  if (norm << 1) {
    const auto d = grf.F64Div(F64FromI64(1 << 16), norm);
    dc->ls.x = F64ToI64(F64MulBits(F64FromI64(dc->ls.x), d), 0x0C00);
    dc->ls.y = F64ToI64(F64MulBits(F64FromI64(dc->ls.y), d), 0x0C00);
    dc->ls.z = F64ToI64(F64MulBits(F64FromI64(dc->ls.z), d), 0x0C00);
  }
  MeshDCDepthBufAlloc(dc);
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    x = tmpv->p.x;
    y = tmpv->p.y;
    z = tmpv->p.z;
    MeshCallHolyC4(
        reinterpret_cast<uintptr_t>(dc->transform),
        reinterpret_cast<uintptr_t>(dc), reinterpret_cast<uintptr_t>(&x),
        reinterpret_cast<uintptr_t>(&y), reinterpret_cast<uintptr_t>(&z));
    tmpv->pt = {int32_t(x), int32_t(y), int32_t(z)};
  }
  const auto count = __atomic_load_n(&mp_cnt, __ATOMIC_ACQUIRE);
  e.dc = dc;
  e.depth_buf = dc->depth_buf;
  e.mp_not_done_flags = count == 64 ? UINT64_MAX : (uint64_t{1} << count) - 1;
  for (int64_t i = 0; i < count; ++i) {
    if (MeshJobQue(reinterpret_cast<uintptr_t>(MeshQueuedDrawHC),
                   reinterpret_cast<uint8_t *>(&e), i, JOBF_FREE_ON_COMPLETE,
                   JOBT_CALL, nullptr, 0, 0))
      request->issued |= uint64_t{1} << i;
    else {
      MPDrawIt(e, i);
      MeshJobDone(MeshMPFlags(e), i);
    }
  }

  const auto color = [&](uint32_t n) {
    dc->color = std::bit_cast<CColorROPU32>(n);
  };
  const auto flash = [&] { return grf.Blink(std::bit_cast<uint64_t>(10.0)); };
  const auto blink = [&] { return grf.Blink(std::bit_cast<uint64_t>(2.5)); };
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    x = tmpv->pt.x;
    y = tmpv->pt.y;
    if (e.vertex_on) {
      color(ROPF_DITHER |
            (flash() ? (BLACK << 16) | WHITE : (WHITE << 16) | BLACK));
      MeshGrLine(dc, x - 3, y - 3, x + 3, y + 3, 1, 0);
      MeshGrLine(dc, x - 3, y + 3, x + 3, y - 3, 1, 0);
    }
    if (tmpv->flags & VF_SEL) {
      if (e.ed_mode == 't') {
        const uint32_t c0 = e.cur_color.c0.color;
        color(ROPF_DITHER |
              (flash() ? (c0 << 16) | (c0 ^ 8) : ((c0 ^ 8) << 16) | c0));
      } else
        color(ROPF_DITHER |
              (blink() ? (RED << 16) | WHITE : (WHITE << 16) | RED));
      MeshGrCircle(dc, x, y, 3, 1, 0,
                   std::bit_cast<uint64_t>(6.283185307179586));
    }
  }
  if (MeshCtrlInside(c, ms.presnap.x, ms.presnap.y) || winmgr.show_menu) {
    MeshGridInit();
    task->win_inhibit = WIF_SELF_DOC;
  } else {
    MeshCurSnap(e);
    task->win_inhibit = (WIG_TASK_DFT | WIF_SELF_DOC) &
                        ~(WIF_SELF_FOCUS | WIF_SELF_BORDER | WIF_SELF_CTRLS |
                          WIF_FOCUS_TASK_MENU | WIF_SELF_GRAB_SCROLL);
  }
  MeshCursorW(e, task, &x, &y, &z);
  constexpr uint32_t xor_rop = uint32_t(ROPB_XOR) << 8;
  color(xor_rop | (z < 0 ? RED ^ TRANSPARENT : TRANSPARENT));
  MeshGrPrint(dc, F64MulBits(e.view_scale, F64FromI64(100)), x, y, z);
  dc->thick = 1;
  const auto mouse_color = std::bit_cast<uint32_t>(dc->color) & 15;
  color(flash() ? mouse_color ^ 15 : mouse_color);
  SpriteGrLine3(dc, x, y, z, x, y, 0, 1, 0);
  if (e.sel_rect) {
    dc->flags &= ~DCF_TRANSFORMATION;
    dc->thick = 1;
    color(ROPF_DITHER | (blink() ? (RED << 16) | WHITE : (WHITE << 16) | RED));
    grf.GrBorder(dc, e.x1, e.y1, e.x2, e.y2, 1, 0);
  }
}

static void DrawIt(CTask *task, CDC *dc, CMeshFrame *frame)
{
  CMeshDraw request{task, dc, frame, 0};
  CallHolyC1Checked(reinterpret_cast<uintptr_t>(MeshDrawFrameHC),
                    reinterpret_cast<uintptr_t>(&request));
  // If a callback raised during dispatch, wait only for jobs already posted.
  while (MeshJobsPending(MeshMPFlags(*frame)) & request.issued)
    MeshYield();
  frame->mp_not_done_flags = 0;
}

extern "C" void MeshDrawGuestCpp(CTask *task, CDC *dc)
{
  // An independent HolyC frame has no CMeshEditor lock after its last field.
  if (auto frame = MeshFramePtr("CMeshFrame", task))
    DrawIt(task, dc, reinterpret_cast<CMeshFrame *>(frame));
}

extern "C" void MeshDrawItCpp(CTask *task, CDC *dc)
{
  if (auto frame = MeshFramePtr("CMeshFrame", task)) {
    auto *editor =
        reinterpret_cast<CMeshEditor *>(frame - offsetof(CMeshEditor, e));
    CMeshLock lock(editor->busy, false);
    if (lock)
      DrawIt(task, dc, &editor->e);
  }
}

void MeshInit(CMeshFrame &e, bool flip_y)
{
  MemSet(&e, 0, sizeof(e));
  QueInit(e.vertex_head.next, e.vertex_head.last);
  QueInit(e.tri_head.next, e.tri_head.last);
  e.ed_mode = 'v';
  e.grid_on = true;
  e.vertex_on = true;
  e.thickness = 25;
  e.closed = true;
  e.view_scale = std::bit_cast<uint64_t>(1.0);
  e.cur_color = std::bit_cast<CColorROPU32>(uint32_t(RED));
  e.cur_snap = 5;
  e.flip_y = flip_y;
}

bool MeshLoad(CMeshFrame &e, const uint8_t *src, size_t available)
{
  int32_t counts[2];
  if (!src || available < sizeof(counts))
    return false;
  __builtin_memcpy(counts, src, sizeof(counts));
  const bool bounded = available != SIZE_MAX;
  if (bounded && (counts[0] < 0 || counts[1] < 0 ||
                  sizeof(counts) + sizeof(CD3I32) * counts[0] +
                          sizeof(CMeshTri) * counts[1] >
                      available))
    return false;
  QueInit(e.vertex_head.next, e.vertex_head.last);
  QueInit(e.tri_head.next, e.tri_head.last);
  e.vertex_cnt = counts[0];
  e.tri_cnt = counts[1];
  src += sizeof(counts);
  for (int64_t i = 0; i < e.vertex_cnt; ++i, src += sizeof(CD3I32)) {
    CD3I32 p;
    __builtin_memcpy(&p, src, sizeof(p));
    auto *tmpv = MeshVertexNew(e, p.x, p.y, p.z);
    if (!tmpv)
      return false;
    tmpv->num = i;
  }
  // MeshLoad numbers vertices in list order. Resolve triangle indices in
  // one pass and keep the original list search if scratch space runs out.
  CMeshEdVertex **index = nullptr;
  if (e.tri_cnt > 0 && e.vertex_cnt > 0) {
    index = reinterpret_cast<CMeshEdVertex **>(
        MAlloc(e.vertex_cnt * sizeof(*index), CurrentTask()->data_heap));
    if (index)
      for (auto *v = e.vertex_head.next; v != &e.vertex_head; v = v->next)
        index[v->num] = v;
  }
  auto vertex = [&](int32_t num) -> CMeshEdVertex * {
    if (num < 0 || num >= e.vertex_cnt)
      return nullptr;
    return index ? index[num] : MeshVertexFindNum(e, num);
  };
  bool okay = true;
  for (int64_t i = 0; i < e.tri_cnt; ++i, src += sizeof(CMeshTri)) {
    CMeshTri mt;
    __builtin_memcpy(&mt, src, sizeof(mt));
    auto *v1 = vertex(mt.nums[0]), *v2 = vertex(mt.nums[1]),
         *v3 = vertex(mt.nums[2]);
    if ((bounded && (!v1 || !v2 || !v3)) ||
        !MeshTriNew(e, std::bit_cast<CColorROPU32>(mt.color), v1, v2, v3)) {
      okay = false;
      break;
    }
  }
  Free(index);
  return okay;
}

extern "C" void MeshLoadCpp(CMeshFrame &e, const uint8_t *src)
{
  if (!MeshLoad(e, src, SIZE_MAX))
    RaiseHolyC(0x6D654D74754FULL); // OutMem
}

size_t MeshSize(CMeshFrame &e)
{
  e.vertex_cnt = 0;
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next)
    tmpv->num = e.vertex_cnt++;
  e.tri_cnt = 0;
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next) {
    ++e.tri_cnt;
    for (unsigned j = 0; j < 3; ++j)
      tmpt->mt.nums[j] = tmpt->t[j]->num;
  }
  return 2 * sizeof(int32_t) + e.vertex_cnt * sizeof(CD3I32) +
         e.tri_cnt * sizeof(CMeshTri);
}

int32_t *MeshSave(CMeshFrame &e, int64_t *_size)
{
  const auto size = MeshSize(e);
  auto *res =
      reinterpret_cast<int32_t *>(MAlloc(size, CurrentTask()->data_heap));
  if (!res)
    return nullptr;
  res[0] = e.vertex_cnt;
  res[1] = e.tri_cnt;
  auto *dst = reinterpret_cast<uint8_t *>(res + 2);
  e.vertex_cnt = 0;
  for (auto *tmpv = e.vertex_head.next; tmpv != &e.vertex_head;
       tmpv = tmpv->next) {
    __builtin_memcpy(dst, &tmpv->p, sizeof(tmpv->p));
    dst += sizeof(tmpv->p);
  }
  e.tri_cnt = 0;
  for (auto *tmpt = e.tri_head.next; tmpt != &e.tri_head; tmpt = tmpt->next) {
    __builtin_memcpy(dst, &tmpt->mt, sizeof(tmpt->mt));
    dst += sizeof(tmpt->mt);
  }
  if (_size)
    *_size = size;
  return res;
}

void MeshCleanUp(CMeshFrame &e)
{
  MeshClipQueDel(e.vertex_head);
  MeshClipQueDel(e.tri_head);
  Free(e.w2s);
  Free(e.s2w);
}

void MeshUpdateMenu(CMeshFrame &e)
{
  auto *menu = CurrentTask()->cur_menu;
  const auto check = [&](const char *name, bool checked) {
    if (auto *entry = MeshMenuEntryFind(menu, name))
      entry->checked = checked;
  };
  check("View/Grid", e.grid_on);
  check("View/Vertex", e.vertex_on);
  check("Mode/PlaceVertex", e.ed_mode == 'v');
  check("Mode/MoveVertex", e.ed_mode == 'm');
  check("Mode/MoveVertexZ", e.ed_mode == 'M');
  check("Mode/Triangle", e.ed_mode == 't');
  check("Mode/Polygon", e.ed_mode == 'n');
  check("Mode/Fence", e.ed_mode == 'f');
  check("Mode/Prism", e.ed_mode == 'p');
  check("View/FlipY", e.flip_y);
}

struct CMeshEdInput
{
  CMeshFrame &e;
  CViewAngles &s;
  CTask *task;
  uint8_t &busy;
  CD3I32 p0a{}, p0b{};
  CMeshEdVertex *va[3]{};
  unsigned make_tri_vertex_num = 0;
  bool adjusting_z = false, moving = false, save_and_exit = false;
};

static void MeshClearSelection(CMeshEdInput &in)
{
  MeshVertexSelAll(in.e, false);
  MeshTriSelAll(in.e, false);
  in.make_tri_vertex_num = 0;
}

static void MeshSetMode(CMeshEdInput &in, int64_t mode)
{
  auto &e = in.e;
  if (mode == 'n' || mode == 'f' || mode == 'p')
    e.chain_pred = e.vertex_head.last;
  if (mode == 'n' || mode == 'f' || mode == 'p' || mode == 't')
    MeshClearSelection(in);
  in.adjusting_z = in.moving = false;
  e.ed_mode = mode;
  in.make_tri_vertex_num = 0;
  SndCpp(0);
}

static void MeshSoundZ(CMeshFrame &e)
{
  SndCpp(MeshFreq2Ona(F64FromI64(uint64_t(e.ms_z) * 3 + 1500)));
}

static void MeshStartZ(CMeshEdInput &in)
{
  in.p0b = {int32_t(ms.presnap.x), int32_t(ms.presnap.y), int32_t(in.e.ms_z)};
  in.adjusting_z = true;
  MeshSoundZ(in.e);
}

static void MeshAdjustZ(CMeshEdInput &in)
{
  auto &e = in.e;
  const auto dx = int64_t(in.p0b.x) - ms.presnap.x;
  const auto dy = int64_t(in.p0b.y) - ms.presnap.y;
  const auto &grf = *SpriteEditorImports();
  const auto magnitude =
      grf.F64Sqrt(F64FromI64(uint64_t(dx) * dx + uint64_t(dy) * dy));
  const auto delta = dy < 0 ? magnitude ^ (uint64_t{1} << 63)
                     : dy   ? magnitude
                            : 0;
  const auto z = F64ToI64(grf.F64Add(F64FromI64(in.p0b.z), delta), 0x0C00);
  e.ms_z = z - z % e.cur_snap;
}

static void MeshMoveToCursor(CMeshEdInput &in, bool z_only, bool capture)
{
  int64_t x, y, z;
  MeshCursorW(in.e, in.task, &x, &y, &z);
  MeshP0Offset(in.e, z_only ? 0 : x - in.p0a.x, z_only ? 0 : y - in.p0a.y,
               z - in.p0a.z);
  if (capture) {
    in.p0a = {int32_t(x), int32_t(y), int32_t(z)};
    MeshP0Capture(in.e);
  }
}

static void MeshSelectRect(CMeshEdInput &in, CMeshLock &lock, int64_t sel_mode,
                           int64_t &msg, int64_t &arg1, int64_t &arg2)
{
  auto &e = in.e;
  constexpr uint64_t buttons = (1ull << MSG_KEY_DOWN) |
                               (1ull << MSG_MS_L_DOWN) | (1ull << MSG_MS_L_UP) |
                               (1ull << MSG_MS_R_DOWN) | (1ull << MSG_MS_R_UP);
  lock.Unlock();
  msg = GetMsgCpp(&arg1, &arg2, buttons, in.task);
  lock.Lock();
  if (msg == MSG_MS_L_DOWN) {
    e.x1 = e.x2 = arg1;
    e.y1 = e.y2 = arg2;
    e.sel_rect = true;
    do {
      lock.Unlock();
      msg = GetMsgCpp(&arg1, &arg2, buttons | (1ull << MSG_MS_MOVE), in.task);
      lock.Lock();
      if (msg == MSG_MS_MOVE || msg == MSG_MS_L_UP) {
        e.x2 = arg1;
        e.y2 = arg2;
      }
    } while (msg == MSG_MS_MOVE);
    e.sel_rect = false;
    if (msg == MSG_MS_L_UP) {
      MeshTriSelRect(e, sel_mode, e.x1, e.x2, e.y1, e.y2);
      if (e.ed_mode == 't')
        MeshVertexSelAll(e, false);
      else
        MeshVertexSelRect(e, sel_mode, e.x1, e.x2, e.y1, e.y2);
      in.make_tri_vertex_num = 0;
      msg = MSG_NULL;
      return;
    }
  }
  MeshBeep(62, false);
  MeshBeep(62, false);
}

extern "C" void MeshEditLoopCpp(CMeshEdInput *input)
{
  auto &in = *input;
  auto &e = in.e;
  auto *task = in.task;
  const auto found_vertex = [&](int64_t x, int64_t y) {
    return MeshVertexFindScrPt(e, x - task->pix_left - task->scroll_x,
                               y - task->pix_top - task->scroll_y);
  };
  constexpr uint64_t messages =
      (1ull << MSG_MS_MOVE) | (1ull << MSG_KEY_DOWN) | (1ull << MSG_MS_L_DOWN) |
      (1ull << MSG_MS_L_UP) | (1ull << MSG_MS_R_DOWN) | (1ull << MSG_MS_R_UP);
  constexpr int64_t ctrl_b = 2, ctrl_c = 3, ctrl_v = 22, ctrl_x = 24;
  for (;;) {
    MeshUpdateMenu(e);
    int64_t arg1, arg2;
    auto msg = GetMsgCpp(&arg1, &arg2, messages, task);
    CMeshLock lock(in.busy, true);
    const auto pop_up = [&](auto call) {
      lock.Unlock();
      const auto result = call();
      lock.Lock();
      return result;
    };
  me_restart:
    switch (msg) {
    case MSG_KEY_DOWN:
      if (!arg1) {
        const auto scan = uint8_t(arg2);
        if (scan == SC_DELETE && (arg2 & SCF_SHIFT))
          arg1 = ctrl_x;
        else if (scan == SC_INS && (arg2 & SCF_CTRL))
          arg1 = ctrl_c;
        else if (scan == SC_INS && (arg2 & SCF_SHIFT))
          arg1 = ctrl_v;
        else if (scan == SC_DELETE) {
          if (MeshSelCnt(e))
            MeshClipDel(e);
          else if (e.ed_mode != 't')
            MeshVertexDel(e, found_vertex(ms.presnap.x, ms.presnap.y));
          MeshClearSelection(in);
        }
      }
      switch (arg1) {
      case CH_BACKSPACE:
        switch (e.ed_mode) {
        case 'n':
        case 'f':
        case 'p':
        case 'v':
          MeshVertexDel(e, e.cur_vertex);
          break;
        case 't':
          if (in.make_tri_vertex_num)
            MeshClearSelection(in);
          else
            MeshTriDel(e, e.cur_tri);
          break;
        }
        break;
      case 'f':
      case 'p': {
        const auto old = e.thickness;
        e.thickness = pop_up([&] {
          return PopUpGetI64Cpp("Thickness (%d):", old, INT64_MIN, INT64_MAX);
        });
      }
        [[fallthrough]];
      case 'n':
        e.closed =
            arg1 != 'f' || pop_up([] {
              return MeshPopUp2("YES", 1, "NO", 0, "Closed?\n", nullptr) > 0;
            });
        [[fallthrough]];
      case 't':
      case 'v':
      case 'm':
      case 'M':
        MeshSetMode(in, arg1);
        break;
      case 'T': {
        int64_t r[16];
        if (pop_up([&] { return SpriteEditorImports()->PopUpTransform(r); }))
          MeshTransformSel(e, r);
        break;
      }
      case 'A':
        MeshTriSelAll(e, true);
        MeshVertexSelAll(e, e.ed_mode != 't');
        in.make_tri_vertex_num = 0;
        break;
      case 'U':
        MeshClearSelection(in);
        break;
      case 'a':
      case 'u':
      case 'o':
        MeshSelectRect(in, lock,
                       arg1 == 'a'   ? SEL_MESH_EQU
                       : arg1 == 'u' ? SEL_MESH_AND
                                     : SEL_MESH_OR,
                       msg, arg1, arg2);
        if (msg != MSG_NULL)
          goto me_restart;
        break;
      case ctrl_b:
        MeshWinBorder((task->display_flags & DISPLAYF_NO_BORDER) != 0, task);
        break;
      case ctrl_c:
      case ctrl_v:
      case ctrl_x:
        if (e.ed_mode == 't') {
          MeshBeep(62, false);
          MeshBeep(62, false);
        } else if (arg1 == ctrl_v) {
          MeshClipPaste(e);
          e.ed_mode = 'm';
        } else if (arg1 == ctrl_x)
          MeshClipCut(e);
        else
          MeshClipCopy(e);
        break;
      case CH_SHIFT_ESC:
      case CH_ESC:
        in.save_and_exit = arg1 == CH_ESC;
        return;
      case 'z':
        MeshScaleZoom(e, std::bit_cast<uint64_t>(1.5));
        break;
      case 'Z':
        MeshScaleZoom(e, std::bit_cast<uint64_t>(1.0 / 1.5));
        break;
      case 'c': {
        const auto color =
            pop_up([] { return MeshPopUpColorLighting(nullptr); });
        e.cur_color = std::bit_cast<CColorROPU32>(uint32_t(color));
        break;
      }
      case 's':
        if (const auto snap =
                pop_up([] { return SpritePopUpRange(1, 25, "New Snap\n"); });
            snap >= 1)
          e.cur_snap = snap;
        MeshCurSnap(e);
        MeshRecalcCxCy(task, e);
        break;
      case 'g':
        e.grid_on = !e.grid_on;
        break;
      case 'V':
        e.vertex_on = !e.vertex_on;
        break;
      case 'N':
        in.s.sx = in.s.sy = in.s.sz = 0;
        break;
      case 'y':
        e.flip_y = !e.flip_y;
        break;
      case 'j':
        if (in.moving)
          MeshVertexIgnoreSet(e, true);
        if (auto *tmpv = found_vertex(ms.pos.x, ms.pos.y)) {
          MeshNoise(25, 86, 110);
          e.ms_z = tmpv->p.z - tmpv->p.z % e.cur_snap;
        } else {
          MeshBeep(62, false);
          MeshBeep(62, false);
          e.ms_z = 0;
        }
        MeshVertexIgnoreSet(e, false);
        if (in.moving)
          MeshMoveToCursor(in, in.adjusting_z, true);
        break;
      case '1':
        MeshSwapAxes(e, offsetof(CD3I32, x), offsetof(CD3I32, y));
        break;
      case '2':
        MeshSwapAxes(e, offsetof(CD3I32, x), offsetof(CD3I32, z));
        break;
      case '3':
        MeshSwapAxes(e, offsetof(CD3I32, y), offsetof(CD3I32, z));
        break;
      case '4':
        MeshInvertAxis(e, offsetof(CD3I32, x));
        break;
      case '5':
        MeshInvertAxis(e, offsetof(CD3I32, y));
        break;
      case '6':
        MeshInvertAxis(e, offsetof(CD3I32, z));
        break;
      case 'r':
        if (e.cur_tri)
          std::swap(e.cur_tri->t[1], e.cur_tri->t[2]);
        break;
      case 'C':
        MeshColorTris(e);
        break;
      case 'R':
        MeshRevTris(e);
        break;
      }
      break;
    case MSG_MS_L_DOWN:
      if (!in.moving &&
          (e.ed_mode == 'm' || (e.ed_mode == 'M' && !in.adjusting_z))) {
        if (!MeshSelCnt(e)) {
          if (auto *tmpv = MeshVertexFindScrPt(e, arg1, arg2)) {
            tmpv->flags |= VF_SEL;
            e.ms_z = tmpv->p.z - tmpv->p.z % e.cur_snap;
          }
        }
        if (MeshSelCnt(e)) {
          int64_t x, y, z;
          MeshCursorW(e, task, &x, &y, &z);
          in.p0a = {int32_t(x), int32_t(y), int32_t(z)};
          MeshP0Capture(e);
          in.moving = true;
          if (e.ed_mode == 'M')
            MeshStartZ(in);
        }
      }
      break;
    case MSG_MS_L_UP:
      switch (e.ed_mode) {
      case 'n':
      case 'f':
      case 'p':
      case 'v': {
        MeshNoise(25, 86, 110);
        int64_t x, y, z;
        MeshCursorW(e, task, &x, &y, &z);
        e.cur_vertex = MeshVertexNew(e, x, y, z);
        break;
      }
      case 'm':
      case 'M':
        if (in.moving) {
          const bool z_only = in.adjusting_z;
          if (z_only) {
            MeshAdjustZ(in);
            SndCpp(0);
            in.adjusting_z = false;
          }
          MeshMoveToCursor(in, z_only, false);
          MeshClearSelection(in);
          in.moving = false;
        }
        break;
      case 't':
        if (auto *tmpv = MeshVertexFindScrPt(e, arg1, arg2)) {
          unsigned i = 0;
          while (i < in.make_tri_vertex_num && in.va[i] != tmpv)
            ++i;
          if (i != in.make_tri_vertex_num) {
            MeshBeep(62, false);
            MeshBeep(62, false);
          } else {
            MeshNoise(25, 86, 110);
            in.va[in.make_tri_vertex_num++] = tmpv;
            tmpv->flags |= VF_SEL;
            if (in.make_tri_vertex_num == 3) {
              e.cur_tri =
                  MeshTriNew(e, e.cur_color, in.va[0], in.va[1], in.va[2]);
              for (auto *v : in.va)
                v->flags &= ~VF_SEL;
              in.make_tri_vertex_num = 0;
            }
          }
        }
        break;
      }
      break;
    case MSG_MS_R_DOWN:
      if (!in.adjusting_z && e.ed_mode != 'M' &&
          (e.chain_pred == e.vertex_head.last ||
           (e.ed_mode != 'n' && e.ed_mode != 'f' && e.ed_mode != 'p'))) {
        if (in.moving)
          MeshMoveToCursor(in, false, true);
        MeshStartZ(in);
      }
      break;
    case MSG_MS_R_UP:
      if (in.adjusting_z) {
        MeshAdjustZ(in);
        SndCpp(0);
        in.adjusting_z = false;
        if (in.moving)
          MeshMoveToCursor(in, true, true);
      } else if (e.ed_mode == 'n' || e.ed_mode == 'f' || e.ed_mode == 'p') {
        if (e.chain_pred && e.chain_pred != e.vertex_head.last) {
          if (e.ed_mode == 'n')
            MeshPolygon(e, e.chain_pred->next, e.vertex_head.last, false);
          else if (e.ed_mode == 'f')
            MeshFence(e);
          else
            MeshPrism(e);
        }
        MeshSetMode(in, e.ed_mode);
      }
      break;
    case MSG_MS_MOVE:
      if (in.adjusting_z) {
        MeshAdjustZ(in);
        MeshSoundZ(e);
      }
      if (in.moving)
        MeshMoveToCursor(in, in.adjusting_z, true);
      break;
    }
  }
}

int32_t *SpriteMeshEd(const uint8_t *head, size_t available, int64_t *_size,
                      bool flip_y)
{
  auto *task = CurrentTask();
  auto *c = MeshCtrlFindUnique(task, CTRLT_VIEWING_ANGLES);
  const bool had_ctrl = c != nullptr;
  if (!c)
    c = MeshViewAnglesNew(task);
  if (!c || !c->state)
    return nullptr;

  auto &s = *reinterpret_cast<CViewAngles *>(c->state);
  CViewAngles old_s;
  MemCpy(&old_s, &s, sizeof(s));
  s.sx = s.sy = s.sz = 0;
  s.cx = std::bit_cast<CColorROPU32>(uint32_t(YELLOW));
  s.cy = std::bit_cast<CColorROPU32>(uint32_t(RED));
  s.cz = std::bit_cast<CColorROPU32>(uint32_t(GREEN));
  static constexpr char menu[] = "File {"
                                 "  Abort(,CH_SHIFT_ESC);"
                                 "  Exit(,CH_ESC);"
                                 "}"
                                 "Edit {"
                                 "  Delete(,,SC_DELETE);"
                                 "  DelLast(,CH_BACKSPACE);"
                                 "  Cut(,CH_CTRLX);"
                                 "  Copy(,CH_CTRLC);"
                                 "  Paste(,CH_CTRLV);"
                                 "  SelectAll(,'A');"
                                 "  UnSelectAll(,'U');"
                                 "  SelectRect(,'a');"
                                 "  UnSelectRect(,'u');"
                                 "  OrSelectRect(,'o');"
                                 "  JumpToZ(,'j');"
                                 "  ResetColor(,'C');"
                                 "  ReverseTri(,'r');"
                                 "}"
                                 "Mode {"
                                 "  PlaceVertex(,'v');"
                                 "  MoveVertex(,'m');"
                                 "  MoveVertexZ(,'M');"
                                 "  Triangle(,'t');"
                                 "  Polygon(,'n');"
                                 "  Fence(,'f');"
                                 "  Prism(,'p');"
                                 "}"
                                 "Settings {"
                                 "  Color(,'c');"
                                 "  Snap(,'s');"
                                 "}"
                                 "View {"
                                 "  ZoomIn(,'z');"
                                 "  ZoomOut(,'Z');"
                                 "  NullAngles(,'N');"
                                 "  FlipY(,'y');"
                                 "  Grid(,'g');"
                                 "  Vertex(,'V');"
                                 "  ToggleBorder(,CH_CTRLB);"
                                 "}"
                                 "Transforms {"
                                 "  Transform(,'T');"
                                 "  SwapXY(,'1');"
                                 "  SwapXZ(,'2');"
                                 "  SwapYZ(,'3');"
                                 "  InvertX(,'4');"
                                 "  InvertY(,'5');"
                                 "  InvertZ(,'6');"
                                 "  ReverseTri(,'R');"
                                 "}";
  const auto &grf = *SpriteEditorImports();
  CMeshEditor editor;
  editor.busy = 0;
  auto &e = editor.e;
  MeshInit(e, flip_y);
  int32_t *result = nullptr;
  if ((!head || MeshLoad(e, head, available)) && MeshMenuPush(menu)) {
    if (grf.SettingsPush(task, 0)) {
      grf.AutoComplete(false);
      constexpr int64_t ARf_MESH_ED = 4;
      RegOneTimePopUpCpp(
          ARf_MESH_ED,
          "$GREEN$Right Mouse$FG$: Hold and move to shift cursor z\n"
          "$GREEN$'j'$FG$: Jump cursor Z to nearest vertex's Z\n"
          "$GREEN$'v'$FG$: Place Vertex Mode\n"
          "$GREEN$'m'$FG$: Move Vertex Mode\n"
          "$GREEN$'M'$FG$: Move Vertex Z\n"
          "$GREEN$'t'$FG$: Form Triangle Mode\n"
          "$GREEN$'n'$FG$: Polygon Mode\n"
          "$GREEN$'f'$FG$: Fence Mode\n"
          "$GREEN$'p'$FG$: Prism Mode\n"
          "$GREEN$'c'$FG$: Set color\n"
          "$GREEN$'s'$FG$: Set snap\n"
          "\nSee menu at top of scrn for more.\n");
      task->win_inhibit = (WIG_TASK_DFT | WIF_SELF_DOC) &
                          ~(WIF_SELF_FOCUS | WIF_SELF_BORDER | WIF_SELF_CTRLS |
                            WIF_FOCUS_TASK_MENU | WIF_SELF_GRAB_SCROLL);
      task->horz_scroll.pos = task->vert_scroll.pos = 0;
      if (MeshFramePtrAdd("CMeshFrame", reinterpret_cast<int64_t>(&e), task)) {
        task->draw_it = MeshDrawItHC;
        MeshCurSnap(e);
        MeshRecalcCxCy(task, e);
        CMeshEdInput in{e, s, task, editor.busy};
        const bool completed =
            CallHolyC1Checked(reinterpret_cast<uintptr_t>(MeshEditLoopHC),
                              reinterpret_cast<uintptr_t>(&in));
        if (!completed)
          task->catch_except = true;
        task->draw_it = nullptr;
        while (__atomic_load_n(&sys_task_being_scrn_updated,
                               __ATOMIC_ACQUIRE) == task)
          MeshYield();
        MeshFramePtrDel("CMeshFrame", task);
        if (completed && in.save_and_exit)
          result = MeshSave(e, _size);
      }
      grf.SettingsPop(task, 0);
    }
    MeshMenuPop();
  }
  MeshCleanUp(e);
  if (had_ctrl)
    MemCpy(&s, &old_s, sizeof(s));
  else
    MeshViewAnglesDel(task);
  return result;
}

extern "C" int32_t *SpriteMeshEdCpp(const uint8_t *head, int64_t *size,
                                    uint8_t flip_y)
{
  return SpriteMeshEd(head, INT64_MAX, size, flip_y != 0);
}
