@echo off
title OBS watcher
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0obs-watcher.ps1"
pause
