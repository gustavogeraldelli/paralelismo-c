#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <stdint.h>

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
    return sqrt(-2.0 * log(u1)) * cos(2.0 * M_PI * u2); // N(0,1)
}

double mc_barrier(
    double S0, double K, double B,
    double r, double sigma, double T,
    int n_steps, long n_paths,
    uint64_t seed
) {
    double dt    = T / (double)n_steps;
    double drift = (r - 0.5 * sigma * sigma) * dt;
    double vol   = sigma * sqrt(dt);

    double payoff_sum = 0.0;
    uint64_t rng_state = seed;

    for (long path = 0; path < n_paths; ++path) {
        double S = S0;
        int knocked_out = 0;

        for (int step = 0; step < n_steps; ++step) {
            double z = box_muller(&rng_state);  // N(0,1)
            S *= exp(drift + vol * z);

            if (S <= B) { // bateu na barreira => opção morre
                knocked_out = 1;
                break;
            }
        }

        double payoff = 0.0;
        if (!knocked_out && S > K) {
            payoff = S - K; // European call payoff
        }
        payoff_sum += payoff;
    }

    double mean_payoff = payoff_sum / (double)n_paths;
    double price = exp(-r * T) * mean_payoff;
    return price;
}

int main(int argc, char *argv[]) {
    // Parâmetros default
    double S0    = 284.1499938964844; // preço atual AAPL
    double K     =  285.0; // Strike escolhido
    double B     = S0 * 0.9; // Barreira 10% abaixo do S0
    double r     = 0.0410; // Taxa Risk-Free (Juros FED último ano)
    double sigma = 0.262336; // Vol implicita do strike escolhido
    double T     = 0.2261904761904762;
    int    n_steps = 252;
    long   n_paths = 10000000; // 10 milhões

    if (argc == 8) {
        S0      = atof(argv[1]);
        K       = atof(argv[2]);
        B       = atof(argv[3]);
        r       = atof(argv[4]);
        sigma   = atof(argv[5]);
        T       = atof(argv[6]);
        n_paths = atol(argv[7]);
    }

    uint64_t seed = (uint64_t)time(NULL);

    double price = mc_barrier(S0, K, B, r, sigma, T,
                                    n_steps, n_paths, seed);

    printf("Barrier call Monte Carlo (sequencial)\n");
    printf("S0=%.2f K=%.2f B=%.2f r=%.4f sigma=%.4f T=%.2f\n",
           S0, K, B, r, sigma, T);
    printf("n_steps=%d n_paths=%ld\n", n_steps, n_paths);
    printf("Preço = %.6f\n", price);

    return 0;
}