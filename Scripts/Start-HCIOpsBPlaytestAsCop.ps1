#Requires -Version 5.1
# Mission + auto-spawn as dOb police at PMC base. Usage: .\Start-HCIOpsBPlaytestAsCop.ps1
& (Join-Path $PSScriptRoot 'Start-HCIOpsBPlaytest.ps1') -SpawnAs Cop @args
