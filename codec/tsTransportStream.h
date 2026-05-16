#pragma once
#include "tsCommon.h"
#include <string>

/*
MPEG-TS packet:
`        3                   2                   1                   0  `
`      1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0  `
`     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ `
`   0 |                             Header                            | `
`     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ `
`   4 |                  Adaptation field + Payload                   | `
`     |                                                               | `
` 184 |                                                               | `
`     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ `


MPEG-TS packet header:
`        3                   2                   1                   0  `
`      1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0  `
`     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ `
`   0 |       SB      |E|S|T|           PID           |TSC|AFC|   CC  | `
`     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ `

Sync byte                    (SB ) :  8 bits
Transport error indicator    (E  ) :  1 bit
Payload unit start indicator (S  ) :  1 bit
Transport priority           (T  ) :  1 bit
Packet Identifier            (PID) : 13 bits
Transport scrambling control (TSC) :  2 bits
Adaptation field control     (AFC) :  2 bits
Continuity counter           (CC ) :  4 bits
*/

//=============================================================================================================================================================================

class xTS
{
public:
  static constexpr uint32_t TS_PacketLength = 188;
  static constexpr uint32_t TS_HeaderLength = 4;

  static constexpr uint32_t PES_HeaderLength = 6;

  static constexpr uint32_t BaseClockFrequency_Hz = 90000;        // Hz
  static constexpr uint32_t ExtendedClockFrequency_Hz = 27000000; // Hz
  static constexpr uint32_t BaseClockFrequency_kHz = 90;          // kHz
  static constexpr uint32_t ExtendedClockFrequency_kHz = 27000;   // kHz
  static constexpr uint32_t BaseToExtendedClockMultiplier = 300;
};

//=============================================================================================================================================================================

class xTS_PacketHeader
{
public:
  enum class ePID : uint16_t
  {
    PAT = 0x0000,
    CAT = 0x0001,
    TSDT = 0x0002,
    IPMT = 0x0003,
    NIT = 0x0010, // DVB specific PID
    SDT = 0x0011, // DVB specific PID
    NuLL = 0x1FFF,
  };

protected:
  // TODO - header fields, e.g.:
  uint8_t m_SB;
  uint8_t m_E;
  uint8_t m_S;
  uint8_t m_T;
  uint16_t m_PID;
  uint8_t m_TSC;
  uint8_t m_AFC;
  uint8_t m_CC;

public:
  void Reset();
  int32_t Parse(const uint8_t *Input);
  void Print() const;

public:
  // TODO - direct acces to header field value, e.g.:
  uint8_t getSyncByte() const { return m_SB; }
  uint8_t getTransportErrorIndicator() const { return m_E; }
  uint8_t getPayloadUnitStartIndicator() const { return m_S; }
  uint8_t getTransportPriority() const { return m_T; }
  uint16_t getPacketIdentifier() const { return m_PID; }
  uint8_t getTransportScramblingControl() const { return m_TSC; }
  uint8_t getAdaptationFieldControl() const { return m_AFC; }
  uint8_t getContinuityCounter() const { return m_CC; }

public:
  // TODO - derrived informations
  bool hasAdaptationField() const { return (m_AFC == 2 || m_AFC == 3); }
  bool hasPayload() const { return (m_AFC == 1 || m_AFC == 3); }
  uint32_t getPayloadSize() const { return 188 - 4 - (hasAdaptationField() ? 0 : 0); } // Placeholder, logic will be in cpp or moved
};

class xTS_AdaptationField
{
protected:
  // setup
  uint8_t m_AFC; // Adaptation Field Control (from packet header)
  // mandatory fields
  uint8_t m_AFL; // Adaptation Field Length (AFL) : 8 bits (if AFC indicates presence of adaptation field)
  // optional fields - PCR
  uint8_t m_DC;  // Discontinuity indicator (DC) : 1 bit
  uint8_t m_RA;  // Random access indicator (RA) : 1 bit
  uint8_t m_SP;  // Elementary stream priority indicator (SP) : 1 bit
  uint8_t m_PR;  // PCR flag (PR) : 1 bit
  uint8_t m_CR;  // OPCR flag (CR) : 1 bit
  uint8_t m_SP2; // Splicing point flag (SP) : 1 bit
  uint8_t m_TP;  // Transport private data flag (TP) : 1 bit
  uint8_t m_EX;  // Adaptation field extension flag (EX) : 1 bit

public:
  void Reset();
  int32_t Parse(const uint8_t *PacketBuffer, uint8_t AdaptationFieldControl);
  void Print() const;

public:
  // mandatory fields
  uint8_t getAdaptationFieldLength() const { return m_AFL; }
  uint8_t getDiscontinuityIndicator() const { return m_DC; }
  uint8_t getRandomAccessIndicator() const { return m_RA; }
  uint8_t getElementaryStreamPriorityIndicator() const { return m_SP; }
  uint8_t getPCRFlag() const { return m_PR; }
  uint8_t getOPCRFlag() const { return m_CR; }
  uint8_t getSplicingPointFlag() const { return m_SP2; }
  uint8_t getTransportPrivateDataFlag() const { return m_TP; }
  uint8_t getAdaptationFieldExtensionFlag() const { return m_EX; }
  uint32_t getStuffingSize() const;
};

class xPES_PacketHeader
{
public:
  enum eStreamId : uint8_t
  {
    eStreamId_program_stream_map = 0xBC,
    eStreamId_padding_stream = 0xBE,
    eStreamId_private_stream_2 = 0xBF,
    eStreamId_ECM = 0xF0,
    eStreamId_EMM = 0xF1,
    eStreamId_program_stream_directory = 0xFF,
    eStreamId_DSMCC_stream = 0xF2,
    eStreamId_ITUT_H222_1_type_E = 0xF8,
  };

protected:
  // PES packet header
  uint32_t m_PacketStartCodePrefix;
  uint8_t m_StreamId;
  uint16_t m_PacketLength;
  uint8_t m_HeaderDataLength;

public:
  void Reset();
  int32_t Parse(const uint8_t *Input);
  void Print() const;

public:
  // PES packet header
  uint32_t getPacketStartCodePrefix() const { return m_PacketStartCodePrefix; }
  uint8_t getStreamId() const { return m_StreamId; }
  uint16_t getPacketLength() const { return m_PacketLength; }
  uint32_t getTotalHeaderLength() const { return 6 + (hasExtendedHeader() ? 3 + m_HeaderDataLength : 0); }
  bool hasExtendedHeader() const;
};

class xPES_Assembler
{
public:
  enum class eResult : int32_t
  {
    UnexpectedPID = 1,
    StreamPackedLost,
    AssemblingStarted,
    AssemblingContinue,
    AssemblingFinished,
  };

protected:
  // setup
  int32_t m_PID;
  // buffer
  uint8_t *m_Buffer;
  uint32_t m_BufferSize;
  uint32_t m_DataOffset;
  // operation
  int8_t m_LastContinuityCounter;
  bool m_Started;
  xPES_PacketHeader m_PESH;

public:
  xPES_Assembler();
  ~xPES_Assembler();
  void Init(int32_t PID);
  eResult AbsorbPacket(const uint8_t *TransportStreamPacket, const xTS_PacketHeader *PacketHeader, const xTS_AdaptationField *AdaptationField);
  void PrintPESH() const { m_PESH.Print(); }
  const xPES_PacketHeader &getPESH() const { return m_PESH; }
  uint8_t *getPacket() { return m_Buffer; }
  int32_t getNumPacketBytes() const { return m_DataOffset; }

protected:
  void xBufferReset();
  void xBufferAppend(const uint8_t *Data, int32_t Size);
};