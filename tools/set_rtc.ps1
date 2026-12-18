# set_rtc.ps1 — send the laptop's current local time to the board's DS3231.
# The board must be running a program that understands "TYYMMDDhhmmssW" (tests/10_rtc).
#   .\tools\set_rtc.ps1            (finds the CH340 port by itself)
#   .\tools\set_rtc.ps1 -Port COM9
param([string]$Port = "")

if ($Port -eq "") {
    $dev = Get-PnpDevice -PresentOnly -Class Ports -ErrorAction SilentlyContinue |
           Where-Object { $_.InstanceId -match 'VID_1A86' } | Select-Object -First 1
    if (-not $dev) { throw "CH340 COM port not found" }
    $Port = [regex]::Match($dev.FriendlyName, 'COM\d+').Value
}

$sp = New-Object System.IO.Ports.SerialPort $Port, 9600, 'None', 8, 'One'
$sp.Open()
try {
    Start-Sleep -Milliseconds 2500          # opening the port may reset the board: let it start
    $null = $sp.ReadExisting()

    # Send exactly at the start of a second (+ ~15 ms for the 15 characters at 9600 baud)
    $now = Get-Date
    Start-Sleep -Milliseconds (1000 - $now.Millisecond)
    $t = (Get-Date).AddMilliseconds(15)
    $dow = [int]$t.DayOfWeek; if ($dow -eq 0) { $dow = 7 }   # 1 = Monday .. 7 = Sunday
    $cmd = "T" + $t.ToString("yyMMddHHmmss") + $dow
    "Port $Port, sending $cmd"
    $sp.Write($cmd + "`r`n")

    Start-Sleep -Milliseconds 1500
    $sp.ReadExisting()
}
finally {
    $sp.Close()
}
