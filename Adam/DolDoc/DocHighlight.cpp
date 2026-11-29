#include "DolDoc.hpp"

extern "C" int64_t HashTypeNumCpp(const CHash *entry);

static constexpr uint32_t DOC_COLOR_ALT_TEXT = LTGRAY,
                          DOC_COLOR_COMMENT = GREEN, DOC_COLOR_STR = BROWN,
                          DOC_COLOR_CHAR_CONST = BROWN;

static constexpr uint8_t highlight_hash_type_colors[]{
    LTPURPLE, 0,    CYAN, LTCYAN, LTBLUE, BLUE, PURPLE, 0, 0,
    BLUE,     BLUE, BLUE, LTRED,  0,      0,    0,      0};

static bool HighlightAlphaNumeric(uint8_t ch)
{
  return char_bmp_alpha_numeric[ch / 32] & (1u << (ch % 32));
}

uint32_t *DocHighlight(CDocEntryBase &doc_e, char *src, size_t len,
                       uint32_t attr)
{
  auto *res = reinterpret_cast<uint32_t *>(
      MAlloc((len + 1) * sizeof(uint32_t), CurrentTask()->data_heap));
  if (!res)
    return nullptr;
  auto *dst = res;
  char *ptr;
  auto &s = doc_e.settings;
  uint8_t ch, ch1, last_ch;
  uint32_t tmp_u32_attr, mask_tmp_u32_attr = attr & 0xFFFFF000;
  int64_t comment_depth, brace_depth = s.brace_depth,
                         paren_depth = s.paren_depth;
  switch (s.state) {
  case DOCSS_NORMAL:
  hl_normal:
    while (len) {
      while (len && !HighlightAlphaNumeric(*src)) {
        tmp_u32_attr = attr;
        ch1 = *src++;
        switch (ch1) {
        case '/':
          if (len >= 2) {
            if (*src == '/') {
              tmp_u32_attr = DOC_COLOR_COMMENT << 8 | mask_tmp_u32_attr;
              *dst++ = ch1 + tmp_u32_attr;
              *dst++ = uint8_t(*src++) + tmp_u32_attr;
              len -= 2;
              goto hl_cpp_comment;
            } else if (*src == '*') {
              tmp_u32_attr = DOC_COLOR_COMMENT << 8 | mask_tmp_u32_attr;
              *dst++ = ch1 + tmp_u32_attr;
              *dst++ = uint8_t(*src++) + tmp_u32_attr;
              len -= 2;
              comment_depth = 1;
              goto hl_comment;
            }
          }
          break;
        case '\'':
          tmp_u32_attr = DOC_COLOR_CHAR_CONST << 8 | mask_tmp_u32_attr;
          *dst++ = ch1 + tmp_u32_attr;
          len--;
          goto hl_single_quote;
        case '"':
          tmp_u32_attr = DOC_COLOR_STR << 8 | mask_tmp_u32_attr;
          *dst++ = ch1 + tmp_u32_attr;
          len--;
          goto hl_dbl_quote;
        case '(':
          if (paren_depth++ & 1)
            tmp_u32_attr = DOC_COLOR_ALT_TEXT << 8 | mask_tmp_u32_attr;
          break;
        case ')':
          if (--paren_depth & 1)
            tmp_u32_attr = DOC_COLOR_ALT_TEXT << 8 | mask_tmp_u32_attr;
          break;
        case '{':
          if (brace_depth++ & 1)
            tmp_u32_attr = DOC_COLOR_ALT_TEXT << 8 | mask_tmp_u32_attr;
          break;
        case '}':
          if (--brace_depth & 1)
            tmp_u32_attr = DOC_COLOR_ALT_TEXT << 8 | mask_tmp_u32_attr;
          break;
        }
        *dst++ = ch1 + tmp_u32_attr;
        if (!--len)
          goto hl_normal_done;
      }
      ptr = src;
      while (len && HighlightAlphaNumeric(*src)) {
        src++;
        len--;
      }
      ch = *src;
      *src = 0;
      if (const auto *tmph = HashFind(
              ptr, adam_task ? adam_task->hash_table : nullptr,
              HTT_EXPORT_SYS_SYM | HTT_DEFINE_STR | HTT_GLBL_VAR | HTT_CLASS |
                  HTT_INTERNAL_TYPE | HTT_FUN | HTT_KEYWORD | HTT_ASM_KEYWORD |
                  HTT_OPCODE | HTT_REG))
        tmp_u32_attr =
            uint32_t(highlight_hash_type_colors[HashTypeNumCpp(tmph)]) << 8 |
            mask_tmp_u32_attr;
      else
        tmp_u32_attr = attr;
      while ((ch1 = *ptr++))
        *dst++ = ch1 + tmp_u32_attr;
      *src = ch;
    }
  hl_normal_done:
    s.state = DOCSS_NORMAL;
    s.comment_depth = 0;
    break;
  case DOCSS_SINGLE_QUOTE:
    tmp_u32_attr = DOC_COLOR_CHAR_CONST << 8 | mask_tmp_u32_attr;
  hl_single_quote:
    last_ch = 0;
    while (len--) {
      ch1 = *src++;
      *dst++ = ch1 + tmp_u32_attr;
      if (last_ch != '\\' && ch1 == '\'')
        goto hl_normal;
      last_ch = last_ch == '\\' && ch1 == '\\' ? 0 : ch1;
    }
    s.state = DOCSS_SINGLE_QUOTE;
    s.comment_depth = 0;
    break;
  case DOCSS_DBL_QUOTE:
    tmp_u32_attr = DOC_COLOR_CHAR_CONST << 8 | mask_tmp_u32_attr;
  hl_dbl_quote:
    last_ch = 0;
    while (len--) {
      ch1 = *src++;
      *dst++ = ch1 + tmp_u32_attr;
      if (last_ch != '\\' && ch1 == '"')
        goto hl_normal;
      last_ch = last_ch == '\\' && ch1 == '\\' ? 0 : ch1;
    }
    s.state = DOCSS_DBL_QUOTE;
    s.comment_depth = 0;
    break;
  case DOCSS_COMMENT:
    tmp_u32_attr = DOC_COLOR_COMMENT << 8 | mask_tmp_u32_attr;
    comment_depth = s.comment_depth;
  hl_comment:
    last_ch = 0;
    while (len--) {
      ch1 = *src++;
      *dst++ = ch1 + tmp_u32_attr;
      if (last_ch == '*' && ch1 == '/') {
        if (!--comment_depth)
          goto hl_normal;
      } else if (last_ch == '/' && ch1 == '*')
        comment_depth++;
      last_ch = ch1;
    }
    s.state = DOCSS_COMMENT;
    s.comment_depth = comment_depth;
    break;
  case DOCSS_CPP_Z_COMMENT:
    tmp_u32_attr = DOC_COLOR_COMMENT << 8 | mask_tmp_u32_attr;
  hl_cpp_comment:
    while (len--)
      *dst++ = uint8_t(*src++) + tmp_u32_attr;
    s.state = DOCSS_CPP_Z_COMMENT;
    s.comment_depth = 0;
    break;
  }
  s.paren_depth = paren_depth;
  s.brace_depth = brace_depth;
  *dst = 0;
  return res;
}

extern "C" uint32_t *DocHighlightCpp(CDocEntryBase *doc_e, char *src,
                                     int64_t len, int64_t attr)
{
  if (!doc_e || !src || uint64_t(len) >= SIZE_MAX / sizeof(uint32_t))
    return nullptr;
  return DocHighlight(*doc_e, src, len, attr);
}
