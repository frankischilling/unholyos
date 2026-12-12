#include "Gr.hpp"
#include "GrGlbls.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "../../Compiler/CompilerA.hpp"
#include "../../Compiler/Lex.hpp"

#include <bit>

struct CCode2Sprite
{
  CCmpCtrl &cc;
  int64_t element;
  CLexBuffer output, data, tris, color;
  char *text = nullptr;

  explicit CCode2Sprite(CCmpCtrl &cc, int64_t element = -1)
      : cc(cc), element(element)
  {
  }
};

static void SpriteCodeNeed(CCmpCtrl &cc, int64_t token, const char *message)
{
  if (cc.token != token)
    LexExceptCpp(cc, message);
}

static void SpriteCodeAppend(CLexBuffer &buffer, const void *data, size_t size)
{
  if (!buffer.Append(data, size))
    RaiseHolyC(0x6D654D74754FULL); // OutMem
}

static void SpriteCodePut(CLexBuffer &buffer, uint8_t ch)
{
  SpriteCodeAppend(buffer, &ch, sizeof(ch));
}

static uint64_t SpriteCodeExpression(CCmpCtrl &cc, bool floating)
{
  return floating ? LexExpressionF64Cpp(cc) : uint64_t(LexExpressionI64Cpp(cc));
}

static int32_t SpriteCodeI32(CCmpCtrl &cc)
{
  return int32_t(SpriteCodeExpression(cc, false));
}

static void SpriteCodeAngle(CCmpCtrl &cc, uint8_t *angle)
{
  constexpr auto scale = std::bit_cast<uint64_t>(3.141592653589793 / 180);
  auto bits = F64MulBits(scale, SpriteCodeExpression(cc, true));
  MemCpy(angle, &bits, sizeof(bits));
}

static CD3I32 SpriteCodePoint(CCmpCtrl &cc, bool depth = false)
{
  CD3I32 point;
  if (depth) {
    LexD3I32Cpp(cc,&point);
  } else {
    CD2I32 p;
    LexD2I32Cpp(cc,&p);
    point={p.x,p.y,0};
  }
  return point;
}

static int32_t SpriteCodePoints(CCode2Sprite &source, bool depth)
{
  auto &cc = source.cc;
  int32_t count = 0;
  while (cc.token == '(') {
    if (count == INT32_MAX)
      LexExceptCpp(cc, "Too many sprite points at ");
    auto point = SpriteCodePoint(cc, depth);
    SpriteCodeAppend(source.data, &point, depth ? sizeof(point) : offsetof(CD3I32, z));
    ++count;
    if (cc.token == ',')
      Lex(cc);
  }
  return count;
}

static uint32_t SpriteCodeColor(CCode2Sprite &source, int64_t marker)
{
  auto &cc = source.cc;
  auto &text = source.color;
  text.Clear();
  int64_t ch;
  while ((ch = LexGetChar(cc)) != 0 && ch != marker)
    SpriteCodePut(text, ch);
  if (ch)
    cc.flags |= CCF_USE_LAST_U16;
  SpriteCodePut(text, 0);
  auto color = Str2ColorU32Cpp(text.Data());
  text.Clear();
  Lex(cc);
  return color;
}

static void SpriteCodePolyPt(CCode2Sprite &source, CSprite &g)
{
  auto &cc = source.cc;
  auto p = SpriteCodePoint(cc);
  SpriteCodeNeed(cc, ',', "Expecting ',' at ");
  g.npu = {SPT_POLYPT,0,p.x,p.y};
  unsigned bits = 0, pending = 0;
  int64_t ch;
  while ((ch = LexGetChar(cc)) != '}') {
    if (!ch)
      LexExceptCpp(cc, "Expecting '}' at ");
    if (ch < '0' || ch > '7')
      continue;
    if (g.npu.num == INT32_MAX)
      LexExceptCpp(cc, "Too many sprite points at ");
    bits |= unsigned(ch - '0') << pending;
    pending += 3;
    ++g.npu.num;
    if (pending >= 8) {
      SpriteCodePut(source.data, bits);
      bits >>= 8;
      pending -= 8;
    }
  }
  if (pending)
    SpriteCodePut(source.data, bits);
  cc.flags |= CCF_USE_LAST_U16;
  Lex(cc);
}

static void SpriteCodeBitmap(CCode2Sprite &source, CSprite &g)
{
  auto &cc = source.cc;
  auto p = SpriteCodePoint(cc);
  SpriteCodeNeed(cc, ':', "Expecting ':' at ");
  Lex(cc);
  auto size = SpriteCodePoint(cc);
  SpriteCodeNeed(cc, ',', "Expecting ',' at ");
  const bool pack = source.element == -1;
  if (pack && (size.x < 0 || size.y < 0))
    LexExceptCpp(cc, "Invalid bitmap dimensions at ");
  const size_t pitch = (size_t(size.x) + 7) & ~size_t{7};
  const size_t extent = pack ? pitch * size.y : SIZE_MAX;
  g.pwhu.pwh = {{SPT_BITMAP,p.x,p.y},size.x,size.y};
  int64_t ch;
  while ((ch = LexGetChar(cc)) != '}') {
    if (!ch)
      LexExceptCpp(cc, "Expecting '}' at ");
    if (source.data.Size() == extent)
      continue;
    if ('0' <= ch && ch <= '9')
      SpriteCodePut(source.data, ch - '0');
    else if ('A' <= ch && ch <= 'F')
      SpriteCodePut(source.data, ch - 'A' + 10);
    else if ('a' <= ch && ch <= 'f')
      SpriteCodePut(source.data, ch - 'a' + 10);
    else if (ch == ' ' || ch == CH_SHIFT_SPACE)
      SpriteCodePut(source.data, TRANSPARENT);
    else if (ch == '_')
      SpriteCodePut(source.data, 0);
  }
  cc.flags |= CCF_USE_LAST_U16;
  Lex(cc);
  // Code2SpriteElem returns all supplied pixels. Only the packed stream
  // needs the full declared extent for SpriteQue2Sprite's copy.
  if (pack && source.data.Size() != extent)
    LexExceptCpp(cc, "Bitmap has too few pixels at ");
}

static void SpriteCodeMesh(CCode2Sprite &source, CSprite &g)
{
  auto &cc = source.cc;
  bool shiftable = SpriteCodeExpression(cc, false);
  SpriteCodeNeed(cc, ',', "Expecting ',' at ");
  Lex(cc);
  CD3I32 origin{};
  if (shiftable) {
    origin = SpriteCodePoint(cc, true);
    SpriteCodeNeed(cc, ':', "Expecting ':' at ");
    Lex(cc);
  }
  auto vertices = SpriteCodePoints(source, true);
  SpriteCodeNeed(cc, ':', "Expecting ':' at ");
  Lex(cc);
  int32_t triangles = 0;
  CLexBuffer &mesh = source.tris;
  while (cc.token == '(') {
    if (triangles == INT32_MAX)
      LexExceptCpp(cc, "Too many mesh triangles at ");
    CMeshTri tri{int32_t(SpriteCodeColor(source, ',')),{}};
    for (int i = 0; i < 3; ++i) {
      SpriteCodeNeed(cc, ',', "Expecting ',' at ");
      Lex(cc);
      tri.nums[i] = SpriteCodeI32(cc);
    }
    SpriteCodeNeed(cc, ')', "Expecting ')' at ");
    Lex(cc);
    SpriteCodeAppend(mesh, &tri, sizeof(tri));
    ++triangles;
    if (cc.token == ',')
      Lex(cc);
  }
  if (shiftable)
    g.pmu = {SPT_SHIFTABLE_MESH,origin.x,origin.y,origin.z,vertices,triangles};
  else
    g.mu = {SPT_MESH,vertices,triangles};
}

static void Code2SpriteElem(CCode2Sprite &source, uint8_t type)
{
  auto &cc = source.cc;
  CSprite g{};
  size_t size = 0;
  source.data.Clear();
  source.tris.Clear();
  if (type == SPT_COLOR || type == SPT_DITHER_COLOR) {
    auto color = SpriteCodeColor(source, '}');
    if (color & ROPF_DITHER) {
      g.d = {SPT_DITHER_COLOR,uint16_t((color & 255) | ((color >> 8) & 0xff00))};
      size = sizeof(g.d);
    } else {
      g.c = {SPT_COLOR,uint8_t(color)};
      size = sizeof(g.c);
    }
  } else {
    Lex(cc);
    switch (type) {
    case SPT_TRANSFORM_ON:
    case SPT_TRANSFORM_OFF:
      g.type = SpriteCodeExpression(cc, false) ? SPT_TRANSFORM_ON : SPT_TRANSFORM_OFF;
      size = sizeof(g.b);
      break;
    case SPT_LINE:
    case SPT_ARROW:
    case SPT_PLANAR_SYMMETRY: {
      auto p = SpriteCodePoint(cc);
      SpriteCodeNeed(cc, ',', "Expecting ',' at ");
      Lex(cc);
      auto q = SpriteCodePoint(cc);
      g.pp = {{type,p.x,p.y},q.x,q.y};
      size = sizeof(g.pp);
      break;
    }
    case SPT_RECT:
    case SPT_ROTATED_RECT: {
      auto p = SpriteCodePoint(cc);
      SpriteCodeNeed(cc, ':', "Expecting ':' at ");
      Lex(cc);
      auto q = SpriteCodePoint(cc);
      int32_t x2 = uint32_t(p.x) + q.x, y2 = uint32_t(p.y) + q.y;
      if (cc.token == ',') {
        Lex(cc);
        g.ppa = {{{SPT_ROTATED_RECT,p.x,p.y},x2,y2},0};
        SpriteCodeAngle(cc, reinterpret_cast<uint8_t *>(&g) +
                              offsetof(CSprite, ppa) + offsetof(CSpritePtPtAng, angle));
        size = sizeof(g.ppa);
      } else {
        g.pp = {{SPT_RECT,p.x,p.y},x2,y2};
        size = sizeof(g.pp);
      }
      break;
    }
    case SPT_PT:
    case SPT_SHIFT:
    case SPT_FLOOD_FILL:
    case SPT_FLOOD_FILL_NOT: {
      auto p = SpriteCodePoint(cc);
      if (type == SPT_FLOOD_FILL || type == SPT_FLOOD_FILL_NOT) {
        type = SPT_FLOOD_FILL;
        if (cc.token == ',') {
          Lex(cc);
          if (SpriteCodeExpression(cc, false))
            type = SPT_FLOOD_FILL_NOT;
        }
      }
      g.p = {type,p.x,p.y};
      size = sizeof(g.p);
      break;
    }
    case SPT_THICK:
      g.t = {type,SpriteCodeI32(cc)};
      size = sizeof(g.t);
      break;
    case SPT_CIRCLE: {
      auto p = SpriteCodePoint(cc);
      SpriteCodeNeed(cc, ':', "Expecting ':' at ");
      Lex(cc);
      g.pr = {{type,p.x,p.y},SpriteCodeI32(cc)};
      size = sizeof(g.pr);
      break;
    }
    case SPT_POLYGON:
    case SPT_ELLIPSE: {
      int32_t sides = 0;
      if (type == SPT_POLYGON) {
        sides = SpriteCodeI32(cc);
        SpriteCodeNeed(cc, ',', "Expecting ',' at ");
        Lex(cc);
      }
      auto p = SpriteCodePoint(cc);
      SpriteCodeNeed(cc, ':', "Expecting ':' at ");
      Lex(cc);
      auto q = SpriteCodePoint(cc);
      SpriteCodeNeed(cc, ',', "Expecting ',' at ");
      Lex(cc);
      if (type == SPT_POLYGON) {
        g.pwhas = {{{{type,p.x,p.y},q.x,q.y},0},sides};
        size = sizeof(g.pwhas);
      } else {
        g.pwha = {{{type,p.x,p.y},q.x,q.y},0};
        size = sizeof(g.pwha);
      }
      SpriteCodeAngle(cc, reinterpret_cast<uint8_t *>(&g) +
                            offsetof(CSprite, pwha) + offsetof(CSpritePtWHAng, angle));
      break;
    }
    case SPT_TEXT:
    case SPT_TEXT_BOX:
    case SPT_TEXT_DIAMOND: {
      auto p = SpriteCodePoint(cc);
      SpriteCodeNeed(cc, ',', "Expecting ',' at ");
      Lex(cc);
      SpriteCodeNeed(cc, TK_STR, "Expecting string at ");
      size_t ignored;
      source.text = LexExtStr(cc, ignored);
      if (!source.text)
        LexExceptCpp(cc, "Expecting string at ");
      size_t len = 0;
      while (source.text[len])
        ++len;
      SpriteCodeAppend(source.data, source.text, len + 1);
      Free(source.text);
      source.text = nullptr;
      g.ps.p = {type,p.x,p.y};
      size = sizeof(g.ps);
      break;
    }
    case SPT_POLYLINE:
    case SPT_BSPLINE2:
    case SPT_BSPLINE2_CLOSED:
    case SPT_BSPLINE3:
    case SPT_BSPLINE3_CLOSED: {
      bool spline = type != SPT_POLYLINE;
      auto points = SpriteCodePoints(source, spline);
      if (points < 2)
        LexExceptCpp(cc, "Expecting point at ");
      if (spline) {
        bool closed = SpriteCodeExpression(cc, false);
        bool cubic = type == SPT_BSPLINE3 || type == SPT_BSPLINE3_CLOSED;
        type = cubic ? SPT_BSPLINE3 : SPT_BSPLINE2;
        if (closed)
          ++type;
      }
      g.nu = {type,points};
      size = sizeof(g.nu);
      break;
    }
    case SPT_POLYPT:
      SpriteCodePolyPt(source, g);
      size = sizeof(g.npu);
      break;
    case SPT_BITMAP:
      SpriteCodeBitmap(source, g);
      size = sizeof(g.pwhu);
      break;
    case SPT_MESH:
    case SPT_SHIFTABLE_MESH:
      SpriteCodeMesh(source, g);
      size = g.type == SPT_MESH ? sizeof(g.mu) : sizeof(g.pmu);
      break;
    default:
      LexExceptCpp(cc, "Expecting '}' at ");
    }
  }
  SpriteCodeNeed(cc, '}', "Expecting '}' at ");
  Lex(cc);
  SpriteCodeNeed(cc, ';', "Expecting ';' at ");
  SpriteCodeAppend(source.output, &g.type, size);
  SpriteCodeAppend(source.output, source.data.Data(), source.data.Size());
  SpriteCodeAppend(source.output, source.tris.Data(), source.tris.Size());
}

extern "C" void Code2SpriteBodyCpp(CCode2Sprite *source)
{
  if (source->element != -1) {
    // Single records include the two queue links before CSprite.start.
    const uint64_t links[2]{};
    static_assert(sizeof(links) == offsetof(CSprite, type));
    SpriteCodeAppend(source->output, links, sizeof(links));
    Code2SpriteElem(*source, source->element);
    return;
  }
  auto &cc = source->cc;
  auto *symbols = cc.htc.hash_table_lst;
  do {
    cc.htc.hash_table_lst = nullptr;
    auto token = Lex(cc);
    if (token == TK_EOF)
      break;
    auto *elem = token == TK_IDENT
                     ? HashFind(cc.cur_str, gr.sprite_hash, SPHT_ELEM_CODE)
                     : nullptr;
    if (!elem)
      LexExceptCpp(cc, "Expecting sprite element type name at ");
    cc.htc.hash_table_lst = symbols;
    if (Lex(cc) == '{')
      Code2SpriteElem(*source, reinterpret_cast<CHashGeneric *>(elem)->user_data0);
  } while (cc.token);
}

extern "C" void Code2SpriteBodyHC();

static bool SpriteParse(CCode2Sprite &source)
{
  const auto okay =
      CallHolyC1Checked(reinterpret_cast<uintptr_t>(Code2SpriteBodyHC),
                        reinterpret_cast<uintptr_t>(&source));
  Free(source.text);
  return okay;
}

extern "C" CSprite *Code2SpriteElemCpp(CCmpCtrl *cc, int64_t type)
{
  if (!cc || type <= SPT_END || type >= SPT_TYPES_NUM)
    RaiseHolyC(COMPILER_ERROR);
  uint64_t error;
  {
    CCode2Sprite source(*cc, type);
    if (SpriteParse(source)) {
      if (auto *record = source.output.TakeString())
        return reinterpret_cast<CSprite *>(record);
      error = 0x6D654D74754FULL; // OutMem
    } else
      error = CurrentTask()->except_ch;
  }
  // Code2Sprite catches syntax errors. A direct Code2SpriteElem caller
  // owns the lexer and expects the exception after the buffers are freed.
  RaiseHolyC(error);
}

uint8_t *Code2Sprite(CDoc *&doc, int64_t *size)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL || !gr.sprite_hash) {
    if (size)
      *size = 0;
    return nullptr;
  }
  CCmpCtrl cc;
  CLexFile file;
  CCode2Sprite source(cc);
  auto *task = CurrentTask();
  LexSourceInit(cc, file, nullptr, CCF_DONT_FREE_BUF, nullptr,
                task->hash_table);
  bool unlock = DocLock(*doc);
  bool okay = false;
  if (LexAttachDoc(cc, *doc)) {
    // LexFilePop owns a nonempty document above the initial source frame.
    // An empty attachment is a character buffer in Compiler/Lex.HC.
    const bool attached = cc.lex_include_stk->flags & LFSF_DOC;
    if (!attached)
      cc.lex_include_stk->doc = nullptr;
    okay = SpriteParse(source);
    if (attached) {
      auto *input = cc.lex_include_stk;
      while (input->next && input->next != &file)
        input = input->next;
      if (input == &file)
        doc = nullptr;
      else
        input->doc = nullptr; // A syntax error left the draft in the editor.
    }
  }
  LexSourceDel(cc);
  if (unlock && doc)
    DocUnlock(*doc);
  const auto bytes =
      okay && source.output.Put(SPT_END) ? source.output.Size() : 0;
  auto *result =
      bytes ? reinterpret_cast<uint8_t *>(source.output.TakeString()) : nullptr;
  if (size)
    *size = result ? bytes : 0;
  return result;
}

extern "C" uint8_t *Code2SpriteCpp(CDoc *doc, int64_t *size)
{
  return Code2Sprite(doc, size);
}
