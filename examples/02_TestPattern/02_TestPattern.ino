/**
 * @file    02_TestPattern.ino
 * @brief   CH7035B 내장 테스트 패턴 순환 출력 예제
 *
 * 내장 테스트 패턴(흰색, 수직 램프, 수평 램프, 컬러바)을
 * 순서대로 전환하여 DVI 출력을 확인합니다.
 * 하드웨어 없이도 DVI 모니터 연결만으로 출력 동작을 검증할 수 있습니다.
 *
 * 테스트 패턴 순서 (각 3초):
 *   흰색 → 수직 램프 → 수평 램프 → 컬러바 → 반복
 *
 * 사용 해상도: 720p (1280x720 @60Hz)
 */

#include <Wire.h>
#include <CH7035B.h>

CH7035B dvi;

// 테스트 패턴 목록과 이름
struct PatternEntry {
    CH7035B_TestPattern pattern;
    const char         *name;
};

static const PatternEntry PATTERNS[] = {
    { CH7035B_TEST_WHITE,    "흰색 전체 화면" },
    { CH7035B_TEST_VRAMP,    "수직 그라데이션" },
    { CH7035B_TEST_HRAMP,    "수평 그라데이션" },
    { CH7035B_TEST_COLORBAR, "컬러바 (SMPTE)" },
};

static const uint8_t PATTERN_COUNT =
    sizeof(PATTERNS) / sizeof(PATTERNS[0]);

static uint8_t patternIndex = 0;  // 현재 패턴 인덱스

// --------------------------------------------------------------------------
void setup()
{
    Serial.begin(115200);
    while (!Serial) {}

    Serial.println(F("=== CH7035B 테스트 패턴 예제 ==="));

    // ---- 초기화 ----
    if (!dvi.begin()) {
        Serial.println(F("[오류] CH7035B 감지 실패"));
        while (true) delay(1000);
    }

    dvi.reset();
    dvi.wake();

    // 720p@60Hz 설정 (픽셀 클록 74.25 MHz)
    dvi.setPixelClock(74250, 27000);
    dvi.setInputTiming(CH7035B_1280x720);
    dvi.setInputFormat(CH7035B_FMT_RGB888, CH7035B_MULTI_NONE);
    dvi.setOutputTiming(CH7035B_1280x720);
    dvi.setSyncPolarity(true, true);  // 720p: H+, V+

    Serial.println(F("[완료] 초기화 완료 (1280x720)"));
    Serial.println(F("[안내] 3초마다 테스트 패턴이 변경됩니다."));
    Serial.println();

    // 첫 번째 패턴 표시
    showNextPattern();
}

void loop()
{
    delay(3000);          // 3초 대기
    showNextPattern();    // 다음 패턴으로 전환
}

// --------------------------------------------------------------------------
/** 다음 테스트 패턴으로 전환하는 함수 */
void showNextPattern()
{
    const PatternEntry &p = PATTERNS[patternIndex];

    Serial.print(F("[패턴 "));
    Serial.print(patternIndex + 1);
    Serial.print(F("/"));
    Serial.print(PATTERN_COUNT);
    Serial.print(F("] "));
    Serial.println(p.name);

    // 테스트 패턴 활성화 (내부 동기 사용)
    dvi.showTestPattern(p.pattern, false);

    // 다음 패턴 인덱스 (순환)
    patternIndex = (patternIndex + 1) % PATTERN_COUNT;
}
