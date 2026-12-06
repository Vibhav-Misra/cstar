#include<stdlib.h>
void cudaMalloc(void **mem, int sz)
{
  void *bytes;
  bytes = malloc(sz);
  *mem = bytes;
}
int main()
{
  int *stkloc;
  void *mem;
  int sz = 8;
  /*
  stkloc = (int *)malloc(sz);
  */
  cudaMalloc(&mem, sz);
  stkloc = mem;
  *stkloc = 42;
  cout << "allocated integer" << *stkloc << endl;
  free(mem);
  return 0;
}

