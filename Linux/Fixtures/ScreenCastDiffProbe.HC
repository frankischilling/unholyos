U0 ScreenCastDiffProbe()
{
  CDC *base,*update,*diff;
  I64 width,x,other,left,right,checks=0;
  for (width=8;width<=72;width+=8) {
    base=DCNew(width,3);
    DCFill(base,WHITE);
    update=DCCopy(base);
    for (x=0;x<width;x++) {
      other=width-1-x;
      left=MinI64(x,other);
      right=MaxI64(x,other);
      update->body[x]=RED;
      update->body[2*width+other]=BLUE;
      diff=DCDiff(base,update);
      if (diff && diff->x0==left && !diff->y0 &&
          diff->width==right-left+1 && diff->height==3 &&
          diff->body[x-left]==RED &&
          diff->body[2*diff->width_internal+other-left]==BLUE)
        checks++;
      DCDel(diff);
      update->body[x]=WHITE;
      update->body[2*width+other]=WHITE;
      update->body[width+x]=RED;
      diff=DCDiff(base,update);
      if (diff && diff->x0==x && diff->y0==1 &&
          diff->width==1 && diff->height==1 && *diff->body==RED)
        checks++;
      DCDel(diff);
      update->body[width+x]=WHITE;
    }
    if (!DCDiff(base,update))
      checks++;
    DCDel(update);
    DCDel(base);
  }
  "SC bounds %d DONE\n",checks;
}

ScreenCastDiffProbe;
