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

    arreglos_py(a_np,b_np,c_np_py,n)
    print(type(c_np[0]))  # imprimir el tipo de dato de c_np[0]
    print(c_np_py)  # impresion del arreglo c 



    # definir valores para los valores de C++

    lib = ctypes.CDLL("./practicar3.so") 
    # ahora las variables tiene punteros   
    lib.arreglo_cpp.argtypes = [np.ctypeslib.ndpointer(dtype = np.int32) , np.ctypeslib.ndpointer(dtype = np.int32), np.ctypeslib.ndpointer(dtype = np.int32), ctypes.c_int32]
    lib.arreglo_cpp(a_np,b_np,c_np,n)
    print(c_np)



