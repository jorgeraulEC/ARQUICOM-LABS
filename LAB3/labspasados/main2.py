import sys
import random
import time
import matplotlib.pyplot as plt
import math
import ctypes
import numpy as np
import statistics


# funcion PY
def funcion_ascii (N, arreglo):
    numeroH = 0 
    for i in range(N):
        numeroH = (2**i)*arreglo[N- 1- i] + numeroH
    return numeroH


if __name__ == '__main__':

    N_total = [10, 100, 1000, 10000]  # valores que iteraremos

    arreglo1 = [1,1,1]
    n = len(arreglo1)
    rpta = funcion_ascii(n, arreglo1)

    # definir lib
    lib = ctypes.CDLL("./asci_c.so")

    # convertir la lista en un arreglo 
    a_np = np.asarray(arreglo1,dtype=np.int32)

    # (entrada y salida)
    lib.ascii.argtypes = [ ctypes.c_int32 , np.ctypeslib.ndpointer(dtype = np.int32)]
    lib.ascii.restype = ctypes.c_int32 

    # bucle PRINCIPAL

    for N in N_total:
            lista_temp_py = []
            lista_temp_cpp = []

            for _ in range (N):
                # Medir tiempo para PY
                t1 = time.perf_counter()
                funcion_ascii (n, arreglo1)
                t2 = time.perf_counter()
                lista_temp_py.append(1e6*(t2 - t1))


                # medicion para C 
                t3 = time.perf_counter()
                lib.ascii(n, a_np)
                t4 = time.perf_counter()
                lista_temp_cpp.append(1e6*(t4 - t3))

            plt.figure(figsize=(9, 5))
            plt.plot(range(1, N + 1), lista_temp_py, label='Factorial Iterativo 1 ')
            plt.plot(range(1, N + 1), lista_temp_cpp , label='Factorial Iterativo 2')
            plt.xlabel('Iteraciones')
            plt.ylabel('Tiempo (us)')
            plt.title('Comparacion')
            plt.grid()
            plt.legend()
            plt.show()
            plt.close()




    

