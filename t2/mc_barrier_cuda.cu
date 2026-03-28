#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <cuda_runtime.h>
#include <curand_kernel.h>

#define TAM_BLOCK 256

__global__ void init_states(curandState *state, unsigned long seed, int N) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < N) {
        curand_init(seed, idx, 0, &state[idx]);
    }
}

__global__ void mc_barrier(
    double S0, double K, double B,
    double r, double sigma, double T,
    int n_steps, int n_paths,
    double drift, double vol,
    curandState *state,
    double *soma_total
) {
    // memória compartilhada para fazer a soma local do bloco
    __shared__ double payoffs_locais[TAM_BLOCK];
    
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int tid = threadIdx.x;

    double payoff = 0.0;

    if (idx < n_paths) {
        curandState local = state[idx];
        double S = S0;
        int knocked_out = 0;

        for (int step = 0; step < n_steps; ++step) {
            double z = curand_normal_double(&local);
            S *= exp(drift + vol * z);
            if (S <= B) {
                knocked_out = 1;
                break;
            }
        }

        if (!knocked_out && S > K) {
            payoff = S - K;
        }
    }

    payoffs_locais[tid] = payoff;
    __syncthreads();

    // redução na GPU (soma os 256 valores do bloco em 1 só)
    for (int i = blockDim.x / 2; i > 0; i /= 2) {
        if (tid < i) {
            payoffs_locais[tid] += payoffs_locais[tid + i];
        }
        __syncthreads();
    }

    // thread 0 do bloco soma o resultado na memória global
    if (tid == 0) {
        atomicAdd(soma_total, payoffs_locais[0]);
    }
}

int main(int argc, char *argv[]) {

    /*
    FILE *fp = fopen("dados.bin", "rb");
    */

    double S0     = 284.1499938964844;
    double K      = 285.0;
    double B      = S0 * 0.9;
    double r      = 0.0410;
    double sigma  = 0.262336;
    double T      = 0.2261904761904762;
    int n_steps   = 252;
    long n_paths  = 10000000;
    int tam_block = TAM_BLOCK;

    if (argc >= 8) {
        S0      = atof(argv[1]);
        K       = atof(argv[2]);
        B       = atof(argv[3]);
        r       = atof(argv[4]);
        sigma   = atof(argv[5]);
        T       = atof(argv[6]);
        n_paths = atol(argv[7]);
    }

    double dt    = T / (double)n_steps;
    double drift = (r - 0.5 * sigma * sigma) * dt;
    double vol   = sigma * sqrt(dt);

    int tam_grid = (n_paths + tam_block - 1) / tam_block;

    double *soma_total;
    curandState *d_states;

    cudaMallocManaged((void**)&soma_total, sizeof(double));
    cudaMalloc((void**)&d_states, n_paths * sizeof(curandState));

    *soma_total = 0.0;

    init_states<<<tam_grid, tam_block>>>(d_states, 12345, n_paths);
    mc_barrier<<<tam_grid, tam_block>>>(
        S0, K, B, r, sigma, T, n_steps, n_paths, drift, vol, d_states, soma_total
    );
    cudaDeviceSynchronize();

    cudaError_t error = cudaGetLastError();
    if (error != cudaSuccess) {
        printf("Erro CUDA: %s\n", cudaGetErrorString(error));
        return 1;
    }

    // copia apenas o resultado final
    //cudaMemcpy(&h_soma_total, soma_total, sizeof(double), cudaMemcpyDeviceToHost);

    double price = exp(-r * T) * (*soma_total / n_paths);

    printf("Barrier call Monte Carlo (CUDA)\n");
    printf("S0=%.2f K=%.2f B=%.2f r=%.4f sigma=%.4f T=%.2f\n",
           S0, K, B, r, sigma, T);
    printf("n_steps=%d n_paths=%ld\n", n_steps, n_paths);
    printf("tam_block=%d, tam_gri=%d)\n", tam_block, tam_grid);
    printf("Preço = %.6f\n", price);

    cudaFree(soma_total);
    cudaFree(d_states);

    return 0;
}