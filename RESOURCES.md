# 🗂️ 리소스 다운로드 가이드

## 📁 폴더 구조 (필수)

```
IslandRacing/
├── resources/
│   ├── models/
│   │   ├── car/
│   │   │   └── car.obj  (+  .mtl, 텍스처)
│   │   └── island/
│   │       └── island.obj  (+  .mtl, 텍스처)
│   └── textures/
│       └── skybox/
│           ├── right.jpg
│           ├── left.jpg
│           ├── top.jpg
│           ├── bottom.jpg
│           ├── front.jpg
│           └── back.jpg
└── include/
    ├── glad/glad.h + glad.c
    ├── stb_image.h
    └── glm/
```

---

## 🌅 1. Skybox (바다 + 하늘 큐브맵)

### 옵션 A – 무료 HDR/큐브맵 팩
| 사이트 | 링크 | 설명 |
|--------|------|------|
| **Poly Haven** | https://polyhaven.com/hdris | HDRI → 큐브맵 변환 필요 (cmgen 사용) |
| **LearnOpenGL 예제** | https://learnopengl.com/Advanced-OpenGL/Cubemaps | 강의 내 skybox 이미지 zip 다운로드 |
| **Humus** | https://www.humus.name/index.php?page=Textures | 다양한 야외/바다 큐브맵 무료 제공 |
| **OpenGameArt** | https://opengameart.org/content/sky-box-sunny-day | 맑은 하늘+바다 큐브맵 |

> **추천**: LearnOpenGL 사이트의 `skybox.zip` 을 먼저 사용해보세요.  
> 다운 후 `right.jpg ~ back.jpg` 6장을 `resources/textures/skybox/` 에 넣으면 됩니다.

### HDRI → 큐브맵 변환 도구
```bash
# cmgen (Google Filament 포함)
cmgen --format=png --size=1024 --ibl-samples=1 ocean.hdr
```

---

## 🚗 2. 자동차 모델 (car.obj)

| 사이트 | 링크 | 비고 |
|--------|------|------|
| **Sketchfab** | https://sketchfab.com/3d-models?q=car&features=downloadable&sort_by=-likeCount | 필터: Free + Downloadable |
| **Free3D** | https://free3d.com/3d-models/car | OBJ 포맷 직접 다운 가능 |
| **TurboSquid (Free)** | https://www.turbosquid.com/Search/3D-Models/free/car | 무료 필터 선택 |
| **CGTrader (Free)** | https://www.cgtrader.com/free-3d-models/car | 계정 필요 |

> **팁**: "low poly car OBJ" 로 검색하면 렌더링 성능에 유리한 모델을 찾을 수 있습니다.  
> 다운 받은 후 Blender에서 열어 → File > Export > Wavefront(.obj) 로 재export하면 Assimp 호환성이 올라갑니다.

---

## 🏝️ 3. 섬 지형 모델 (island.obj)

| 사이트 | 링크 | 비고 |
|--------|------|------|
| **Sketchfab** | https://sketchfab.com/3d-models?q=island&features=downloadable | "tropical island" 검색 |
| **OpenGameArt** | https://opengameart.org | "island" 검색 |
| **itch.io (Free Assets)** | https://itch.io/game-assets/free/tag-3d | 인디 게임 에셋 무료 팩 |
| **Kenney.nl** | https://kenney.nl/assets | 섬/자연 팩 무료 제공 |

> 지형이 없을 경우 **Blender** 에서 Landscape Add-on으로 빠르게 생성 후 OBJ export 가능합니다.

---

## 📦 4. C++ 라이브러리 설치

### Windows (vcpkg 권장)
```powershell
vcpkg install glfw3 glad assimp glm
```

### macOS (Homebrew)
```bash
brew install glfw assimp glm
# glad는 https://glad.dav1d.de 에서 생성
```

### Linux (apt)
```bash
sudo apt install libglfw3-dev libassimp-dev libglm-dev
# glad는 https://glad.dav1d.de 에서 생성
```

### glad 생성 설정
- 사이트: https://glad.dav1d.de
- Language: C/C++
- Specification: OpenGL
- API gl: Version 3.3
- Profile: Core
- ✅ Generate a loader 체크
- 다운로드 후 `glad.h`, `glad.c`를 `include/glad/` 에 배치

### stb_image (헤더 전용)
```bash
# 단일 파일 다운로드
curl -O https://raw.githubusercontent.com/nothings/stb/master/stb_image.h
```
`include/` 폴더에 배치 후, **한 개의 .cpp 파일에만** 다음을 추가:
```cpp
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
```

---

## ✅ 빠른 시작 체크리스트

- [ ] GLFW, Glad, GLM, Assimp 설치 완료
- [ ] stb_image.h 배치 완료
- [ ] car.obj + 텍스처를 `resources/models/car/` 에 배치
- [ ] island.obj + 텍스처를 `resources/models/island/` 에 배치
- [ ] 큐브맵 6장을 `resources/textures/skybox/` 에 배치
- [ ] CMake로 빌드: `cmake -B build && cmake --build build`
- [ ] 실행: `./build/IslandRacing`
