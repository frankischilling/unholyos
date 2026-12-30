// Run after loading Terry A. Davis's unchanged Sup1CodeScraps/Circuit.HC.
// These calls exercise the layout and connection routines without the UI.
I64 CircuitLayoutProbe()
{
  I64 bits=0,i,j,x,y,rx,ry,*angle;
  static I64 turns[8]={7,-11,11,7,-7,11,-11,-7};
  static I64 positions[6]={7,15,24,25,35,46};
  static I64 distances[9]={34,25,41,9,0,16,45,36,52};
  static I64 extents[16]={7,15,18,27,3,12,17,25,5,13,13,22,8,17,15,23};
  Element a,b,obstacle;
  ElementType shape;
  Node n,*n1,*n2,*n3;
  Terminal *terms;
  Dot head,d1,d2,d3;
  F64 score,expect;

  for (i=-4;i<8;i++) {
    x=7;y=-11;
    OrthRot(&x,&y,i);
    j=(i&3)*2;
    if (x!=turns[j] || y!=turns[j+1]) break;
  }
  if (i==8) bits|=1;

  MemSet(&a,0,sizeof(a));
  a.min_x=10;a.max_x=20;a.min_y=30;a.max_y=40;
  for (i=0;i<9;i++)
    if (ElementDistSqr(&a,positions[i%3],positions[3+i/3])!=distances[i]) break;
  if (i==9 && !ElementDistSqr(&a,10,30) && !ElementDistSqr(&a,20,40)) bits|=2;

  MemSet(&shape,0,sizeof(shape));
  shape.min_x=-3;shape.max_x=5;shape.min_y=-2;shape.max_y=7;
  shape.terminals=2;
  shape.term[0].x=-12;shape.term[0].y=1;
  shape.term[1].x=13;shape.term[1].y=1;
  a.type=&shape;a.x=10;a.y=20;
  // Circuit.HC places the rotation field immediately before min_x.
  // Access its position without changing the original extended-byte name.
  angle=&a.min_x-1;
  rubber_band=NULL;
  for (i=0;i<4;i++) {
    *angle=i;
    ElementExtents(&a);
    j=i*4;
    if (a.min_x!=extents[j] || a.max_x!=extents[j+1] ||
        a.min_y!=extents[j+2] || a.max_y!=extents[j+3]) break;
  }
  if (i==4) bits|=4;

  for (i=0;i<4;i++) {
    *angle=i;
    for (j=0;j<2;j++) {
      x=shape.term[j].x;y=shape.term[j].y;
      OrthRot(&x,&y,i);
      TerminalXY(&a,j,&rx,&ry);
      if (rx!=10+x || ry!=20+y) break;
      TerminalXY(&a,j,&rx,NULL);
      if (rx!=10+x) break;
      TerminalXY(&a,j,NULL,&ry);
      if (ry!=20+y) break;
    }
    if (j!=2) break;
  }
  if (i==4) bits|=8;

  *angle=0;
  rubber_band=&a;
  rubber_band_x=ms.pos.x-5;
  rubber_band_y=ms.pos.y+3;
  ElementExtents(&a);
  if (a.min_x==12 && a.max_x==20 && a.min_y==15 && a.max_y==24) bits|=16;
  rubber_band=NULL;

  MemSet(&n,0,sizeof(n));
  MemSet(&a,0,sizeof(a));
  MemSet(&b,0,sizeof(b));
  if (!NodeAdd(&n,&a,0,Fs) && n.cnt==1 && n.terms[0].e==&a && !n.terms[0].terminal) {
    terms=n.terms;
    if (NodeAdd(&n,&a,0,Fs) && n.cnt==1 && n.terms==terms &&
        !NodeAdd(&n,&a,1,Fs) && n.cnt==2 && n.terms!=terms &&
        !NodeAdd(&n,&b,0,Fs) && n.cnt==3 &&
        n.terms[0].e==&a && !n.terms[0].terminal &&
        n.terms[1].e==&a && n.terms[1].terminal==1 &&
        n.terms[2].e==&b && !n.terms[2].terminal &&
        MHeapCtrl(n.terms)==Fs->data_heap) bits|=32;
  }
  Free(n.terms);

  QueInit(&node_head);
  n1=NodeNew(Fs);n2=NodeNew(Fs);
  NodeAdd(n1,&a,0,Fs);a.nodes[0]=n1;
  NodeAdd(n2,&a,1,Fs);a.nodes[1]=n2;
  NodeAdd(n2,&b,0,Fs);b.nodes[0]=n2;
  if (NodeCat(n1,n2,Fs)==n1 && n1->cnt==3 &&
      a.nodes[0]==n1 && a.nodes[1]==n1 && b.nodes[0]==n1 &&
      node_head.next==n1 && node_head.last==n1 && n1->next==&node_head &&
      NodeCat(n1,n1,Fs)==n1 && n1->cnt==3) bits|=64;
  n3=NodeCat(NULL,NULL,Fs);
  if (!n3 || n3->cnt || n3->terms) bits&=~64;
  NodeDel(n1);NodeDel(n3);
  if (node_head.next!=&node_head || node_head.last!=&node_head) bits&=~64;

  MemSet(&d1,0,sizeof(d1));MemSet(&d2,0,sizeof(d2));
  d2.x=10;
  if (DotHVDecideConnect(&d1,&d2)==CT_RIGHT && DotHVConnect(&d1,&d2) &&
      d1.right==&d2 && d2.left==&d1 && DotHVConnect(&d2,&d1)) {
    d1.right=&d3;
    if (DotHVDecideConnect(&d1,&d2)==CT_NONE && !DotHVConnect(&d1,&d2)) bits|=128;
  }

  MemSet(&d1,0,sizeof(d1));MemSet(&d2,0,sizeof(d2));
  d1.y=10;
  if (DotHVDecideConnect(&d1,&d2)==CT_TOP && DotHVConnect(&d1,&d2) &&
      d1.top==&d2 && d2.bottom==&d1 &&
      DotHVDecideConnect(&d1,&d2)==CT_NONE && !DotHVConnect(&d1,&d2) &&
      DotHVDecideConnect(&d2,&d1)==CT_BOTTOM && DotHVConnect(&d2,&d1)) bits|=256;

  MemSet(&head,0,sizeof(head));
  MemSet(&d1,0,sizeof(d1));MemSet(&d2,0,sizeof(d2));
  QueInit(&head);QueIns(&d1,&head);QueIns(&d2,&d1);
  Bts(head.flags,Df_JUNCTION);
  Bts(d1.flags,Df_PROCESSED);Bts(d1.flags,Df_TERMINAL);
  Bts(d2.flags,Df_PROCESSED);Bts(d2.flags,Df_JUNCTION);
  DotRst(&head);
  if (head.flags[0]==((1<<Df_PROCESSED)|(1<<Df_JUNCTION)) &&
      d1.flags[0]==(1<<Df_TERMINAL) && d2.flags[0]==(1<<Df_JUNCTION)) {
    d1.right=&d2;d2.left=&d1;
    if (DotMarkConnected(&d1) && Bt(d1.flags,Df_PROCESSED) &&
        Bt(d2.flags,Df_PROCESSED) && !DotMarkConnected(&d1) && !DotMarkConnected(NULL))
      bits|=512;
  }

  MemSet(&d3,0,sizeof(d3));
  d1.x=4;d1.y=0;d2.x=0;d2.y=6;
  d1.right=NULL;d2.left=NULL;
  Btr(d1.flags,Df_PROCESSED);Bts(d2.flags,Df_PROCESSED);
  if (DotNearest(&head,&d3,FALSE)==&d1 && DotNearest(&head,&d3,TRUE)==&d2) {
    Bts(d1.flags,Df_PROCESSED);d2.y=4;
    if (DotNearest(&head,&d3,TRUE)==&d1 && !DotNearest(NULL,&d3,FALSE) &&
        !DotNearest(&head,NULL,FALSE)) bits|=1024;
  }

  QueInit(&el_head);
  MemSet(&d1,0,sizeof(d1));MemSet(&d2,0,sizeof(d2));
  QueInit(&head);QueIns(&d1,&head);QueIns(&d2,&d1);
  d2.x=3;d1.right=&d2;d2.left=&d1;
  score=DotNetScore(&head);
  expect=1.0/(27.0*18.1*0.1);
  if (Abs(DotNetScore(NULL)-100.0)<1e-10 && Abs(score-expect)<1e-12) {
    d1.right=NULL;d2.left=NULL;
    Bts(d1.flags,Df_TERMINAL);Bts(d2.flags,Df_JUNCTION);
    score=DotNetScore(&head);
    if (Abs(score-310.0)<1e-10) {
      MemSet(&obstacle,0,sizeof(obstacle));
      obstacle.min_x=-1;obstacle.max_x=1;obstacle.min_y=-1;obstacle.max_y=1;
      QueIns(&obstacle,&el_head);
      d1.flags[0]=d2.flags[0]=0;
      d2.e=&obstacle;
      score=DotNetScore(&head);
      if (Abs(score-10.0)<1e-10) bits|=2048;
      QueRem(&obstacle);
    }
  }
  return bits;
}

supplemental_circuit_result=CircuitLayoutProbe;
"        Circuit layout %X DONE\n",supplemental_circuit_result;
