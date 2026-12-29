# OBS watcher: records takes of the game when asked through a file. It talks to OBS on this PC only (its WebSocket server).
# Asked in request.txt beside this script, one line "<number> <word> [name]"; answered in reply.txt. The words:
#   status           what OBS is doing
#   setup            adds the scene "HellForge takes" with a capture of the game, if it is not there; changes no other scene
#   start <name>     switches to that scene and records; refused while you stream or record yourself
#   stop             ends its own take, puts your scene back, moves the file to clips\<name>-NN
#   save <name>      copies the replay buffer's last seconds to clips, if you have the replay buffer running
# Any other word is refused. A take still running after 10 minutes is stopped.
param([int]$Port = 4455, [string]$Clips = '')
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $Clips) { $Clips = Join-Path (Split-Path -Parent $here) 'clips' }
$request = Join-Path $here 'request.txt'
$reply = Join-Path $here 'reply.txt'
$alive = Join-Path $here 'watcher-alive.txt'
$stateFile = Join-Path $here 'take.json'
$secret = Join-Path ([Environment]::GetFolderPath('ApplicationData')) 'hellforge-obs-watcher.txt'
$Scene = 'HellForge takes'
$GameInput = 'HellForge game'
$utf8 = New-Object System.Text.UTF8Encoding $false
$script:ws = $null
$script:id = 0
New-Item -ItemType Directory -Force -Path $Clips | Out-Null

function Get-Password([switch]$Again) {
    if ($Again -or -not (Test-Path $secret)) {
        Write-Host ''
        Write-Host 'OBS asks for its WebSocket password (OBS: Tools > WebSocket Server Settings > Show Connect Info).'
        Write-Host 'It is kept encrypted for your Windows account only; Claude never sees it.'
        $typed = Read-Host 'Password' -AsSecureString
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $secret) | Out-Null
        ConvertFrom-SecureString $typed | Set-Content -Path $secret -Encoding ASCII
    }
    $s = ConvertTo-SecureString (Get-Content $secret -Raw).Trim()
    return (New-Object System.Management.Automation.PSCredential 'obs', $s).GetNetworkCredential().Password
}
function Wait-Task($task, [int]$ms) {
    if (-not $task.Wait($ms)) { throw 'OBS did not answer in time' }
}
function Send-Json($o) {
    $b = $utf8.GetBytes((ConvertTo-Json $o -Depth 12 -Compress))
    $seg = New-Object 'System.ArraySegment[byte]' -ArgumentList @(,$b)
    Wait-Task ($script:ws.SendAsync($seg, [System.Net.WebSockets.WebSocketMessageType]::Text, $true, [System.Threading.CancellationToken]::None)) 5000
}
function Read-Json {
    $buffer = New-Object byte[] 65536
    $all = New-Object System.IO.MemoryStream
    do {
        $seg = New-Object 'System.ArraySegment[byte]' -ArgumentList @(,$buffer)
        $t = $script:ws.ReceiveAsync($seg, [System.Threading.CancellationToken]::None)
        Wait-Task $t 10000
        if ($t.Result.MessageType -eq [System.Net.WebSockets.WebSocketMessageType]::Close) { throw "OBS closed the connection (code $([int]$script:ws.CloseStatus))" }
        $all.Write($buffer, 0, $t.Result.Count)
    } until ($t.Result.EndOfMessage)
    return ($utf8.GetString($all.ToArray()) | ConvertFrom-Json)
}
function Get-Hash64([string]$text) {
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try { return [Convert]::ToBase64String($sha.ComputeHash($utf8.GetBytes($text))) } finally { $sha.Dispose() }
}
function Disconnect-Obs {
    if ($script:ws) { try { $script:ws.Dispose() } catch { }; $script:ws = $null }
}
function Connect-Obs([switch]$Again) {
    Disconnect-Obs
    $script:ws = New-Object System.Net.WebSockets.ClientWebSocket
    try { Wait-Task ($script:ws.ConnectAsync([Uri]"ws://127.0.0.1:$Port", [System.Threading.CancellationToken]::None)) 5000 }
    catch { throw 'OBS was not reached: is it open, with Tools > WebSocket Server Settings > Enable WebSocket server on?' }
    $hello = Read-Json
    $d = @{ rpcVersion = 1; eventSubscriptions = 0 }
    if ($hello.d.authentication) {
        $p = Get-Password -Again:$Again
        $d.authentication = Get-Hash64 ((Get-Hash64 ($p + $hello.d.authentication.salt)) + $hello.d.authentication.challenge)
    }
    try { Send-Json @{ op = 1; d = $d }; $null = Read-Json }
    catch {
        if ([int]$script:ws.CloseStatus -ne 4009) { throw }
        if ($Again) { throw 'OBS refused the password twice' }
        Write-Host 'OBS refused the password.'
        Connect-Obs -Again
    }
}
function Ask-Obs([string]$type, $data = @{}, [switch]$MayFail) {
    $script:id++
    $n = "$script:id"
    Send-Json @{ op = 6; d = @{ requestType = $type; requestId = $n; requestData = $data } }
    do { $r = Read-Json } until ($r.op -eq 7 -and $r.d.requestId -eq $n)
    if (-not $r.d.requestStatus.result) {
        if ($MayFail) { return $null }
        throw "OBS refused $type ($($r.d.requestStatus.code) $($r.d.requestStatus.comment))"
    }
    if ($r.d.responseData) { return $r.d.responseData }
    return (New-Object psobject)
}
function Get-Take { if (Test-Path $stateFile) { return (Get-Content $stateFile -Raw -Encoding UTF8 | ConvertFrom-Json) }; return $null }
function Set-Take($o) { [IO.File]::WriteAllText($stateFile, $(if ($o) { ConvertTo-Json $o -Compress } else { 'null' }), $utf8) }
function New-ClipPath([string]$name, [string]$from) {
    for ($i = 1; $i -lt 1000; $i++) {
        $stem = '{0}-{1:00}' -f $name, $i
        if (-not (Get-ChildItem -LiteralPath $Clips -Filter "$stem.*")) { return (Join-Path $Clips ($stem + [IO.Path]::GetExtension($from))) }
    }
    throw 'too many takes of that name'
}
function Send-Clip([string]$from, [string]$name, [switch]$Copy) {
    $to = New-ClipPath $name $from
    for ($try = 1; ; $try++) {
        try {
            if ($Copy) { Copy-Item -LiteralPath $from -Destination $to } else { Move-Item -LiteralPath $from -Destination $to }
            return $to
        }
        catch { if ($try -ge 20) { throw "the take is recorded, but could not be moved from $from" }; Start-Sleep -Milliseconds 500 }   # OBS is still closing it
    }
}
function Stop-Take {
    $take = Get-Take
    if (-not $take) { return 'refused: no take of mine is running (your own recordings are left alone)' }
    if (-not (Ask-Obs 'GetRecordStatus').outputActive) { Set-Take $null; return "the take $($take.name) had been stopped already: its file is in OBS's own folder" }
    $done = Ask-Obs 'StopRecord'
    for ($i = 0; $i -lt 60 -and (Ask-Obs 'GetRecordStatus').outputActive; $i++) { Start-Sleep -Milliseconds 250 }
    Set-Take $null
    if ($take.scene -and $take.scene -ne $Scene) { $null = Ask-Obs 'SetCurrentProgramScene' @{ sceneName = $take.scene } -MayFail }
    $to = Send-Clip $done.outputPath $take.name
    return "recorded $(Split-Path -Leaf $to) $([math]::Round((Get-Item -LiteralPath $to).Length / 1MB, 1)) MB"
}
function Test-Scene { return [bool](@((Ask-Obs 'GetSceneList').scenes) | Where-Object { $_.sceneName -eq $Scene }) }
function Invoke-Word([string]$word, [string]$name) {
    if ($word -in 'start', 'save' -and $name -notmatch '^[A-Za-z0-9][A-Za-z0-9-]{0,59}$') { return 'refused: a take needs a name of letters, digits and -' }
    switch ($word) {
        'status' {
            $v = Ask-Obs 'GetVersion'; $s = Ask-Obs 'GetStreamStatus'; $r = Ask-Obs 'GetRecordStatus'; $w = Ask-Obs 'GetVideoSettings'
            $b = Ask-Obs 'GetReplayBufferStatus' -MayFail
            $sp = Ask-Obs 'GetSpecialInputs'
            $on = @($sp.PSObject.Properties | Where-Object { $_.Value } | ForEach-Object { $m = Ask-Obs 'GetInputMute' @{ inputName = $_.Value } -MayFail; if ($m -and -not $m.inputMuted) { $_.Name } })
            $t = Get-Take
            return "OBS $($v.obsVersion); streaming $($s.outputActive); recording $($r.outputActive); replay buffer $([bool]($b -and $b.outputActive)); picture $($w.outputWidth)x$($w.outputHeight) at $([math]::Round($w.fpsNumerator / $w.fpsDenominator)) fps; takes scene $(Test-Scene); sound on: $($on -join ' '); take $(if ($t) { $t.name } else { 'none' })"
        }
        'setup' {
            $made = @()
            if (-not (Test-Scene)) { $null = Ask-Obs 'CreateScene' @{ sceneName = $Scene }; $made += 'scene' }
            $items = @((Ask-Obs 'GetSceneItemList' @{ sceneName = $Scene }).sceneItems)
            if (-not ($items | Where-Object { $_.sourceName -eq $GameInput })) {
                $window = "HELLDIVERS$([char]0x2122) 2:stingray_window:helldivers2.exe"
                $new = Ask-Obs 'CreateInput' @{ sceneName = $Scene; inputName = $GameInput; inputKind = 'game_capture'; sceneItemEnabled = $true
                    inputSettings = @{ capture_mode = 'window'; window = $window; priority = 2; capture_cursor = $false; capture_audio = $true } }
                $v = Ask-Obs 'GetVideoSettings'
                $null = Ask-Obs 'SetSceneItemTransform' @{ sceneName = $Scene; sceneItemId = $new.sceneItemId
                    sceneItemTransform = @{ positionX = 0; positionY = 0; boundsType = 'OBS_BOUNDS_SCALE_INNER'; boundsWidth = $v.baseWidth; boundsHeight = $v.baseHeight } }
                $made += 'game capture'
            }
            return $(if ($made) { "added: $($made -join ', ')" } else { 'it was all there already' })
        }
        'start' {
            if ((Ask-Obs 'GetStreamStatus').outputActive) { return 'refused: you are streaming' }
            if ((Ask-Obs 'GetRecordStatus').outputActive) { return 'refused: OBS is recording already' }
            if (-not (Test-Scene)) { return 'refused: the takes scene is missing (setup makes it)' }
            $before = (Ask-Obs 'GetCurrentProgramScene').currentProgramSceneName
            $null = Ask-Obs 'SetCurrentProgramScene' @{ sceneName = $Scene }
            Start-Sleep -Milliseconds 700   # the capture hooks the game, and a scene transition ends
            try { $null = Ask-Obs 'StartRecord' }
            catch { $null = Ask-Obs 'SetCurrentProgramScene' @{ sceneName = $before } -MayFail; throw }
            Set-Take @{ name = $name; scene = $before; started = [DateTime]::UtcNow.ToString('o') }
            for ($i = 0; $i -lt 20 -and -not (Ask-Obs 'GetRecordStatus').outputActive; $i++) { Start-Sleep -Milliseconds 200 }
            return "recording $name"
        }
        'stop' { return (Stop-Take) }
        'save' {
            $b = Ask-Obs 'GetReplayBufferStatus' -MayFail
            if (-not $b -or -not $b.outputActive) { return 'refused: the replay buffer is not running' }
            $old = (Ask-Obs 'GetLastReplayBufferReplay' -MayFail).savedReplayPath
            $null = Ask-Obs 'SaveReplayBuffer'
            for ($i = 0; $i -lt 40; $i++) {
                Start-Sleep -Milliseconds 250
                $now = (Ask-Obs 'GetLastReplayBufferReplay' -MayFail).savedReplayPath
                if ($now -and $now -ne $old) { return "saved $(Split-Path -Leaf (Send-Clip $now $name -Copy))" }
            }
            return 'refused: OBS did not write the replay in 10 seconds'
        }
        default { return "refused: $word is not status, setup, start, stop or save" }
    }
}

$done = [uint64]0
foreach ($f in $request, $reply) { if (Test-Path $f) { foreach ($l in Get-Content $f) { $n = [uint64]0; if ([uint64]::TryParse(($l -split '\s+')[0], [ref]$n) -and $n -gt $done) { $done = $n } } } }
try { Connect-Obs; Write-Host (Invoke-Word 'status' '') } catch { Write-Host $_.Exception.Message -ForegroundColor Yellow } finally { Disconnect-Obs }
Write-Host "OBS watcher: waiting for requests (last one: $done). Takes go to $Clips. Close this window to stop it."
while ($true) {
    Set-Content -Path $alive -Value (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') -Encoding ASCII
    $lines = @()
    try { if (Test-Path $request) { $lines = @(Get-Content $request) } } catch { $lines = @() }
    foreach ($l in $lines) {
        $parts = $l.Trim() -split '\s+'
        $n = [uint64]0
        if ($parts.Count -lt 2 -or -not [uint64]::TryParse($parts[0], [ref]$n) -or $n -le $done) { continue }
        $done = $n
        $code = 0
        try { Connect-Obs; $text = Invoke-Word $parts[1] "$($parts[2])"; if ($text -like 'refused*') { $code = 1 } }
        catch { $code = 2; $text = $_.Exception.Message }
        finally { Disconnect-Obs }
        Write-Host "$(Get-Date -Format 'HH:mm:ss') $($parts[1]) $($parts[2]): $text"
        Add-Content -Path $reply -Value "$n`t$code`t$($text -replace "[`t`r`n]", ' ')" -Encoding UTF8
    }
    $take = $null
    try { $take = Get-Take } catch { }
    if ($take -and ([DateTime]::UtcNow - ([DateTime]$take.started).ToUniversalTime()).TotalMinutes -gt 10) {
        try { Connect-Obs; Write-Host "stopped a take left running: $(Stop-Take)" } catch { Write-Host $_.Exception.Message } finally { Disconnect-Obs }
    }
    Start-Sleep -Milliseconds 300
}
