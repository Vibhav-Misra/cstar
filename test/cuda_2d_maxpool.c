/*
*/
#define NR 8
#define NC 8
#define PD 2
#define nbrOfBlocks 1
#define nbrOfThreads 16
#define GridBlocks 64
#define BlockThreads 64
#define GridColumns 8
#define BlockColumns 8
ARCHITECTURE GPU(GridBlocks, GridColumns, BlockThreads, BlockColumns);
#include <stdlib.h>
#include <cuda_runtime.h>
__global__ void maxpool2d(float* in, float* out, int i_siz, int i_cls, int k_dim)
{
  /* different approach - needs work */
  float val, max_val;
  int kr, kc, kx;
  int i_idx = threadIdx.y * blockDim.y + threadIdx.x;
  /*
  cout << "bdx" << blockDim.x << " bdy" << blockDim.y << " bix" << blockIdx.x << " biy" <<
          blockIdx.y << " tix" << threadIdx.x << " tiy" << threadIdx.y << endl;
  */
  if (i_idx < i_siz)
  {
    max_val = -1.0E20;
    for (kr = 0; kr < k_dim; kr += 1)
    {
      kx = kr * i_cls;
      for (kc = 0; kc < k_dim; kc += 1)
      {
        val = *(in + i_idx + kx + kc);
        if (val > max_val)
          max_val = val;
      }
    }
    *(out + i_idx) = max_val;
  }
}
__global__ void maxpool(const float *imat, float *omat, int oh, int ow, int pdim)
{
  /* written to be run on the threads of a single block */
  /* if more blocks are used, modify the index computations accordingly */
  float val, max, *ip;
  div_t ox;
  int iw;    /* input array width */
  int orx, ocx;  /* output row and column indices */
  int prx, pcx;  /* pool row and column indices */
  int off, wrt, wct;
  off = threadIdx.y * blockDim.x + threadIdx.x;
  if (off < ow * oh)
  {
    ox = div(off, ow); /* convert to output row and column */
    ocx = ox.rem;  /* output column */
    orx = ox.quot;  /* output row */
    wrt = orx * pdim;
    wct = ocx * pdim;
    iw = ow * pdim;
    max = -1.0E20;
    for (prx = 0; prx < pdim; prx += 1)
    {
      ip = imat + iw * (wrt + prx);
      for (pcx = 0; pcx < pdim; pcx += 1)
      {
        val = *(ip + wct + pcx);
        if (val > max)
          max = val;
      }
    }
    *(omat + ow * orx + ocx) = max;
  }
}
void maxpool2d_opt(const float *imat, float *omat, int ih, int iw, int pdim)
{
  float minimum = -1.0E20;
  float val, max;
  float *ip1, *ip2, *op, *wp;
  int oh, ow;    /* output height and width */
  int orx, ocx;  /* output row and column indices */
  int irx, icx;  /* input row and column indices */
  int prx, pcx;  /* pool row and column indices */
  int wrt, iwt, owt, k1, k1t;
  oh = ih / pdim;
  ow = iw / pdim;
  k1 = iw * pdim;
  for (k1t = owt = orx = 0; orx < oh; orx += 1, owt += ow, k1t += k1)
  {
    op = omat + owt;
    ip1 = imat + k1t;
    for (wrt = ocx = 0; ocx < ow; ocx += 1, wrt += pdim)
    {
      max = minimum;
      ip2 = ip1 + wrt;
      for (iwt = prx = 0; prx < pdim; prx += 1, iwt += iw)
      {
        wp = ip2 + iwt;
        for (pcx = 0; pcx < pdim; pcx += 1)
        {
          val = *(wp + pcx);
          if (val > max)
            max = val;
        }
      }
      *(op + ocx) = max;
    }
  }
}
void maxpool2d_seq(const float *imat, float *omat, int ih, int iw, int pdim)
{
  float minimum = -1.0E20;
  float val, max;
  int oh, ow;    /* output height and width */
  int orx, ocx;  /* output row and column indices */
  int irx, icx;  /* input row and column indices */
  int prx, pcx;  /* pool row and column indices */
  oh = ih / pdim;
  ow = iw / pdim;
  for (orx = 0; orx < oh; orx += 1)
  {
    for (ocx = 0; ocx < ow; ocx += 1)
    {
      max = minimum;
      for (prx = 0; prx < pdim; prx += 1)
      {
        for (pcx = 0; pcx < pdim; pcx += 1)
        {
          val = *(imat + iw * ((orx * pdim) + prx) + (ocx * pdim) + pcx);
          if (val > max)
            max = val;
        }
      }
      *(omat + ow * orx + ocx) = max;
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
void display(float *mat, int rdim, int cdim, char *tle)
{
  int ix, ct, lim;
  float el;
  while (*tle != '\0')
  {
    cout << *tle;
    tle += 1;
  }
  cout << endl;
  lim = rdim * cdim;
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
    }
  }
  if (ct != 0)
    cout << endl;
}
int main() {
    int input_size = NR * NC;
    int pool_dim = PD;
    int pool_size = pool_dim * pool_dim;
    int output_size = input_size / pool_dim;
    size_t iels, oels;
    float *d_i, *d_o;
    float *imat, *omat;
    iels = input_size * sizeof(float);
    imat = fmalloc(iels);
    init_data(imat, NR, NC);
    display(imat, NR, NC, "initial data");
    oels = output_size * sizeof(float);
    omat = fmalloc(output_size);
    /*
    maxpool2d_opt(imat, omat, NR, NC, pool_dim);
    display(omat, NR / PD, NC / PD, "seq maxpool output");
    */
    cudaMalloc(&d_i, iels);
    cudaMalloc(&d_o, oels);
    cudaMemcpy(d_i, imat, iels, cudaHostToDevice);
    cudaMemcpy(d_o, omat, oels, cudaHostToDevice);

    maxpool<<<nbrOfBlocks, nbrOfThreads>>>(d_i, d_o, NR / PD, NC / PD, pool_dim);

    cudaMemcpy(omat, d_o, oels, cudaDeviceToHost);
    display(omat, NR / PD, NC / PD, "CUDA maxpool output");
    /*
    cout << "input size " << input_size << endl;
    cout << "output size " << output_size << endl;
    */
    cudaFree(d_i);
    cudaFree(d_o);
    free(imat);
    free(omat);
    /*
    */
    return 0;
}
