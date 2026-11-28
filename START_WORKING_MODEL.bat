@echo off
title SRMS - Student Data Entry Working Model
color 0b
cd /d "%~dp0"

echo =================================================================
echo       SRMS - STUDENT DATA ENTRY WORKING MODEL LAUNCHER
echo       Authors: Shubham Gupta (45) and Swapnil Yadav (46)
echo =================================================================
echo.
echo [INFO] Launching interactive Student Data Entry Model in default browser...
echo.

if exist "working_model.html" (
    start "" "working_model.html"
    echo [SUCCESS] Working model opened successfully!
    echo.
    echo Features available in Working Model:
    echo  - Interactive Student Data Entry Form
    echo  - Real-time Input Validation (Duplicate ID TC-04, Email, Phone)
    echo  - One-Click Evaluation Demo Presets
    echo  - Live Searchable Student Roster
    echo  - Digital Student ID Card Badge Generator
    echo  - C++ Compatible Export (data/students.txt format)
    echo.
) else (
    echo [ERROR] working_model.html not found in current folder!
)

echo Press any key to exit this window...
pause >nul
