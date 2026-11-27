#!/bin/bash
# Builds the PC simulator (demo data). Run inside the TouchGFX shell:
# C:\TouchGFX\4.27.0\env\MinGW\msys\1.0\bin\bash.exe
# Then run TouchGFX/build/bin/simulator.exe (keys D / A change page).
export PATH=/c/TouchGFX/4.27.0/env/MinGW/bin:/c/TouchGFX/4.27.0/env/MinGW/msys/1.0/bin:/c/TouchGFX/4.27.0/env/MinGW/msys/1.0/Ruby4.0.6-1-x64/bin:$PATH
cd "$(dirname "$0")/.." && make -f simulator/gcc/Makefile -j8 "$@" 2>&1
