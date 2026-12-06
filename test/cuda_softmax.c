/*
 * only 1 block row in grid and 1 thread row in block makes index 1-dimensional 
*/
#define blocksPerGrid 1
#define threadsPerBlock 64
#define GridRows   1
#define BlockRows   8
ARCHITECTURE GPU(blocksPerGrid, GridRows, threadsPerBlock, BlockRows);
#include <stdlib.h>
#include <math.h>
#include <cuda_runtime.h>
__global__ void softmax1_kernel(const float *A, float *B, float *C, int num_rows, int num_cols)
{
  float sum_exp;
  float val, max_val;
  int rx, rc, col;
  /*
  int row = blockIdx.y * blockDim.y + threadIdx.y;
  */
  /* must work with rows
     thread index is used as a row reference */
  int row = blockIdx.x * blockDim.x + threadIdx.x;
  /*
  cout << "gridDim x" << gridDim.x << " y" << gridDim.y << endl;
  cout << "blockDim x" << blockDim.x << " y" << blockDim.y << endl;
  cout << "blockIdx x" << blockIdx.x << " y" << blockIdx.y << endl;
  cout << "threadIdx x" << threadIdx.x << " y" << threadIdx.y << endl;
  */
  if (row < num_rows)
  {
    rx = row * num_cols;
    max_val = *(A + rx);
    for (col = 1; col < num_cols; ++col)
    {
      val = *(A + rx + col);
      if (val > max_val)
      {
        max_val = val;
      }
    }
    sum_exp = 0.0;
    for (col = 0; col < num_cols; ++col)
    {
      rc = rx + col;
      *(C + rc) = exp(*(A + rc) - max_val);
      sum_exp += *(C + rc);
    }
    *(B + row) = sum_exp;
  }
}
__global__ void softmax2_kernel(float *B, float *C, int num_rows, int num_cols)
{
  int rc;
  int row = blockIdx.y * blockDim.y + threadIdx.y;
  int column = blockIdx.x * blockDim.x + threadIdx.x;
  /*
  cout << "pid " << myid << " row" << row << " col" << column << endl;
  */
  if (row < num_rows && column < num_cols)
  {
    rc = row * num_cols + column;
    *(C + rc) /= *(B + row);
  }
}
void display(float *mat, int rdim, int cdim, char *tle);
void softmax_seq(const float *in, float *out, int num_rows, int num_cols)
{
  float sum_exp;
  float val, max_val;
  float *tmp;
  int row, col, rx, rc;
  rx = 0;
  tmp = malloc(num_cols * sizeof(float));
  for (row = 0; row < num_rows; ++row)
  {
    max_val = *(in + rx);
    for (col = 1; col < num_cols; ++col)
    {
      val = *(in + rx + col);
      if (val > max_val)
      {
        max_val = val;
      }
    }
    sum_exp = 0.0;
    for (col = 0; col < num_cols; ++col)
    {
      *(tmp + col) = exp(*(in + rx + col) - max_val);
      sum_exp += *(tmp + col);
    }
    /*
    display(tmp, 1, num_cols, "intermediate");
    cout << "exp sum " << sum_exp << endl;
    */
    for (col = 0; col < num_cols; ++col)
    {
      rc = rx + col;
      *(out + rc) = *(tmp + col) / sum_exp;
    }
    rx += num_cols;
  }
  free(tmp);
}
#define NR 8
#define NC 8
float h_A[NR][NC] = {
{0.3535534,  0.3535534,  0.3535534,  0.3535534,  0.3535534,  0.3535534,  0.3535534,  0.3535534},
{0.3535534, -0.3535534,  0.3535534, -0.3535534,  0.3535534, -0.3535534,  0.3535534, -0.3535534},
{0.3535534,  0.3535534, -0.3535534, -0.3535534,  0.3535534,  0.3535534, -0.3535534, -0.3535534},
{0.3535534, -0.3535534, -0.3535534,  0.3535534,  0.3535534, -0.3535534, -0.3535534,  0.3535534},
{0.3535534,  0.3535534,  0.3535534,  0.3535534, -0.3535534, -0.3535534, -0.3535534, -0.3535534},
{0.3535534, -0.3535534,  0.3535534, -0.3535534, -0.3535534,  0.3535534, -0.3535534,  0.3535534},
{0.3535534,  0.3535534, -0.3535534, -0.3535534, -0.3535534, -0.3535534,  0.3535534,  0.3535534},
{0.3535534, -0.3535534, -0.3535534,  0.3535534, -0.3535534,  0.3535534,  0.3535534, -0.3535534}};
float *h_C;

void display(float *mat, int rdim, int cdim, char *tle)
{
  int ix, lim;
  float el;
  while (*tle != '\0')
  {
    cout << *tle;
    tle += 1;
  }
  cout << endl;
  lim = rdim * cdim;
  ix = 0;
  cout.precision(3);
  while (ix < lim)
  {
    el = *(mat + ix);
    cout << " " << el;
    ix += 1;
    if (ix % cdim == 0)
      cout << endl;
  }
}
int main()
{
  int Asize = NR * NC;
  int Bsize = NR;
  int Csize = NR * NC;
  size_t Aels, Bels, Cels;
  float *d_A, *d_B, *d_C;
  /*
  */
  Cels = Csize * sizeof(float);
  h_C = malloc(Cels);
  softmax_seq(h_A, h_C, NR, NC);
  display(h_C, NR, NC, "SEQ softmax out");
  free(h_C);
  /* end sequential */
  Aels = Asize * sizeof(float);
  cudaMalloc(&d_A, Aels);
  Bels = Bsize * sizeof(float);
  cudaMalloc(&d_B, Bels);
  Cels = Csize * sizeof(float);
  cudaMalloc(&d_C, Cels);
  h_C = malloc(Cels);
  cudaMemcpy(d_A, &h_A[0][0], Aels, cudaHostToDevice);
  /* 1st phase - row calculations */
  softmax1_kernel<<<1, NR>>>(d_A, d_B, d_C, NR, NC);
  /*
  display(d_C, NR, NC, "CUDA softmax 1a");
  display(d_B, 1, NC, "CUDA softmax 1b");
  */
  /* 2nd phase - element calculations */
  softmax2_kernel<<<1, NR * NC>>>(d_B, d_C, NR, NC);
  cudaMemcpy(h_C, d_C, Cels, cudaDeviceToHost);
  display(h_C, NR, NC, "CUDA softmax out");
  /*
  */
  cudaFree(d_A);
  cudaFree(d_B);
  cudaFree(d_C);
  free(h_C);
}
