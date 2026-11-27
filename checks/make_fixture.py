from pathlib import Path

import numpy as np
from PIL import Image


out = Path(__file__).resolve().parent
rng = np.random.default_rng(14293)
y, x = np.mgrid[:96, :128]
disk = (x - 83) ** 2 + (y - 38) ** 2 < 25 ** 2
material = np.where(disk[..., None], [0.88, 0.39, 0.23],
                    np.where((x < 41)[..., None], [0.28, 0.65, 0.38], [0.28, 0.45, 0.73]))
clean = material * (0.4 + x / 300 + y / 550)[..., None]
alpha = np.broadcast_to((0.2 + x / 180)[..., None], x.shape + (1,))
noisy = clean * rng.gamma(8, 1 / 8, clean.shape)
normal = np.broadcast_to([0., 0., 1.], clean.shape)
for name, rgb in [('clean', clean), ('noisy', noisy), ('albedo', material), ('normal', normal)]:
    rgba = np.concatenate([rgb, alpha], axis=2)
    Image.fromarray(np.uint8(np.clip(rgba, 0, 1) * 255 + 0.5)).save(out / (name + '.png'))
