# CH7035B Arduino 라이브러리

Chrontel CH7035B DVI 트랜스미터를 Arduino에서 I2C로 제어하는 라이브러리입니다.

---

## 개요

CH7035B는 Chrontel이 제조한 DVI 인코더 IC로, 병렬 RGB/YCbCr 영상 입력을 받아 DVI 신호로 출력합니다.  
온칩 SDRAM 프레임버퍼와 스케일러를 내장하여 해상도 변환, 이미지 회전/반전, 언더스캔 등 다양한 기능을 지원합니다.

| 항목 | 사양 |
|------|------|
| 최대 출력 해상도 | 1920×1080 (1080p) |
| 입력 인터페이스 | 8/12/16/18/24비트 병렬 (RGB, YCbCr) |
| 제어 인터페이스 | I2C (SPC/SPD, 주소 0x76) |
| 오디오 입력 | SPDIF, 2채널 I2S (최대 192kHz) |
| 패키지 | 88핀 QFN (10×10mm) |
| 데이터시트 | Rev1.13, 07/23/2013 |

---

## 디렉토리 구조

```
CH7035B/
├── library.properties
├── README.md
├── src/
│   ├── CH7035B.h       헤더 — 레지스터 정의, 열거형, 클래스 선언
│   └── CH7035B.cpp     구현 — I2C 통신, 모든 설정 함수
└── examples/
    ├── 01_BasicDVI/              기본 DVI 출력 (1080p60)
    ├── 02_TestPattern/           내장 테스트 패턴 순환
    └── 03_MultiResolution/       시리얼 명령으로 해상도 실시간 전환
```

---

## 설치

Arduino IDE 기준으로 아래 두 가지 방법 중 하나를 선택합니다.

**방법 1 — 직접 복사**  
`CH7035B` 폴더 전체를 Arduino `libraries/` 폴더에 복사합니다.
```
Windows : C:\Users\<사용자명>\Documents\Arduino\libraries\
macOS   : ~/Documents/Arduino/libraries/
Linux   : ~/Arduino/libraries/
```

**방법 2 — ZIP 가져오기**  
Arduino IDE → 스케치 → 라이브러리 포함 → .ZIP 라이브러리 추가

설치 후 IDE를 재시작하면 **파일 → 예제 → CH7035B** 메뉴에서 예제를 열 수 있습니다.

---

## 하드웨어 연결

### 필수 연결

| CH7035B 핀 | MCU 핀 | 비고 |
|------------|--------|------|
| SPC | SCL | 6.8kΩ 풀업 (to 3.3V) 필수 |
| SPD | SDA | 6.8kΩ 풀업 (to 3.3V) 필수 |
| RESETB | 3.3V | HIGH = 정상 동작 (LOW = 리셋) |
| VSWING | — | AGND 사이에 **1.2kΩ 1%** 저항 연결 (DVI 스윙 레벨 설정) |

### 선택 연결

| CH7035B 핀 | MCU 핀 | 비고 |
|------------|--------|------|
| HPD | GPIO (INPUT) | 47kΩ 풀다운 연결, DVI 모니터 연결 감지 |
| IRQ | GPIO (INPUT) | 인터럽트 출력, 필요 시 연결 |
| DDC_SC | I2C SCL | EDID 읽기용, 1.8kΩ 풀업 |
| DDC_SD | I2C SDA | EDID 읽기용, 1.8kΩ 풀업 |

### 전원

| 핀 | 전압 |
|----|------|
| DVDD | 1.8V |
| AVDD, VDDH, VDDMS, VDDMQ | 3.3V |
| AVDD_PLL | 1.8V |
| VDDIO | 1.2V ~ 3.3V (MCU IO 전압에 맞춤) |

---

## 빠른 시작

```cpp
#include <Wire.h>
#include <CH7035B.h>

CH7035B dvi;  // 기본 I2C 주소 0x76, Wire 사용

void setup() {
    // 1. 초기화 — Device ID(0x56) 확인
    if (!dvi.begin()) {
        // 감지 실패: 배선 확인
        while (true) {}
    }

    // 2. 소프트웨어 리셋
    dvi.reset();

    // 3. 전원 인가 및 SDRAM 초기화
    dvi.wake();

    // 4. 픽셀 클록 (1080p60 → 148.5 MHz, 크리스탈 27 MHz)
    dvi.setPixelClock(148500, 27000);

    // 5. 입력 타이밍 설정
    dvi.setInputTiming(CH7035B_1920x1080);

    // 6. 입력 포맷 (RGB888)
    dvi.setInputFormat(CH7035B_FMT_RGB888);

    // 7. 출력 타이밍 (DVI)
    dvi.setOutputTiming(CH7035B_1920x1080);

    // 8. 동기 극성 (1080p: H+, V+)
    dvi.setSyncPolarity(true, true);
}

void loop() {}
```

---

## API 레퍼런스

### 초기화

| 함수 | 설명 |
|------|------|
| `begin()` | I2C 초기화 및 Device ID 확인. 성공 시 `true` 반환 |
| `reset()` | 소프트웨어 리셋 (레지스터 + 데이터 경로) |
| `readDeviceID()` | Device ID 읽기 — 정상: `0x56` |
| `readVersionID()` | Revision ID 읽기 (하위 4비트) |

### 전원 관리

| 함수 | 설명 |
|------|------|
| `wake()` | 정상 동작 모드로 전환 (SDRAM 초기화 포함) |
| `powerDown(bool)` | 풀 파워다운 (FPD) |
| `dviPowerDown(bool)` | DVI 블록 파워다운 |
| `scalerPowerDown(bool)` | 스케일러 + SDRAM 파워다운 |
| `freezeOutput(bool)` | DVI 출력 이미지 동결 |
| `bypassScaler(bool)` | 스케일러 바이패스 |

### 입력 설정

| 함수 | 설명 |
|------|------|
| `setInputTiming(timing)` | 입력 영상 타이밍 설정 |
| `setInputFormat(fmt, multi)` | 입력 데이터 포맷 및 멀티플렉스 모드 |
| `setInputInterlaced(bool)` | 인터레이스 입력 모드 |
| `setMPUInterface(bool)` | 80/86 MPU 인터페이스 활성화 |

### 출력 설정

| 함수 | 설명 |
|------|------|
| `setOutputTiming(timing)` | DVI 출력 타이밍 설정 |
| `setSyncPolarity(hPos, vPos)` | 입력 동기 신호 극성 |
| `setPixelClock(pixKHz, crysKHz)` | 픽셀 클록 주파수 프로그래밍 |

### 이미지 조작

| 함수 | 설명 |
|------|------|
| `setRotation(rot)` | 이미지 회전 (0 / 90 / 180 / 270°) |
| `setHFlip(bool)` | 수평 반전 (좌우) |
| `setVFlip(bool)` | 수직 반전 (상하) |
| `setPosition(hPos, vPos)` | 출력 위치 오프셋 (픽셀 단위) |

### 오디오

| 함수 | 설명 |
|------|------|
| `setAudioMode(mode)` | SPDIF / I2S 선택 |
| `setI2SFormat(fmt)` | I2S 비트 폭 (16/18/20/24비트) |
| `setSPDIFMode(cmos)` | SPDIF 신호 모드 (CMOS / 차동) |
| `setI2SMSBInvert(bool)` | I2S MSB 반전 |

### 기타

| 함수 | 설명 |
|------|------|
| `setUnderscan(enable, hScale, vScale)` | 언더스캔 (화면 축소 여백) |
| `showTestPattern(pattern, extSync)` | 내장 테스트 패턴 표시 |
| `disableTestPattern()` | 테스트 패턴 비활성화 |
| `setIRQFormat(fmt)` | IRQ 핀 출력 형식 |

### 저수준 접근

| 함수 | 설명 |
|------|------|
| `writeReg(page, reg, val)` | 레지스터 직접 쓰기 |
| `readReg(page, reg)` | 레지스터 직접 읽기 |
| `modifyReg(page, reg, mask, val)` | 비트 마스크 단위 수정 (RMW) |
| `setPage(page)` | 페이지 전환 |

---

## 열거형

### CH7035B_InputFormat — 입력 데이터 포맷

| 값 | 설명 |
|----|------|
| `CH7035B_FMT_RGB888` | RGB 888 (24비트) |
| `CH7035B_FMT_RGB666` | RGB 666 (18비트) |
| `CH7035B_FMT_RGB565` | RGB 565 (16비트) |
| `CH7035B_FMT_RGB555` | RGB 555 (15비트) |
| `CH7035B_FMT_YCbCr422_8` | YCbCr 4:2:2 8비트 |
| `CH7035B_FMT_YCbCr422_10` | YCbCr 4:2:2 10비트 |
| `CH7035B_FMT_YCbCr444_8` | YCbCr 4:4:4 8비트 |

### CH7035B_Rotation — 회전 각도

| 값 | 설명 |
|----|------|
| `CH7035B_ROTATE_0` | 회전 없음 |
| `CH7035B_ROTATE_90` | 시계 방향 90° |
| `CH7035B_ROTATE_180` | 180° |
| `CH7035B_ROTATE_270` | 시계 방향 270° |

### CH7035B_TestPattern — 테스트 패턴

| 값 | 설명 |
|----|------|
| `CH7035B_TEST_WHITE` | 흰색 전체 화면 |
| `CH7035B_TEST_VRAMP` | 수직 그라데이션 |
| `CH7035B_TEST_HRAMP` | 수평 그라데이션 |
| `CH7035B_TEST_COLORBAR` | 컬러바 |
| `CH7035B_TEST_EXT` | 외부 입력 그대로 |

---

## 사전 정의 타이밍 상수

| 상수 | 해상도 | 픽셀 클록 | 동기 극성 |
|------|--------|-----------|-----------|
| `CH7035B_640x480` | 640×480 @60Hz | 25.175 MHz | H-, V- |
| `CH7035B_720x480` | 720×480 @60Hz | 27 MHz | H-, V- |
| `CH7035B_800x600` | 800×600 @60Hz | 40 MHz | H+, V+ |
| `CH7035B_1024x768` | 1024×768 @60Hz | 65 MHz | H-, V- |
| `CH7035B_1280x720` | 1280×720 @60Hz | 74.25 MHz | H+, V+ |
| `CH7035B_1920x1080` | 1920×1080 @60Hz | 148.5 MHz | H+, V+ |

커스텀 해상도는 `CH7035B_Timing` 구조체를 직접 작성합니다:

```cpp
CH7035B_Timing myTiming = {
    1366, 1792, 112, 64,   // hActive, hTotal, hSyncWidth, hSyncOffset
     768,  798,   6,  3,   // vActive, vTotal, vSyncWidth, vSyncOffset
    true, true, false      // hSyncPos, vSyncPos, embeddedSync
};
dvi.setInputTiming(myTiming);
dvi.setOutputTiming(myTiming);
```

---

## 레지스터 페이지 구조

CH7035B는 I2C 레지스터를 4개 페이지로 구분합니다.  
페이지 전환은 레지스터 `0x03`의 `PG[2:0]` 비트로 합니다.

| 페이지 | PG[2:0] | 주요 내용 |
|--------|---------|-----------|
| Page 1 | `0x00` | 전원 관리, 입출력 타이밍, 포맷, 오디오, 이미지 제어 |
| Page 2 | `0x01` | IO 모드, 동기 극성, 언더스캔, SPDIF 세부 |
| Page 3 | `0x03` | IRQ 제어 |
| Page 4 | `0x04` | Device ID, Version ID, 리셋 |

`writeReg()` / `readReg()` 함수가 페이지 전환을 자동으로 처리합니다.

---

## 예제

### 01_BasicDVI
1080p60 DVI 출력 기본 초기화 흐름을 단계별로 보여줍니다.

### 02_TestPattern
흰색 → 수직 램프 → 수평 램프 → 컬러바 순서로 3초마다 전환합니다.  
DVI 출력 및 모니터 연결 상태를 빠르게 확인할 때 유용합니다.

### 03_MultiResolution
시리얼 모니터(115200 baud)에서 명령을 입력하여 해상도·회전·반전 등을 실시간 변경합니다.

```
1~5 : 해상도 선택 (VGA / SVGA / XGA / 720p / 1080p)
r   : 회전 +90°
h   : 수평 반전 토글
v   : 수직 반전 토글
u   : 언더스캔 토글
f   : 출력 동결/해제
p   : 컬러바 테스트 패턴 토글
?   : 현재 상태 출력
```

---

## 의존성

- **Wire** 라이브러리 (Arduino 기본 내장)
- Arduino IDE 1.8 이상 또는 Arduino CLI

---

## 라이센스

MIT License — 자유롭게 사용, 수정, 배포 가능합니다.

---

## 참고 자료

- Chrontel CH7035B Full Datasheet Rev1.13 (201-1000-032, 07/23/2013)
- VESA Discrete Monitor Timings (DMT) Standard
- CEA-861 DTV Profile for Uncompressed High Speed Digital Interfaces
