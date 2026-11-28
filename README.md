# Nuke oidnDenoise

This is a Nuke plugin for denoising images rendered with ray tracing using latest version of Intel's Open Image Denoise library.

Compared to [NukeCGDenoiser](https://github.com/mateuszwojt/NukeCGDenoiser.git), oidnDenoise provides more parameters and more accurate results.

<div style="display: flex;">
  <img src="images/usage_color_only.png" width="230" height="390" style="margin-right: 10px;" />
  <img src="images/usage_all.png" width="230" height="390" style="margin-right: 10px;" />
</div>

## Requirements

- CMake 3.10 or later
- Nuke 14.x/15.x/16.x
- [Intel's OpenImageDenoise 2.x](https://github.com/OpenImageDenoise/oidn)

This plugin should compile fine on Windows, Linux and MacOS. 

- This plugin was tested on Nuke 15.0v1 / MacOS Sonoma 14.5 (Apple M2) with Open Image Denoise v2.3.3.

- This plugin was tested on Nuke 15.0v1 / Windows 10 with Open Image Denoise v2.3.3.

- This plugin was tested on Nuke 15.2v4 / Ubuntu 22.04.5 LTS x86_64 with Open Image Denoise v2.3.3.


## Building

### MacOS

```
curl -OL https://github.com/RenderKit/oidn/releases/download/v2.3.3/oidn-2.3.3.arm64.macos.tar.gz

tar xvf oidn-2.3.3.arm64.macos.tar.gz

git clone https://github.com/twins-annning/NukeOIDNDenoise.git

cd NukeOIDNDenoise

mkdir build && cd build

cmake -DOIDN_ROOT=/path/to/oidn-2.3.3.arm64.macos ..

make && make install


Optionally,

// when MacOS is x86_64
// curl -OL https://github.com/RenderKit/oidn/releases/download/v2.3.3/oidn-2.3.3.x86_64.macos.tar.gz

// when set Nuke path manually
// cmake -DOIDN_ROOT=/path/to/oidn-2.3.3.arm64.macos -DCMAKE_PREFIX_PATH=/Applications/Nuke15.0v1/Nuke15.0v1.app/Contents/MacOS ..

```

### Windows

The Windows package supports CPU and NVIDIA CUDA. HDR is enabled by default.
The tested host and OIDN combinations are listed below.

| Nuke | Open Image Denoise |
| --- | --- |
| 15.1v10, 16.0v7, 17.0v2 | 2.2.2 |
| 17.1v2 | 2.5.1 |

Install Visual Studio 2022 with the x64 C++ tools, a Windows SDK and CMake.
Extract both [OIDN Windows x64 SDKs](https://github.com/RenderKit/oidn/releases)
under `deps/` as `oidn-2.2.2.x64.windows` and `oidn-2.5.1.x64.windows`.
Run `.\build.ps1` from PowerShell with the four Nuke installations under
`C:\Program Files`. The script stages a complete package in `oidnDenoise/`.
Copy the entire `oidnDenoise` folder into `%USERPROFILE%\.nuke\`.
Append the following line to `%USERPROFILE%\.nuke\init.py` (create the file if needed), then restart Nuke.

```python
nuke.pluginAddPath("./oidnDenoise")
```

To test a build in isolation, generate the small fixtures with
`python checks/make_fixture.py` (NumPy and Pillow), then run
`.\checks\run.ps1 -Version 17.1v2 -Device cuda`. Use `cpu` to test CPU rendering.
For the interactive Cycles comparison, generate its two EXRs once with Blender
5.2 using `blender --background --factory-startup --python checks/render_fixture.py`,
then run `.\open-demo.ps1 -Version 17.1`.

### Ubuntu

```
sudo apt install cmake
sudo apt install curl
sudo apt install build-essential
sudo apt install libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev

curl -OL https://github.com/RenderKit/oidn/releases/download/v2.3.3/oidn-2.3.3.x86_64.linux.tar.gz

tar xvf oidn-2.3.3.x86_64.linux.tar.gz

git clone https://github.com/twins-annning/NukeOIDNDenoise.git

cd NukeOIDNDenoise

mkdir build && cd build

cmake -DOIDN_ROOT=/path/to/oidn-2.3.3.x86_64.linux ..

make && make install


Optionally,

# if can not find Nuke
# add -DCMAKE_PREFIX_PATH=/path/to/your Nuke installation Path
# for example -DCMAKE_PREFIX_PATH=/path/to/Nuke15.2v4

# cmake -DOIDN_ROOT=/path/to/oidn-2.3.3.x86_64.linux -DCMAKE_PREFIX_PATH=/path/to/NukePATH ..

```


## Usage

### Parameters

[Parameters supported by the OIDN](https://github.com/RenderKit/oidn?tab=readme-ov-file#rt)


### Input

- color only

- color and albedo and normal


## Attribution

This project utilizes [NukeCGDenoiser](https://github.com/mateuszwojt/NukeCGDenoiser.git) by Mateusz Wojt, licensed under the MIT license.

Thank you for your great work. Just have referenced a lot of your code, was like standing on the shoulder of giants.













