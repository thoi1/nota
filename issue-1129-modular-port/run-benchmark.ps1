param([Parameter(Mandatory)][string]$Folder)
$ErrorActionPreference='Stop'
$csv=Join-Path $Folder 'results.csv'
$wav=Join-Path $Folder 'reference.wav'
$scenarios=@(
 ,@('idle')
 ,@('audio','8','offline',$wav)
 ,@('audio','32','offline',$wav)
 ,@('mapped','8','offline',$wav)
 ,@('mapped','8','rt',$wav)
)
$hostInfo=Get-CimInstance Win32_Processor | Select-Object -First 1
$os=Get-CimInstance Win32_OperatingSystem
@(
 "os: $($os.Caption) ($($os.Version))"
 "cpu: $($hostInfo.Name), $($hostInfo.NumberOfLogicalProcessors) threads"
 'runs: 3 interleaved per build and scenario'
 'build: before=7dd50e9 (develop)'
 'build: after=1045cbe (interactive tempo mapping)'
 'mapped scenario: 8 RePitch warped audio tracks at the same tempo map. Baseline manually edits tempo points and stretches audio. Feature build commits a 250 ms beat-8 remap and preserves original playback.'
) | Set-Content -LiteralPath (Join-Path $Folder 'machine.txt') -Encoding utf8
'label,run,scenario,tracks,mode,block,cpu_ms_per_s,wall_ms_per_s,cpu_pct,misses' | Set-Content -LiteralPath $csv -Encoding ascii
for ($i=1; $i -le 3; $i++) {
  $order = if ($i -eq 2) {@('after','before')} else {@('before','after')}
  foreach ($scenarioArgs in $scenarios) {
    foreach ($label in $order) {
      $runner=Join-Path $Folder "$label/engine-bench.exe"
      $output=& $runner @scenarioArgs
      if ($LASTEXITCODE -ne 0 -or !$output) { throw "Benchmark failed: $label $scenarioArgs (exit $LASTEXITCODE)" }
      $row=$output | Select-Object -Last 1
      "$label,$i,$row" | Add-Content -LiteralPath $csv -Encoding ascii
      Write-Output "$label,$i,$row"
    }
  }
}
