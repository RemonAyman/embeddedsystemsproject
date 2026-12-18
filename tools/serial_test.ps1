# serial_test.ps1 — open the board's COM port at 9600, show what it sends,
# type a test word and show the echo.
#   .\tools\serial_test.ps1                 (finds the CH340 port by itself)
#   .\tools\serial_test.ps1 -Port COM5 -Seconds 12 -Send "hello"
#   .\tools\serial_test.ps1 -Reset           (pulse DTR = reset the board, to see its start-up text)
param(
    [string]$Port = "",
    [int]$Seconds = 12,
    [string]$Send = "hello",
    [switch]$Reset
)

if ($Port -eq "") {
    $dev = Get-PnpDevice -PresentOnly -Class Ports -ErrorAction SilentlyContinue |
           Where-Object { $_.InstanceId -match 'VID_1A86' } | Select-Object -First 1
    if (-not $dev) { throw "CH340 COM port not found (driver installed? cable plugged?)" }
    $Port = [regex]::Match($dev.FriendlyName, 'COM\d+').Value
}
"Port: $Port"

$sp = New-Object System.IO.Ports.SerialPort $Port, 9600, 'None', 8, 'One'
$sp.ReadTimeout = 200
$sp.Open()
if ($Reset) {
    # On this board the CH340 DTR line is wired to RESET: a short pulse restarts the program
    $sp.DtrEnable = $true
    Start-Sleep -Milliseconds 100
    $sp.DtrEnable = $false
}
try {
    $end = (Get-Date).AddSeconds($Seconds)
    $sent = $false
    while ((Get-Date) -lt $end) {
        if (-not $sent -and (Get-Date) -gt $end.AddSeconds(-$Seconds / 2)) {
            "`n>>> sending: $Send"
            $sp.Write($Send)
            $sent = $true
        }
        $text = $sp.ReadExisting()
        if ($text) { Write-Host -NoNewline $text }
        Start-Sleep -Milliseconds 100
    }
    ""
}
finally {
    $sp.Close()
}
