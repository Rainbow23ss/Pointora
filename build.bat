@echo off
setlocal
cd /d "%~dp0"
set "PY=python"
where py >nul 2>nul && set "PY=py -3"
%PY% -m ziglang version >nul 2>nul || %PY% -m pip install --user ziglang==0.17.1 || goto err
if not exist build mkdir build
set "LIBS=-lgdiplus -lgdi32 -luser32 -ladvapi32 -lcomdlg32 -lshell32 -lole32 -ldwmapi"
set "FLAGS=-target x86_64-windows-gnu -Os -s -std=c++17 -Wno-everything"
if /i "%~1"=="onizleme" goto preview
if /i "%~1"=="gif" goto gif
if /i "%~1"=="test" goto test
%PY% -m ziglang rc app.rc build\app.res || goto err
%PY% -m ziglang c++ %FLAGS% imlec.cpp build\app.res -o build\Pointora.exe -Wl,--subsystem,windows %LIBS% || goto err
%PY% tools\gizlilik.py build\Pointora.exe || goto leak
if /i "%~1"=="yayin" goto release
echo Hazir: build\Pointora.exe
exit /b 0
:release
if not exist build\yayin mkdir build\yayin
copy /y build\Pointora.exe build\yayin\ >nul || goto err
%PY% -c "import hashlib;h=hashlib.sha256(open('build/yayin/Pointora.exe','rb').read()).hexdigest();open('build/yayin/SHA256.txt','w',newline='\n').write(h+'  Pointora.exe\n')" || goto err
echo Hazir: build\yayin
exit /b 0
:preview
%PY% -m ziglang c++ %FLAGS% tools\onizleme.cpp -o build\onizleme.exe %LIBS% || goto err
build\onizleme.exe build\onizleme.png || goto err
echo Hazir: build\onizleme.png
exit /b 0
:gif
%PY% -c "import PIL" >nul 2>nul || %PY% -m pip install --user pillow || goto err
%PY% -m ziglang c++ %FLAGS% tools\gif.cpp -o build\gif.exe %LIBS% || goto err
build\gif.exe || goto err
%PY% tools\gif.py || goto err
echo Hazir: docs\efektler.gif
exit /b 0
:test
%PY% -m ziglang c++ %FLAGS% tools\test.cpp -o build\test.exe %LIBS% || goto err
build\test.exe || goto testerr
exit /b 0
:leak
echo HATA: exe icinde kisisel iz var, yayinlama.
exit /b 1
:testerr
echo HATA: denetimlerden biri gecmedi.
exit /b 1
:err
echo HATA: derleme tamamlanamadi. Python kurulu mu, program acik mi kontrol et.
exit /b 1
