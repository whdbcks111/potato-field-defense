---
name: pixelfx
description: PixelFX에서 픽셀 이펙트와 스프라이트 시트를 검색하고 색상과 움직임을 조정해 PNG와 JSON으로 내보낸다. PixelFX를 지정하거나 픽셀풍 타격·처치·획득·UI 연출을 요청할 때 사용한다.
---

# PixelFX 이펙트

[효과 목록](https://pixelfx.io/effects/)에서 종류와 반복 여부를 확인한다. 웹에서 색을 바꾸고 투명 PNG와 JSON을 받을 수 있다. 로컬 수정은 [Patch의 원본 스킬](https://github.com/patch-gg/pixelfx/blob/5294518ce7c72e48b6100a744596e0acf57f2826/skills/pixelfx/SKILL.md)과 아래 절차를 따른다.

- 타격의 섬광과 잔상은 시트 애니메이션으로, 터져 나오는 잎이나 감자 껍질 같은 입체 파편은 대상에 맞는 전용 메시로 만든다. 엔진 기본 도형으로 파편을 대체하지 않는다. 시트 프레임 수와 크기, 루프 여부, 재생 종료 후 제거까지 확인한다.

## 로컬에서 검색하고 확인하기

Node.js 18 이상을 사용한다. 이 PC에서는 PowerShell에서 다음처럼 실행한다. 캐시가 없으면 프로젝트 밖의 빈 경로에 [원본 저장소](https://github.com/patch-gg/pixelfx)를 복제해 아래 리비전을 사용한다. 기존 수정본은 덮어쓰지 않는다.

```powershell
Push-Location "$HOME/.codex/cache/pixelfx-5294518"
try {
    git rev-parse HEAD
    node tools/list.mjs "hit spark"
    node tools/render.mjs impacts/hit-spark --sheet
    node tools/check.mjs impacts/hit-spark
} finally {
    Pop-Location
}
```

- 검증한 리비전은 `5294518ce7c72e48b6100a744596e0acf57f2826`이다. 검색 결과의 정확한 ID를 사용한다. 검사가 0건이면 검색어와 ID를 다시 확인한다.
- `records/<분류>/<이름>/contact.png`에서 시작, 가장 강한 프레임, 잔상과 루프 경계를 눈으로 확인한다. `src/fx/<분류>/<이름>.js`의 옵션을 읽고 `--opts`에 JSON으로 팔레트, 발광, 방향 등을 지정한다. 새 효과가 필요하면 원본의 `docs`와 예제를 참고해 작업 사본에서 수정하고 다시 렌더링한다.
- 실제로 가져올 때는 같은 폴더의 시트 PNG와 JSON을 짝으로 사용하고 원본 URL, 리비전, 변경 사항과 [MIT 고지](LICENSE)를 남긴다. 다른 서비스의 유료 팩은 별도 조건을 확인한다.

## 감자밭에서 사용하기

기존 3D 연출과 함께 쓸 때는 쿼터뷰에서 타격점, 크기, 알파 경계와 툰 외곽선을 확인한다. 월드 효과에는 카메라를 향한 평면이나 Niagara를, HUD에는 UMG를 검토한다. JSON의 프레임 위치와 시간, 반복 여부를 보존한다. 단발 효과는 대상이 사라져도 끝까지 보여 주고 회수한다. 적용 요청이 있을 때만 프로젝트 에셋을 변경한다.
