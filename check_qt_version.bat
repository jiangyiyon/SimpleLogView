@echo off
echo Checking Qt installation at E:\Qt\6.10.1

if exist "E:\Qt\6.10.1" (
    echo Qt 6.10.1 directory exists
    dir "E:\Qt\6.10.1" /AD
) else (
    echo Qt 6.10.1 directory does not exist at E:\Qt\6.10.1
    echo Available Qt installations:
    if exist "E:\Qt\" (
        dir "E:\Qt\" /AD
    ) else (
        echo E:\Qt\ directory does not exist
    )
)

echo.
echo Looking for Qt6 CMake files...
for /d %%i in ("E:\Qt\6.10.1\*") do (
    if exist "%%i\lib\cmake\Qt6" (
        echo Found Qt6 CMake configuration in: %%i
    )
)

pause