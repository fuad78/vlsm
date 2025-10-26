@echo off
echo Compiling VLSM Calculator Web Server...
gcc -o simple_server.exe simple_server.c -lws2_32

if %ERRORLEVEL% EQU 0 (
    echo Compilation successful!
    echo Starting web server...
    echo.
    echo Open your browser and go to: http://localhost:8080
    echo Press Ctrl+C to stop the server
    echo.
    simple_server.exe
) else (
    echo Compilation failed!
    pause
)