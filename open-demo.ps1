param([ValidateSet('15.1','16.0','17.0','17.1')][string]$Version = '17.1')
$builds = @{ '15.1' = '15.1v10'; '16.0' = '16.0v7'; '17.0' = '17.0v2'; '17.1' = '17.1v2' }
$start = [Diagnostics.ProcessStartInfo]::new()
$start.FileName = "C:\Program Files\Nuke$($builds[$Version])\Nuke$Version.exe"
$start.Arguments = '--safe "' + "$PSScriptRoot\checks\compare-cycles.nk" + '"'
$start.UseShellExecute = $false
$start.EnvironmentVariables['NUKE_PATH'] = "$PSScriptRoot\oidnDenoise"
$start.EnvironmentVariables['OIDN_DEMO_INIT'] = "$PSScriptRoot\oidnDenoise\init.py"
[void][Diagnostics.Process]::Start($start)
