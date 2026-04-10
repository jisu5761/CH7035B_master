/**
 * @file    CH7035B.cpp
 * @brief   Chrontel CH7035B DVI 트랜스미터 Arduino 라이브러리 구현
 *
 * 데이터시트: Chrontel CH7035B Full Datasheet Rev1.13 (07/23/2013)
 */

#include "CH7035B.h"

// ==========================================================================
// 사전 정의 영상 타이밍 상수
// 출처: VESA/CEA-861 표준 타이밍
// ==========================================================================

/** VGA 640×480 @60Hz — 픽셀 클록 25.175 MHz */
const CH7035B_Timing CH7035B_640x480 = {
    /*hActive*/  640,  /*hTotal*/ 800,  /*hSyncWidth*/ 96,  /*hSyncOffset*/ 16,
    /*vActive*/  480,  /*vTotal*/ 525,  /*vSyncWidth*/  2,  /*vSyncOffset*/ 10,
    /*hSyncPos*/ false, /*vSyncPos*/ false, /*embeddedSync*/ false
};

/** 480p 720×480 @60Hz — 픽셀 클록 27 MHz */
const CH7035B_Timing CH7035B_720x480 = {
    720,  858,  62,  16,
    480,  525,   6,   9,
    false, false, false
};

/** SVGA 800×600 @60Hz — 픽셀 클록 40 MHz */
const CH7035B_Timing CH7035B_800x600 = {
    800,  1056, 128,  40,
    600,   628,   4,   1,
    true, true, false   // H+, V+ 양극
};

/** XGA 1024×768 @60Hz — 픽셀 클록 65 MHz */
const CH7035B_Timing CH7035B_1024x768 = {
    1024, 1344, 136,  24,
     768,  806,   6,   3,
    false, false, false  // H-, V- 음극
};

/** 720p 1280×720 @60Hz — 픽셀 클록 74.25 MHz */
const CH7035B_Timing CH7035B_1280x720 = {
    1280, 1650,  40, 110,
     720,  750,   5,   5,
    true, true, false   // H+, V+ 양극
};

/** 1080p 1920×1080 @60Hz — 픽셀 클록 148.5 MHz */
const CH7035B_Timing CH7035B_1920x1080 = {
    1920, 2200,  44,  88,
    1080, 1125,   5,   4,
    true, true, false   // H+, V+ 양극
};

// ==========================================================================
// 생성자
// ==========================================================================
CH7035B::CH7035B(uint8_t addr, TwoWire &wire)
    : _wire(wire), _addr(addr), _currentPage(0xFF)
{
    // _currentPage를 0xFF로 초기화하여 첫 번째 setPage() 호출 시 반드시 전송되게 함
}

// ==========================================================================
// begin() — I2C 초기화 및 Device ID 검증
// ==========================================================================
bool CH7035B::begin()
{
    _wire.begin();

    // Device ID 확인 (CH7035B: 0x56)
    uint8_t id = readDeviceID();
    return (id == 0x56);
}

// ==========================================================================
// reset() — 소프트웨어 리셋
// Page 4, 레지스터 0x52: RESETIB=0, RESETDB=0 → 리셋 → 해제
// ==========================================================================
void CH7035B::reset()
{
    // 두 비트 모두 0으로 설정 → 레지스터 + 데이터 경로 동시 리셋
    writeReg(CH7035B_PAGE4, CH7035B_P4_RESET, 0x00);
    delay(10);

    // 리셋 해제: RESETIB=1, RESETDB=1
    writeReg(CH7035B_PAGE4, CH7035B_P4_RESET, CH7035B_RESETIB | CH7035B_RESETDB);
    delay(50);  // 내부 초기화 완료 대기
}

// ==========================================================================
// readDeviceID() — Page 4, 0x50
// ==========================================================================
uint8_t CH7035B::readDeviceID()
{
    return readReg(CH7035B_PAGE4, CH7035B_P4_DID);
}

// ==========================================================================
// readVersionID() — Page 4, 0x51, VID[3:0]
// ==========================================================================
uint8_t CH7035B::readVersionID()
{
    return readReg(CH7035B_PAGE4, CH7035B_P4_VID) & 0x0F;
}

// ==========================================================================
// 전원 관리
// ==========================================================================

void CH7035B::powerDown(bool enable)
{
    // Page1, 0x04, bit5: FPD — 전체 파워다운
    modifyReg(CH7035B_PAGE1, CH7035B_P1_POWER1,
              CH7035B_FPD, enable ? CH7035B_FPD : 0);
}

void CH7035B::dviPowerDown(bool enable)
{
    // Page1, 0x09, bit0: DVI_PD
    modifyReg(CH7035B_PAGE1, CH7035B_P1_POWER3,
              CH7035B_DVI_PD, enable ? CH7035B_DVI_PD : 0);
}

void CH7035B::scalerPowerDown(bool enable)
{
    // Page1, 0x09, bit4: SCLPD (스케일러 + SDRAM 동시 파워다운)
    modifyReg(CH7035B_PAGE1, CH7035B_P1_POWER3,
              CH7035B_SCLPD, enable ? CH7035B_SCLPD : 0);
}

void CH7035B::freezeOutput(bool enable)
{
    // Page1, 0x09, bit6: GCKOFF — 현재 프레임 유지
    modifyReg(CH7035B_PAGE1, CH7035B_P1_POWER3,
              CH7035B_GCKOFF, enable ? CH7035B_GCKOFF : 0);
}

void CH7035B::bypassScaler(bool enable)
{
    // Page1, 0x09, bit5: TV_BP — 스케일러 우회
    modifyReg(CH7035B_PAGE1, CH7035B_P1_POWER3,
              CH7035B_TV_BP, enable ? CH7035B_TV_BP : 0);

    // 데이터시트 주의사항: 스케일러 바이패스 시 DIV4_PD=1 필요
    modifyReg(CH7035B_PAGE4, CH7035B_P4_UCLK,
              (1 << 1), enable ? (1 << 1) : 0);
}

void CH7035B::wake()
{
    // 1단계: 풀 파워다운 해제
    writeReg(CH7035B_PAGE1, CH7035B_P1_POWER1, 0x00);

    // 2단계: DVI PD, SCLPD, SDPD 모두 해제 (정상 동작)
    writeReg(CH7035B_PAGE1, CH7035B_P1_POWER3, 0x00);

    // 3단계: SDRAM 초기화 시작 (MEMINIT=1, STOP=0, MCU_PD=0)
    writeReg(CH7035B_PAGE1, CH7035B_P1_POWER4, CH7035B_MEMINIT);
    delay(20);  // SDRAM 초기화 완료 대기

    // 4단계: MEMINIT 해제 (초기화 완료 신호)
    modifyReg(CH7035B_PAGE1, CH7035B_P1_POWER4, CH7035B_MEMINIT, 0);
}

// ==========================================================================
// 입력 타이밍 설정
// ==========================================================================
void CH7035B::setInputTiming(const CH7035B_Timing &t)
{
    setPage(CH7035B_PAGE1);
    _writeInputTiming(t);
}

void CH7035B::_writeInputTiming(const CH7035B_Timing &t)
{
    // ---- 수평 타이밍 ------------------------------------------------
    //
    // HAI[10:0] : 입력 수평 유효 픽셀
    //   HAI[10:8] → R0Bh bits[2:0]
    //   HAI[7:0]  → R0Ch
    //
    // HTI[11:0] : 입력 수평 전체 픽셀
    //   HTI[11:8] → R0Bh bits[6:3]
    //   HTI[7:0]  → R0Dh

    uint8_t mpuen = _read(CH7035B_P1_ITIME1) & 0x80;  // MPUEN 비트 보존
    uint8_t r0B   = mpuen
                  | (((t.hTotal  >> 8) & 0x0F) << 3)  // HTI[11:8] → bits[6:3]
                  | ((t.hActive  >> 8) & 0x07);        // HAI[10:8] → bits[2:0]
    _write(CH7035B_P1_ITIME1, r0B);
    _write(CH7035B_P1_ITIME2, (uint8_t)(t.hActive & 0xFF));  // HAI[7:0]
    _write(CH7035B_P1_ITIME3, (uint8_t)(t.hTotal  & 0xFF));  // HTI[7:0]

    // HOI[10:0] : 입력 수평 동기 오프셋 (프론트 포치)
    // HWI[10:0] : 입력 수평 동기 폭
    //   DES      → R0Eh bit6
    //   HWI[10:8]→ R0Eh bits[5:3]
    //   HOI[10:8]→ R0Eh bits[2:0]
    //   HOI[7:0] → R0Fh
    //   HWI[7:0] → R10h
    uint8_t r0E = (t.embeddedSync ? (1 << 6) : 0)
                | (((t.hSyncWidth  >> 8) & 0x07) << 3)  // HWI[10:8]
                | ((t.hSyncOffset  >> 8) & 0x07);        // HOI[10:8]
    _write(CH7035B_P1_ITIME4, r0E);
    _write(CH7035B_P1_ITIME5, (uint8_t)(t.hSyncOffset & 0xFF));  // HOI[7:0]
    _write(CH7035B_P1_ITIME6, (uint8_t)(t.hSyncWidth  & 0xFF));  // HWI[7:0]

    // ---- 수직 타이밍 ------------------------------------------------
    //
    // VAI[10:0] : 입력 수직 유효 라인
    //   VAI[10:8] → R11h bits[2:0]
    //   VAI[7:0]  → R12h
    //
    // VTI[10:0] : 입력 수직 전체 라인
    //   VTI[10:8] → R11h bits[5:3]
    //   VTI[7:0]  → R13h

    uint8_t italign = _read(CH7035B_P1_ITIME7) & 0x80;  // ITALIGN 비트 보존
    uint8_t r11     = italign
                    | (((t.vTotal  >> 8) & 0x07) << 3)  // VTI[10:8]
                    | ((t.vActive  >> 8) & 0x07);        // VAI[10:8]
    _write(CH7035B_P1_ITIME7, r11);
    _write(CH7035B_P1_ITIME8, (uint8_t)(t.vActive & 0xFF));  // VAI[7:0]
    _write(CH7035B_P1_ITIME9, (uint8_t)(t.vTotal  & 0xFF));  // VTI[7:0]

    // VOI[10:0] : 입력 수직 동기 오프셋
    // VWI[10:0] : 입력 수직 동기 폭
    //   VWI[10:8] → R14h bits[5:3]
    //   VOI[10:8] → R14h bits[2:0]
    //   VOI[7:0]  → R15h
    //   VWI[7:0]  → R16h
    uint8_t swp = _read(CH7035B_P1_ITIME10) & 0xC0;  // SWP_PAPB, SWP_YC 보존
    uint8_t r14 = swp
                | (((t.vSyncWidth  >> 8) & 0x07) << 3)  // VWI[10:8]
                | ((t.vSyncOffset  >> 8) & 0x07);        // VOI[10:8]
    _write(CH7035B_P1_ITIME10, r14);
    _write(CH7035B_P1_VOI_LO, (uint8_t)(t.vSyncOffset & 0xFF));  // VOI[7:0]
    _write(CH7035B_P1_VWI_LO, (uint8_t)(t.vSyncWidth  & 0xFF));  // VWI[7:0]
}

// ==========================================================================
// 입력 데이터 포맷 설정
// ==========================================================================
void CH7035B::setInputFormat(CH7035B_InputFormat fmt, CH7035B_MultiMode multi)
{
    setPage(CH7035B_PAGE1);

    // MULTI[1:0]: 멀티플렉스 모드 → R17h bits[1:0]
    _modify(CH7035B_P1_IFMT1, 0x03, (uint8_t)multi & 0x03);

    // IDF[3:0]: 입력 데이터 포맷
    //   IDF[0]   → R18h bit4
    //   IDF[3:1] → R19h bits[7:5]
    _modify(CH7035B_P1_IFMT2, (1 << 4),
            ((fmt & 0x01) ? (1 << 4) : 0));
    _modify(CH7035B_P1_IFMT3, (0x07 << 5),
            ((uint8_t)(fmt >> 1) & 0x07) << 5);
}

// ==========================================================================
// 인터레이스 입력 모드
// ==========================================================================
void CH7035B::setInputInterlaced(bool interlaced)
{
    setPage(CH7035B_PAGE1);
    // INTLACE → R18h bit7
    _modify(CH7035B_P1_IFMT2, (1 << 7), interlaced ? (1 << 7) : 0);
}

// ==========================================================================
// MPU 인터페이스 활성화
// ==========================================================================
void CH7035B::setMPUInterface(bool enable)
{
    setPage(CH7035B_PAGE1);
    // MPUEN → R0Bh bit7
    _modify(CH7035B_P1_ITIME1, (1 << 7), enable ? (1 << 7) : 0);
}

// ==========================================================================
// 출력 타이밍 설정
// ==========================================================================
void CH7035B::setOutputTiming(const CH7035B_Timing &t)
{
    setPage(CH7035B_PAGE1);
    _writeOutputTiming(t);
}

void CH7035B::_writeOutputTiming(const CH7035B_Timing &t)
{
    // ---- 수평 출력 타이밍 -------------------------------------------
    //
    // HAO[10:0] : 출력 수평 유효 픽셀
    //   HAO[10:8] → R20h bits[5:3]
    //   HAO[7:0]  → R21h
    //
    // HTO[10:0] : 출력 수평 전체 픽셀
    //   HTO[10:8] → R20h bits[2:0]
    //   HTO[7:0]  → R25h

    uint8_t r20 = (((t.hActive >> 8) & 0x07) << 3)  // HAO[10:8]
                | ((t.hTotal  >> 8) & 0x07);          // HTO[10:8]
    _write(CH7035B_P1_OTIME_HH, r20);
    _write(CH7035B_P1_HAO_LO,   (uint8_t)(t.hActive & 0xFF));
    _write(CH7035B_P1_HTO_LO,   (uint8_t)(t.hTotal  & 0xFF));

    // ---- 수직 출력 타이밍 -------------------------------------------
    //
    // VAO[10:0] : 출력 수직 유효 라인
    //   VAO[10:8] → R26h bits[5:3]
    //   VAO[7:0]  → R27h
    //
    // VTO[10:0] : 출력 수직 전체 라인
    //   VTO[10:8] → R26h bits[2:0]
    //   VTO[7:0]  → R2Dh (SDRAM 설정 레지스터와 공유 — 하위 바이트만 사용)

    uint8_t r26 = (((t.vActive >> 8) & 0x07) << 3)  // VAO[10:8]
                | ((t.vTotal  >> 8) & 0x07);          // VTO[10:8]
    _write(CH7035B_P1_OTIME_VH, r26);
    _write(CH7035B_P1_VAO_LO,   (uint8_t)(t.vActive & 0xFF));
    // VTO[7:0]: 0x2D 레지스터 하위 바이트 — 상위 비트(ROTATE 등) 보존
    _modify(CH7035B_P1_VTO_LO, 0xFF, (uint8_t)(t.vTotal & 0xFF));

    // ---- DVI 출력 수평 동기 타이밍 ---------------------------------
    //
    // HOO[10:0] : 출력 수평 동기 오프셋
    // HWO[10:0] : 출력 수평 동기 폭
    //   HWO[10:8] → R54h bits[5:3]
    //   HOO[10:8] → R54h bits[2:0]
    //   HOO[7:0]  → R55h
    //   HWO[7:0]  → R56h

    uint8_t r54 = (((t.hSyncWidth  >> 8) & 0x07) << 3)
                | ((t.hSyncOffset  >> 8) & 0x07);
    _write(CH7035B_P1_OTIME1, r54);
    _write(CH7035B_P1_OTIME2, (uint8_t)(t.hSyncOffset & 0xFF));
    _write(CH7035B_P1_OTIME3, (uint8_t)(t.hSyncWidth  & 0xFF));

    // ---- DVI 출력 수직 동기 타이밍 ---------------------------------
    //
    // VOO[10:0] : 출력 수직 동기 오프셋
    // VWO[10:0] : 출력 수직 동기 폭
    //   VWO[10:8] → R57h bits[5:3]
    //   VOO[10:8] → R57h bits[2:0]
    //   VOO[7:0]  → R58h
    //   VWO[7:0]  → R59h

    uint8_t r57 = (((t.vSyncWidth  >> 8) & 0x07) << 3)
                | ((t.vSyncOffset  >> 8) & 0x07);
    _write(CH7035B_P1_OTIME4, r57);
    _write(CH7035B_P1_OTIME5, (uint8_t)(t.vSyncOffset & 0xFF));
    _write(CH7035B_P1_OTIME6, (uint8_t)(t.vSyncWidth  & 0xFF));

    // ---- 출력 동기 극성 (HPO_O, VPO_O) ----------------------------
    // R2Eh bits[4:3]
    uint8_t polMask = CH7035B_HPO_O | CH7035B_VPO_O;
    uint8_t polVal  = (t.hSyncPos ? CH7035B_HPO_O : 0)
                    | (t.vSyncPos ? CH7035B_VPO_O : 0);
    _modify(CH7035B_P1_IMGCTRL, polMask, polVal);
}

// ==========================================================================
// 입력 동기 극성 설정 (Page 2)
// ==========================================================================
void CH7035B::setSyncPolarity(bool hPos, bool vPos)
{
    // Page2, 0x24: bit5=VSP, bit4=HSP
    // 1=정상(양극), 0=반전(음극)
    uint8_t val = (vPos ? (1 << 5) : 0)
                | (hPos ? (1 << 4) : 0);
    modifyReg(CH7035B_PAGE2, CH7035B_P2_SYNC_POL, 0x30, val);
}

// ==========================================================================
// 이미지 회전 설정
// ==========================================================================
void CH7035B::setRotation(CH7035B_Rotation rot)
{
    // Page1, 0x2D: ROTATE[1:0] → bits[5:4]
    modifyReg(CH7035B_PAGE1, CH7035B_P1_SDRAM,
              0x30, ((uint8_t)rot & 0x03) << 4);
}

// ==========================================================================
// 수평/수직 반전
// ==========================================================================
void CH7035B::setHFlip(bool enable)
{
    // Page1, 0x2E: HFLIP → bit7
    modifyReg(CH7035B_PAGE1, CH7035B_P1_IMGCTRL,
              CH7035B_HFLIP, enable ? CH7035B_HFLIP : 0);
}

void CH7035B::setVFlip(bool enable)
{
    // Page1, 0x2E: VFLIP → bit6
    modifyReg(CH7035B_PAGE1, CH7035B_P1_IMGCTRL,
              CH7035B_VFLIP, enable ? CH7035B_VFLIP : 0);
}

// ==========================================================================
// 출력 위치 오프셋 설정
// ==========================================================================
void CH7035B::setPosition(uint16_t hPos, uint16_t vPos)
{
    setPage(CH7035B_PAGE1);

    // R39h: VP[11:8] bits[7:4], HP[11:8] bits[3:0]
    uint8_t r39 = (((vPos >> 8) & 0x0F) << 4)
                | ((hPos >> 8) & 0x0F);
    _write(CH7035B_P1_POS_H, r39);
    _write(CH7035B_P1_HP_LO, (uint8_t)(hPos & 0xFF));
    _write(CH7035B_P1_VP_LO, (uint8_t)(vPos & 0xFF));
}

// ==========================================================================
// 오디오 설정
// ==========================================================================
void CH7035B::setAudioMode(CH7035B_AudioMode mode)
{
    // Page1, 0x1E: I2S_SPDIF → bit6  (0=SPDIF, 1=I2S)
    modifyReg(CH7035B_PAGE1, CH7035B_P1_AUDIO,
              (1 << 6), (mode == CH7035B_AUDIO_I2S) ? (1 << 6) : 0);
}

void CH7035B::setI2SFormat(CH7035B_I2SFormat fmt)
{
    // Page1, 0x1E: I2SFMT[1:0] → bits[1:0]
    modifyReg(CH7035B_PAGE1, CH7035B_P1_AUDIO,
              0x03, (uint8_t)fmt & 0x03);
}

void CH7035B::setSPDIFMode(bool cmos)
{
    // Page2, 0x1A: SPDIF_MODE → bit1  (0=차동, 1=CMOS)
    modifyReg(CH7035B_PAGE2, CH7035B_P2_TERMCTL,
              (1 << 1), cmos ? (1 << 1) : 0);
}

void CH7035B::setI2SMSBInvert(bool invert)
{
    // Page2, 0x22: I2S_MSB_INV → bit7
    modifyReg(CH7035B_PAGE2, CH7035B_P2_I2S_CTL1,
              (1 << 7), invert ? (1 << 7) : 0);
}

// ==========================================================================
// 언더스캔 설정
// ==========================================================================
void CH7035B::setUnderscan(bool enable, uint16_t hScale, uint16_t vScale)
{
    // Page2, 0x1C: SCAN_EN → bit3
    modifyReg(CH7035B_PAGE2, CH7035B_P2_SCAN,
              (1 << 3), enable ? (1 << 3) : 0);

    if (enable) {
        // HAO_SCL[10:0]: 수평 스케일
        //   HAO_SCL[10:3] → R1Bh
        //   HAO_SCL[2:0]  → R1Ch bits[2:0]
        writeReg(CH7035B_PAGE2, CH7035B_P2_HAO_SCL_H,
                 (uint8_t)((hScale >> 3) & 0xFF));
        modifyReg(CH7035B_PAGE2, CH7035B_P2_SCAN,
                  0x07, (uint8_t)(hScale & 0x07));

        // VAO_SCL[10:0]: 수직 스케일
        //   VAO_SCL[10:3] → R1Dh
        //   VAO_SCL[2:0]  → R1Ch bits[6:4] (MIN_VAL 바로 위)
        writeReg(CH7035B_PAGE2, CH7035B_P2_VAO_SCL_H,
                 (uint8_t)((vScale >> 3) & 0xFF));
        modifyReg(CH7035B_PAGE2, CH7035B_P2_SCAN,
                  0x70, (uint8_t)((vScale & 0x07) << 4));
    }
}

// ==========================================================================
// 테스트 패턴
// ==========================================================================
void CH7035B::showTestPattern(CH7035B_TestPattern pattern, bool extSync)
{
    // Page1, 0x7F:
    //   TSYNC  → bit5  (0=내부 동기, 1=외부 동기 사용)
    //   TEST   → bit4  (1=테스트 패턴 활성)
    //   TSTP   → bits[3:0]
    uint8_t val = CH7035B_TEST_EN
                | ((uint8_t)pattern & 0x0F)
                | (extSync ? 0 : CH7035B_TSYNC);  // 내부 동기 = TSYNC=1
    writeReg(CH7035B_PAGE1, CH7035B_P1_TEST, val);
}

void CH7035B::disableTestPattern()
{
    // TEST 비트만 클리어 (나머지 유지)
    modifyReg(CH7035B_PAGE1, CH7035B_P1_TEST, CH7035B_TEST_EN, 0);
}

// ==========================================================================
// IRQ 형식 설정
// ==========================================================================
void CH7035B::setIRQFormat(CH7035B_IRQFormat fmt)
{
    // Page3, 0x27: IRQ_FMT[1:0] → bits[2:1]
    modifyReg(CH7035B_PAGE3, CH7035B_P3_IRQ,
              0x06, ((uint8_t)fmt & 0x03) << 1);
}

// ==========================================================================
// 픽셀 클록 주파수 설정
//
// GCLKFREQ[17:0] = round( pixelClockKHz / crystalKHz × 2^18 )
//
// 예) 픽셀 클록 148.5 MHz, 크리스탈 27 MHz
//     GCLKFREQ = 148500 / 27000 × 262144 ≈ 1440795 = 0x15F91B
// ==========================================================================
void CH7035B::setPixelClock(uint32_t pixelClockKHz, uint32_t crystalKHz)
{
    // 64비트 곱셈으로 오버플로 방지
    uint32_t freq = (uint32_t)(((uint64_t)pixelClockKHz << 18) / crystalKHz);

    setPage(CH7035B_PAGE1);

    // GCLKFREQ[17:16] → R19h bits[1:0]
    _modify(CH7035B_P1_IFMT3, 0x03, (uint8_t)((freq >> 16) & 0x03));
    // GCLKFREQ[15:8]  → R1Ah
    _write(CH7035B_P1_GCLKFREQ_H, (uint8_t)((freq >>  8) & 0xFF));
    // GCLKFREQ[7:0]   → R1Bh
    _write(CH7035B_P1_GCLKFREQ_L, (uint8_t)(freq & 0xFF));

    // CRYSFREQ = 크리스탈 주파수 비율 (= 2^18 when crystal = reference)
    // 단순화: CRYSFREQ = 2^18 = 0x040000
    uint32_t crys = 0x040000UL;
    _modify(CH7035B_P1_CRYSFREQ_HH, 0x03, (uint8_t)((crys >> 16) & 0x03));
    _write(CH7035B_P1_CRYSFREQ_H,   (uint8_t)((crys >>  8) & 0xFF));
    _write(CH7035B_P1_CRYSFREQ_L,   (uint8_t)(crys & 0xFF));
}

// ==========================================================================
// 저수준 레지스터 접근 — public
// ==========================================================================
void CH7035B::setPage(uint8_t page)
{
    if (_currentPage == page) return;  // 이미 같은 페이지면 전송 생략
    _write(CH7035B_REG_PAGE, page & 0x07);
    _currentPage = page;
}

void CH7035B::writeReg(uint8_t page, uint8_t reg, uint8_t val)
{
    setPage(page);
    _write(reg, val);
}

uint8_t CH7035B::readReg(uint8_t page, uint8_t reg)
{
    setPage(page);
    return _read(reg);
}

void CH7035B::modifyReg(uint8_t page, uint8_t reg, uint8_t mask, uint8_t val)
{
    setPage(page);
    _modify(reg, mask, val);
}

// ==========================================================================
// 저수준 I2C 통신 — private
// ==========================================================================

/** I2C 레지스터 1바이트 쓰기 */
void CH7035B::_write(uint8_t reg, uint8_t val)
{
    _wire.beginTransmission(_addr);
    _wire.write(reg);
    _wire.write(val);
    _wire.endTransmission();
}

/** I2C 레지스터 1바이트 읽기 (Repeated Start 사용) */
uint8_t CH7035B::_read(uint8_t reg)
{
    _wire.beginTransmission(_addr);
    _wire.write(reg);
    _wire.endTransmission(false);           // Repeated Start (STOP 없이)
    _wire.requestFrom(_addr, (uint8_t)1);
    return _wire.available() ? _wire.read() : 0xFF;
}

/** Read-Modify-Write: mask 범위 비트만 val로 교체 */
void CH7035B::_modify(uint8_t reg, uint8_t mask, uint8_t val)
{
    uint8_t cur = _read(reg);
    _write(reg, (cur & ~mask) | (val & mask));
}
