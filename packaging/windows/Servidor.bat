@echo off
rem Abre el servidor de cHive
chcp 65001 > nul
"%~dp0chive.exe" --server
