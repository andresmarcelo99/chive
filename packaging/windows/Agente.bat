@echo off
rem Abre un agente de cHive. Pide la IP del servidor y el ID del nodo
chcp 65001 > nul
set "HOST=127.0.0.1"
set "ID=agente-01"
set /p "HOST=IP del servidor [127.0.0.1]: "
set /p "ID=ID del agente [agente-01]: "
"%~dp0chive.exe" --agent --host %HOST% --id %ID%
