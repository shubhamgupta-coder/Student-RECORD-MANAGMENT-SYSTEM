@echo off
title SRMS - Student Data Entry Working Model (C++)
color 0b
cd /d "%~dp0"

echo =================================================================
echo       SRMS - STUDENT DATA ENTRY WORKING MODEL (C++ PROGRAM)
echo       Authors: Shubham Gupta (45) and Swapnil Yadav (46)
echo       Standard C++17 Core with Relational File Persistence
echo =================================================================
echo.

if not exist student_data_entry_model.exe (
    if exist bin\student_data_entry_model.exe (
        copy /Y bin\student_data_entry_model.exe student_data_entry_model.exe >nul 2>&1
    ) else (
        echo [INFO] Compiling C++ Student Data Entry Working Model...
        g++ -std=c++17 -Wall -O2 -Iinclude src/StudentDataEntryModel.cpp src/User.cpp src/Course.cpp src/Student.cpp src/Enrollment.cpp src/Mark.cpp src/Attendance.cpp src/ReportService.cpp src/StudentRepository.cpp -o bin/student_data_entry_model.exe
        if exist bin\student_data_entry_model.exe (
            copy /Y bin\student_data_entry_model.exe student_data_entry_model.exe >nul 2>&1
        )
    )
)

if exist student_data_entry_model.exe (
    cls
    .\student_data_entry_model.exe
) else if exist bin\student_data_entry_model.exe (
    cls
    .\bin\student_data_entry_model.exe
) else (
    echo [ERROR] Unable to locate or compile student_data_entry_model.exe.
)

echo.
echo =================================================================
echo Student Data Entry Working Model session ended.
pause
