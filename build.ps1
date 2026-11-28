# Build each DLL against its installed NDK and stage a version-aware Windows package.
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot 'oidnDenoise'
foreach ($version in '15.1v10','16.0v7','17.0v2','17.1v2') {
    $series = $version.Split('v')[0]
    $oidn = if ($series -eq '17.1') { '2.5.1' } else { '2.2.2' }
    $sdk = Join-Path $PSScriptRoot "deps/oidn-$oidn.x64.windows"
    $build = Join-Path $PSScriptRoot "build/$version"
    if (!(Test-Path "$sdk/lib/OpenImageDenoise.lib")) { throw "Missing SDK: $sdk" }
    cmake -S "$PSScriptRoot" -B $build -G 'Visual Studio 17 2022' -A x64 '-UOpenImageDenoise_*' "-DNuke_ROOT=C:/Program Files/Nuke$version" "-DOIDN_ROOT=$sdk" -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed for $version" }
    cmake --build $build --config Release
    if ($LASTEXITCODE -ne 0) { throw "Build failed for $version" }
    $null = New-Item -ItemType Directory -Force "$out/$series", "$out/runtime/$oidn", "$out/runtime/$oidn/licenses"
    Copy-Item "$build/src/Release/oidnDenoise.dll" "$out/$series/"
    foreach ($dll in 'OpenImageDenoise.dll','OpenImageDenoise_core.dll','OpenImageDenoise_device_cpu.dll','OpenImageDenoise_device_cuda.dll','tbb12.dll','tbbbind*.dll') {
        Copy-Item "$sdk/bin/$dll" "$out/runtime/$oidn/"
    }
    Copy-Item "$sdk/doc/*.txt" "$out/runtime/$oidn/licenses/"
}
Copy-Item "$PSScriptRoot/LICENSE" "$out/LICENSE"
