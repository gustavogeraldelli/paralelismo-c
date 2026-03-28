#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <stdint.h>
#include <mpi.h>

#define MULT 6364136223846793005ULL
#define INC  1442695040888963407ULL

static inline double lcg_uniform(uint64_t *state) {
    *state = *state * MULT + INC;
    return (*state >> 11) * (1.0 / 9007199254740992.0);
}

static inline double box_muller(uint64_t *state) {
    double u1 = lcg_uniform(state);
    double u2 = lcg_uniform(state);
    if (u1 < 1e-12) u1 = 1e-12;
    return sqrt(-2.0 * log(u1)) * cos(2.0 * M_PI * u2);
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank;
    int comm_size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

    double S0, K, B, r, sigma, T;
    int    n_steps = 252;
    long   n_paths = 10000000;

    // buffer para enviar tudo de uma vez
    double params[6];

    if (rank == 0) {
        FILE *fp = fopen("inputs.csv", "r");
        if (fp == NULL) {
            fprintf(stderr, "Erro ao abrir inputs.csv no Rank 0\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        char buffer[1024];
        fgets(buffer, 1024, fp); // Pula cabeçalho
        if (fscanf(fp, "%lf,%lf,%lf,%lf,%lf,%lf", 
                   &params[0], &params[1], &params[2], &params[3], &params[4], &params[5]) != 6) {
             fprintf(stderr, "Erro na leitura dos dados no Rank 0\n");
             fclose(fp);
             MPI_Abort(MPI_COMM_WORLD, 1);
        }
        fclose(fp);
    }

    MPI_Bcast(params, 6, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    S0    = params[0];
    K     = params[1];
    B     = params[2];
    r     = params[3];
    sigma = params[4];
    T     = params[5];

    // cada processo com uma parte dos caminhos
    long n_paths_local = n_paths / comm_size;
    // sobras
    if (rank == comm_size - 1) {
        n_paths_local += n_paths % comm_size;
    }

    double dt    = T / (double)n_steps;
    double drift = (r - 0.5 * sigma * sigma) * dt;
    double vol   = sigma * sqrt(dt);

    // cada proceso com semente única
    uint64_t seed_base = (uint64_t)time(NULL);
    uint64_t rng_state = seed_base ^ (123456789ULL * (uint64_t)(rank + 1));

    double local_payoff_sum = 0.0;

    for (long path = 0; path < n_paths_local; ++path) {
        double S = S0;
        int knocked_out = 0;

        for (int step = 0; step < n_steps; ++step) {
            double z = box_muller(&rng_state);
            S *= exp(drift + vol * z);

            if (S <= B) {
                knocked_out = 1;
                break;
            }
        }

        if (!knocked_out && S > K) {
            local_payoff_sum += (S - K);
        }
    }

    // reduce de todos local_payoff_sum em uma variável no Rank 0
    double global_payoff_sum = 0.0;

    MPI_Reduce(&local_payoff_sum, &global_payoff_sum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        double mean_payoff = global_payoff_sum / (double)n_paths;
        double price = exp(-r * T) * mean_payoff;

        printf("Barrier call Monte Carlo (MPI)\n");
        printf("S0=%.2f K=%.2f B=%.2f r=%.4f sigma=%.4f T=%.2f\n",
           S0, K, B, r, sigma, T);
        printf("n_steps=%d n_paths=%ld\n", n_steps, n_paths);
        printf("rank=%d\n", comm_size);
        printf("Preço = %.6f\n", price);
    }

    MPI_Finalize();
    return 0;
}