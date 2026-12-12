#pragma once

#include "Gr.hpp"

enum : int32_t
{
  VF_SEL = 1,
  VF_COPIED = 2,
  VF_IGNORE = 4
};
enum : int32_t
{
  TF_SEL = 1,
  TF_COPIED = 2
};
enum : int64_t
{
  SEL_MESH_EQU,
  SEL_MESH_OR,
  SEL_MESH_AND
};

#pragma pack(push, 4)
struct CMeshEdVertex
{
  CMeshEdVertex *next, *last, *copy;
  CD3I32 p, p0, pt;
  int32_t num, flags;
};

struct CMeshEdTri
{
  CMeshEdTri *next, *last;
  CMeshTri mt;
  int32_t cpu_num, flags;
  CMeshEdVertex *t[3];
};

struct CMeshFrame
{
  int64_t ms_z, thickness;
  int64_t ed_mode, cx, cy;
  CColorROPU32 cur_color;
  bool grid_on, flip_y, sel_rect, vertex_on, closed, pad[3];
  uint64_t mp_not_done_flags, view_scale;
  CDC *dc;
  int32_t *depth_buf;
  int64_t *w2s, *s2w;
  int64_t vertex_cnt, tri_cnt;
  CMeshEdVertex vertex_head, *cur_vertex, *chain_pred;
  CMeshEdTri tri_head, *cur_tri;
  int64_t x1, y1, x2, y2, cur_snap;
};
#pragma pack(pop)

static_assert(sizeof(CD3I32) == 12 && sizeof(CMeshTri) == 16);
static_assert(sizeof(CMeshEdVertex) == 68 && sizeof(CMeshEdTri) == 64 &&
              sizeof(CMeshFrame) == 312 && offsetof(CMeshEdVertex, p) == 24 &&
              offsetof(CMeshEdVertex, p0) == 36 &&
              offsetof(CMeshEdTri, mt) == 16 &&
              offsetof(CMeshEdTri, cpu_num) == 32 &&
              offsetof(CMeshFrame, mp_not_done_flags) == 52 &&
              offsetof(CMeshFrame, vertex_head) == 116 &&
              offsetof(CMeshFrame, tri_head) == 200 &&
              offsetof(CMeshFrame, cur_snap) == 304);

extern "C" {
CMeshEdVertex *MeshVertexNew(CMeshFrame &e, int64_t x, int64_t y, int64_t z);
CMeshEdTri *MeshTriNew(CMeshFrame &e, CColorROPU32 color, CMeshEdVertex *v1,
                       CMeshEdVertex *v2, CMeshEdVertex *v3);
CMeshEdVertex *MeshVertexFindScrPt(CMeshFrame &e, int64_t x, int64_t y);
CMeshEdVertex *MeshVertexFindNum(CMeshFrame &e, int64_t needle_num);
void MeshTriDel(CMeshFrame &e, CMeshEdTri *tmpt);
void MeshVertexDel(CMeshFrame &e, CMeshEdVertex *tmpv);
void MeshFence(CMeshFrame &e);
void MeshPolygon(CMeshFrame &e, CMeshEdVertex *start, CMeshEdVertex *end,
                 bool rev);
void MeshPrism(CMeshFrame &e);
void MeshVertexSelAll(CMeshFrame &e, bool val);
void MeshTriSelAll(CMeshFrame &e, bool val);
void MeshVertexIgnoreSet(CMeshFrame &e, bool val);
void MeshP0Capture(CMeshFrame &e);
void MeshP0Offset(CMeshFrame &e, int64_t dx, int64_t dy, int64_t dz);
void MeshVertexSelRect(CMeshFrame &e, int64_t sel_mode, int64_t x1, int64_t x2,
                       int64_t y1, int64_t y2);
void MeshTriSelRect(CMeshFrame &e, int64_t sel_mode, int64_t x1, int64_t x2,
                    int64_t y1, int64_t y2);
int64_t MeshSelCnt(CMeshFrame &e);
void MeshSwapAxes(CMeshFrame &e, size_t o1, size_t o2);
void MeshInvertAxis(CMeshFrame &e, size_t o);
void MeshTransformSel(CMeshFrame &e, const int64_t *r);
void MeshColorTris(CMeshFrame &e);
void MeshRevTris(CMeshFrame &e);
void MeshRecalcCxCy(CTask *task, CMeshFrame &e);
void MeshCurSnap(CMeshFrame &e);
void MeshScaleZoom(CMeshFrame &e, uint64_t scale);
int64_t *MeshSetW2S(CMeshFrame &e, CTask *task);
void MeshCursorW(CMeshFrame &e, CTask *task, int64_t *x, int64_t *y,
                 int64_t *z);
void MeshClipBind(CMeshEdVertex *vertices, CMeshEdTri *triangles);
void MeshClipInit();
void MeshClipRst();
bool MeshClipCopy(CMeshFrame &e);
void MeshClipCut(CMeshFrame &e);
void MeshClipDel(CMeshFrame &e);
void MeshClipPaste(CMeshFrame &e);
void MeshInit(CMeshFrame &e, bool flip_y);
bool MeshLoad(CMeshFrame &e, const uint8_t *src, size_t available);
size_t MeshSize(CMeshFrame &e);
int32_t *MeshSave(CMeshFrame &e, int64_t *_size = nullptr);
void MeshCleanUp(CMeshFrame &e);
void MeshUpdateMenu(CMeshFrame &e);
int32_t *SpriteMeshEd(const uint8_t *head, size_t available, int64_t *_size,
                      bool flip_y);
}
