@echo off
CALL BUILD.BAT
if errorlevel 1 GOTO error
cd BIN
INVADER
cd ..

:error