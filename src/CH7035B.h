/**
 * @file    CH7035B.h
 * @brief   Chrontel CH7035B DVI 트랜스미터 Arduino 라이브러리
 *
 * CH7035B는 Chrontel이 제조한 DVI 인코더 IC입니다.
 * 최대 1080p 해상도의 DVI 출력을 지원하며, I2C(SPC/SPD 핀)로 설정합니다.
 *
 * 주요 기능:
 *  - 24비트 병렬 영상 입력 (RGB888/666/565, YCbCr 등)
 *  - DVI 출력 (최대 1080p60)
 *  - 스케일러 / 프레임버퍼 (온칩 SDRAM)
 *  - SPDIF / I2S 오디오 입력
 *  - 이미지 회전(90/180/270°), 좌우/상하 반전
 *  - DDC 마스터(EDID 읽기), HPD 감지
 *
 * 데이터시트: Chrontel CH7035B Full Datasheet Rev1.13 (07/23/2013)
 *
 * 하드웨어 연결:
 *   SPC  → MCU I2C SCL (외부 6.8kΩ 풀업 필요)
 *   SPD  → MCU I2C SDA (외부 6.8kΩ 풀업 필요)
 *   RESETB → 3.3V (HIGH = 정상 동작)
 *   HPD  → 47kΩ 풀다운 후 MCU GPIO (선택)
 *   VSWING → AGND 사이 1.2kΩ 1% 저항 (스윙 레벨 설정)
 */

#ifndef CH7035B_H
#define CH7035B_H

#include <Arduino.h>
#include <Wire.h>

// ==========================================================================
// I2C 주소
// ==========================================================================
/** CH7035B 기본 7비트 I2C 주소 */
#define CH7035B_I2C_ADDR   0x76

// ==========================================================================
// 페이지 선택 레지스터 (모든 페이지 공통: 0x03)
// ==========================================================================
#define CH7035B_REG_PAGE   0x03  ///< 페이지 선택 레지스터 주소

/** PG[2:0] 페이지 번호 */
#define CH7035B_PAGE1      0x00  ///< 페이지 1 (메인 설정)
#define CH7035B_PAGE2      0x01  ///< 페이지 2 (IO 모드, 스케일, 오디오 세부)
#define CH7035B_PAGE3      0x03  ///< 페이지 3 (IRQ 제어)
#define CH7035B_PAGE4      0x04  ///< 페이지 4 (디바이스ID, 리셋)

// ==========================================================================
// 페이지 1 레지스터 주소
// ==========================================================================

/** 전원 관리 */
#define CH7035B_P1_POWER1  0x04  ///< 전원 레지스터 1: FPD(풀 파워다운)
#define CH7035B_P1_POWER3  0x09  ///< 전원 레지스터 3: DPD, GCKOFF, TV_BP, SCLPD, SDPD, DVI_PD
#define CH7035B_P1_POWER4  0x0A  ///< 전원 레지스터 4: MEMINIT, MEMPD, STOP, MCU_PD

/** 입력 타이밍 레지스터 */
#define CH7035B_P1_ITIME1  0x0B  ///< MPUEN, HTI[11:8], HAI[10:8]
#define CH7035B_P1_ITIME2  0x0C  ///< HAI[7:0]  — 입력 수평 유효 픽셀 하위
#define CH7035B_P1_ITIME3  0x0D  ///< HTI[7:0]  — 입력 수평 전체 픽셀 하위
#define CH7035B_P1_ITIME4  0x0E  ///< DES, HWI[10:8], HOI[10:8]
#define CH7035B_P1_ITIME5  0x0F  ///< HOI[7:0]  — 입력 수평 동기 오프셋 하위
#define CH7035B_P1_ITIME6  0x10  ///< HWI[7:0]  — 입력 수평 동기 폭 하위
#define CH7035B_P1_ITIME7  0x11  ///< ITALIGN, VTI[10:8], VAI[10:8]
#define CH7035B_P1_ITIME8  0x12  ///< VAI[7:0]  — 입력 수직 유효 라인 하위
#define CH7035B_P1_ITIME9  0x13  ///< VTI[7:0]  — 입력 수직 전체 라인 하위
#define CH7035B_P1_ITIME10 0x14  ///< SWP_PAPB, SWP_YC, VWI[10:8], VOI[10:8]
#define CH7035B_P1_VOI_LO  0x15  ///< VOI[7:0]  — 입력 수직 동기 오프셋 하위
#define CH7035B_P1_VWI_LO  0x16  ///< VWI[7:0]  — 입력 수직 동기 폭 하위

/** 입력 포맷 레지스터 */
#define CH7035B_P1_IFMT1   0x17  ///< REVERSE, POS3X[1:0], MULTI[1:0]
#define CH7035B_P1_IFMT2   0x18  ///< INTLACE, AH_LB, HIGH, IDF[0], SWAP[2:0]
#define CH7035B_P1_IFMT3   0x19  ///< IDF[3:1], GCLKFREQ[17:16]

/** 클록 주파수 레지스터 */
#define CH7035B_P1_GCLKFREQ_HH  0x19  ///< GCLKFREQ[17:16] (하위 2비트)
#define CH7035B_P1_GCLKFREQ_H   0x1A  ///< GCLKFREQ[15:8]
#define CH7035B_P1_GCLKFREQ_L   0x1B  ///< GCLKFREQ[7:0]
#define CH7035B_P1_CRYSFREQ_HH  0x1C  ///< CRYSFREQ[17:16] (상위 2비트, bits[1:0])
#define CH7035B_P1_CRYSFREQ_H   0x1C  ///< CRYSFREQ[15:8]  (동일 레지스터, 상위 비트 포함)
#define CH7035B_P1_CRYSFREQ_L   0x1D  ///< CRYSFREQ[7:0]

/** 오디오 레지스터 */
#define CH7035B_P1_AUDIO   0x1E  ///< I2S_SPDIF, INTLC, GTH[1], I2SFMT[1:0]
#define CH7035B_P1_AUDIO2  0x1F  ///< CRYSFREQ[7:0] 일부 + I2SFMT[0]

/** 출력 타이밍 레지스터 */
#define CH7035B_P1_OTIME_HH 0x20 ///< HAO[10:8], HTO[10:8]
#define CH7035B_P1_HAO_LO   0x21 ///< HAO[7:0]  — 출력 수평 유효 픽셀 하위
#define CH7035B_P1_HTO_LO   0x25 ///< HTO[7:0]  — 출력 수평 전체 픽셀 하위
#define CH7035B_P1_OTIME_VH 0x26 ///< VAO[10:8], VTO[10:8]
#define CH7035B_P1_VAO_LO   0x27 ///< VAO[7:0]  — 출력 수직 유효 라인 하위
#define CH7035B_P1_VTO_LO   0x2D ///< VTO[7:0]  — 출력 수직 전체 라인 하위 (SDRAM 설정과 공유)

/** SDRAM / 이미지 제어 레지스터 */
#define CH7035B_P1_SDRAM   0x2D  ///< ROTATE[1:0], YC2RGB_SEL, CSSEL[2:0]
#define CH7035B_P1_IMGCTRL 0x2E  ///< HFLIP, VFLIP, DEPO_O, HPO_O, VPO_O, TE[2:0]

/** 위치 조정 레지스터 */
#define CH7035B_P1_POS_H   0x39  ///< VP[11:8], HP[11:8]
#define CH7035B_P1_HP_LO   0x3A  ///< HP[7:0]  — 수평 위치 오프셋 하위
#define CH7035B_P1_VP_LO   0x3B  ///< VP[7:0]  — 수직 위치 오프셋 하위

/** DVI 출력 동기 타이밍 레지스터 */
#define CH7035B_P1_OTIME1  0x54  ///< HWO[10:8], HOO[10:8]
#define CH7035B_P1_OTIME2  0x55  ///< HOO[7:0]  — 출력 수평 동기 오프셋 하위
#define CH7035B_P1_OTIME3  0x56  ///< HWO[7:0]  — 출력 수평 동기 폭 하위
#define CH7035B_P1_OTIME4  0x57  ///< VWO[10:8], VOO[10:8]
#define CH7035B_P1_OTIME5  0x58  ///< VOO[7:0]  — 출력 수직 동기 오프셋 하위
#define CH7035B_P1_OTIME6  0x59  ///< VWO[7:0]  — 출력 수직 동기 폭 하위

/** 플리커 필터 / 스케일 계수 */
#define CH7035B_P1_VFFSPP  0x69  ///< VFFSPP[2:0] — 적응형 플리커 필터 강도(0~7)

/** 테스트 패턴 레지스터 */
#define CH7035B_P1_TEST    0x7F  ///< TSYNC, TEST, TSTP[3:0]

// ==========================================================================
// 페이지 2 레지스터 주소
// ==========================================================================
#define CH7035B_P2_DIFFEN     0x09  ///< IO 차동 모드 활성화 (DIFFEN)
#define CH7035B_P2_VRTM       0x12  ///< VRTM[1:0] — 차동 모드 기준 전압 트리밍
#define CH7035B_P2_TERMCTL    0x1A  ///< SPDIF_MODE, SPDIF_SEL
#define CH7035B_P2_HAO_SCL_H  0x1B  ///< HAO_SCL[10:3] — 수평 언더스캔 스케일 상위
#define CH7035B_P2_SCAN       0x1C  ///< VAO_SCL[2:0], SCAN_EN, HAO_SCL[2:0]
#define CH7035B_P2_VAO_SCL_H  0x1D  ///< VAO_SCL[10:3] — 수직 언더스캔 스케일 상위
#define CH7035B_P2_I2S_CTL1   0x22  ///< I2S_MSB_INV
#define CH7035B_P2_SYNC_POL   0x24  ///< VSP(수직 동기 극성), HSP(수평 동기 극성)
#define CH7035B_P2_I2S_CTL2   0x4F  ///< MULDATA[1:0]
#define CH7035B_P2_MULDATA    0x63  ///< MULTDATA[1:0], DEP

// ==========================================================================
// 페이지 3 레지스터 주소
// ==========================================================================
#define CH7035B_P3_IRQ        0x27  ///< IRQ_FMT[1:0], DSGEN_PD

// ==========================================================================
// 페이지 4 레지스터 주소
// ==========================================================================
#define CH7035B_P4_DID        0x50  ///< Device ID (읽기 전용, CH7035B = 0x56)
#define CH7035B_P4_VID        0x51  ///< Version ID (읽기 전용)
#define CH7035B_P4_RESET      0x52  ///< 리셋 레지스터 (RESETIB, RESETDB)
#define CH7035B_P4_UCLK       0x61  ///< UCLK 제어 (DIV4_PD)

// ==========================================================================
// 비트 필드 상수
// ==========================================================================

/* --- 전원 레지스터 1 (0x04) --- */
#define CH7035B_FPD         (1 << 5)  ///< 풀 파워다운 (Full Power Down), 활성 HIGH

/* --- 전원 레지스터 3 (0x09) --- */
#define CH7035B_DPD         (1 << 7)  ///< 디지털 경로 파워다운
#define CH7035B_GCKOFF      (1 << 6)  ///< DVI 출력 이미지 동결 (1=동결)
#define CH7035B_TV_BP       (1 << 5)  ///< 스케일러 바이패스 활성화
#define CH7035B_SCLPD       (1 << 4)  ///< 스케일러 + SDRAM 파워다운
#define CH7035B_SDPD        (1 << 3)  ///< SDRAM 파워다운
#define CH7035B_DVI_PD      (1 << 0)  ///< DVI 블록 파워다운

/* --- 전원 레지스터 4 (0x0A) --- */
#define CH7035B_MEMINIT     (1 << 7)  ///< SDRAM 초기화 상태 (1=초기화 중)
#define CH7035B_MEMPD       (1 << 5)  ///< 메모리 딥 파워다운 활성화
#define CH7035B_STOP        (1 << 4)  ///< SDRAM 읽기 정지 (1=정지)
#define CH7035B_MCU_PD      (1 << 0)  ///< MCU 블록 파워다운

/* --- 이미지 제어 레지스터 (0x2E) --- */
#define CH7035B_HFLIP       (1 << 7)  ///< 수평 반전 (좌우)
#define CH7035B_VFLIP       (1 << 6)  ///< 수직 반전 (상하)
#define CH7035B_DEPO_O      (1 << 5)  ///< 출력 DE 극성 (1=HIGH 유효)
#define CH7035B_HPO_O       (1 << 4)  ///< 출력 H-sync 극성 (1=양극)
#define CH7035B_VPO_O       (1 << 3)  ///< 출력 V-sync 극성 (1=양극)

/* --- 리셋 레지스터 Page4 (0x52) --- */
#define CH7035B_RESETIB     (1 << 1)  ///< 제어 레지스터 리셋 (0=리셋, 1=정상)
#define CH7035B_RESETDB     (1 << 0)  ///< 데이터 경로 리셋  (0=리셋, 1=정상)

/* --- 테스트 패턴 레지스터 (0x7F) --- */
#define CH7035B_TSYNC       (1 << 5)  ///< 테스트 동기 선택 (0=내부, 1=외부)
#define CH7035B_TEST_EN     (1 << 4)  ///< 테스트 패턴 활성화

// ==========================================================================
// 열거형 (enum)
// ==========================================================================

/**
 * @brief 입력 데이터 포맷 (IDF[3:0])
 */
enum CH7035B_InputFormat : uint8_t {
    CH7035B_FMT_RGB888       = 0,   ///< RGB 888 (24비트)
    CH7035B_FMT_RGB666       = 1,   ///< RGB 666 (18비트)
    CH7035B_FMT_RGB565       = 2,   ///< RGB 565 (16비트)
    CH7035B_FMT_RGB555       = 3,   ///< RGB 555 (15비트)
    CH7035B_FMT_YCbCr422_8   = 5,   ///< YCbCr 4:2:2, 8비트
    CH7035B_FMT_YCbCr422_10  = 6,   ///< YCbCr 4:2:2, 10비트
    CH7035B_FMT_YCbCr444_8   = 7,   ///< YCbCr 4:4:4, 8비트
    CH7035B_FMT_RGB666_CA    = 9,   ///< RGB 666 연속 정렬 모드
    CH7035B_FMT_RGB565_CA    = 10,  ///< RGB 565 연속 정렬 모드
    CH7035B_FMT_RGB555_CA    = 11,  ///< RGB 555 연속 정렬 모드
};

/**
 * @brief 입력 멀티플렉싱 모드 (MULTI[1:0])
 * 픽셀 데이터 버스 사용 방식을 선택합니다.
 */
enum CH7035B_MultiMode : uint8_t {
    CH7035B_MULTI_NONE = 0,  ///< 단일 모드 (1× SDR)
    CH7035B_MULTI_2X   = 1,  ///< 2× 멀티플렉스 (DDR, 1× 클록)
    CH7035B_MULTI_3X   = 2,  ///< 3× 멀티플렉스
};

/**
 * @brief 이미지 회전 각도
 */
enum CH7035B_Rotation : uint8_t {
    CH7035B_ROTATE_0   = 0,  ///< 회전 없음
    CH7035B_ROTATE_90  = 1,  ///< 시계 방향 90°
    CH7035B_ROTATE_180 = 2,  ///< 180°
    CH7035B_ROTATE_270 = 3,  ///< 시계 방향 270° (반시계 90°)
};

/**
 * @brief 오디오 인터페이스 선택
 */
enum CH7035B_AudioMode : uint8_t {
    CH7035B_AUDIO_SPDIF = 0,  ///< SPDIF 입력
    CH7035B_AUDIO_I2S   = 1,  ///< I2S 입력
};

/**
 * @brief I2S 데이터 비트 폭
 */
enum CH7035B_I2SFormat : uint8_t {
    CH7035B_I2S_16BIT = 0,  ///< 16비트 스테레오
    CH7035B_I2S_18BIT = 1,  ///< 18비트 스테레오
    CH7035B_I2S_20BIT = 2,  ///< 20비트 스테레오
    CH7035B_I2S_24BIT = 3,  ///< 24비트 스테레오
};

/**
 * @brief 테스트 패턴 종류 (TSTP[3:0])
 */
enum CH7035B_TestPattern : uint8_t {
    CH7035B_TEST_EXT        = 0,  ///< 외부 입력 데이터 그대로 출력
    CH7035B_TEST_WHITE      = 1,  ///< 흰색 전체 화면
    CH7035B_TEST_VRAMP      = 2,  ///< 수직 그라데이션 램프
    CH7035B_TEST_HRAMP      = 3,  ///< 수평 그라데이션 램프
    CH7035B_TEST_COLORBAR   = 4,  ///< 컬러바 (방송용 테스트)
    CH7035B_TEST_PRODUCTION = 7,  ///< 양산 검사용 패턴
};

/**
 * @brief IRQ 핀 출력 형식
 */
enum CH7035B_IRQFormat : uint8_t {
    CH7035B_IRQ_LOW_ACTIVE  = 0,  ///< LOW 레벨 활성
    CH7035B_IRQ_HIGH_ACTIVE = 1,  ///< HIGH 레벨 활성
    CH7035B_IRQ_LOW_PULSE   = 2,  ///< LOW 펄스
    CH7035B_IRQ_HIGH_PULSE  = 3,  ///< HIGH 펄스
};

// ==========================================================================
// 타이밍 구조체
// ==========================================================================

/**
 * @brief 영상 타이밍 파라미터 구조체
 *
 * 입력 및 출력 해상도를 설정할 때 사용합니다.
 * 단위: 픽셀(수평) / 라인(수직)
 */
struct CH7035B_Timing {
    uint16_t hActive;     ///< 수평 유효 픽셀 수
    uint16_t hTotal;      ///< 수평 전체 픽셀 수 (유효 + 블랭킹)
    uint16_t hSyncWidth;  ///< 수평 동기 펄스 폭
    uint16_t hSyncOffset; ///< 수평 동기 오프셋 (프론트 포치)
    uint16_t vActive;     ///< 수직 유효 라인 수
    uint16_t vTotal;      ///< 수직 전체 라인 수 (유효 + 블랭킹)
    uint16_t vSyncWidth;  ///< 수직 동기 펄스 폭
    uint16_t vSyncOffset; ///< 수직 동기 오프셋 (프론트 포치)
    bool     hSyncPos;    ///< 수평 동기 극성 (true=양극, false=음극)
    bool     vSyncPos;    ///< 수직 동기 극성 (true=양극, false=음극)
    bool     embeddedSync;///< 임베디드 동기 (BT.656 등) 사용 여부
};

// --------------------------------------------------------------------------
// 사전 정의 타이밍 (extern 선언 — 구현은 .cpp에)
// --------------------------------------------------------------------------
extern const CH7035B_Timing CH7035B_640x480;    ///< VGA  640×480  @60Hz
extern const CH7035B_Timing CH7035B_720x480;    ///< 480p 720×480  @60Hz
extern const CH7035B_Timing CH7035B_800x600;    ///< SVGA 800×600  @60Hz
extern const CH7035B_Timing CH7035B_1024x768;   ///< XGA  1024×768 @60Hz
extern const CH7035B_Timing CH7035B_1280x720;   ///< 720p 1280×720 @60Hz
extern const CH7035B_Timing CH7035B_1920x1080;  ///< 1080p 1920×1080 @60Hz

// ==========================================================================
// CH7035B 클래스
// ==========================================================================

/**
 * @class CH7035B
 * @brief Chrontel CH7035B DVI 트랜스미터 제어 클래스
 *
 * @example
 * @code
 *   CH7035B dvi;               // 기본 주소 0x76, Wire 사용
 *   dvi.begin();               // 초기화 (Device ID 확인)
 *   dvi.reset();               // 소프트웨어 리셋
 *   dvi.wake();                // 전원 인가
 *   dvi.setPixelClock(74250, 27000);         // 720p 픽셀 클록
 *   dvi.setInputTiming(CH7035B_1280x720);    // 입력 타이밍
 *   dvi.setInputFormat(CH7035B_FMT_RGB888);  // RGB888 포맷
 *   dvi.setOutputTiming(CH7035B_1280x720);   // DVI 출력 타이밍
 * @endcode
 */
class CH7035B {
public:
    // -----------------------------------------------------------------------
    // 생성자
    // -----------------------------------------------------------------------
    /**
     * @brief 생성자
     * @param addr  7비트 I2C 주소 (기본값: 0x76)
     * @param wire  TwoWire 인스턴스 (기본값: Wire)
     */
    explicit CH7035B(uint8_t addr = CH7035B_I2C_ADDR, TwoWire &wire = Wire);

    // -----------------------------------------------------------------------
    // 초기화
    // -----------------------------------------------------------------------
    /**
     * @brief I2C 초기화 및 디바이스 존재 확인
     * @return true  : CH7035B 감지 성공 (Device ID = 0x56)
     * @return false : 감지 실패 (배선 또는 주소 확인 필요)
     */
    bool begin();

    /**
     * @brief 소프트웨어 리셋
     * 제어 레지스터와 데이터 경로를 모두 초기화합니다.
     * 리셋 후 약 50ms 대기합니다.
     */
    void reset();

    // -----------------------------------------------------------------------
    // 디바이스 정보
    // -----------------------------------------------------------------------
    /**
     * @brief Device ID 읽기 (Page 4, 0x50)
     * @return 0x56 이면 CH7035B 정상 감지
     */
    uint8_t readDeviceID();

    /**
     * @brief Version/Revision ID 읽기 (Page 4, 0x51, VID[3:0])
     * @return 하위 4비트 버전 번호
     */
    uint8_t readVersionID();

    // -----------------------------------------------------------------------
    // 전원 관리
    // -----------------------------------------------------------------------
    /**
     * @brief 풀 파워다운 제어 (FPD 비트)
     * @param enable true=파워다운, false=정상
     */
    void powerDown(bool enable);

    /**
     * @brief DVI 출력 블록 파워다운 제어
     * @param enable true=파워다운, false=정상
     */
    void dviPowerDown(bool enable);

    /**
     * @brief 스케일러 및 SDRAM 파워다운 제어
     * @param enable true=파워다운, false=정상
     */
    void scalerPowerDown(bool enable);

    /**
     * @brief DVI 출력 이미지 동결 (GCKOFF)
     * @param enable true=동결(현재 프레임 유지), false=해제
     */
    void freezeOutput(bool enable);

    /**
     * @brief 스케일러 바이패스 (TV_BP)
     * @param enable true=스케일러 우회, false=스케일러 사용
     */
    void bypassScaler(bool enable);

    /**
     * @brief 정상 동작 모드로 복귀
     * 모든 파워다운 비트를 해제하고 SDRAM 초기화를 수행합니다.
     */
    void wake();

    // -----------------------------------------------------------------------
    // 입력 설정
    // -----------------------------------------------------------------------
    /**
     * @brief 입력 영상 타이밍 설정
     * @param t  CH7035B_Timing 구조체 (사전 정의 상수 또는 커스텀 값)
     */
    void setInputTiming(const CH7035B_Timing &t);

    /**
     * @brief 입력 데이터 포맷 및 멀티플렉스 모드 설정
     * @param fmt    입력 포맷 (CH7035B_InputFormat)
     * @param multi  멀티플렉스 모드 (기본값: NONE — 단일 모드)
     */
    void setInputFormat(CH7035B_InputFormat fmt,
                        CH7035B_MultiMode multi = CH7035B_MULTI_NONE);

    /**
     * @brief 인터레이스 입력 모드 설정
     * @param interlaced true=인터레이스, false=프로그레시브
     */
    void setInputInterlaced(bool interlaced);

    /**
     * @brief MPU 인터페이스 활성화 (80/86 MPU 모드)
     * @param enable true=MPU 모드, false=일반 병렬 모드
     */
    void setMPUInterface(bool enable);

    // -----------------------------------------------------------------------
    // 출력 설정
    // -----------------------------------------------------------------------
    /**
     * @brief DVI 출력 타이밍 설정
     * @param t  CH7035B_Timing 구조체
     */
    void setOutputTiming(const CH7035B_Timing &t);

    /**
     * @brief 입력 동기 신호 극성 설정 (Page 2, VSP/HSP)
     * @param hPos true=수평 동기 양극, false=음극
     * @param vPos true=수직 동기 양극, false=음극
     */
    void setSyncPolarity(bool hPos, bool vPos);

    // -----------------------------------------------------------------------
    // 이미지 조작
    // -----------------------------------------------------------------------
    /**
     * @brief 이미지 회전 설정
     * @param rot CH7035B_Rotation 열거형
     */
    void setRotation(CH7035B_Rotation rot);

    /**
     * @brief 수평 반전 (좌우 뒤집기)
     * @param enable true=활성화
     */
    void setHFlip(bool enable);

    /**
     * @brief 수직 반전 (상하 뒤집기)
     * @param enable true=활성화
     */
    void setVFlip(bool enable);

    /**
     * @brief 출력 화면 위치 오프셋 설정
     * @param hPos 수평 오프셋 픽셀 수 (HP[11:0])
     * @param vPos 수직  오프셋 라인 수 (VP[11:0])
     */
    void setPosition(uint16_t hPos, uint16_t vPos);

    // -----------------------------------------------------------------------
    // 오디오 설정
    // -----------------------------------------------------------------------
    /**
     * @brief 오디오 인터페이스 선택 (SPDIF / I2S)
     * @param mode CH7035B_AudioMode
     */
    void setAudioMode(CH7035B_AudioMode mode);

    /**
     * @brief I2S 데이터 비트 폭 설정
     * @param fmt CH7035B_I2SFormat (16/18/20/24비트)
     */
    void setI2SFormat(CH7035B_I2SFormat fmt);

    /**
     * @brief SPDIF 신호 모드 설정
     * @param cmos true=CMOS 단방향 모드, false=차동 모드
     */
    void setSPDIFMode(bool cmos);

    /**
     * @brief I2S MSB 반전 설정
     * @param invert true=MSB 반전, false=정상
     */
    void setI2SMSBInvert(bool invert);

    // -----------------------------------------------------------------------
    // 언더스캔
    // -----------------------------------------------------------------------
    /**
     * @brief 언더스캔(화면 축소 여백) 설정
     * @param enable  true=언더스캔 활성화
     * @param hScale  수평 스케일 값 HAO_SCL[10:0] (비활성화 시 무시)
     * @param vScale  수직 스케일 값 VAO_SCL[10:0] (비활성화 시 무시)
     */
    void setUnderscan(bool enable, uint16_t hScale = 0, uint16_t vScale = 0);

    // -----------------------------------------------------------------------
    // 테스트 패턴
    // -----------------------------------------------------------------------
    /**
     * @brief 내장 테스트 패턴 표시
     * @param pattern  CH7035B_TestPattern 열거형
     * @param extSync  true=외부 동기 사용, false=내부 동기 사용
     */
    void showTestPattern(CH7035B_TestPattern pattern,
                         bool extSync = false);

    /**
     * @brief 테스트 패턴 비활성화 (정상 영상 출력 복귀)
     */
    void disableTestPattern();

    // -----------------------------------------------------------------------
    // IRQ 설정
    // -----------------------------------------------------------------------
    /**
     * @brief 하드웨어 인터럽트 출력 형식 설정
     * @param fmt CH7035B_IRQFormat
     */
    void setIRQFormat(CH7035B_IRQFormat fmt);

    // -----------------------------------------------------------------------
    // 클록 주파수 설정
    // -----------------------------------------------------------------------
    /**
     * @brief 픽셀 클록 주파수 프로그래밍
     *
     * GCLKFREQ = (pixelClockKHz / crystalKHz) × 2^18 으로 계산합니다.
     *
     * @param pixelClockKHz  픽셀 클록 주파수 [kHz] (예: 1080p60 → 148500)
     * @param crystalKHz     외부 크리스탈 주파수 [kHz] (기본값: 27000 = 27 MHz)
     */
    void setPixelClock(uint32_t pixelClockKHz, uint32_t crystalKHz = 27000);

    // -----------------------------------------------------------------------
    // 저수준(Low-level) 레지스터 접근
    // -----------------------------------------------------------------------
    /**
     * @brief 레지스터 페이지 전환
     * @param page CH7035B_PAGE1 ~ CH7035B_PAGE4
     */
    void    setPage(uint8_t page);

    /**
     * @brief 특정 페이지의 레지스터에 값 쓰기
     * @param page  페이지 번호
     * @param reg   레지스터 주소
     * @param val   기록할 8비트 값
     */
    void    writeReg(uint8_t page, uint8_t reg, uint8_t val);

    /**
     * @brief 특정 페이지의 레지스터 값 읽기
     * @param page  페이지 번호
     * @param reg   레지스터 주소
     * @return 읽은 8비트 값 (오류 시 0xFF)
     */
    uint8_t readReg(uint8_t page, uint8_t reg);

    /**
     * @brief 특정 비트 마스크 범위만 수정 (Read-Modify-Write)
     * @param page  페이지 번호
     * @param reg   레지스터 주소
     * @param mask  변경할 비트 마스크
     * @param val   마스크 범위에 기록할 값
     */
    void    modifyReg(uint8_t page, uint8_t reg, uint8_t mask, uint8_t val);

private:
    TwoWire &_wire;          ///< I2C 버스 인스턴스
    uint8_t  _addr;          ///< 7비트 I2C 주소
    uint8_t  _currentPage;   ///< 현재 선택된 페이지 캐시 (불필요한 페이지 전환 방지)

    // I2C 기본 R/W 함수
    void    _write(uint8_t reg, uint8_t val);
    uint8_t _read(uint8_t reg);
    void    _modify(uint8_t reg, uint8_t mask, uint8_t val);

    // 내부 타이밍 계산 함수
    void _writeInputTiming(const CH7035B_Timing &t);
    void _writeOutputTiming(const CH7035B_Timing &t);
};

#endif // CH7035B_H
