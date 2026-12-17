import sys
import random
import time
import matplotlib.pyplot as plt
import math
import ctypes
import numpy as np
import statistics


# definimos las dos funciones 

def arr_circ (x , N , j):
    r = (((j % N) + N )% N) 
    return x[r]


def suma_circular(x, y, N, A):
    for i in range (N):
        suma = np.float32(0)
        for k in range (-A,A+1):
            suma  = suma + arr_circ (x , N , i+k)
        y[i] = suma 


if __name__ == '__main__':
    
    N_total = [1024, 4096, 65536, 1048576]  
    # declaracion de las variables
    A = 2
    # arreglo X 
    #arregloX = [1, 2, 3, 4, 5, 6, 7, 8]
   


    lib = ctypes.CDLL("./ejercicio.so")
    # argumentos de la funcion 1
    lib.arr_circ.argtypes = [ np.ctypeslib.ndpointer(dtype = np.float32), ctypes.c_int , ctypes.c_int]
    lib.suma_circular.argtypes = [ np.ctypeslib.ndpointer(dtype = np.float32), np.ctypeslib.ndpointer(dtype = np.float32) , ctypes.c_int , ctypes.c_int]
    
    lista_py = []
    lista_cpp = []
    for N in N_total:
        X = np.random.rand(N).astype(np.float32) 
        Y1 = np.zeros_like(X, dtype=np.float32)
        Y2 = np.zeros_like(X, dtype=np.float32)         
        lista_py_med = []
        lista_cpp_med = []
        for j in range(20):
            t1 = time.perf_counter()
            suma_circular(X, Y1, N, A)
            t2 = time.perf_counter()
            lista_py_med.append(1e6*(t2 - t1))
                    
            t3 = time.perf_counter()
            lib.suma_circular(X, Y2 , N , A)
            t4 = time.perf_counter()
            lista_cpp_med.append(1e6*(t4 - t3))

        lista_py.append(statistics.median(lista_py_med))
        lista_cpp.append(statistics.median(lista_cpp_med))

    # grafica 
    plt.figure(figsize=(10, 5))
    plt.plot(N_total,lista_py, label='Factorial Iterativo')
    plt.xlabel('Ejecución #')
    plt.ylabel('Tiempo (us)')
    plt.title('Tiempos de Ejecución de Factorial')
    plt.grid()
    plt.legend()
    plt.show()
    plt.close()
    plt.savefig("Tiempo-png",dpi = 300)

    