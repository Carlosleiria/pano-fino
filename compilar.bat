@echo off
echo Encerrando execucoes anteriores...
taskkill /f /im loja.exe >nul 2>&1
echo Compilando...
g++ main.cpp -o loja.exe
if %errorlevel% equ 0 (
    echo Compilacao concluida com sucesso!
    loja.exe
) else (
    echo Erro na compilacao.
)
pause