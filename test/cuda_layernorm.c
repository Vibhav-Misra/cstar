#define ROWS 4
#define COLS 8
#define EPS 0.00001
#define TOL 0.001

#define GridBlocks 1
#define GridColumns 1
#define BlockThreads 8
#define BlockColumns 8
ARCHITECTURE GPU(GridBlocks, GridColumns, BlockThreads, BlockColumns);

#include <stdlib.h>
#include <cuda_runtime.h>
#include <math.h>

void layernorm_seq(float *in, float *out, int rows, int cols) {
    int r, c;
    float sum, mean, diff, var, inv_std;
    float *in_row, *out_row;

    for (r = 0; r < rows; r += 1) {
        in_row = in + r * cols;
        out_row = out + r * cols;

        sum = 0.0;
        for (c = 0; c < cols; c += 1) {
            sum += *(in_row + c);
        }
        mean = sum / (float)cols;

        var = 0.0;
        for (c = 0; c < cols; c += 1) {
            diff = *(in_row + c) - mean;
            var += diff * diff;
        }
        var = var / (float)cols;

        inv_std = 1.0 / sqrt(var + EPS);
        for (c = 0; c < cols; c += 1) {
            *(out_row + c) = (*(in_row + c) - mean) * inv_std;
        }
    }
}

/* CUDA kernel: 1 thread per row */
__global__ void layernorm_kernel(float *in, float *out, int rows, int cols) {
    int row, c;
    float sum, mean, diff, var, inv_std;
    float *in_row, *out_row;

    row = blockIdx.x * blockDim.x + threadIdx.x;

    if (row < rows) {
        in_row = in + row * cols;
        out_row = out + row * cols;

        sum = 0.0;
        for (c = 0; c < cols; c += 1) {
            sum += *(in_row + c);
        }
        mean = sum / (float)cols;

        var = 0.0;
        for (c = 0; c < cols; c += 1) {
            diff = *(in_row + c) - mean;
            var += diff * diff;
        }
        var = var / (float)cols;

        inv_std = 1.0 / sqrt(var + EPS);
        for (c = 0; c < cols; c += 1) {
            *(out_row + c) = (*(in_row + c) - mean) * inv_std;
        }
    }
}

int main() {
    int r, c, idx;
    int total = ROWS * COLS;
    int elems = total * sizeof(float);
    int success = 1;
    float err;

    float *h_in = (float *)malloc(elems);
    float *h_seq = (float *)malloc(elems);
    float *h_gpu = (float *)malloc(elems);
    float *d_in, *d_out;

    for (r = 0; r < ROWS; r += 1) {
        for (c = 0; c < COLS; c += 1) {
            *(h_in + r * COLS + c) = (float)((r + 1) * (c + 1));
        }
    }

    layernorm_seq(h_in, h_seq, ROWS, COLS);

    cudaMalloc(&d_in, elems);
    cudaMalloc(&d_out, elems);
    cudaMemcpy(d_in, h_in, elems, cudaHostToDevice);

    layernorm_kernel<<<1, 8>>>(d_in, d_out, ROWS, COLS);

    cudaMemcpy(h_gpu, d_out, elems, cudaDeviceToHost);

    for (idx = 0; idx < total; idx += 1) {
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
        cout << "LayerNorm passed: all " << total << " elements match sequential baseline." << endl;
    }

    cout << "Row 0 normalized:" << endl;
    for (c = 0; c < COLS; c += 1) {
        cout << "  [" << c << "] " << *(h_gpu + c) << endl;
    }
    cout << endl;

    free(h_in);
    free(h_seq);
    free(h_gpu);
    cudaFree(d_in);
    cudaFree(d_out);

    return 0;
}