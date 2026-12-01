#include "../../Compiler/CompilerA.hpp"
#include "DolDoc.hpp"

extern "C" CQueVectU8 *QueVectU8NewCpp(int64_t min_idx);
extern "C" void QueVectU8PutCpp(CQueVectU8 *v, int64_t idx, uint8_t ch);

struct CRILex
{
  CCmpCtrl &cc1, &cc2;
  CQueVectU8 &indent;
  int64_t depth{}, exp_depth{}, one_shot{};
  bool was_new_line{}, is_not_cont{};
};

static int64_t EdRILex(CRILex &rx)
{
  rx.is_not_cont = false;
  do {
    Lex(rx.cc1);
    Lex(rx.cc2);
    const auto i = PrsKeyWord(rx.cc2);
    const auto t1 = rx.cc1.token, t2 = rx.cc2.token;
    if ((t1 == '\n' && t2 == ';') || t2 == '{' || t2 == '}' || t2 == ':' ||
        (t2 == ')' && !rx.exp_depth) || i == KW_ELSE || i == KW_CATCH ||
        i == KW_DO)
      rx.is_not_cont = true;
    if (rx.was_new_line && t2 > TK_EOF &&
        (t1 != ':' || i == KW_CASE || i == KW_DFT || i == KW_START ||
         i == KW_END)) {
      auto *file = rx.cc2.lex_include_stk;
      while (file->next)
        file = file->next;
      if (file->cur_entry != &file->doc->head)
        QueVectU8PutCpp(&rx.indent, file->cur_entry->y,
                        uint8_t(rx.depth + rx.one_shot));
      rx.one_shot = 0;
    }
    rx.was_new_line = t2 == '\n';
  } while (rx.cc1.token == '\n');
  return rx.cc1.token;
}

static void EdRIExp(CRILex &rx)
{
  const auto token = rx.cc1.token;
  if (token == '(' || token == '[') {
    if (!rx.exp_depth++)
      rx.depth += 3;
    const auto close = token == '(' ? ')' : ']';
    EdRILex(rx);
    while (rx.cc1.token > TK_EOF && rx.cc1.token != close)
      EdRIExp(rx);
    if (!--rx.exp_depth) {
      rx.depth -= 3;
      if (rx.depth < 0)
        rx.depth = 0;
    }
  }
  if (rx.cc1.token > TK_EOF)
    EdRILex(rx);
}

static void EdRIStmt(CRILex &rx, bool indent)
{
  if (rx.cc1.token <= TK_EOF)
    return;
  if (rx.cc1.token == '{') {
    rx.depth++;
    EdRILex(rx);
    while (rx.cc1.token > TK_EOF && rx.cc1.token != '}')
      EdRIStmt(rx, false);
    if (--rx.depth < 0)
      rx.depth = 0;
    if (rx.cc1.token > TK_EOF)
      EdRILex(rx);
    return;
  }
  if (indent)
    rx.depth++;
  bool cont;
  do {
    cont = false;
    switch (PrsKeyWord(rx.cc1)) {
    case KW_IF:
      EdRILex(rx);
      EdRIExp(rx);
      EdRIStmt(rx, true);
      if (PrsKeyWord(rx.cc1) == KW_ELSE) {
        EdRILex(rx);
        EdRIStmt(rx, PrsKeyWord(rx.cc1) != KW_IF || rx.cc2.token == '\n');
      }
      break;
    case KW_TRY:
      EdRILex(rx);
      EdRIStmt(rx, true);
      if (PrsKeyWord(rx.cc1) == KW_CATCH) {
        EdRILex(rx);
        EdRIStmt(rx, true);
      }
      break;
    case KW_LOCK:
      EdRILex(rx);
      EdRIStmt(rx, true);
      break;
    case KW_FOR:
    case KW_WHILE:
      EdRILex(rx);
      EdRIExp(rx);
      EdRIStmt(rx, true);
      break;
    case KW_ASM:
    case KW_CLASS:
    case KW_UNION:
      if (EdRILex(rx) == TK_IDENT)
        EdRILex(rx);
      EdRIStmt(rx, true);
      break;
    case KW_DO:
      EdRILex(rx);
      EdRIStmt(rx, true);
      if (PrsKeyWord(rx.cc1) == KW_WHILE) {
        EdRILex(rx);
        EdRIExp(rx);
      }
      if (rx.cc1.token == ';')
        EdRILex(rx);
      break;
    case KW_SWITCH:
      EdRILex(rx);
      EdRIExp(rx);
      if (rx.cc1.token == '{') {
        rx.depth++;
        EdRILex(rx);
        int64_t pending = 0;
        while (rx.cc1.token > TK_EOF && rx.cc1.token != '}') {
          const auto keyword = PrsKeyWord(rx.cc1);
          if (keyword == KW_START || keyword == KW_END || keyword == KW_CASE ||
              keyword == KW_DFT) {
            rx.depth += pending;
            pending = keyword == KW_START;
            if (keyword == KW_END && --rx.depth < 0)
              rx.depth = 0;
            while (EdRILex(rx) > TK_EOF && rx.cc1.token != ':') {
            }
            if (rx.cc1.token > TK_EOF)
              EdRILex(rx);
          } else {
            EdRIStmt(rx, true);
          }
        }
        if (--rx.depth < 0)
          rx.depth = 0;
        if (rx.cc1.token > TK_EOF)
          EdRILex(rx);
      }
      break;
    default:
      if (rx.cc1.token == TK_IDENT &&
          AsmHashFind(rx.cc1.cur_str, HTT_OPCODE | HTT_ASM_KEYWORD)) {
        do {
          EdRILex(rx);
        } while (rx.cc2.token > TK_EOF && rx.cc2.token != '\n');
        rx.is_not_cont = true;
      } else {
        while (rx.cc1.token > TK_EOF && rx.cc1.token != ';' &&
               rx.cc1.token != ':') {
          if (rx.cc2.token == '\n' && !rx.is_not_cont)
            rx.one_shot = 3;
          EdRILex(rx);
        }
        cont = rx.cc1.token == ':';
        if (rx.cc1.token > TK_EOF)
          EdRILex(rx);
      }
    }
  } while (cont && rx.cc1.token != '}');
  if (indent && --rx.depth < 0)
    rx.depth = 0;
}

extern "C" CQueVectU8 *EdRICodeCpp(CDoc *target)
{
  auto &doc = *target;
  auto *indent = QueVectU8NewCpp(doc.cur_entry->y);
  if (!indent)
    return nullptr;
  auto *table = CurrentTask()->hash_table;
  CCmpCtrl cc1, cc2;
  CLexFile file1, file2;
  LexSourceInit(cc1, file1, nullptr, CCF_KEEP_NEW_LINES, doc.filename.name,
                table);
  LexSourceInit(cc2, file2, nullptr, CCF_KEEP_NEW_LINES, doc.filename.name,
                table);
  CRILex rx{cc1, cc2, *indent};
  if (LexAttachDoc(cc1, doc, &file1, doc.cur_entry, doc.cur_col) &&
      LexAttachDoc(cc2, doc, &file2, doc.cur_entry, doc.cur_col)) {
    Lex(cc1);
    EdRIStmt(rx, false);
  }
  LexSourceDel(cc1);
  LexSourceDel(cc2);
  return indent;
}
