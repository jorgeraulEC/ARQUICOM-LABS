import numpy as np
import ctypes
import asyncio
import time
from multiprocessing import Pool
from functools import partial
from pathlib import Path
from itertools import repeat
import matplotlib.pyplot as plt


def medir_mediana(func, *args, repeticiones=5):
    tiempos = []
    for _ in range(repeticiones):
        t1 = time.perf_counter()
        func(*args)
        t2 = time.perf_counter()
        tiempos.append(1e3 * (t2 - t1)) # ms
    return float(np.median(tiempos))

# calculo serial

def procesarArreglo(A ,B ,R ,N , K):
    for i in range(N):
        x = float(A[i])
        b = float(B[i])
        for j in range(K):
            x = 0.5 * abs(x-b) + 0.25*x
        R[i] = x


# caluclo SIMD
# SIMD EXTERN C
lib_simd = ctypes.CDLL('./libsimd.so')
lib_simd.sumaCuadradosSIMD.argtypes = [ np.ctypeslib.ndpointer(dtype=np.float32), np.ctypeslib.ndpointer(dtype=np.float32),np.ctypeslib.ndpointer(dtype=np.float32) , ctypes.c_longlong, ctypes.c_longlong]
def suma_simd(a,b, R, N, K):
    lib_simd.sumaCuadradosSIMD(a, b, R, N, K)



if __name__ == '__main__':

    A_val = np.array([4,-2,1,6], dtype=np.float32)
    B_val = np.array([1,3,-2,2], dtype=np.float32)
    K_prueba = 2
    N = 4
    R1 = np.zeros(N, dtype=np.float32)
    R2 = np.zeros(N, dtype=np.float32)
    R_esperado = np.array([1.375, 1.0, 2.3125, 1.625], dtype=np.float32)

    procesarArreglo(A_val , B_val ,R1, N, K_prueba)

    suma_simd(A_val , B_val ,R2, N, K_prueba)

    print(f"{R1}")
    print(f"{R2}")
    print(f"{R_esperado}")


