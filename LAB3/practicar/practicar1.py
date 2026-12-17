import ctypes 
import math 

# definimos la misma funcion en py para ver cual es mas rapido 

def funcion_py (a,b,c):
     return a*b+c

if __name__ == '__main__':

# impresion de la funcion de py
    a = 2**20         # le coloque elevado a 20 porque a*b da x elevado a la 40, por lo que excede a int , y por eso se usa long long como return 
    b = 2**20
    c = 10
    print(funcion_py(a,b,c))

# llamado a la funcion de c++

    lib = ctypes.CDLL("./practicar1.so")   # se escribe una unica vez (si es que decides hacer mas llamados)
    lib.funcion.argtypes = [ctypes.c_int32,ctypes.c_int32,ctypes.c_int32]  # definimos los tipos de variables de los argumentos
    lib.funcion.restype = ctypes.c_longlong     # el tipo de funcion que se devolvera

    print(lib.funcion(a,b,c))