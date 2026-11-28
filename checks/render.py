"""Run with Nuke -t. Load from this workspace and verify a rendered EXR."""
import json
import math
import os
import ctypes
import runpy
from pathlib import Path

import nuke


base = Path(__file__).resolve().parent
version = nuke.NUKE_VERSION_STRING
mode = os.environ.get("OIDN_CASE", "beauty")
device = os.environ.get("OIDN_TEST_DEVICE", "default")
cls = "oidnDenoise"
series = version.split("v")[0]
package = base.parent / "oidnDenoise"
plugin = package / series
name = f"{version}-{cls}-{mode}-{device}"
print("Loading", plugin / (cls + ".dll"), flush=True)
entry = package
assert Path(os.environ["NUKE_PATH"]).resolve() == entry.resolve()
assert all("Nuke_Workgroup" not in p for p in nuke.pluginPath())
runtime = Path(os.environ["OIDN_TEST_RUNTIME"])
print("NUKE_PATH", os.environ["NUKE_PATH"], flush=True)
runpy.run_path(str(entry / "init.py"))
nuke.load(cls)
print("Loaded", cls, flush=True)
node = nuke.createNode(cls, inpanel=False)
print("Created", cls, flush=True)


def read(path):
    reader = nuke.nodes.Read(file=path.as_posix())
    reader["raw"].setValue(True)
    return reader


cycles = mode.startswith("cycles")
noisy = read(base / ("cycles-4spp.exr" if cycles else "noisy.png"))
clean = read(base / ("cycles-512spp.exr" if cycles else "clean.png"))
if cycles:
    print("EXR passes", noisy.channels(), flush=True)

    def extract(source, pass_name, letters):
        channels = source.channels()
        layer = next(ch.rsplit(".", 1)[0] for ch in channels
                     if ch.rsplit(".", 1)[0].lower().endswith(pass_name))
        node = nuke.nodes.Shuffle2(inputs=[source])
        node["in1"].setValue(layer)
        mappings = [(0, layer + "." + ch, "rgba." + dst)
                    for ch, dst in zip(letters, ("red", "green", "blue", "alpha"))]
        assert all(mapping[1] in channels for mapping in mappings), mappings
        node["mappings"].setValue(mappings)
        node["label"].setValue(layer)
        for _, src, dst in mappings:
            assert abs(node.sample(dst, 182.5, 79.5) - source.sample(src, 182.5, 79.5)) < 1e-5
        return node

    source, target = noisy, clean
    noisy = extract(source, "combined", ("red", "green", "blue", "alpha"))
    clean = extract(target, "combined", ("red", "green", "blue", "alpha"))
    if mode != "cycles-beauty":
        guides = target if mode.startswith("cycles-refaux") else source
        node.setInput(1, extract(guides, "denoising_albedo", ("red", "green", "blue")))
        node.setInput(2, extract(guides, "denoising_normal", ("X", "Y", "Z")))
node.setInput(0, noisy)
reference_input = noisy
if mode == "crop":
    reference_input = nuke.nodes.Crop(inputs=[noisy], reformat=False, crop=True)
    reference_input["box"].fromScript("13 9 104 78")
    assert tuple(reference_input["box"].value()) == (13, 9, 104, 78)
    node.setInput(0, reference_input)
if mode.startswith("aux"):
    node.setInput(1, read(base / "albedo.png"))
    node.setInput(2, read(base / "normal.png"))
def control(label):
    return next(k for k in node.knobs().values() if label in (k.label(), k.name(), k.name().replace("_", " ")))

device_knob = control("Device Type")
assert list(device_knob.values()) == ["default", "cpu", "cuda"]
device_knob.setValue(device)
assert control("HDR").value()
if mode in ("aux-clean", "cycles-refaux-clean"):
    control("Clean Aux").setValue(True)
if mode == "lightmap":
    control("Filter Type").setValue("RTLightmap")
output = base / (name + ".exr")
writer = nuke.nodes.Write(inputs=[node], file=output.as_posix(), channels="rgba")
writer["file_type"].setValue("exr")
writer["channels"].setValue("rgba")
writer["raw"].setValue(True)
writer["datatype"].setValue("32 bit float")
nuke.execute(writer, 1, 1)
actual = read(output)
system = ctypes.WinDLL("kernel32", use_last_error=True)
system.GetModuleHandleW.argtypes = [ctypes.c_wchar_p]
system.GetModuleHandleW.restype = ctypes.c_void_p
system.GetModuleFileNameW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p, ctypes.c_uint32]
for module in (cls, "OpenImageDenoise", "OpenImageDenoise_core",
               "OpenImageDenoise_device_cpu", "OpenImageDenoise_device_cuda"):
    handle = system.GetModuleHandleW(module + ".dll")
    if handle:
        path = ctypes.create_unicode_buffer(32768)
        assert system.GetModuleFileNameW(handle, path, len(path))
        assert Path(path.value).resolve().parent == (plugin if module == cls else runtime).resolve()
        print("DLL", path.value, flush=True)
print("EXR channels", actual.channels(), "write mask", writer["channels"].value(),
      "alpha (source/node/EXR)", [n.sample("alpha", 43.5, 27.5) for n in (noisy, node, actual)], flush=True)
sum_input = sum_output = max_alpha_error = 0.
count = 0
width, height = (320, 192) if cycles else (128, 96)
assert (actual.width(), actual.height()) == (width, height)
step = 1 if cycles else 4
for y in range(0 if cycles else 1, height, step):
    for x in range(0 if cycles else 1, width, step):
        if mode == "crop" and not (13 <= x < 104 and 9 <= y < 78):
            continue
        for channel in ("red", "green", "blue"):
            args = channel, x + 0.5, y + 0.5
            ref = clean.sample(*args)
            sum_input += (noisy.sample(*args) - ref) ** 2
            sum_output += (actual.sample(*args) - ref) ** 2
            count += 1
        args = "alpha", x + 0.5, y + 0.5
        max_alpha_error = max(max_alpha_error, abs(actual.sample(*args) - noisy.sample(*args)))
metrics = dict(case=name, input_rmse=math.sqrt(sum_input / count),
               output_rmse=math.sqrt(sum_output / count), max_alpha_error=max_alpha_error,
               rgb_samples=count)
print("MEASURED", json.dumps(metrics), flush=True)
assert math.isfinite(sum_output) and sum_output < sum_input, metrics
assert max_alpha_error < 1e-5, metrics
