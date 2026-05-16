#include "tsCommon.h"
#include "tsTransportStream.h"
#include <map>

//=============================================================================================================================================================================

int main(int argc, char *argv[])
{
  if (argc < 2)
  {
    printf("Usage: %s input.ts\n", argv[0]);
    return EXIT_FAILURE;
  }

  FILE *file = fopen(argv[1], "rb");
  if (!file)
  {
    printf("Cannot open file\n");
    return EXIT_FAILURE;
  }

  FILE *outFile = fopen("PID136.mp2", "wb");
  if (!outFile)
  {
    printf("Cannot open output file\n");
    fclose(file);
    return EXIT_FAILURE;
  }

  uint8_t TS_PacketBuffer[xTS::TS_PacketLength];
  xTS_PacketHeader TS_PacketHeader;
  xTS_AdaptationField TS_AdaptationField;
  int32_t TS_PacketId = 0;

  std::map<uint16_t, xPES_Assembler *> PES_Assemblers;

  while (fread(TS_PacketBuffer, 1, xTS::TS_PacketLength, file) == xTS::TS_PacketLength)
  {
    TS_PacketHeader.Reset();
    TS_PacketHeader.Parse(TS_PacketBuffer);

    printf("%010d ", TS_PacketId);
    TS_PacketHeader.Print();

    if (TS_PacketHeader.hasAdaptationField())
    {
      TS_AdaptationField.Reset();
      TS_AdaptationField.Parse(TS_PacketBuffer + 4, TS_PacketHeader.getAdaptationFieldControl());
      TS_AdaptationField.Print();
    }

    uint16_t PID = TS_PacketHeader.getPacketIdentifier();
    // We care about PIDs that can carry PES (not the predefined SI tables in general, but let's be flexible)
    if (PID != 0x1FFF && PID != 0 && PID != 4096 && PID != 17)
    {
      if (PES_Assemblers.find(PID) == PES_Assemblers.end())
      {
        PES_Assemblers[PID] = new xPES_Assembler();
        PES_Assemblers[PID]->Init(PID);
      }

      uint32_t OldLen = PES_Assemblers[PID]->getNumPacketBytes();
      xPES_Assembler::eResult Result = PES_Assemblers[PID]->AbsorbPacket(TS_PacketBuffer, &TS_PacketHeader, &TS_AdaptationField);

      if (Result == xPES_Assembler::eResult::AssemblingFinished)
      {
        printf(" Finished PES: Len=%d", PES_Assemblers[PID]->getNumPacketBytes() + 6);

        if (PID == 136)
        {
          const xPES_PacketHeader &PESH = PES_Assemblers[PID]->getPESH();
          uint32_t HeaderLen = PESH.getTotalHeaderLength();
          uint32_t PayloadOffset = HeaderLen - 6;
          if (PES_Assemblers[PID]->getNumPacketBytes() > PayloadOffset)
          {
            uint32_t PayloadSize = PES_Assemblers[PID]->getNumPacketBytes() - PayloadOffset;
            fwrite(PES_Assemblers[PID]->getPacket() + PayloadOffset, 1, PayloadSize, outFile);
          }
        }

        if (TS_PacketHeader.getPayloadUnitStartIndicator() == 1)
        {
          // Re-absorb to start new one
          Result = PES_Assemblers[PID]->AbsorbPacket(TS_PacketBuffer, &TS_PacketHeader, &TS_AdaptationField);
        }
      }

      if (Result == xPES_Assembler::eResult::AssemblingStarted)
      {
        const xPES_PacketHeader &PESH = PES_Assemblers[PID]->getPESH();
        printf(" Started PES: PSCP=%d SID=%d L=%d", PESH.getPacketStartCodePrefix(), PESH.getStreamId(), PESH.getPacketLength());
      }
      else if (Result == xPES_Assembler::eResult::AssemblingContinue)
      {
        printf(" Continue");
      }
      else if (Result == xPES_Assembler::eResult::AssemblingFinished)
      {
        // This case might happen if re-absorbed packet also finishes immediately
        // But for now it's unlikely to be needed here as a separate block
      }
    }

    printf("\n");
    TS_PacketId++;
  }

  for (auto const &[pid, assembler] : PES_Assemblers)
  {
    delete assembler;
  }
  fclose(file);
  fclose(outFile);
  return EXIT_SUCCESS;
}

//=============================================================================================================================================================================