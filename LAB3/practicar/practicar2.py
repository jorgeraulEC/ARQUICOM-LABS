import matplotlib.pyplot as plt
import math
import ctypes

def funcion2_py (n):
    i = 1
    for N in range(1,n+1):
        i = i*N
    return i


if __name__ == '__main__':

    N = 8
    funcion2_py(N)
    print(funcion2_py(N))

# impresion de c++
    lib = ctypes.CDLL("./practicar2.so")   
    lib.factorial_cpp.argtypes = [ctypes.c_int32]            
    lib.factorial_cpp.restype = ctypes.c_ulonglong   # el tipo de valor que devolverá  

    print(lib.factorial_cpp(N))

