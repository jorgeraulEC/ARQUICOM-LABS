import multiprocessing as mp
import time
import math

# Trabajo pesado (CPU-bound)
def heavy_compute(n):
    s = 0.0
    for i in range(n):
        s += math.sqrt((i * i) % 1000)
    return s

def sin_multiprocessing(num_tareas, trabajo_por_tarea):
    t0 = time.perf_counter()
    resultados = []
    for _ in range(num_tareas):
        resultados.append(heavy_compute(trabajo_por_tarea))
    t1 = time.perf_counter()
    return t1 - t0, resultados

def con_multiprocessing(num_tareas, trabajo_por_tarea):
    t0 = time.perf_counter()
    with mp.Pool(processes=mp.cpu_count()) as pool:
        resultados = pool.map(heavy_compute, [trabajo_por_tarea] * num_tareas)
    t1 = time.perf_counter()
    return t1 - t0, resultados

if __name__ == "__main__":

    NUM_TAREAS = 8
    TRABAJO_POR_TAREA = int(1e6) 

    print(f"Núcleos disponibles: {mp.cpu_count()}")
    print(f"Número de tareas   : {NUM_TAREAS}")
    print(f"Trabajo por tarea  : {TRABAJO_POR_TAREA:,} iteraciones\n")

    # Secuencial
    t_seq, res_seq = sin_multiprocessing(NUM_TAREAS, TRABAJO_POR_TAREA)
    print(sum(res_seq))
    print(f"Tiempo sin multiprocessing : {t_seq:.10f} s")

    # Paralela
    t_par, res_par = con_multiprocessing(NUM_TAREAS, TRABAJO_POR_TAREA)
    print(sum(res_par))
    print(f"Tiempo con multiprocessing : {t_par:.10f} s")

    # Speedup
    print(f"\nSpeedup aproximado: {t_seq / t_par:.2f}")