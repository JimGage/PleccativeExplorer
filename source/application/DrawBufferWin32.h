#pragma once

#ifndef DRAWBUFFERWIN32_H
#define DRAWBUFFERWIN32_H

#include "application/DrawBuffer.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

class DrawBufferWin32 final : public DrawBuffer
{
public:

   virtual ~DrawBufferWin32();

   virtual void SetSize( int32_t const width, int32_t const height ) override;
   virtual void Present( void* deviceContext ) const override;

private:

   void CleanUp();

   HDC mBufferDC{ 0 };
   HBITMAP mhBitmap{ 0 };
};

#endif