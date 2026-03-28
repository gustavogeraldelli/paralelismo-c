import subprocess
import re

S0 = "284.1499938964844"
B_val = str(284.1499938964844 * 0.9)
PARAMS = [S0, "285.0", B_val, "0.0410", "0.262336", "0.2261904761904762", "10000000"]

ARGS = {
    "seq": [],
    "omp": ["8"],   # threads
    "cuda": ["512"] # threads/block
}

EXECUTABLES = {
    "seq": "./mc_barrier_seq",
    "omp": "./mc_barrier_omp",
    "cuda": "./mc_barrier_cuda"
}

def get_price_from_output(output):
    match = re.search(r"(?:Preço|preço)\s*=?\s*(\d+\.\d+)", output)
    if match:
        return float(match.group(1))
    return None

results = {}

print(f"Validação de consistêncian")
print(f"S0={S0}, K=285.0, T=0.226")

for key, exe in EXECUTABLES.items():
    cmd = [exe] + PARAMS + ARGS[key]
    try:
        out = subprocess.check_output(cmd, universal_newlines=True)
        price = get_price_from_output(out)
        
        if price is not None:
            results[key] = price
            print(f"[{key.upper()}] Preço: {price:.6f}")
        else:
            print(f"[{key.upper()}] Erro ao ler preço.")
            
    except Exception as e:
        print(f"Erro ao executar {key}: {e}")

if len(results) == 3:
    base = results['seq']
    diff_omp = abs(results['omp'] - base)
    diff_cuda = abs(results['cuda'] - base)
    
    print(f"Diff OpenMP: {diff_omp:.6f}")
    print(f"Diff CUDA:   {diff_cuda:.6f}")
    
    if diff_omp < 0.05 and diff_cuda < 0.05:
        print("\nResultados consistentes")
    else:
        print("\nDivergência numérica")