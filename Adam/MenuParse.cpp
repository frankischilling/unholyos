#include "../Compiler/CompilerA.hpp"
#include "Menu.hpp"

static bool MenuNewSub(CCmpState &state, CTask *task, CMenuEntry **link,
                       const char *&error)
{
  auto &cc=state.cc;
  while (cc.token == TK_IDENT) {
    auto *entry = reinterpret_cast<CMenuEntry *>(
        CAlloc(sizeof(CMenuEntry), task->data_heap));
    if (!entry) {
      error = "Out of memory";
      return false;
    }
    *link = entry;
    link = &entry->next;
    auto length = StrLen(cc.cur_str);
    if (length >= sizeof(entry->name))
      length = sizeof(entry->name) - 1;
    MemCpy(entry->name, cc.cur_str, length);

    if (Lex(state) == '(') {
      entry->msg_code = -MSG_KEY_DOWN;
      Lex(state);
      int64_t *args[]{&entry->msg_code, &entry->arg1, &entry->arg2};
      for (size_t i = 0; i < 3 && cc.token != ')'; i++) {
        if (cc.token != ',') {
          auto *machine = LexTypedExpression2Bin(state, RT_I64, true);
          uint64_t value;
          bool okay = machine && CmpCall(state, machine, value);
          Free(machine);
          if (!okay) {
            error = "Invalid menu expression";
            return false;
          }
          *args[i] = value;
        }
        if (i == 2 || cc.token != ',')
          break;
        Lex(state);
      }
      if (cc.token != ')') {
        error = "Missing ')' at ";
        return false;
      }
      if (Lex(state) != ';') {
        error = "Missing ';' at";
        return false;
      }
      Lex(state);
    } else if (cc.token == '{') {
      entry->dir = true;
      Lex(state);
      if (!MenuNewSub(state, task, &entry->sub, error))
        return false;
      if (cc.token != '}') {
        error = "Missing '}' at ";
        return false;
      }
      Lex(state);
    } else {
      error = "Expecting '{' at ";
      return false;
    }
  }
  return true;
}

extern "C" bool MenuParseCpp(CCmpCtrl &cc,CTask *task,CMenuEntry **link,
                             const char *&error,uint64_t &exception)
{
  CCmpState state{cc};
  Lex(state);
  bool okay=MenuNewSub(state,task,link,error);
  if (okay && cc.token==TK_ERROR) {
    error="Invalid menu source";
    okay=false;
  }
  exception=state.jit_exception;
  return okay;
}
