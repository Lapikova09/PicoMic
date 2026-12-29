@echo off
setlocal
cd /d "%~dp0"
if not defined PICO_SDK_PATH set "PICO_SDK_PATH=%USERPROFILE%\pico-sdk"
if not exist "%PICO_SDK_PATH%\lib\tinyusb\src\tusb.h" (
 echo Check PICO_SDK_PATH and the TinyUSB submodule.
 exit /b 1
)
cmake -S . -B build -G Ninja -DPICO_BOARD=pico -DPICO_NO_PICOTOOL=1 -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON || exit /b 1
cmake --build build || exit /b 1
pushd build
python ..\uf2.py || exit /b 1
popd
python tests\check.py build\PicoMic-SDK.uf2 || exit /b 1
echo Firmware: build\PicoMic-SDK.uf2
