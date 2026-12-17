cmake_minimum_required(VERSION 3.22.1)
project("chromakey" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(chromakey SHARED chromakey_lab12.cpp)

# Desactivar auto-vectorización en el compilador; los intrínsecos explícitos NEON/SSE4.1
# siguen compilándose como instrucciones SIMD reales mientras los bucles escalares quedan puros.
if(ANDROID_ABI STREQUAL "armeabi-v7a")
    target_compile_options(chromakey PRIVATE -O2 -fno-vectorize -fno-slp-vectorize -mfpu=neon -Wall -Wextra)
elseif(ANDROID_ABI STREQUAL "x86_64" OR ANDROID_ABI STREQUAL "x86")
    target_compile_options(chromakey PRIVATE -O2 -fno-vectorize -fno-slp-vectorize -msse4.1 -Wall -Wextra)
else()
    target_compile_options(chromakey PRIVATE -O2 -fno-vectorize -fno-slp-vectorize -Wall -Wextra)
endif()

find_library(log-lib log)
find_library(jnigraphics-lib jnigraphics)

target_link_libraries(chromakey ${log-lib} ${jnigraphics-lib})
