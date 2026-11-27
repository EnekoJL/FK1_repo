#!/bin/bash
# Builds the ARM image with gcc/Makefile (same sources as the CubeIDE project).
# Run inside the TouchGFX shell: C:\TouchGFX\4.27.0\env\MinGW\msys\1.0\bin\bash.exe
# Output: TouchGFX/build/bin/target.elf / target.hex (internal + QSPI).
# Change CUBEIDE_TOOLS if STM32CubeIDE is installed elsewhere.
CUBEIDE_TOOLS=${CUBEIDE_TOOLS:-/c/ST/STM32CubeIDE_1.16.1/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740/tools/bin}
export PATH=$CUBEIDE_TOOLS:/c/TouchGFX/4.27.0/env/MinGW/bin:/c/TouchGFX/4.27.0/env/MinGW/msys/1.0/bin:/c/TouchGFX/4.27.0/env/MinGW/msys/1.0/Ruby4.0.6-1-x64/bin:$PATH
cd "$(dirname "$0")/.." && make -f ../gcc/Makefile -j10 "$@" 2>&1
