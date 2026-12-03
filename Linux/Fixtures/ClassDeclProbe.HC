class CDeclFirst {I64 value;}
class CDeclSecond {U8 value;} decl_second,*decl_second_ptr;

U32 class CDeclScalar {U16 half[2];};

class CDeclLone {U16 word;}
"Class declaration widths %d %d %d\n",sizeof(CDeclFirst),
      sizeof(CDeclSecond),sizeof(CDeclLone);

U0 ClassDeclValues()
{
  class CDeclInner {U16 word;};
  CDeclInner inner;
  CDeclScalar scalar;
  inner.word=1234;
  scalar=0x002A0000;
  decl_second.value=17;
  decl_second_ptr=&decl_second;
  "Class declaration values %d %d %d\n",decl_second_ptr->value,
        inner.word,scalar.half[1];
}

ClassDeclValues;
