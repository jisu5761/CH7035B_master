/**
 * @file    03_MultiResolution.ino
 * @brief   CH7035B 다중 해상도 전환 예제
 *
 * 시리얼 명령으로 DVI 출력 해상도를 동적으로 전환합니다.
 * 이미지 회전, 반전, 언더스캔 기능도 테스트할 수 있습니다.
 *
 * 시리얼 명령 (115200 baud):
 *   '1' → 640×480  @60Hz (VGA)
 *   '2' → 800×600  @60Hz (SVGA)
 *   '3' → 1024×768 @60Hz (XGA)
 *   '4' → 1280×720 @60Hz (720p)
 *   '5' → 1920×1080@60Hz (1080p)
 *   'r' → 회전 +90° (0→90→180→270→0)
 *   'h' → 수평 반전 토글
 *   'v' → 수직 반전 토글
 *   'u' → 언더스캔 토글 (5% 축소)
 *   'f' → 출력 동결/해제 (GCKOFF)
 *   'p' → 컬러바 테스트 패턴 토글
 *   '?' → 현재 설정 출력
 */

#include <Wire.h>
#include <CH7035B.h>

CH7035B dvi;

// --------------------------------------------------------------------------
// 해상도 목록
// --------------------------------------------------------------------------
struct ResEntry {
    const CH7035B_Timing *timing;  // 타이밍 구조체 포인터
    uint32_t pixelClockKHz;        // 픽셀 클록 [kHz]
    const char *label;             // 이름
};

static const ResEntry RES_LIST[] = {
    { &CH7035B_640x480,   25175,  "640x480  @60Hz (VGA)"  },
    { &CH7035B_800x600,   40000,  "800x600  @60Hz (SVGA)" },
    { &CH7035B_1024x768,  65000,  "1024x768 @60Hz (XGA)"  },
    { &CH7035B_1280x720,  74250,  "1280x720 @60Hz (720p)" },
    { &CH7035B_1920x1080, 148500, "1920x1080@60Hz (1080p)"},
};

// --------------------------------------------------------------------------
// 현재 상태 변수
// --------------------------------------------------------------------------
static uint8_t  currentRes     = 3;     // 기본: 720p (인덱스 3)
static uint8_t  rotation       = 0;     // 회전: 0/1/2/3
static bool     hFlip          = false; // 수평 반전
static bool     vFlip          = false; // 수직 반전
static bool     underscan      = false; // 언더스캔
static bool     frozen         = false; // 출력 동결
static bool     testPatternOn  = false; // 테스트 패턴 활성

// --------------------------------------------------------------------------
void setup()
{
    Serial.begin(115200);
    while (!Serial) {}

    Serial.println(F("=== CH7035B 다중 해상도 전환 예제 ==="));

    // ---- 초기화 ----
    if (!dvi.begin()) {
        Serial.println(F("[오류] CH7035B 감지 실패. 배선을 확인하세요."));
        while (true) delay(1000);
    }

    Serial.print(F("[확인] Device ID: 0x"));
    Serial.println(dvi.readDeviceID(), HEX);

    dvi.reset();
    dvi.wake();

    // 기본 해상도로 시작
    applyResolution(currentRes);

    printHelp();
    printStatus();
}

void loop()
{
    if (!Serial.available()) return;

    char cmd = Serial.read();

    switch (cmd) {
        // ---- 해상도 선택 ----
        case '1': applyResolution(0); break;
        case '2': applyResolution(1); break;
        case '3': applyResolution(2); break;
        case '4': applyResolution(3); break;
        case '5': applyResolution(4); break;

        // ---- 회전 +90° ----
        case 'r':
        case 'R':
            rotation = (rotation + 1) % 4;
            dvi.setRotation((CH7035B_Rotation)rotation);
            Serial.print(F("[회전] "));
            Serial.print(rotation * 90);
            Serial.println(F("°"));
            break;

        // ---- 수평 반전 토글 ----
        case 'h':
        case 'H':
            hFlip = !hFlip;
            dvi.setHFlip(hFlip);
            Serial.print(F("[수평 반전] "));
            Serial.println(hFlip ? F("ON") : F("OFF"));
            break;

        // ---- 수직 반전 토글 ----
        case 'v':
        case 'V':
            vFlip = !vFlip;
            dvi.setVFlip(vFlip);
            Serial.print(F("[수직 반전] "));
            Serial.println(vFlip ? F("ON") : F("OFF"));
            break;

        // ---- 언더스캔 토글 (약 5% 축소) ----
        case 'u':
        case 'U':
            underscan = !underscan;
            if (underscan) {
                // 현재 해상도의 5% 축소: hScale = hActive * 0.95 등
                // 여기서는 간단히 고정값 사용
                dvi.setUnderscan(true, 912, 684);  // 예: 1024×768 기준
            } else {
                dvi.setUnderscan(false);
            }
            Serial.print(F("[언더스캔] "));
            Serial.println(underscan ? F("ON") : F("OFF"));
            break;

        // ---- 출력 동결 토글 ----
        case 'f':
        case 'F':
            frozen = !frozen;
            dvi.freezeOutput(frozen);
            Serial.print(F("[출력 동결] "));
            Serial.println(frozen ? F("ON (현재 프레임 유지)") : F("OFF (정상 출력)"));
            break;

        // ---- 테스트 패턴 토글 ----
        case 'p':
        case 'P':
            testPatternOn = !testPatternOn;
            if (testPatternOn) {
                dvi.showTestPattern(CH7035B_TEST_COLORBAR);
                Serial.println(F("[테스트 패턴] 컬러바 ON"));
            } else {
                dvi.disableTestPattern();
                Serial.println(F("[테스트 패턴] OFF (정상 영상)"));
            }
            break;

        // ---- 현재 상태 출력 ----
        case '?':
            printStatus();
            break;

        // ---- 도움말 ----
        case '\n':
        case '\r':
            // 무시 (줄바꿈)
            break;

        default:
            Serial.print(F("[알 수 없는 명령] '"));
            Serial.print(cmd);
            Serial.println(F("' — '?'를 입력하면 도움말이 표시됩니다."));
            break;
    }
}

// --------------------------------------------------------------------------
/** 해상도 적용 함수 */
void applyResolution(uint8_t index)
{
    if (index >= sizeof(RES_LIST) / sizeof(RES_LIST[0])) return;

    currentRes = index;
    const ResEntry &r = RES_LIST[index];

    Serial.print(F("[해상도] "));
    Serial.println(r.label);

    // 픽셀 클록 설정
    dvi.setPixelClock(r.pixelClockKHz, 27000);

    // 입력/출력 타이밍 동일하게 설정 (스케일러 1:1 통과)
    dvi.setInputTiming(*r.timing);
    dvi.setInputFormat(CH7035B_FMT_RGB888, CH7035B_MULTI_NONE);
    dvi.setOutputTiming(*r.timing);

    // 동기 극성 적용
    dvi.setSyncPolarity(r.timing->hSyncPos, r.timing->vSyncPos);

    // 기존 회전/반전 재적용
    dvi.setRotation((CH7035B_Rotation)rotation);
    dvi.setHFlip(hFlip);
    dvi.setVFlip(vFlip);
}

/** 현재 설정 상태 출력 */
void printStatus()
{
    const ResEntry &r = RES_LIST[currentRes];
    Serial.println(F("---------- 현재 상태 ----------"));
    Serial.print(F("  해상도   : ")); Serial.println(r.label);
    Serial.print(F("  회전     : ")); Serial.print(rotation * 90); Serial.println(F("°"));
    Serial.print(F("  수평반전 : ")); Serial.println(hFlip      ? F("ON") : F("OFF"));
    Serial.print(F("  수직반전 : ")); Serial.println(vFlip      ? F("ON") : F("OFF"));
    Serial.print(F("  언더스캔 : ")); Serial.println(underscan  ? F("ON") : F("OFF"));
    Serial.print(F("  출력동결 : ")); Serial.println(frozen     ? F("ON") : F("OFF"));
    Serial.print(F("  테스트패턴: ")); Serial.println(testPatternOn ? F("ON") : F("OFF"));
    Serial.println(F("--------------------------------"));
}

/** 도움말 출력 */
void printHelp()
{
    Serial.println(F("---------- 명령어 ----------"));
    Serial.println(F("  1~5 : 해상도 선택"));
    Serial.println(F("  r   : 회전 +90°"));
    Serial.println(F("  h   : 수평 반전 토글"));
    Serial.println(F("  v   : 수직 반전 토글"));
    Serial.println(F("  u   : 언더스캔 토글"));
    Serial.println(F("  f   : 출력 동결/해제"));
    Serial.println(F("  p   : 컬러바 테스트 패턴"));
    Serial.println(F("  ?   : 현재 상태 출력"));
    Serial.println(F("-----------------------------"));
}
