#define numberOfBlocks 1
#define numberOfThreads 8
ARCHITECTURE GPU(4, 2, 4, 2);
/*
#define numberOfBlocks 1
#define numberOfThreads 2
ARCHITECTURE GPU(2, 2, 2, 2);
*/
#include <stdlib.h>
#include <cuda_runtime.h>
__global__ void t1(int ix) {
    /*
    int sub = threadIdx.x +
              threadIdx.y +
              blockIdx.x +
              blockIdx.y;
    if (sub == 0)
      cout << "cudablocks" << cudablocks << "  " <<
              "cudathreads" << cudathreads << "  " <<
              "parameter" << ix << endl;
    */
    cout << "threadIdx.x" << threadIdx.x << "  " <<
            "threadIdx.y" << threadIdx.y << "  " <<
            "blockIdx.x" << blockIdx.x << "  " <<
            "blockIdx.y" << blockIdx.y << " id" << myid << endl;
}
int bpg = numberOfBlocks;
int tpb = numberOfThreads * 2;
int main() {
    int n = 8;
    cout << "1st invocation"
         << numberOfBlocks * numberOfThreads
         << endl;
    t1<<<numberOfBlocks, numberOfThreads>>>(n);
    cout << "2nd invocation"
         << bpg * tpb
         << endl;
    t1<<<bpg, tpb>>>(n);
    return 0;
}
