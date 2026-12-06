/*
*/
#define NR 8
#define NC 8
#define NK 2
#define blocksPerGrid 64
#define threadsPerBlock 64
#define GridRows   8
#define BlockRows   8
#define PIX 15180
ARCHITECTURE GPU(blocksPerGrid, GridRows, threadsPerBlock, BlockRows);
#include <stdlib.h>
#include <cuda_runtime.h>
/*
#include <image_utils.c>
*/
__global__ void conv2d(float* in, float* out, float *ker, int i_rws, int i_cls, int k_dim)
{
  float sum;
  int kr, kc, kx, ky, ix;
  int i_idx = threadIdx.y * blockDim.y + threadIdx.x;
  int i_siz = i_rws * i_cls;
  /*
  cout << "bdx" << blockDim.x << " bdy" << blockDim.y << " bix" << blockIdx.x << " biy" <<
          blockIdx.y << " tix" << threadIdx.x << " tiy" << threadIdx.y << endl;
  */
  if (i_idx < i_siz)
  {
    sum = 0.0;
    for (kr = 0; kr < k_dim; kr += 1)
    {
      ix = kr * i_cls;
      kx = kr * k_dim;
      for (kc = 0; kc < k_dim; kc += 1)
      {
        sum += *(in + i_idx + ix + kc) * *(ker + kx + kc);
      }
    }
    *(out + i_idx) = sum;
  }
}
void conv2d_seq(const float *in, float *out, const float *kernel, int height, int width, int kernel_dim)
{
  float sum;
  int output_h = height - kernel_dim + 1;
  int output_w = width - kernel_dim + 1;
  int r, c, kr, kc;
  int irw, krk, rwd;
  for (r = 0; r < output_h; ++r)
  {
    rwd = r * width;
    for (c = 0; c < output_w; ++c)
    {
      sum = 0.0;
      /*
      cout << "start" << r << c << endl;
      */
      for (kr = 0; kr < kernel_dim; ++kr)
      {
        irw = (r + kr) * width;
        krk = kr * kernel_dim;
        for (kc = 0; kc < kernel_dim; ++kc)
        {
          sum += *(in + irw + c + kc) * *(kernel + krk + kc);
          /*
          cout << "sum" << sum << " krow" << input_row << " kcol" << input_col << endl;
          */
        }
      }
      /*
      cout << "store" << sum << " at" << r << "," << c << endl;
      display(out, height, width, "before output");
      */
      *(out + rwd + c) = sum;
      /*
      display(out, height, width, "after output");
      */
    }
  }
}
void chk_alloc(void *loc, char *lbl)
{
  if (loc == null)
  {
    cout << "alloc fail for ";
    while (*lbl != '\0')
    {
      cout << *lbl;
      lbl += 1;
    }
    cout << endl;
  }
}
void init_data(float *mat, int rws, int cls)
{
  int rx, cx, rd, cd, md, ct;
  float *m1;
  m1 = mat + (cls * (rws - 1));
  for (cx = 0; cx < cls; ++cx)
  {
    *(mat + cx) = 0.0;
    *(m1  + cx) = 0.0;
  }
  m1 = mat;
  md = rws * cls;
  cd = cls - 1;
  for (rx = 0; rx < md; rx += cls)
  {
    *(m1 + rx) = 0.0;
    *(m1 + rx + cd) = 0.0;
  }
  m1 += cls + 1;
  rd = rws - 2;
  cd = cls - 2;
  ct = 0;
  for (rx = 0; rx < rd; ++rx)
  {
    for (cx = 0; cx < cd; ++cx)
    {
      *(m1 + cx) = ++ct;
    }
    m1 += cls;
  }
}
void clr_mem(void *loc, int len)
{
  int ix;
  float *mem;
  mem = loc;
  for (ix = 0; ix < len; ix += 1, mem += 1)
  {
    *mem = 0.0;
  }
}
void display(float *mat, int rdim, int cdim, int str, char *tle)
{
  int ix, ct, lim;
  float el;
  while (*tle != '\0')
  {
    cout << *tle;
    tle += 1;
  }
  cout << endl;
  lim = (rdim + str) * cdim;
  ct = ix = 0;
  cout.precision(3);
  while (ix < lim)
  {
    el = *(mat + ix);
    cout << " " << el;
    ix += 1;
    ct += 1;
    if (ct == cdim)
    {
      cout << endl;
      ct = 0;
      ix += str;
    }
  }
  if (ct != 0)
    cout << endl;
}
void init_kernel(float *k, int dim)
{
  *(k + 0) = 1.0;
  *(k + 1) = 0.0;
  *(k + 2) = 0.0;
  *(k + 3) = -1.0;
  /*
  *(k + 3) = 0.0;
  *(k + 5) = 0.0;
  *(k + 6) = 0.0;
  *(k + 7) = 0.0;
  *(k + 8) = 1.0;
  */
}
int main() {
    int n = threadsPerBlock;
    int i;
    int input_size = NR * NC;
    int kernel_dim = NK;
    int kernel_size = kernel_dim * kernel_dim;
    int output_size = input_size;
    size_t iels, oels, kels;
    float *d_i, *d_o, *d_k;
    float *imat, *omat, *ker;
    iels = input_size * sizeof(float);
    imat = fmalloc(iels);
    init_data(imat, NR, NC);
    display(imat, NR, NC, 0, "initial data");
    oels = output_size * sizeof(float);
    omat = fcalloc(output_size);
    clr_mem(omat, output_size);
    kels = kernel_size * sizeof(float);
    ker = fmalloc(kels);
    init_kernel(ker, kernel_size);
    display(ker, kernel_dim, kernel_dim, 0, "convolution kernel");

    conv2d_seq(imat, omat, ker, NR, NC, kernel_dim);

    /*
    display(omat, NR - kernel_dim + 1, NC - kernel_dim + 1, "convolution output");
    */
    display(omat, NR - 1, NC - 1, 1, "seq convolution output");
    cudaMalloc(&d_i, iels);
    cudaMalloc(&d_o, oels);
    cudaMalloc(&d_k, kels);
    cudaMemcpy(d_i, imat, iels, cudaHostToDevice);
    cudaMemcpy(d_o, omat, oels, cudaHostToDevice);
    cudaMemcpy(d_k, ker, kels, cudaHostToDevice);

    conv2d<<<1, threadsPerBlock>>>(d_i, d_o, ker, NR, NC, kernel_dim);

    cudaMemcpy(omat, d_o, oels, cudaDeviceToHost);
    display(omat, NR - 1, NC - 1, 1, "cuda convolution output");
    /*
    */
    /*
    cout << "input size " << input_size << endl;
    cout << "output size " << output_size << endl;
    cout << "kernel size " << kernel_size << endl;
    */
    cudaFree(d_i);
    cudaFree(d_o);
    cudaFree(d_k);
    free(ker);
    free(imat);
    free(omat);
    /*
    */
    return 0;
}
