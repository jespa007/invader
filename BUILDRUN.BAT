@echo off
CALL BUILD.BAT
if errorlevel 1 GOTO error
cd BIN
INV_D
cd ..

:error