"""원본 텍스처의 외곽과 결을 따라 흘러내린 그라탕의 입체 표면을 메시로 만든다.

입력은 투명한 배경의 위에서 본 그라탕 원본이다. 출력 OBJ는 반경 1m, 단위 cm다.
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image
from scipy import ndimage
from scipy.spatial import Delaunay
from skimage.measure import find_contours


def sculpt(source, output):
    rgba = np.asarray(Image.open(source), dtype=float) / 255
    r, g, b, alpha = rgba.transpose(2, 0, 1)
    h, w = alpha.shape
    mask = ndimage.binary_fill_holes(alpha > .76)
    distance = ndimage.distance_transform_edt(mask)
    # 사진의 밝기만 따라가지 않도록 구운 면과 파슬리, 치즈가 얇게 늘어나는 부분을 구분한다.
    toasted = (g < r * .67) & mask
    herbs = (g > r * 1.09) & mask
    crust = ndimage.gaussian_filter(toasted.astype(float), 16)
    garnish = ndimage.gaussian_filter(herbs.astype(float), 9)
    ridges = ndimage.gaussian_filter(g, 9) - ndimage.gaussian_filter(g, 37)
    rim = 1 - np.exp(-distance / 33.)
    height = rim * (4.8 + 5.6 * crust + 5 * garnish + 7 * ridges + .006 * distance)
    # 3D 경계의 곡률을 유지하고, 내부는 불규칙한 간격으로 테셀레이션한다.
    curves = [line[::7, ::-1] for line in find_contours(distance, 3.5) if len(line) > 60]
    rng = np.random.default_rng(146)
    xy = rng.uniform((0, 0), (w - 1, h - 1), (8500, 2))
    xy = xy[distance[xy[:, 1].astype(int), xy[:, 0].astype(int)] > 10]
    xy = np.vstack([xy, *curves])
    faces = Delaunay(xy).simplices
    tri = xy[faces]
    valid = np.ones(len(faces), dtype=bool)
    for p in (tri.mean(axis=1), *(tri[:, i] * .5 + tri[:, i-1] * .5 for i in range(3))):
        valid &= mask[p[:, 1].astype(int), p[:, 0].astype(int)]
    # UV의 세로축을 뒤집을 때도 면이 위를 향하도록 정점 순서를 맞춘다.
    faces = faces[valid][:, ::-1]
    z = ndimage.map_coordinates(height, xy[:, ::-1].T, order=1)
    uv = xy / [w, h]
    uv[:, 1] = 1 - uv[:, 1]
    xyz = np.column_stack([(uv - .5) * 201., z])
    with Path(output).open("w", encoding="ascii") as dst:
        print("o SM_GratinPool", "s 1", sep="\n", file=dst)
        for (x, y, elevation), (u, v) in zip(xyz, uv):
            print(f"v {x:.5f} {y:.5f} {elevation:.5f}\nvt {u:.6f} {v:.6f}", file=dst)
        for i, j, k in faces + 1:
            print(f"f {i}/{i} {j}/{j} {k}/{k}", file=dst)
    print(len(faces), xyz.min(axis=0), xyz.max(axis=0))


if __name__ == "__main__":
    sculpt(*sys.argv[1:])
