#include "application/DrawBufferWin32.h"

DrawBufferWin32::~DrawBufferWin32()
{
   CleanUp();
}

//---------------------------------------------------------------------------------------------------------------------

void DrawBufferWin32::SetSize( int32_t const width, int32_t const height )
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

void DrawBufferWin32::Present( void* deviceContext ) const
{
   HDC const hdc = reinterpret_cast<HDC>(deviceContext);
   ::SelectObject( mBufferDC, mhBitmap );
   ::BitBlt( hdc, 0, 0, static_cast<int>(mWidth), static_cast<int>(mHeight), mBufferDC, 0, 0, SRCCOPY );
}

//---------------------------------------------------------------------------------------------------------------------

void DrawBufferWin32::CleanUp()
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

//---------------------------------------------------------------------------------------------------------------------
