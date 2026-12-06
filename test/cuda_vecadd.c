#define numberOfBlocks 2
#define numberOfThreads 8
#define GridBlocks 4
#define GridColumns 4
#define BlockThreads 8
#define BlockColumns 8
ARCHITECTURE GPU(GridBlocks, GridColumns, BlockThreads, BlockColumns);
#include <stdlib.h>
#include <cuda_runtime.h>
__global__ void vectorAdd(float *a, float *b, float *c) {
    int i;
    i = blockIdx.x * blockDim.x + threadIdx.x;
    /*
    i = threadIdx.x;
    cout << myid << " Gx" << gridDim.x << endl;
    cout << myid << " Gy" << gridDim.y << endl;
    cout << myid << " Bx" << blockDim.x << endl;
    cout << myid << " By" << blockDim.y << endl;
    if (i < 2 || i > 13)
    {
    cout << i << " Kx" << blockIdx.x << endl;
    cout << i << " Ky" << blockIdx.y << endl;
    cout << i << " Tx" << threadIdx.x << endl;
    cout << i << " Ty" << threadIdx.y << endl;
    }
    */
    *(c + i) = *(a + i) + *(b + i);
}
int main() {
    int n = numberOfBlocks * numberOfThreads;
    int i;
    size_t elems = n * sizeof(float);
    float *h_a = (float *)malloc(elems);
    float *h_b = (float *)malloc(elems);
    float *h_c = fmalloc(elems);
    float *d_a, *d_b, *d_c;
    for (i = 0; i < n; ++i) {
        *(h_a + i) = (float)i;
        *(h_b + i) = (float)(i * 2);
    }
    cudaMalloc(&d_a, elems);
    cudaMalloc(&d_b, elems);
    cudaMalloc(&d_c, elems);
    cudaMemcpy(d_a, h_a, elems, cudaHostToDevice);
    cudaMemcpy(d_b, h_b, elems, cudaHostToDevice);

    vectorAdd<<<numberOfBlocks, numberOfThreads>>>(d_a, d_b, d_c);

    cudaMemcpy(h_c, d_c, elems, cudaDeviceToHost);
    /*
    for (i = 0; i < n; ++i)
    {
        cout.width(1);
        cout << "h_c[" << i << "]" << *(h_c + i) << endl;
    }
    */
    int success = 1;
    for (i = 0; i < n; ++i) {
        if (*(h_c + i) != *(h_a + i) + *(h_b + i)) {
            cout << "Error at index " << i <<
                    " : Got " <<  *(h_c + i) <<
                    " expected " << (*(h_a + i) + *(h_b + i)) << endl;
            success = 0;
            break;
        }
    }
    if (success) {
        cout << "All elements are correct." << endl;
    }
    free(h_a);
    free(h_b);
    free(h_c);
    cudaFree(d_a);
    cudaFree(d_b);
    cudaFree(d_c);
    return 0;
}
