#include "application/DrawBuffer.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

//---------------------------------------------------------------------------------------------------------------------


DrawBuffer::~DrawBuffer()
{
   CleanUp();
}

//---------------------------------------------------------------------------------------------------------------------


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

//---------------------------------------------------------------------------------------------------------------------


void DrawBuffer::SetSize( int32_t const width, int32_t const height )
{
   CleanUp();

   int32_t const alignedWidth = (width + 3) & ~3;

   mWidth = alignedWidth;
   mHeight = height;

   BITMAPINFOHEADER const bitMapInfo =
   {
      sizeof( BITMAPINFOHEADER ),
      alignedWidth,
      -height,
      1,         // planes
      32,        // bit count
      BI_RGB,    // compression
      0,         // biSizeImage
      0,         // biXPelsPermeter
      0,         // biYPelsPerMeter
      0,         // biClrUsed
      0          // biClrImportant
   };

   mBufferDC = ::CreateCompatibleDC( nullptr );
   mhBitmap = ::CreateDIBSection( mBufferDC,
                                  reinterpret_cast<BITMAPINFO const*>(&bitMapInfo),
                                  DIB_RGB_COLORS,
                                  reinterpret_cast<void**>(&mpBitmapBuffer),
                                  nullptr,
                                  0 );
}

//---------------------------------------------------------------------------------------------------------------------


void DrawBuffer::Present( HDC const hdc ) const
{
   ::SelectObject( mBufferDC, mhBitmap );
   ::BitBlt( hdc, 0, 0, static_cast<int>(mWidth), static_cast<int>(mHeight), mBufferDC, 0, 0, SRCCOPY );
}

//---------------------------------------------------------------------------------------------------------------------


void DrawBuffer::CleanUp()
{
   if (mhBitmap)
   {
      ::DeleteObject( mhBitmap );
      mpBitmapBuffer = nullptr;
   }

   if (mBufferDC)
   {
      ::DeleteDC( mBufferDC );
   }
}
