"""흙 원본의 가장자리와 밝기를 따라 두둑을 빚는다. 원본 색과 알파는 그대로 둔다.

입력은 3줄 밭을 수직으로 본 RGBA PNG, 출력은 Z가 위인 cm 단위 OBJ다.
L_Farm의 포기 간격을 지키고 네 모서리가 초지에 자연스럽게 묻히게 한다.
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image
from scipy import ndimage
from scipy.spatial import Delaunay
from skimage.measure import find_contours
import trimesh


def sculpt(source, output):
    rgba = np.asarray(Image.open(source), dtype=float) / 255
    r, g, b, alpha = rgba.transpose(2, 0, 1)
    height, width = alpha.shape
    mask = ndimage.binary_fill_holes(alpha > .75)
    distance = ndimage.distance_transform_edt(np.pad(mask, 1))[1:-1, 1:-1]
    edge = max(find_contours(distance, 5), key=len)[::5, ::-1]
    rng = np.random.default_rng(408)
    # 띄엄띄엄 뿌린 내부 정점과 외곽 실루엣으로 불규칙한 삼각망을 만든다.
    xy = rng.uniform((0, 0), (width - 1, height - 1), (9600, 2))
    xy = xy[distance[xy[:, 1].astype(int), xy[:, 0].astype(int)] > 10]
    xy = np.vstack((xy, edge))
    tri = Delaunay(xy).simplices
    samples = xy[tri]
    keep = np.ones(len(tri), dtype=bool)
    for pt in [samples.mean(axis=1), *(.5 * (samples[:, i-1] + samples[:, i]) for i in range(3))]:
        keep &= distance[pt[:, 1].astype(int), pt[:, 0].astype(int)] > 2
    faces = tri[keep, ::-1]
    uv = xy / (width, height)
    uv[:, 1] = 1. - uv[:, 1]
    plane = (uv - .5) * (710., 706.)
    ridge = np.exp(-(np.abs((plane[:, 1] + 107.5) % 215. - 107.5) / 81.)**4)
    shade = ndimage.gaussian_filter(.35*r + .5*g + .15*b, sigma=4.)
    tone = ndimage.map_coordinates(shade, xy[:, ::-1].T, order=1)
    depth = ndimage.map_coordinates(distance, xy[:, ::-1].T, order=1)
    # 얕은 고랑과 흙 표면을 오갈 때 발목 위로 올라오지 않게 한다.
    crest = 3.7 + ridge * 4.7 + np.clip((tone - .48) * 11, -1.65, 2.5)
    z = -2. + (crest + 2.) * np.clip((depth - 5.) / 23., 0., 1.)
    vertices = np.column_stack((plane, z))
    mesh = trimesh.Trimesh(vertices=vertices, faces=faces, process=False)
    assert mesh.unique_faces().all() and mesh.nondegenerate_faces().all()
    assert (mesh.face_normals[:, 2] > 0).all()
    with Path(output).open("w", encoding="ascii") as dst:
        print("o SM_HearthLoam", "s 1", sep="\n", file=dst)
        for point, tex, normal in zip(vertices, uv, mesh.vertex_normals):
            for tag, values in (("v", point), ("vt", tex), ("vn", normal)):
                print(tag, *(f"{value:.7f}" for value in values), file=dst)
        for face in faces + 1:
            print("f", *(f"{i}/{i}/{i}" for i in face), file=dst)
    print(len(faces), vertices.min(axis=0), vertices.max(axis=0))


if __name__ == "__main__":
    sculpt(*sys.argv[1:])
