import numpy as np
import ctypes
import time
from multiprocessing import Pool
from pathlib import Path
from itertools import repeat
import matplotlib.pyplot as plt

BASE_DIR = Path(__file__).resolve().parent


# definir funcion mediana (en milisegundos)
def medir_mediana(func, *args, repeticiones=7):
    tiempos = []
    for _ in range(repeticiones):
        t1 = time.perf_counter()
        func(*args)
        t2 = time.perf_counter()
        tiempos.append(1e3 * (t2 - t1))
    return float(np.median(tiempos))


# SUMA SECUENCIAL
def calculoIterativo(x, R):  # colocar "x" ya asume que es un arreglo de por si
    N = len(x)
    y = np.zeros(N, dtype=np.int64)

    for i in range(N):
        suma = 0
        for j in range(R):
            valor = x[i] + j
            suma = suma + valor * valor
        y[i] = suma
    return y


# MULTIPROCESSING
def con_multiprocessing(x, R, num_proc):
    bloques = np.array_split(x, num_proc)

    with Pool(processes=num_proc) as p:
        args = zip(bloques, repeat(R))
        resultados = p.starmap(calculoIterativo, args)
    return np.concatenate(resultados)


# SIMD EXTERN C (solo SIMD)
lib_simd = ctypes.CDLL(str(BASE_DIR / 'libsimd.so'))
lib_simd.sumaCuadradosSIMD.argtypes = [
    np.ctypeslib.ndpointer(dtype=np.int64),
    np.ctypeslib.ndpointer(dtype=np.int64),
    ctypes.c_longlong,
    ctypes.c_longlong,
]


def suma_simd(x, R, N):
    y = np.zeros(N, dtype=np.int64)
    lib_simd.sumaCuadradosSIMD(x, y, N, R)
    return y


# THREADING EN C++ (solo Threads)
lib_hilos = ctypes.CDLL(str(BASE_DIR / 'hilos.so'))
lib_hilos.suma_paralela.argtypes = [
    np.ctypeslib.ndpointer(dtype=np.int64),
    np.ctypeslib.ndpointer(dtype=np.int64),
    ctypes.c_int,
    ctypes.c_int,
    ctypes.c_int,
]


def suma_hilos(x, R, N, hilos):
    y = np.zeros(N, dtype=np.int64)
    lib_hilos.suma_paralela(x, y, R, N, hilos)
    return y


# SIMD + THREADING EN C++ (combinacion SIMD AVX2 + std::thread)
lib_simd_hilos = ctypes.CDLL(str(BASE_DIR / 'simd_hilos.so'))
lib_simd_hilos.suma_simd_paralela.argtypes = [
    np.ctypeslib.ndpointer(dtype=np.int64),
    np.ctypeslib.ndpointer(dtype=np.int64),
    ctypes.c_longlong,
    ctypes.c_longlong,
    ctypes.c_int,
]


def suma_simd_hilos(x, R, N, hilos):
    y = np.zeros(N, dtype=np.int64)
    lib_simd_hilos.suma_simd_paralela(x, y, N, R, hilos)
    return y


if __name__ == '__main__':

    # 1. Corroboracion con datos de prueba (N = 8, R = 3)
    N_prueba = 8
    R_prueba = 3
    hilos = 4
    x = np.arange(1, N_prueba + 1, dtype=np.int64)
    y_esperado = np.array([14, 29, 50, 77, 110, 149, 194, 245], dtype=np.int64)

    y1 = calculoIterativo(x, R_prueba)
    y2 = suma_simd(x, R_prueba, N_prueba)
    y3 = suma_hilos(x, R_prueba, N_prueba, hilos)
    y4 = suma_simd_hilos(x, R_prueba, N_prueba, hilos)

    print("=== CORROBORACION DE RESULTADOS (N=8, R=3) ===")
    print(f"Esperado     : {y_esperado}")
    print(f"Secuencial   : {y1}")
    print(f"SIMD         : {y2}")
    print(f"Hilos C++    : {y3}")
    print(f"SIMD + Hilos : {y4}")
    iguales = (
        np.array_equal(y_esperado, y1)
        and np.array_equal(y_esperado, y2)
        and np.array_equal(y_esperado, y3)
        and np.array_equal(y_esperado, y4)
    )
    print(f"¿Todos coinciden exactamente?: {iguales}\n")

    # 2. Benchmarking incluyendo N grandes (2**16 y 2**18)
    exponentes = [8, 10, 12, 14, 16, 18]
    lista = [2**p for p in exponentes]
    etiquetas = [f"2^{p}" for p in exponentes]
    R_bench = 1000

    tiempos_simd = []
    tiempos_hilos = []
    tiempos_simd_hilos = []

    print(f"=== BENCHMARK C++ (R={R_bench}, hilos={hilos}) ===")
    print(
        f"{'Tamano N':<15} | {'SIMD (ms)':>10} | {'Hilos (ms)':>10} | {'SIMD+Hilos (ms)':>15} | {'Speedup vs SIMD':>15} | {'Speedup vs Hilos':>16}"
    )
    print("-" * 95)

    for exp, N in zip(exponentes, lista):
        x = np.arange(1, 1 + N, dtype=np.int64)

        # Comprobar igualdad de resultados fuera del tiempo medido
        y_ref = suma_simd(x, R_bench, N)
        assert np.array_equal(y_ref, suma_hilos(x, R_bench, N, hilos))
        assert np.array_equal(y_ref, suma_simd_hilos(x, R_bench, N, hilos))

        # Calcular la mediana de cada implementacion en C++
        t_simd = medir_mediana(suma_simd, x, R_bench, N)
        t_hilos = medir_mediana(suma_hilos, x, R_bench, N, hilos)
        t_simd_hilos = medir_mediana(suma_simd_hilos, x, R_bench, N, hilos)

        tiempos_simd.append(t_simd)
        tiempos_hilos.append(t_hilos)
        tiempos_simd_hilos.append(t_simd_hilos)

        sp_simd = t_simd / t_simd_hilos
        sp_hilos = t_hilos / t_simd_hilos

        print(
            f"2^{exp:<2} ({N:6d})   | {t_simd:10.4f} | {t_hilos:10.4f} | {t_simd_hilos:15.4f} | {sp_simd:14.2f}x | {sp_hilos:15.2f}x"
        )

    # 3. Graficas comparativas
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))

    # Escala lineal: resalta la diferencia en N grandes (2^16, 2^18)
    ax1.plot(etiquetas, tiempos_simd, marker='^', label='SIMD (AVX2)')
    ax1.plot(etiquetas, tiempos_hilos, marker='d', label=f'Threads C++ ({hilos} hilos)')
    ax1.plot(etiquetas, tiempos_simd_hilos, marker='o', label=f'SIMD + Threads ({hilos} hilos)')
    ax1.set_xlabel('Tamaño del arreglo (N)')
    ax1.set_ylabel('Tiempo (ms)')
    ax1.set_title('Tiempos de Ejecución - Escala Lineal (N grandes)')
    ax1.grid(True)
    ax1.legend()

    # Escala logaritmica: permite ver tambien N pequenos (overhead de hilos)
    ax2.plot(etiquetas, tiempos_simd, marker='^', label='SIMD (AVX2)')
    ax2.plot(etiquetas, tiempos_hilos, marker='d', label=f'Threads C++ ({hilos} hilos)')
    ax2.plot(etiquetas, tiempos_simd_hilos, marker='o', label=f'SIMD + Threads ({hilos} hilos)')
    ax2.set_yscale('log')
    ax2.set_xlabel('Tamaño del arreglo (N)')
    ax2.set_ylabel('Tiempo (ms) [escala log]')
    ax2.set_title('Tiempos de Ejecución - Escala Logarítmica')
    ax2.grid(True, which='both', linestyle='--', alpha=0.6)
    ax2.legend()

    plt.tight_layout()
    plt.savefig(BASE_DIR / 'comparacion_simd_hilos.png', dpi=150)
    plt.show()
    plt.close()
