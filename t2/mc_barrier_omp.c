#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <stdint.h>
#include <omp.h>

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

double mc_barrier(
    double S0, double K, double B,
    double r, double sigma, double T,
    int n_steps, long n_paths,
    uint64_t seed,
    int num_threads
) {
    double dt    = T / (double)n_steps;
    double drift = (r - 0.5 * sigma * sigma) * dt;
    double vol   = sigma * sqrt(dt);

    double payoff_sum = 0.0;

    #pragma omp parallel num_threads(num_threads) reduction(+:payoff_sum)
    {
        int tid = omp_get_thread_num();
        uint64_t rng_state = seed ^ (1234u * (uint64_t)(tid + 1));

        #pragma omp for schedule(dynamic, 1000)
        for (long path = 0; path < n_paths; ++path) {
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

            double payoff = 0.0;
            if (!knocked_out && S > K) {
                payoff = S - K;
            }
            payoff_sum += payoff;
        }
    }

    double mean_payoff = payoff_sum / (double)n_paths;
    double price = exp(-r * T) * mean_payoff;
    return price;
}

int main(int argc, char *argv[]) {
    double S0    = 284.1499938964844; // preço atual AAPL
    double K     =  285.0; // out-the-money
    double B     = S0 * 0.9; // Barreira 10% abaixo do S0
    double r     = 0.0410; // Taxa Risk-Free (Juros FED último ano)
    double sigma = 0.262336; // Vol implicita do strike escolhido (último ano)
    double T     = 0.2261904761904762;
    int    n_steps = 252;
    long   n_paths = 10000000; // 10 milhões
    int    num_threads = 4;

    if (argc == 9) {
        S0          = atof(argv[1]);
        K           = atof(argv[2]);
        B           = atof(argv[3]);
        r           = atof(argv[4]);
        sigma       = atof(argv[5]);
        T           = atof(argv[6]);
        n_paths     = atol(argv[7]);
        num_threads = atoi(argv[8]);
    }

    uint64_t seed = (uint64_t)time(NULL);

    double price = mc_barrier(S0, K, B, r, sigma, T,
                                        n_steps, n_paths, seed,
                                        num_threads);

    printf("Barrier call Monte Carlo (OpenMP)\n");
    printf("S0=%.2f K=%.2f B=%.2f r=%.4f sigma=%.4f T=%.2f\n",
           S0, K, B, r, sigma, T);
    printf("n_steps=%d n_paths=%ld\n", n_steps, n_paths);
    printf("Threads = %d\n", num_threads);
    printf("Preço = %.6f\n", price);

    return 0;
}