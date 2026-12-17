// FunctionPointer.HC
// Calls a HolyC function through a function pointer.

I64 SnippetSquare(I64 n)
{
  return n*n;
}

U0 SnippetRunPointer()
{
  I64 (*operation)(I64 n);
  operation=&SnippetSquare;
  "Indirect result %d\n",(*operation)(6);
}

SnippetRunPointer;
