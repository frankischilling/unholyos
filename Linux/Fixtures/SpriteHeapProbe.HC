// Allocation order in Terry A. Davis's GrSpritePlot.HC, GrDC.HC and GrMath.HC.
I64 sh_calls,sh_used;

U0 SHTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  if (dc && x && y && z) {
    sh_calls++;
    sh_used=Fs->data_heap->used_u8s;
  }
}

U0 SpriteHeapProbe()
{
  CDC *dc=DCNew(16,16),*src,*dst;
  CHeapCtrl *save=Fs->data_heap,*empty;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  U8 data[256],*p,*q;
  CSprite *s=data;
  I64 flags=dc->flags,*r=dc->r,i,bits=0,before,expected;
  Bool single,raw;
  Refresh(0,FALSE);
  single=SingleUser(TRUE);
  raw=Raw(TRUE);
  empty=HeapCtrlInit(,Fs,bp);
  dc->transform=&SHTransform;
  for (i=0;i<23;i++) {
    MemSet(data,0,sizeof(data));
    dc->flags=flags;
    dc->x=dc->y=dc->z=0;
    sh_calls=0;
    switch (i) {
      case 0...3:
        s->type=SPT_BSPLINE2+i;
        s->nu.num=4;
        break;
      case 4:
      case 20:
        s->type=SPT_MESH;
        s->mu.vertex_cnt=3;
        break;
      case 5:
        s->type=SPT_SHIFTABLE_MESH;
        s->pmu.vertex_cnt=3;
        s->pmu.x=3; s->pmu.y=-7; s->pmu.z=15;
        dc->flags|=DCF_TRANSFORMATION;
        break;
      case 6:
        s->type=SPT_BITMAP;
        s->pwhu.width=s->pwhu.height=2;
        break;
      case 7:
        s->type=SPT_ROTATED_RECT;
        s->pp.x2=s->pp.y2=4;
        break;
      default:
        s->type=SPT_PT;
    }
    try {
      if (i!=21) Fs->data_heap=empty;
      switch (i) {
        case 0...7: Sprite3(dc,0,0,0,&s->start,TRUE); break;
        case 8...9: Free(SpriteInterpolate(i-8,&s->start,&s->start)); break;
        case 10: Free(Mat4x4IdentNew); break;
        case 11: Free(Mat4x4New(r)); break;
        case 12: Free(Mat4x4MulMat4x4New(r,r)); break;
        case 13: DCDel(DCNew(4,4)); break;
        case 14: DCDel(DCCopy(dc)); break;
        case 15: DCDepthBufAlloc(dc); break;
        case 16: SpriteExtents(&s->start); break;
        case 17: DCDel(Sprite2DC(&s->start)); break;
        case 18: DCDel(DCAlias(dc)); break;
        case 19: DCDel(DCNew(4,4,,TRUE)); break;
        case 20: Sprite3B(dc,5,6,7,&s->start); break;
        case 21: Free(Mat4x4New(r,empty)); break;
        case 22: DCDel(DCScrnCapture); break;
      }
      Fs->data_heap=save;
    } catch {
      Fs->data_heap=save;
      if (Fs->except_ch=='OutMem' && !empty->used_u8s && !sh_calls &&
          dc->r==r && (i!=7 || dc->flags&DCF_TRANSFORMATION) &&
          (i!=20 || dc->x==5 && dc->y==6 && dc->z==7 && dc->flags&DCF_TRANSFORMATION) &&
          (i!=5 || dc->x==3 && dc->y==-7 && dc->z==15))
        bits|=1<<i;
      Fs->catch_except=TRUE;
    }
  }
  // Measure the allocator's actual overhead, then observe live allocations
  // in the callback and check that both draws release their temporary data.
  for (i=0;i<2;i++) {
    MemSet(data,0,sizeof(data));
    dc->flags=flags|DCF_TRANSFORMATION;
    before=save->used_u8s;
    if (i) {
      s->type=SPT_ROTATED_RECT;
      s->pp.x2=s->pp.y2=4;
      p=MAlloc(16*sizeof(I64));
      q=MAlloc(16*sizeof(I64));
    } else {
      s->type=SPT_BITMAP;
      s->pwhu.width=s->pwhu.height=2;
      p=CAlloc(sizeof(CDC));
      q=NULL;
    }
    expected=save->used_u8s;
    Free(q); Free(p);
    sh_calls=sh_used=0;
    Sprite3(dc,0,0,0,&s->start,TRUE);
    if (sh_used==expected && sh_calls==3+i && save->used_u8s==before &&
        dc->r==r && dc->flags==(flags|DCF_TRANSFORMATION))
      bits|=1<<(23+i);
  }
  HeapCtrlDel(empty);
  Free(bp);
  Raw(raw);
  SingleUser(single);
  src=DCNew(13,7,,TRUE);
  dst=DCCopy(src);
  if (!dst->body && !dst->depth_buf && dst->r!=src->r &&
      MHeapCtrl(dst->r)==save && !DCCopy(NULL))
    bits|=1<<25;
  DCDel(dst);
  DCDel(src);
  DCDel(dc);
  "Sprite heap %X DONE\n",bits;
}

SpriteHeapProbe;
