#include "tsCommon.h"
#include "tsTransportStream.h"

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

  uint8_t TS_PacketBuffer[xTS::TS_PacketLength];

  xTS_PacketHeader TS_PacketHeader;
  int32_t TS_PacketId = 0;

  xTS_AdaptationField TS_AdaptationField;


  while (fread(TS_PacketBuffer, 1, xTS::TS_PacketLength, file) == xTS::TS_PacketLength)
  {
    TS_PacketHeader.Reset();
    TS_PacketHeader.Parse(TS_PacketBuffer);

    TS_AdaptationField.Reset();
    TS_AdaptationField.Parse(TS_PacketBuffer + 4, TS_PacketHeader.getAdaptationFieldControl());

    printf("%010d ", TS_PacketId);
    TS_PacketHeader.Print();
    if (TS_PacketHeader.hasAdaptationField())
    {
      TS_AdaptationField.Print();
    }
    printf("\n");

    TS_PacketId++;
  }

  fclose(file);
  return EXIT_SUCCESS;
}

//============================================================================================================================================================================= 