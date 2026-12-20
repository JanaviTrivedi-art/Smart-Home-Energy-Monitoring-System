@echo off
title Smart Home Energy Monitoring System - Node-RED (Port 1881)
cd /d "%~dp0"
echo =================================================================
echo   SMART HOME ENERGY MONITORING SYSTEM - NODE-RED DASHBOARD 2.0
echo =================================================================
echo   Dashboard URL : http://localhost:1881/dashboard/energy
echo   Node-RED Editor: http://localhost:1881
echo   MQTT Broker   : broker.hivemq.com:1883
echo   MQTT Topic    : smart-home-energy/483921658631108609/data
echo =================================================================
echo   Keep this window open while using the dashboard.
echo   Press Ctrl+C to stop.
echo.
node-red -u "%~dp0" -p 1881 "%~dp0flow.json"
pause
