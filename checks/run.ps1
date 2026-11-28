param(
    [ValidateSet('15.1v10','16.0v7','17.0v2','17.1v2')][string]$Version = '16.0v7',
    [string]$Case = 'beauty',
    [ValidateSet('default','cpu','cuda')][string]$Device = 'default'
)
$ErrorActionPreference = 'Stop'
$project = Split-Path $PSScriptRoot
$series = $Version.Split('v')[0]
$OidnVersion = if ($series -eq '17.1') { '2.5.1' } else { '2.2.2' }
$nuke = "C:\Program Files\Nuke$Version\Nuke$series.exe"
$plugin = "$project\oidnDenoise"
$runtime = "$project\oidnDenoise\runtime\$OidnVersion"
$start = [Diagnostics.ProcessStartInfo]::new()
$start.FileName = $nuke
$start.Arguments = '--safe -t "' + "$PSScriptRoot\render.py" + '"'
$start.UseShellExecute = $false
$start.CreateNoWindow = $true
$start.RedirectStandardOutput = $true
$start.RedirectStandardError = $true
$start.WorkingDirectory = $project
$start.EnvironmentVariables['NUKE_PATH'] = $plugin
$start.EnvironmentVariables['OIDN_TEST_RUNTIME'] = $runtime
$start.EnvironmentVariables['OIDN_CASE'] = $Case
$start.EnvironmentVariables['OIDN_TEST_DEVICE'] = $Device
$start.EnvironmentVariables['OIDN_VERBOSE'] = '2'
$process = [Diagnostics.Process]::Start($start)
$stdout = $process.StandardOutput.ReadToEndAsync()
$stderr = $process.StandardError.ReadToEndAsync()
$process.WaitForExit()
Write-Output $stdout.Result
Write-Output $stderr.Result
exit $process.ExitCode
