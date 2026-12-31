#pragma once

#ifndef DRAWBUFFER_H
#define DRAWBUFFER_H

#include <stdint.h>

class DrawBuffer 
{
public:
   DrawBuffer() = default;
   virtual ~DrawBuffer() = default;

   void SetPixel( uint32_t const x, uint32_t const y, uint8_t const r, uint8_t const g, uint8_t const b );

   virtual void SetSize( int32_t const width, int32_t const height ) = 0;
   virtual void Present( void * deviceContext ) const = 0;

protected:

   uint32_t mWidth{ 0 };
   uint32_t mHeight{ 0 };

   uint8_t* mpBitmapBuffer{ nullptr };

private:
   DrawBuffer( DrawBuffer const& ) = delete;
   DrawBuffer( DrawBuffer&& ) = delete;
   DrawBuffer& operator=( DrawBuffer const& ) = delete;
   DrawBuffer& operator=( DrawBuffer&& ) = delete;
};

#endif
