class CDeclFirst {I64i value;}
class CDeclSecond {U8i value;} decl_second,*decl_second_ptr;

U32i class CDeclScalar {U16i half[2];};

class CDeclLone {U16i word;}
#ifjit
"Class declaration widths %d %d %d\n",sizeof(CDeclFirst),
      sizeof(CDeclSecond),sizeof(CDeclLone);
#else
;
#endif

public I64i ClassDeclValues()
{
  class CDeclInner {U16i word;};
  CDeclInner inner;
  CDeclScalar scalar;
  inner.word=1234;
  scalar=0x002A0000;
  decl_second.value=17;
  decl_second_ptr=&decl_second;
#ifjit
  "Class declaration values %d %d %d\n",decl_second_ptr->value,
        inner.word,scalar.half[1];
#endif
  if (sizeof(CDeclFirst)!=8 || sizeof(CDeclSecond)!=1 || sizeof(CDeclLone)!=2)
    return -1;
  return decl_second_ptr->value*1000000+inner.word*100+scalar.half[1];
}

#ifjit
ClassDeclValues;
#endif
