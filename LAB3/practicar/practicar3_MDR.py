import sys
import random
import time
import matplotlib.pyplot as plt
import math
import numpy as np
import ctypes

#funcion en py
def arreglos_py (a,b,c,N):
    for i in range(N):
        c[i] = a[i] + b[i]


if __name__ == '__main__':
    # PY
    n = 5
    a = [1,2,3,4,5]  # definir listas 
    b = [10,20,30,40,50]
    a_np = np.asarray(a,dtype=np.int32) # convertir listas a arreglos 
    b_np = np.asarray(b,dtype=np.int32)
    c_np = np.zeros_like(b, dtype=np.int32) 
    c_np_py = np.zeros_like(a, dtype=np.int32) 

    # benchmarking para el codigo en py
    
    n = 500
    tiempos = []

    for _ in range(50):
    # Medir tiempo para el método iterativo
        t1 = time.perf_counter()
        arreglos_py(a_np,b_np,c_np_py,n)
        t2 = time.perf_counter()
        tiempo = tiempos.append(1e6*(t1 - t2))
    
    print(f"los tiempos son = {tiempo}")





    # benchmarking para el codigo en C++
    tiempos2 = []
    lib = ctypes.CDLL("./practicar3.so") 
    lib.arreglo_cpp.argtypes = [np.ctypeslib.ndpointer(dtype = np.int32) , np.ctypeslib.ndpointer(dtype = np.int32), np.ctypeslib.ndpointer(dtype = np.int32), ctypes.c_int32]


    for _ in range(50):
    # Medir tiempo para el método iterativo
        t3 = time.perf_counter()
        lib.arreglo_cpp(a_np,b_np,c_np,n)
        t4 = time.perf_counter()
        tiempo2 = tiempos.append(1e6*(t4 - t3))

    print(f"los tiempos son = {tiempo2}")


