#pragma once

#ifndef DRAWBUFFER_H
#define DRAWBUFFER_H

#include <stdint.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

class DrawBuffer final
{
public:
   DrawBuffer() = default;
   ~DrawBuffer();

   void SetSize( int32_t const width, int32_t const height );

   void SetPixel( uint32_t const x, uint32_t const y, uint8_t const r, uint8_t const g, uint8_t const b );

   void Present( HDC dc ) const;

private:

   void CleanUp();

   DrawBuffer( DrawBuffer const& ) = delete;
   DrawBuffer( DrawBuffer&& ) = delete;
   DrawBuffer& operator=( DrawBuffer const& ) = delete;
   DrawBuffer& operator=( DrawBuffer&& ) = delete;

   uint32_t mWidth{ 0 };
   uint32_t mHeight{ 0 };

   HDC mBufferDC{ 0 };
   uint8_t* mpBitmapBuffer{ nullptr };
   HBITMAP mhBitmap{ 0 };
};

#endif
