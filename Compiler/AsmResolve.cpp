#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"

extern "C" void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,
                            const uintptr_t *frame);

const CHashExport *AsmExternal(const CCmpCtrl &cc,const CAOT *aot,
                               const char *name)
{
  auto *entry=HashFind(name,cc.htc.hash_table_lst,HTT_EXPORT_SYS_SYM);
  if (!entry && !aot)
    entry=HashFind(name,CurrentTask()->hash_table,HTT_EXPORT_SYS_SYM);
  return entry && !(entry->type & (HTF_IMPORT | HTF_UNRESOLVED))
             ? reinterpret_cast<const CHashExport *>(entry)
             : nullptr;
}

bool AsmGlobalAddress(const CHashGlblVar &var,const CAOT *aot,uint64_t &address)
{
  if (var.sym.hash.type & HTF_UNRESOLVED)
    return false;
  if (!aot && var.data_addr)
    address=reinterpret_cast<uintptr_t>(var.data_addr);
  else if (aot && (var.flags & (GVF_ALIAS | GVF_IMPORT))==GVF_ALIAS &&
           var.data_addr)
    address=reinterpret_cast<const CHashExport *>(var.data_addr)->val;
  else if (auto *block=aot ? AOTBinBlkFind(*aot,&var) : nullptr)
    address=block->rip;
  else
    return false;
  return true;
}

struct CAsmValue
{
  uint64_t num;
  int bases;
  bool c_address;

  void Add(uint64_t address,int sign,bool relocatable)
  {
    num+=sign*address;
    if (relocatable)
      bases+=sign;
    else
      c_address=!c_address;
  }
};

struct CAsmAOTRef
{
  CAsmAOTRef *next;
  uint8_t *dest;
  CAsmValue value;
  const char *plus,*minus;
  CAsmDeferredExpr *expression;
  size_t rip,line_num;
  unsigned width;
  bool relative, short_form;
};

struct CAsmDeferredExpr
{
  CAsmDeferredExpr *next;
  uint8_t *machine;
  CAsmLabelDistance *distances;
  uint64_t value;
  size_t base;
  bool prepared,ready;
};

void AsmLabelDistancesDel(CAsmLabelDistance *distances)
{
  while (distances) {
    auto *term=distances;
    distances=term->next;
    Free(term->plus.name);
    Free(term->minus.name);
    Free(term);
  }
}

CAsmDeferredExpr *AsmDeferExpression(CAsmDeferredExpr *&expressions,uint8_t *machine,
                                      CAsmLabelDistance *&distances)
{
  auto *expr=reinterpret_cast<CAsmDeferredExpr *>(
      MAlloc(sizeof(CAsmDeferredExpr),CurrentTask()->data_heap));
  if (!expr)
    return nullptr;
  *expr={expressions,machine,distances,0,0,false,false};
  expressions=expr;
  distances=nullptr;
  return expr;
}

void AsmDeferredExpressionsDel(CAsmDeferredExpr *expressions)
{
  while (expressions) {
    auto *expr=expressions;
    expressions=expr->next;
    AsmLabelDistancesDel(expr->distances);
    Free(expr->machine);
    Free(expr);
  }
}

static bool AsmAddGlobal(const CCmpCtrl &cc,const CAOT *aot,CAsmValue &value,
                         const char *name,int sign)
{
  if (auto *symbol=AsmExternal(cc,aot,name)) {
    value.Add(symbol->val,sign,aot && !(symbol->sym.hash.type & HTF_IMM));
    return true;
  }
  if (aot) {
    auto *entry=HashFind(name,cc.htc.hash_table_lst,HTT_FUN);
    if (auto *block=entry ? AOTBinBlkFind(*aot,entry) : nullptr) {
      value.Add(block->rip,sign,true);
      return true;
    }
  }
  return false;
}

static bool AsmResolveNames(const CCmpCtrl &cc,CAOT &aot,CAsmValue &value,
                            const char *plus,const char *minus,size_t line_num)
{
  const char *missing=nullptr;
  if (plus && !AsmAddGlobal(cc,&aot,value,plus,1))
    missing=plus;
  else if (minus && !AsmAddGlobal(cc,&aot,value,minus,-1))
    missing=minus;
  if (!missing)
    return true;
  const uint64_t args[]{line_num,reinterpret_cast<uintptr_t>(missing)};
  PrintErrCpp("Undefined sym at line:%04d %s\n",2,args,nullptr);
  return false;
}

static bool AsmAddSymbol(const CCmpCtrl &cc,const CAOT *aot,CCodeCtrl *coc,
                         CAsmValue &value,const CAsmSymbol *symbol,int sign,
                         const char *&ref)
{
  if (!symbol)
    return true;
  if (symbol->block) {
    value.Add(AsmOrigin(*symbol->block)+symbol->offset,sign,true);
    return true;
  }
  if (auto *var=symbol->var) {
    uint64_t address;
    if (!AsmGlobalAddress(*var,aot,address))
      return false;
    value.Add(address,sign,aot!=nullptr);
    return true;
  }
  if (coc && !symbol->imported) {
    if (auto *label=coc->GoToLabelFind(symbol->name)) {
      size_t offset=coc->code[label->ic].data;
      value.Add(offset+(aot ? aot->size : 0),sign,true);
      return true;
    }
  }
  if (!symbol->scope && AsmAddGlobal(cc,aot,value,symbol->name,sign))
    return true;
  if (!aot || symbol->scope || symbol->imported)
    return false;
  ref=symbol->name;
  return true;
}

static bool AsmEvalDeferred(CCmpState &state,CAOT *aot,CAsmDeferredExpr &expr,
                            size_t line_num)
{
  if (expr.ready)
    return true;
  for (auto *term=expr.distances;term;term=term->next) {
    CAsmLabelPart *parts[]{&term->plus,&term->minus};
    for (auto *part:parts) {
      if (!part->name)
        continue;
      CAsmValue value{0,0,false};
      if (!aot || !AsmResolveNames(state.cc,*aot,value,part->name,nullptr,line_num))
        return false;
      part->value=value.num-value.bases*expr.base;
      part->bases=value.bases;
    }
    if (term->plus.bases!=term->minus.bases)
      return false;
  }
  if (!CmpCall(state,expr.machine,expr.value))
    return false;
  Free(expr.machine);
  AsmLabelDistancesDel(expr.distances);
  expr.machine=nullptr;
  expr.distances=nullptr;
  expr.ready=true;
  return true;
}

static bool AsmPrepareDeferred(CCmpState &state,CAOT *aot,CCodeCtrl *coc,
                               CAsmDeferredExpr &expr,size_t origin,
                               size_t line_num)
{
  if (expr.prepared)
    return true;
  auto *heap=CurrentTask()->data_heap;
  bool pending=false;
  expr.base=coc ? origin : 0;
  for (auto *term=expr.distances;term;term=term->next) {
    CAsmLabelPart *parts[]{&term->plus,&term->minus};
    for (auto *part:parts) {
      if (!part->symbol)
        continue;
      CAsmValue value{0,0,false};
      const char *name=nullptr;
      if (!AsmAddSymbol(state.cc,aot,coc,value,part->symbol,1,name))
        return false;
      // A later assembly block may define the label. The current
      // assembler's symbol does not live past the end of its block.
      if (name && !(part->name=StrNew(name,heap)))
        return false;
      part->symbol=nullptr;
      part->value=value.num-value.bases*expr.base;
      part->bases=value.bases;
      pending|=name!=nullptr;
    }
  }
  expr.prepared=true;
  return pending || AsmEvalDeferred(state,aot,expr,line_num);
}

static bool AsmWriteValue(CAOT *aot,CAsmValue value,size_t rip,unsigned width,
                          bool relative,uint8_t *dest,uintptr_t base,
                          size_t line_num,const char *label,
                          bool short_form,const char *scope_label)
{
  if (relative) {
    value.num-=rip+width;
    // Only an absolute target needs the image base subtracted.
    value.bases=value.c_address ? -1 : 0;
  } else
    // AsmStoreNum counts absolute operands independently of their signs.
    value.bases&=1;
  if (!aot)
    value.num+=value.bases*base;
  else if (value.bases) {
    // TOSB records only the offset, even for a byte-sized assembler field.
    if (relative ||
        !AOTRelAdd(*aot,rip,nullptr,nullptr,IET_ABS_ADDR))
      return false;
  }
  if (relative) {
    unsigned shift=64-8*width;
    if (uint64_t(int64_t(value.num<<shift)>>shift)!=value.num) {
      const uint64_t args[]{line_num,reinterpret_cast<uintptr_t>(label)};
      PrintErrCpp("Branch out of range at line:%04d %s\n",2,args,nullptr);
      return false;
    }
    if (short_form && AsmShortDisp(value.num)) {
      const uint64_t args[]{line_num,reinterpret_cast<uintptr_t>(scope_label),
                            reinterpret_cast<uintptr_t>(label)};
      PrintWarnCpp("could use I8 displacement at line:%04d %s %s\n",3,args,nullptr);
    }
  }
  MemCpy(dest,&value.num,width);
  return true;
}

static bool AOTAsmRefAdd(CAOT &aot,const CAsmUnresolvedRef &fix,size_t rip,
                         CAsmValue value,const char *plus,const char *minus)
{
  const size_t plus_len=plus ? StrLen(plus)+1 : 0;
  const size_t minus_len=minus ? StrLen(minus)+1 : 0;
  auto *ref=reinterpret_cast<CAsmAOTRef *>(
      MAlloc(sizeof(CAsmAOTRef)+plus_len+minus_len,CurrentTask()->data_heap));
  if (!ref)
    return false;
  auto *names=reinterpret_cast<char *>(ref+1);
  if (plus)
    MemCpy(names,plus,plus_len);
  if (minus)
    MemCpy(names+plus_len,minus,minus_len);
  *ref={aot.asm_unresolved,nullptr,value,plus ? names : nullptr,
        minus ? names+plus_len : nullptr,fix.num.deferred,rip,fix.line_num,
        fix.width,fix.relative,fix.short_form};
  aot.asm_unresolved=ref;
  return true;
}

bool AsmResolve(CCmpState &state,CAOT *aot,CCodeCtrl *coc,size_t origin,
                const CAsmUnresolvedRef &fix,uint8_t *dest,uintptr_t base)
{
  auto &cc=state.cc;
  // AsmStoreNum adds the image base for an odd count of absolute labels.
  CAsmValue value{fix.num.addend,fix.num.label_absolute,fix.num.c_address};
  if (coc && value.bases)
    value.num+=origin;
  const char *plus_ref=nullptr,*minus_ref=nullptr;
  auto *symbol=fix.num.plus ? fix.num.plus : fix.num.minus;
  const auto *import=symbol && symbol->var &&
                     (symbol->var->flags & (GVF_IMPORT | GVF_ALIAS))
      ? symbol->var->sym.import_name
      : symbol && symbol->imported ? symbol->name : nullptr;
  const size_t rip=origin+fix.offset;
  if (auto *expr=fix.num.deferred) {
    if (!AsmPrepareDeferred(state,aot,coc,*expr,origin,fix.line_num))
      return false;
    if (!expr->ready) {
      if (!aot)
        return false;
      if (value.bases && !fix.relative) {
        // Reserve the patch at its original position even if a later block
        // supplies a label needed to finish evaluating the expression.
        if (!AOTRelAdd(*aot,rip,nullptr,nullptr,IET_ABS_ADDR))
          return false;
        value.bases=0;
      }
      return AOTAsmRefAdd(*aot,fix,rip,value,nullptr,nullptr);
    }
    value.num+=expr->value;
  }
  if (aot && import) {
    if (fix.num.plus && fix.num.minus)
      return false;
    const uint8_t type=IET_REL_I8+2*__builtin_ctz(fix.width)+!fix.relative;
    // AsmResolve.HC writes the constant part. LoadOneImport replaces the field.
    MemCpy(dest+fix.offset,&value.num,fix.width);
    if (symbol->imported && !symbol->var)
      return AOTAsmImportAdd(*symbol,rip,type);
    return AOTRelAdd(*aot,rip,nullptr,import,type);
  }
  if (!AsmAddSymbol(cc,aot,coc,value,fix.num.plus,1,plus_ref) ||
      !AsmAddSymbol(cc,aot,coc,value,fix.num.minus,-1,minus_ref))
    return false;
  if (plus_ref || minus_ref)
    return AOTAsmRefAdd(*aot,fix,rip,value,plus_ref,minus_ref);
  return AsmWriteValue(aot,value,rip,fix.width,fix.relative,dest+fix.offset,
                       base,fix.line_num,symbol ? symbol->name : "",
                       fix.short_form,fix.scope_label);
}

bool AOTAsmBind(CAOT &aot,CAOTBinBlk &block)
{
  // The emitter records sites in the payload that AOTStore is copying.
  auto *body=reinterpret_cast<uint8_t *>(&block+1);
  for (auto *ref=aot.asm_unresolved; ref && !ref->dest; ref=ref->next) {
    const size_t offset=ref->rip-block.rip;
    if (offset>block.size || ref->width>block.size-offset)
      return false;
    ref->dest=body+offset;
  }
  return true;
}

bool AOTGlblsResolve(CCmpState &state,CAOT &aot)
{
  auto &cc=state.cc;
  for (auto *ref=aot.asm_unresolved; ref; ref=ref->next) {
    if (!ref->dest)
      return false;
    auto value=ref->value;
    if (auto *expr=ref->expression) {
      if (!AsmEvalDeferred(state,&aot,*expr,ref->line_num))
        return false;
      value.num+=expr->value;
    }
    if (!AsmResolveNames(cc,aot,value,ref->plus,ref->minus,ref->line_num) ||
        !AsmWriteValue(&aot,value,ref->rip,ref->width,ref->relative,ref->dest,
                       0,ref->line_num,ref->plus ? ref->plus : ref->minus,
                       ref->short_form,aot.asm_last_label))
      return false;
  }
  return true;
}

void AOTAsmRefsDel(CAOT &aot)
{
  while (auto *ref=aot.asm_unresolved) {
    aot.asm_unresolved=ref->next;
    Free(ref);
  }
  AsmDeferredExpressionsDel(aot.asm_expressions);
  aot.asm_expressions=nullptr;
}

bool AsmUnresolvedAdd(CCmpCtrl &cc,CHeapCtrl *hc,CAsmUnresolvedRef *&fixups,
                      const CAsmNum &n,size_t offset,unsigned width,
                      bool relative,unsigned tail,bool short_form,
                      const char *scope_label)
{
  auto *fix=reinterpret_cast<CAsmUnresolvedRef *>(
      MAlloc(sizeof(CAsmUnresolvedRef),hc));
  if (!fix)
    return false;
  *fix={fixups,n,offset,size_t(cc.lex_include_stk->line_num),width,relative,
        short_form,scope_label};
  fix->num.addend-=tail;
  fixups=fix;
  return true;
}
