@echo off
rem Build SpeedTest (speedtest.cof, cd_app.cof, NUON.CD)
cd /d "%~dp0"
gmake clean
gmake
