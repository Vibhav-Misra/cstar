#define numberOfBlocks 1
#define numberOfThreads 32
#define GridBlocks 16
#define GridColumns 16
#define BlockThreads 16
#define BlockColumns 16
#define ROWS 4
#define COLS 8
ARCHITECTURE GPU(GridBlocks, GridColumns, BlockThreads, BlockColumns);
#include <stdlib.h>
#include <cuda_runtime.h>
__global__ void transpose(int *d_i, int *d_o, int rdim, int cdim) {
    int i, r, c;
    div_t x;
    i = blockIdx.x * blockDim.x + threadIdx.x;
    x = div(i, cdim);
    r = x.quot;
    c = x.rem;
    *(d_o + c * rdim + r) = *(d_i +  r * cdim + c);
}
void display(int *mat, int rdim, int cdim, char *tle)
{
  int ix, lim;
  int el;
  while (*tle != '\0')
  {
    cout << *tle;
    tle += 1;
  }
  cout << endl;
  lim = rdim * cdim;
  ix = 0;
  while (ix < lim)
  {
    el = *(mat + ix);
    cout << " " << el;
    ix += 1;
    if (ix % cdim == 0)
      cout << endl;
  }
}
int n = numberOfThreads;
size_t elems;
int main() {
    int imat[ROWS][COLS] = {1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,15,16,
                           17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32};
    int omat[ROWS][COLS];
    int i;
    elems = ROWS * COLS * sizeof(int);
    int *d_i, *d_o, *dd;
    display(imat, ROWS, COLS, "original");
    cudaMalloc(&d_o, elems);
    cudaMalloc(&d_i, elems);
    cout << "1st: n" << n << "  elems" << elems << endl;
    cudaMemcpy(d_i, &imat[0][0], elems, cudaHostToDevice);

    transpose<<<numberOfBlocks, numberOfThreads>>>(d_i, d_o, ROWS, COLS);

    cudaMemcpy(&omat[0][0], d_o, elems, cudaDeviceToHost);
    display(omat, COLS, ROWS, "transposed");
    cudaMemcpy(d_i, &omat[0][0], elems, cudaHostToDevice);

    transpose<<<numberOfBlocks, numberOfThreads>>>(d_i, d_o, COLS, ROWS);

    cudaMemcpy(&omat[0][0], d_o, elems, cudaDeviceToHost);
    display(omat, ROWS, COLS, "transposed again");
    cout << "2nd: n" << n << "  elems" << elems << endl;
    cudaFree(d_i);
    cudaFree(d_o);
    return 0;
}
