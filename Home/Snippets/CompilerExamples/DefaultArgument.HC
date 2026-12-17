// DefaultArgument.HC
// Shows how a HolyC function uses a default argument.

I64 SnippetScale(I64 value,I64 factor=3)
{
  return value*factor;
}

"Default scale %d\n",SnippetScale(7);
"Explicit scale %d\n",SnippetScale(7,2);
