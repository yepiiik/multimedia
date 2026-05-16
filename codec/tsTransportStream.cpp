#include "tsTransportStream.h"
#include <cstring>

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

  return 4;
}

/// @brief Print all TS packet header fields
void xTS_PacketHeader::Print() const
{
  printf("TS: SB=%d E=%d S=%d P=%d PID=%4d TSC=%d AF=%d CC=%2d",
          this->m_SB,
          this->m_E,
          this->m_S,
          this->m_T,
          this->m_PID,
          this->m_TSC,
          this->m_AFC,
          this->m_CC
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
  m_SP2 = 0;
  m_TP = 0;
  m_EX = 0;
}

int32_t xTS_AdaptationField::Parse(const uint8_t* PacketBufferPtr, uint8_t AFC)
{
  if (AFC != 2 && AFC != 3) // Check if adaptation field is present (AFC bit 1)
    return 0; // No adaptation field, nothing to parse

  m_AFL = PacketBufferPtr[0];
  if (m_AFL > 0)
  {
    uint8_t Flags = PacketBufferPtr[1];
    m_DC = (Flags >> 7) & 0x01;
    m_RA = (Flags >> 6) & 0x01;
    m_SP = (Flags >> 5) & 0x01;
    m_PR = (Flags >> 4) & 0x01;
    m_CR = (Flags >> 3) & 0x01;
    m_SP2 = (Flags >> 2) & 0x01;
    m_TP = (Flags >> 1) & 0x01;
    m_EX = (Flags >> 0) & 0x01;
  }

  return m_AFL + 1;
}

uint32_t xTS_AdaptationField::getStuffingSize() const
{
  if (m_AFL == 0) return 0;
  uint32_t Size = 1; // Flags byte
  if (m_PR) Size += 6;
  if (m_CR) Size += 6;
  if (m_SP2) Size += 1;
  // We don't parse TP and EX lengths yet, but for the example it's enough
  if (Size > m_AFL) return 0;
  return m_AFL - Size;
}

void xTS_AdaptationField::Print() const
{
  printf(" AF: L=%2d DC=%d RA=%d SP=%d PR=%d OR=%d SP=%d TP=%d EX=%d Stuffing=%d",
    this->m_AFL,
    this->m_DC,
    this->m_RA,
    this->m_SP,
    this->m_PR,
    this->m_CR,
    this->m_SP2,
    this->m_TP,
    this->m_EX,
    this->getStuffingSize()
  );
}

void xPES_PacketHeader::Reset()
{
  m_PacketStartCodePrefix = 0;
  m_StreamId = 0;
  m_PacketLength = 0;
  m_HeaderDataLength = 0;
}

bool xPES_PacketHeader::hasExtendedHeader() const
{
  return (m_StreamId != eStreamId_program_stream_map &&
          m_StreamId != eStreamId_padding_stream &&
          m_StreamId != eStreamId_private_stream_2 &&
          m_StreamId != eStreamId_ECM &&
          m_StreamId != eStreamId_EMM &&
          m_StreamId != eStreamId_program_stream_directory &&
          m_StreamId != eStreamId_DSMCC_stream &&
          m_StreamId != eStreamId_ITUT_H222_1_type_E);
}

int32_t xPES_PacketHeader::Parse(const uint8_t* Input)
{
  const uint32_t* HeadPtr = (uint32_t*)Input;
  const uint32_t Header = xSwapBytes32(*HeadPtr);

  m_PacketStartCodePrefix = (Header >> 8) & 0x00FFFFFF; // Packet Start Code Prefix (24 bits)
  m_StreamId = uint8_t(Header & 0x000000FF);     // Stream ID (8 bits)

  // The Packet Length field is located immediately after the Stream ID, so we need to read the next 2 bytes
  const uint16_t* LengthPtr = (uint16_t*)(Input + 4); // Move pointer to the Packet Length field
  m_PacketLength = xSwapBytes16(*LengthPtr); // Packet Length (16 bits)

  if (hasExtendedHeader())
  {
    m_HeaderDataLength = Input[8];
  }

  return getTotalHeaderLength();
}

void xPES_PacketHeader::Print() const
{
  printf("PES: PacketStartCodePrefix=%06X StreamId=%02X PacketLength=%d",
    this->m_PacketStartCodePrefix,
    this->m_StreamId,
    this->m_PacketLength
  );
}

void xPES_Assembler::Init(int32_t PID)
{
  m_PID = PID;
  xBufferReset();
}

xPES_Assembler::xPES_Assembler()
{
  m_PID = NOT_VALID;
  m_Buffer = nullptr;
  m_BufferSize = 0;
  m_DataOffset = 0;
  m_LastContinuityCounter = -1;
  m_Started = false;
  m_PESH.Reset();
}

xPES_Assembler::~xPES_Assembler()
{
  if (m_Buffer)
  {
    delete[] m_Buffer;
    m_Buffer = nullptr;
  }
}

xPES_Assembler::eResult xPES_Assembler::AbsorbPacket(const uint8_t* TransportStreamPacket, const xTS_PacketHeader* PacketHeader, const xTS_AdaptationField* AdaptationField)
{ 
  // Check if the packet PID matches the assembler's PID
  if (PacketHeader->getPacketIdentifier() != m_PID)
    return eResult::UnexpectedPID;

  // Check for transport errors
  if (PacketHeader->getTransportErrorIndicator() == 1)
  {
    xBufferReset(); // Reset assembler state on error
    return eResult::StreamPackedLost;
  }

  uint32_t HeaderSize = xTS::TS_HeaderLength;
  uint32_t AFSize = PacketHeader->hasAdaptationField() ? AdaptationField->getAdaptationFieldLength() + 1 : 0;
  uint32_t PayloadSize = xTS::TS_PacketLength - HeaderSize - AFSize;
  const uint8_t* PayloadPtr = TransportStreamPacket + HeaderSize + AFSize;

  // Handle payload unit start indicator
  if (PacketHeader->getPayloadUnitStartIndicator() == 1)
  {
    if (m_Started) return eResult::AssemblingFinished;
    
    xBufferReset();
    m_Started = true;
    m_LastContinuityCounter = PacketHeader->getContinuityCounter();
    
    // Parse PES header from the payload of the TS packet
    m_PESH.Parse(PayloadPtr);
    
    if (PayloadSize >= xTS::PES_HeaderLength)
    {
       xBufferAppend(PayloadPtr + xTS::PES_HeaderLength, PayloadSize - xTS::PES_HeaderLength);
    }
    
    return eResult::AssemblingStarted;
  }
  else if (m_Started)
  {
    // Continuity counter check
    if (((m_LastContinuityCounter + 1) & 0x0F) != PacketHeader->getContinuityCounter())
    {
      xBufferReset();
      return eResult::StreamPackedLost;
    }
    m_LastContinuityCounter = PacketHeader->getContinuityCounter();

    // Continue assembling PES packet
    if (PayloadSize > 0)
    {
      xBufferAppend(PayloadPtr, PayloadSize);
    }
    
    if (m_PESH.getPacketLength() != 0 && m_DataOffset >= m_PESH.getPacketLength())
    {
       m_Started = false; // Mark as finished, but keep buffer!
       return eResult::AssemblingFinished;
    }
    
    return eResult::AssemblingContinue;
  }

  return eResult::UnexpectedPID; // No valid assembly in progress and no start indicator
}

void xPES_Assembler::xBufferReset()
{
  m_DataOffset = 0;
  m_Started = false;
  m_LastContinuityCounter = -1;
  m_PESH.Reset();
}

void xPES_Assembler::xBufferAppend(const uint8_t* Data, int32_t Size)
{
  if (Size <= 0) return;

  if (m_DataOffset + Size > m_BufferSize)
  {
    uint32_t NewSize = m_BufferSize == 0 ? 65536 : m_BufferSize * 2;
    while (m_DataOffset + Size > NewSize) NewSize *= 2;
    
    uint8_t* NewBuffer = new uint8_t[NewSize];
    if (m_Buffer)
    {
      memcpy(NewBuffer, m_Buffer, m_DataOffset);
      delete[] m_Buffer;
    }
    m_Buffer = NewBuffer;
    m_BufferSize = NewSize;
  }
  
  memcpy(m_Buffer + m_DataOffset, Data, Size);
  m_DataOffset += Size;
}