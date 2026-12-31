cmake_minimum_required(VERSION 3.20)
project(criar-musica VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(WIN32)
    option(CRIAR_MUSICA_BUILD_APP "Compilar o aplicativo Windows" ON)
else()
    option(CRIAR_MUSICA_BUILD_APP "Compilar o aplicativo Windows" OFF)
endif()

# Núcleo portátil do app de beat (modelo, JSON, WAV, renderização).
# Os instrumentos ficam na pasta instrumentos/ da raiz do repo e são
# lidos em tempo de execução; o segundo app vai compartilhar a pasta.
add_library(beat_core STATIC apps/beat/src/beat_core.cpp)
target_include_directories(beat_core PUBLIC apps/beat/src)

if(MSVC)
    target_compile_options(beat_core PRIVATE /W4 /utf-8)
    # Runtime do MSVC estático: exe portátil, sem DLL de runtime.
    set_property(TARGET beat_core PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    target_compile_options(beat_core PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_executable(beat_tests apps/beat/tests/beat_tests.cpp)
target_link_libraries(beat_tests PRIVATE beat_core)
if(MSVC)
    target_compile_options(beat_tests PRIVATE /W4 /utf-8)
    set_property(TARGET beat_tests PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
add_test(NAME beat_tests COMMAND beat_tests)

if(CRIAR_MUSICA_BUILD_APP)
    if(NOT WIN32)
        message(FATAL_ERROR "O aplicativo usa Win32 e só compila no Windows.")
    endif()
    add_executable(CriarMusicaBeat WIN32 apps/beat/src/main.cpp)
    target_link_libraries(CriarMusicaBeat PRIVATE
        beat_core
        user32
        gdi32
        comctl32
        comdlg32
        shell32
        ole32
        uuid
        winmm
    )
    target_compile_definitions(CriarMusicaBeat PRIVATE
        UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
        _WIN32_WINNT=0x0A00 WINVER=0x0A00)
    if(MSVC)
        target_compile_options(CriarMusicaBeat PRIVATE /W4 /utf-8)
        set_property(TARGET CriarMusicaBeat PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
endif()
