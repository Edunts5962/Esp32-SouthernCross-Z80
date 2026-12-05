@echo off
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (python eprom_sc5.py) else (py -3 eprom_sc5.py)
if errorlevel 1 pause
