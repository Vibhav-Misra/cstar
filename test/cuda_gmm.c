/*
 * only 1 block row in grid and 1 thread row in block makes index 1-dimensional 
*/
#define numberOfBlocks 1
#define numberOfThreads 64
#define blocksPerGrid 8
#define threadsPerBlock 64
#define GridColumns   8
#define BlockColumns   8
ARCHITECTURE GPU(blocksPerGrid, GridColumns, threadsPerBlock, BlockColumns);
#include <stdlib.h>
#include <cuda_runtime.h>
__global__ void gmm_kernel(const float *A, const float *B, float *C, 
                            int M_rows, int N_cols, int K_shared_dim)
{
  float sum;
  int k_idx, rx, kx;
  int row = blockIdx.y * blockDim.y + threadIdx.y;
  int col = blockIdx.x * blockDim.x + threadIdx.x;
  if (row < M_rows && col < N_cols)
  {
    sum = 0.0;
    rx = row * K_shared_dim;
    kx = 0;
    for (k_idx = 0; k_idx < K_shared_dim; ++k_idx)
    {
      sum += *(A + rx + k_idx) * *(B + kx + col);
      kx += N_cols;
    }
    *(C + row * N_cols + col) = sum;
   }
}
void gmm_seq(const float *A, const float *B, float *C, 
                            int M_rows, int N_cols, int K_shared_dim)
{
  float sum;
  int row, col, k_idx, rx, kx;
  for (row = 0; row < M_rows; row += 1)
  {
    for (col = 0; col < N_cols; col += 1)
    {
      sum = 0.0;
      rx = row * K_shared_dim;
      kx = 0;
      for (k_idx = 0; k_idx < K_shared_dim; ++k_idx)
      {
        sum += *(A + rx + k_idx) * *(B + kx + col);
        kx += N_cols;
      }
      *(C + row * N_cols + col) = sum;
    }
  }
}
float dotProduct(float *v1, float *v2, int siz)
{
  float dp = 0.0;
  int fx;
  for (fx = 0; fx < siz; fx += 1)
  {
    dp += *(v1 + fx) * *(v2 + fx);
  }
  return dp;
}
float mmdotProduct(float *v1, float *v2, int siz)
{
  float dp = 0.0;
  int fx;
  for (fx = 0; fx < siz; fx += 1)
  {
    dp += *(v1 + fx) * *(v2 + siz * fx);
  }
  return dp;
}
#define N 8
#define Z 8
#define M 8
void mm1(float A[N][Z], float B[Z][M], float C[N][M])
{
  int i, j;
  for (i = 0; i < M; i += 1)
    for (j = 0; j < N; j += 1)
      C[i][j] = dotProduct(&A[i][0], &B[0][j], Z);
}
void mm2(float *A, float *B, float *C, int n, int z, int m)
{
  int i, j;
  for (i = 0; i < n; i += 1)
    for (j = 0; j < m; j += 1)
      *(C + m * i + j) = mmdotProduct(A + z * i, B + j, z);
}
__global__ void gmm3_kernel(float *A, float *B, float *C, int n, int z, int m)
{
  float dp, *Ap, *Bp, *Cp;
  int i, j, k, zk, off;
  div_t twod;
  off = threadIdx.x + 
        blockDim.x * (threadIdx.y +
          blockDim.y * ( blockIdx.x +
            gridDim.x * blockIdx.y));
  twod = div(off, m);
  i = twod.quot;
  j = twod.rem;
  if (i < n && j < m)
  {
    Cp = C + m * i;
    Ap = A + z * i;
    Bp = B + j;
    dp = 0.0;
    for (zk = k = 0; k < z; k += 1, zk += z)
    {
      dp += *(Ap + k) * *(Bp + zk);
    }
    *(Cp + j) = dp;
  }
}
void mm3(float *A, float *B, float *C, int n, int z, int m)
{
  float dp, *Ap, *Bp, *Cp;
  int i, j, k, zk;
  for (i = 0; i < n; i += 1)
  {
    Cp = C + m * i;
    Ap = A + z * i;
    for (j = 0; j < m; j += 1)
    {
      Bp = B + j;
      dp = 0.0;
      for (zk = k = 0; k < z; k += 1, zk += z)
      {
        dp += *(Ap + k) * *(Bp + zk);
      }
      *(Cp + j) = dp;
    }
  }
}
float h_X[4][4] = {
{0.3535534,  0.3535534,  0.3535534,  0.3535534},
{0.3535534, -0.3535534,  0.3535534, -0.3535534},
{0.3535534,  0.3535534, -0.3535534, -0.3535534},
{0.3535534, -0.3535534, -0.3535534,  0.3535534}};
#define NR 8
#define NC 8
#define NK 8
float h_A[NR * NK] = {
.354,  .354,  .354,  .354,  .354,  .354,  .354,  .354,
.354, -.354,  .354, -.354,  .354, -.354,  .354, -.354,
.354,  .354, -.354, -.354,  .354,  .354, -.354, -.354,
.354, -.354, -.354,  .354,  .354, -.354, -.354,  .354,
.354,  .354,  .354,  .354, -.354, -.354, -.354, -.354,
.354, -.354,  .354, -.354, -.354,  .354, -.354,  .354,
.354,  .354, -.354, -.354, -.354, -.354,  .354,  .354,
.354, -.354, -.354,  .354, -.354,  .354,  .354, -.354};
float h_B[NK * NC] = {
0.3535534,  0.3535534,  0.3535534,  0.3535534,  0.3535534,  0.3535534,  0.3535534,  0.3535534,
0.3535534, -0.3535534,  0.3535534, -0.3535534,  0.3535534, -0.3535534,  0.3535534, -0.3535534,
0.3535534,  0.3535534, -0.3535534, -0.3535534,  0.3535534,  0.3535534, -0.3535534, -0.3535534,
0.3535534, -0.3535534, -0.3535534,  0.3535534,  0.3535534, -0.3535534, -0.3535534,  0.3535534,
0.3535534,  0.3535534,  0.3535534,  0.3535534, -0.3535534, -0.3535534, -0.3535534, -0.3535534,
0.3535534, -0.3535534,  0.3535534, -0.3535534, -0.3535534,  0.3535534, -0.3535534,  0.3535534,
0.3535534,  0.3535534, -0.3535534, -0.3535534, -0.3535534, -0.3535534,  0.3535534,  0.3535534,
0.3535534, -0.3535534, -0.3535534,  0.3535534, -0.3535534,  0.3535534,  0.3535534, -0.3535534};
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
  cout.precision(2);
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
    int n = threadsPerBlock;
    int i;
    int Asize = NR * NK;
    int Bsize = NK * NC;
    int Csize = NR * NC;
    size_t Aels, Bels, Cels;
    float *d_A, *d_B, *d_C;
    Aels = Asize * sizeof(float);
    Bels = Bsize * sizeof(float);
    Cels = Csize * sizeof(float);
    h_C = fmalloc(Cels);
    /*
    mm3(h_A, h_A, h_C, NR, NK, NC); 
    */
    cudaMalloc(&d_A, Aels);
    cudaMalloc(&d_B, Bels);
    cudaMalloc(&d_C, Cels);
    cudaMemcpy(d_A, &h_A[0], Aels, cudaHostToDevice);
    cudaMemcpy(d_B, &h_B[0], Bels, cudaHostToDevice);

    gmm_kernel<<<2, numberOfThreads>>>(d_A, d_B, d_C, NR, NC, NK); 

    cudaMemcpy(h_C, d_C, Cels, cudaDeviceToHost);
    cout << "input A size" << NR << " x" << NK << endl;
    cout << "input B size" << NK << " x" << NC << endl;
    cout << "output C size" << NR << " x" << NC << endl;
    display(h_C, NR, NC, "product matrix");
    cudaFree(d_A);
    cudaFree(d_B);
    cudaFree(d_C);
    free(h_C);
    return 0;
}
