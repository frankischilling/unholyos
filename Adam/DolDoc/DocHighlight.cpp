#include "DocSource.hpp"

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

namespace {
constexpr bool Digit(char c) { return c>='0' && c<='9'; }
constexpr char Lower(char c) { return c>='A' && c<='Z' ? c+32 : c; }
constexpr bool Alpha(char c) { return Lower(c)>='a' && Lower(c)<='z'; }

// Build the index at compile time. Compare the spelling on hash collisions.
template<unsigned capacity> struct SourceWords {
  char text[capacity]{};
  uint16_t words[512]{};
  unsigned used=1;

  static constexpr unsigned Hash(const char *p,size_t n,bool fold)
  {
    unsigned h=0;
    for (size_t i=0;i<n;i++)
      h=h*31+(fold ? Lower(p[i]) : p[i]);
    return h%512;
  }

  constexpr void Add(uint8_t color,const char *p)
  {
    while (*p) {
      const auto *start=p;
      while (*p && *p!=' ')
        p++;
      auto n=uint8_t(p-start);
      auto h=Hash(start,n,false);
      while (words[h])
        h=(h+1)%512;
      words[h]=used;
      text[used++]=color;
      text[used++]=n;
      while (start<p)
        text[used++]=*start++;
      if (*p)
        p++;
    }
  }

  int Find(const char *p,size_t n,bool fold) const
  {
    for (auto h=Hash(p,n,fold);words[h];h=(h+1)%512) {
      const auto *w=text+words[h];
      if (uint8_t(w[1])!=n)
        continue;
      size_t i=0;
      while (i<n && w[i+2]==(fold ? Lower(p[i]) : p[i]))
        i++;
      if (i==n)
        return w[0];
    }
    return -1;
  }
};

constexpr int unholy_type=16;

constexpr auto cpp_words=[] {
  SourceWords<1250> table;
  table.Add(BLUE,
    "alignas alignof and and_eq asm auto bitand bitor bool break case catch char "
    "char8_t char16_t char32_t class compl concept const consteval constexpr constinit "
    "const_cast continue co_await co_return co_yield decltype default delete do double "
    "dynamic_cast else enum explicit export extern false float for friend goto if inline "
    "int long mutable namespace new noexcept not not_eq nullptr operator or or_eq private "
    "protected public register reinterpret_cast requires return short signed sizeof static "
    "static_assert static_cast struct switch template this thread_local throw true try "
    "typedef typeid typename union unsigned using virtual void volatile wchar_t while "
    "xor xor_eq final override import module");
  table.Add(unholy_type,"U0 U8 I8 U16 I16 U32 I32 U64 I64 F64 Bool TRUE FALSE NULL");
  return table;
}();

constexpr auto nasm_words=[] {
  SourceWords<2900> table;
  table.Add(CYAN,
    "bits use16 use32 use64 default rel abs section segment global extern common absolute "
    "org cpu align alignb struc endstruc istruc at iend incbin times equ db dw dd dq dt "
    "do dy dz resb resw resd resq rest reso resy resz byte word dword qword tword oword "
    "yword zword strict short near far nosplit wrt");
  table.Add(LTRED,
    "al ah bl bh cl ch dl dh sil dil spl bpl ax bx cx dx si di sp bp ip "
    "eax ebx ecx edx esi edi esp ebp eip rax rbx rcx rdx rsi rdi rsp rbp rip "
    "cs ds es fs gs ss st0 st1 st2 st3 st4 st5 st6 st7 cr0 cr2 cr3 cr4 cr8 "
    "r8 r9 r10 r11 r12 r13 r14 r15 r8b r9b r10b r11b r12b r13b r14b r15b "
    "r8w r9w r10w r11w r12w r13w r14w r15w r8d r9d r10d r11d r12d r13d r14d r15d");
  table.Add(BLUE,
    "adc add and bsf bsr bswap bt btc btr bts call cbw cdq cdqe clc cld cli clts cmc "
    "cmp cmpsb cmpsw cmpsd cmpsq cmpxchg cpuid cqo cwd cwde dec div enter hlt idiv imul "
    "in inc int int3 invlpg iret iretd iretq ja jae jb jbe jc je jg jge jl jle jmp jna "
    "jnae jnb jnbe jnc jne jng jnge jnl jnle jno jnp jns jnz jo jp js jz jrcxz "
    "lea leave lgdt lidt lldt ltr lock lodsb lodsw lodsd lodsq loop loope loopne "
    "mov movsb movsw movsd movsq movsx movsxd movzx mul neg nop not or out pause "
    "pop popa popad popf popfq push pusha pushad pushf pushfq rcl rcr rdmsr rdtsc rep "
    "repe repne repz repnz ret retn retf rol ror sal sar sbb scasb scasw scasd scasq "
    "sete setne setz setnz setc setnc seta setb setl setg cmove cmovne cmovz cmovnz "
    "shl shld shr shrd stc std sti stosb stosw stosd stosq sub syscall sysret test ud2 "
    "wait wrmsr xadd xchg xor fadd faddp fsub fsubp fmul fmulp fdiv fdivp fld fld1 fldz "
    "fldpi fst fstp fild fistp finit fninit fwait fsin fcos fsqrt fabs fchs fxch "
    "fnstsw fldcw fnstcw fucomip fxsave fxrstor movaps movups movd movq pxor");
  return table;
}();
}

uint32_t *DocSourceHighlight(DocSource mode,CDocSettings &s,const char *src,
                             size_t len,uint32_t attr)
{
  auto *res=reinterpret_cast<uint32_t *>(
      MAlloc((len+1)*sizeof(uint32_t),CurrentTask()->data_heap));
  if (!res)
    return nullptr;
  const bool nasm=mode==DocSource::Nasm;
  size_t i=0;
  while (i<len) {
    const auto start=i;
    const char c=src[i],next=i+1<len ? src[i+1] : 0;
    int color=-1;
    if (s.state==DOCSS_CPP_Z_COMMENT || (!s.state && (nasm ? c==';' : c=='/' && next=='/'))) {
      s.state=DOCSS_CPP_Z_COMMENT;
      color=DOC_COLOR_COMMENT;
      i=len;
    } else if (s.state==DOCSS_COMMENT ||
               (!s.state && !nasm && c=='/' && next=='*')) {
      if (!s.state)
        i+=2;
      s.state=DOCSS_COMMENT;
      color=DOC_COLOR_COMMENT;
      while (i<len) {
        if (src[i++]=='*' && i<len && src[i]=='/') {
          i++;
          s.state=DOCSS_NORMAL;
          break;
        }
      }
    } else if (s.state || c=='"' || c=='\'' || (nasm && c==96)) {
      if (!s.state) {
        s.state=c=='\'' ? DOCSS_SINGLE_QUOTE : DOCSS_DBL_QUOTE;
        s.comment_depth=c;
        i++;
      }
      color=DOC_COLOR_STR;
      while (i<len) {
        const char ch=src[i++];
        if (ch==s.comment_depth) {
          s.state=DOCSS_NORMAL;
          s.comment_depth=0;
          break;
        }
        if (ch=='\\' && (!nasm || s.comment_depth==96) && i<len)
          i++;
      }
    } else if (Digit(c) || (c=='.' && Digit(next)) || (nasm && c=='$' && Digit(next))) {
      color=LTPURPLE;
      i++;
      while (i<len) {
        const char ch=src[i],prev=Lower(src[i-1]);
        if (!(Alpha(ch) || Digit(ch) || ch=='_' || ch=='.' || (!nasm && ch=='\'') ||
              ((ch=='+' || ch=='-') && (prev=='e' || prev=='p'))))
          break;
        i++;
      }
    } else if ((!nasm && c=='#') || (nasm && c=='%' && (Alpha(next) || Digit(next)))) {
      color=CYAN;
      i++;
      while (i<len && src[i]==' ')
        i++;
      while (i<len && (Alpha(src[i]) || Digit(src[i]) || src[i]=='_'))
        i++;
    } else if (Alpha(c) || c=='_' || (nasm && (c=='.' || c=='$'))) {
      i++;
      while (i<len && (Alpha(src[i]) || Digit(src[i]) || src[i]=='_' ||
                       (nasm && (src[i]=='.' || src[i]=='$' || src[i]=='@'))))
        i++;
      if (nasm && i<len && src[i]==':')
        color=PURPLE;
      else if (nasm && i-start>=4 && i-start<=5 && Lower(c)>='x' && Lower(c)<='z' &&
               Lower(next)=='m' && Lower(src[start+2])=='m' && Digit(src[start+3]) &&
               Digit(src[i-1]))
        color=LTRED;
      else if (nasm)
        color=nasm_words.Find(src+start,i-start,true);
      else {
        color=cpp_words.Find(src+start,i-start,false);
        if (color==unholy_type)
          color=mode==DocSource::UnholyCpp ? int(BLUE) : -1;
      }
    } else
      i++;
    const auto style=color<0 ? attr : (attr&0xFFFFF000)|(uint32_t(color)<<8);
    for (auto j=start;j<i;j++)
      res[j]=style+uint8_t(src[j]);
  }
  res[len]=0;
  return res;
}
