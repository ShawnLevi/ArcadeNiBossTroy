@ECHO OFF
REM ============================================================================
REM ARCADE NI BOSS TROY - Build Script (DOSBox: TASM / MASM / ML)
REM Usage:
REM   BUILD          (default: TASM + TLINK)
REM   BUILD TASM     (Turbo Assembler + TLINK)
REM   BUILD MASM     (MASM 5.x + LINK)
REM   BUILD ML       (MASM 6.x ML)
REM   BUILD CLEAN    (remove build artifacts)
REM ============================================================================

IF "%1"=="CLEAN" GOTO DO_CLEAN
IF "%1"=="clean" GOTO DO_CLEAN
IF "%1"=="MASM" GOTO DO_MASM
IF "%1"=="masm" GOTO DO_MASM
IF "%1"=="ML" GOTO DO_ML
IF "%1"=="ml" GOTO DO_ML
IF "%1"=="TASM" GOTO DO_TASM
IF "%1"=="tasm" GOTO DO_TASM
IF "%1"=="" GOTO DO_TASM

ECHO Unknown option: %1
ECHO Usage: BUILD [TASM / MASM / ML / CLEAN]
GOTO END

:DO_TASM
ECHO [BUILD] Assembling MAIN.ASM with TASM...
TASM MAIN.ASM
IF ERRORLEVEL 1 GOTO FAIL
ECHO [BUILD] Linking MAIN.OBJ with TLINK...
TLINK MAIN.OBJ
IF ERRORLEVEL 1 GOTO FAIL
GOTO OK

:DO_MASM
ECHO [BUILD] Assembling MAIN.ASM with MASM...
MASM MAIN.ASM;
IF ERRORLEVEL 1 GOTO FAIL
ECHO [BUILD] Linking MAIN.OBJ with LINK...
LINK MAIN.OBJ;
IF ERRORLEVEL 1 GOTO FAIL
GOTO OK

:DO_ML
ECHO [BUILD] Assembling and linking MAIN.ASM with ML...
ML MAIN.ASM
IF ERRORLEVEL 1 GOTO FAIL
GOTO OK

:DO_CLEAN
ECHO [BUILD] Cleaning generated files...
IF EXIST MAIN.OBJ DEL MAIN.OBJ
IF EXIST MAIN.EXE DEL MAIN.EXE
IF EXIST MAIN.MAP DEL MAIN.MAP
IF EXIST MAIN.LST DEL MAIN.LST
ECHO [BUILD] Clean complete.
GOTO END

:OK
ECHO ==================================================
ECHO [BUILD] SUCCESS! Run MAIN.EXE to launch the arcade.
ECHO ==================================================
GOTO END

:FAIL
ECHO ==================================================
ECHO [BUILD] FAILED! Check assembler/linker errors above.
ECHO ==================================================

:END
