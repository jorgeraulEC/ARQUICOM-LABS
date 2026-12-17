import sys
import random
import time
import matplotlib.pyplot as plt
import math
import ctypes
import statistics
import numpy as np


def series_py (N):
    funcion_pi = 0
    for k in range(0,N):
        funcion_pi = ((-1) ** k)/(2*k+1) + funcion_pi

    return funcion_pi*4

if __name__ == '__main__':
    #variables para escanear
    n=int(sys.argv[1])

    lib = ctypes.CDLL("./seriePI_c.so")   
    lib.series_cpp.argtypes = [ctypes.c_int32]            
    lib.series_cpp.restype = ctypes.c_double
    valores_N = [512, 2048, 8192, 32768, 131072] 

    for n in valores_N:

        #llamado a la funcion de c++ y benchmarking 
        times_iterative2 = []
        for _ in range(10):
         # Medir tiempo para el método iterativo
            t3 = time.perf_counter()
            lib.series_cpp(n)
            t4 = time.perf_counter()
            times_iterative2.append(1e6*(t4 - t3))


            # benchmarking 
        times_iterative = []
        for _ in range(10):
            # Medir tiempo para el método iterativo
            t1 = time.perf_counter()
            series_py (n)
            t2 = time.perf_counter()
            times_iterative.append(1e6*(t2 - t1))    


        mediana1 = statistics.median(times_iterative)
        mediana2 = statistics.median(times_iterative2)

        print(f"{n} \t {mediana1} \t {mediana2}")
   

