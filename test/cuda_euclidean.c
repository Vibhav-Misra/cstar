#define N_ROWS 4
#define M_ROWS 6
#define D_FEAT 3
#define TOL 0.001

#define GridBlocks 1
#define GridColumns 1
#define BlockThreads 32
#define BlockColumns 8
ARCHITECTURE GPU(GridBlocks, GridColumns, BlockThreads, BlockColumns);

#include <stdlib.h>
#include <math.h>
#include <cuda_runtime.h>

void euclidean_seq(float *A, float *B, float *C, int n, int m, int d) {
    int i, j, k;
    float sum, diff;
    float *a_row, *b_row;

    for (i = 0; i < n; i += 1) {
        a_row = A + i * d;
        for (j = 0; j < m; j += 1) {
            b_row = B + j * d;
            sum = 0.0;
            for (k = 0; k < d; k += 1) {
                diff = *(a_row + k) - *(b_row + k);
                sum += diff * diff;
            }
            *(C + i * m + j) = sqrt(sum);
        }
    }
}

__global__ void euclidean_kernel(float *A, float *B, float *C, int n, int m, int d) {
    int i, j, k;
    float sum, diff;
    float *a_row, *b_row;

    i = threadIdx.y;
    j = threadIdx.x;

    if (i < n && j < m) {
        a_row = A + i * d;
        b_row = B + j * d;
        sum = 0.0;
        for (k = 0; k < d; k += 1) {
            diff = *(a_row + k) - *(b_row + k);
            sum += diff * diff;
        }
        *(C + i * m + j) = sqrt(sum);
    }
}

int main() {
    int i, j, idx;
    int size_a = N_ROWS * D_FEAT;
    int size_b = M_ROWS * D_FEAT;
    int size_c = N_ROWS * M_ROWS;

    int bytes_a = size_a * sizeof(float);
    int bytes_b = size_b * sizeof(float);
    int bytes_c = size_c * sizeof(float);

    int success = 1;
    float err;

    float *h_A = (float *)malloc(bytes_a);
    float *h_B = (float *)malloc(bytes_b);
    float *h_seq = (float *)malloc(bytes_c);
    float *h_gpu = (float *)malloc(bytes_c);
    float *d_A, *d_B, *d_C;

    for (i = 0; i < N_ROWS; i += 1) {
        for (j = 0; j < D_FEAT; j += 1) {
            *(h_A + i * D_FEAT + j) = (float)(i + j + 1);
        }
    }
    for (i = 0; i < M_ROWS; i += 1) {
        for (j = 0; j < D_FEAT; j += 1) {
            *(h_B + i * D_FEAT + j) = (float)((i + 1) * 2 - j);
        }
    }

    euclidean_seq(h_A, h_B, h_seq, N_ROWS, M_ROWS, D_FEAT);

    cudaMalloc(&d_A, bytes_a);
    cudaMalloc(&d_B, bytes_b);
    cudaMalloc(&d_C, bytes_c);
    cudaMemcpy(d_A, h_A, bytes_a, cudaHostToDevice);
    cudaMemcpy(d_B, h_B, bytes_b, cudaHostToDevice);

    euclidean_kernel<<<1, 32>>>(d_A, d_B, d_C, N_ROWS, M_ROWS, D_FEAT);

    cudaMemcpy(h_gpu, d_C, bytes_c, cudaDeviceToHost);

    for (idx = 0; idx < size_c; idx += 1) {
        err = *(h_gpu + idx) - *(h_seq + idx);
        if (err < 0.0) {
            err = -err;
        }
        if (err > TOL) {
            cout << "Mismatch at index " << idx
                 << ": GPU=" << *(h_gpu + idx)
                 << " SEQ=" << *(h_seq + idx) << endl;
            success = 0;
            break;
        }
    }

    if (success) {
        cout << "Euclidean Distance passed: all " << size_c
             << " elements match sequential baseline." << endl;
    }

    cout << "Row 0 distances (A[0] to B[0..5]):" << endl;
    for (j = 0; j < M_ROWS; j += 1) {
        cout << "  C[0][" << j << "] = " << *(h_gpu + j) << endl;
    }

    free(h_A);
    free(h_B);
    free(h_seq);
    free(h_gpu);
    cudaFree(d_A);
    cudaFree(d_B);
    cudaFree(d_C);

    return 0;
}