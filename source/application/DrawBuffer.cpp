#include "application/DrawBuffer.h"


void DrawBuffer::SetPixel( uint32_t const x, uint32_t const y, uint8_t const r, uint8_t const g, uint8_t const b )
{
   if (mpBitmapBuffer && x >= 0 && y >= 0 && x < mWidth && y < mHeight)
   {
      uint32_t offset = (y * mWidth + x) * 4;

      mpBitmapBuffer[offset + 0] = b;
      mpBitmapBuffer[offset + 1] = g;
      mpBitmapBuffer[offset + 2] = r;
   }
}
