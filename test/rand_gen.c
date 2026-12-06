#include <stdlib.h>
#define RMAX 32765
int main()
{
  int ix, rx;
  for (ix = 1; ix <= 20; ++ix)
  {
    rx = rand() % RMAX;
    cout << cout.width(6) << rx;
    if (ix % 10 == 0)
      cout << endl;
  }
}
