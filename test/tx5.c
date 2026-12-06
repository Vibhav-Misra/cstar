#include <ctype.h>
int main()
{
  int ix;
  char ch;
  for (ix = 33; ix < 36; ++ix)
  {
    ch = (char)ix;
    if (ispunct(ch))
      cout << ch << " ispunct" << endl;
  }
  return 0;
}
