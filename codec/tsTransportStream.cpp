#include "tsTransportStream.h"

//=============================================================================================================================================================================
// xTS_PacketHeader
//=============================================================================================================================================================================


/// @brief Reset - reset all TS packet header fields
void xTS_PacketHeader::Reset()
{
  m_SB  = 0;
  m_E   = 0;
  m_S   = 0;
  m_T   = 0;
  m_PID = 0;
  m_TSC = 0;
  m_AFC = 0;
  m_CC  = 0;
}

/**
  @brief Parse all TS packet header fields
  @param Input is pointer to buffer containing TS packet
  @return Number of parsed bytes (4 on success, -1 on failure)
 */
int32_t xTS_PacketHeader::Parse(const uint8_t* Input)
{
  const uint32_t* HeadPtr = (uint32_t*)Input;
  const uint32_t Header = xSwapBytes32(*HeadPtr);

  m_SB =  uint8_t((Header & 0b11111111000000000000000000000000) >> 24);
  m_E =   uint8_t((Header & 0b00000000100000000000000000000000) >> 23);    //   Transport error indicator    (E  ) :  1 bit
  m_S =   uint8_t((Header & 0b00000000010000000000000000000000) >> 22);    //   Payload unit start indicator (S  ) :  1 bit
  m_T =   uint8_t((Header & 0b00000000001000000000000000000000) >> 21);    //   Transport priority           (T  ) :  1 bit
  m_PID = uint16_t((Header & 0b00000000000111111111111100000000) >> 8);    //   Packet Identifier            (PID) : 13 bits
  m_TSC = uint8_t((Header & 0b00000000000000000000000011000000) >> 6);    //   Transport scrambling control (TSC) :  2 bits
  m_AFC = uint8_t((Header & 0b00000000000000000000000000110000) >> 4);    //   Adaptation field control     (AFC) :  2 bits
  m_CC =  uint8_t((Header & 0b00000000000000000000000000001111) >> 0);    //   Continuity counter           (CC ) :  4 bits
  //i`m empty
  return NOT_VALID;
}

/// @brief Print all TS packet header fields
void xTS_PacketHeader::Print() const
{
  // Using a format that clearly distinguishes the different bitfields
  printf("TS: SB=%02X E=%d S=%d T=%d PID=%4d TSC=%d AFC=%d CC=%2d",
          this->m_SB,   // Sync Byte (usually 0x47)
          this->m_E,    // Transport Error Indicator
          this->m_S,    // Payload Unit Start Indicator
          this->m_T,    // Transport Priority
          this->m_PID,  // Packet Identifier (13 bits)
          this->m_TSC,  // Transport Scrambling Control
          this->m_AFC,  // Adaptation Field Control
          this->m_CC    // Continuity Counter
  );
}

void xTS_AdaptationField::Reset()
{
  m_AFC = 0;
  m_AFL = 0;
  m_DC = 0;
  m_RA = 0;
  m_SP = 0;
  m_PR = 0;
  m_CR = 0;
  m_SF = 0;
  m_TP = 0;
  m_EX = 0;
}

int32_t xTS_AdaptationField::Parse(const uint8_t* PacketBufferPtr, uint8_t AFC)
{
  if (AFC != 2 && AFC != 3) // Check if adaptation field is present (AFC bit 1)
    return NOT_VALID; // No adaptation field, nothing to parse

  const uint32_t* ParamPointer = (uint32_t*)PacketBufferPtr;
  const uint32_t Parameters = xSwapBytes32(*ParamPointer);

  m_AFL = uint8_t((Parameters & 0b11111111000000000000000000000000) >> 24); // Adaptation Field Length (AFL) : 8 bits (if AFC indicates presence of adaptation field)
  m_DC =  uint8_t((Parameters & 0b00000000100000000000000000000000) >> 23); // Discontinuity indicator (DC) : 1 bit
  m_RA =  uint8_t((Parameters & 0b00000000010000000000000000000000) >> 22); // Random access indicator (RA) : 1 bit
  m_SP =  uint8_t((Parameters & 0b00000000001000000000000000000000) >> 21); // Elementary stream priority indicator (SP) : 1 bit
  m_PR =  uint8_t((Parameters & 0b00000000000100000000000000000000) >> 20); // PCR flag (PR) : 1 bit
  m_CR =  uint8_t((Parameters & 0b00000000000010000000000000000000) >> 19); // OPCR flag (CR) : 1 bit
  m_SF =  uint8_t((Parameters & 0b00000000000001000000000000000000) >> 18); // Splicing point flag (SF) : 1 bit
  m_TP =  uint8_t((Parameters & 0b00000000000000100000000000000000) >> 17); // Transport private data flag (TP) : 1 bit
  m_EX =  uint8_t((Parameters & 0b00000000000000000000000010000000) >> 16); // Adaptation field extension flag (EX) : 1 bit

  return m_AFL;
}

void xTS_AdaptationField::Print() const
{
  printf(" AF: AFL=%d DC=%d RA=%d SP=%d PR=%d CR=%d SF=%d TP=%d EX=%d",
    this->m_AFL,
    this->m_DC,
    this->m_RA,
    this->m_SP,
    this->m_PR,
    this->m_CR,
    this->m_SF,
    this->m_TP,
    this->m_EX
  );
}