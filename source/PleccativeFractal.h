#pragma once

#ifndef PLECCATIVEFRACTAL_H
#define PLECCATIVEFRACTAL_H

#include "DrawBuffer.h"
#include "Vector2f.h"

#define DRAW_ESCAPE() 0

#if DRAW_ESCAPE()
#include <windows.h>
#endif

class Vector2i;

class PleccativeFractal final
{
public:

   PleccativeFractal();

   Vector2f ScreenToField( int32_t const x, int32_t const y ) const;
   Vector2i FieldToScreen( Vector2f const& point ) const;

   Vector2f ScreenToField( int32_t const width, int32_t const height, int32_t const x, int32_t const y ) const;
   Vector2i FieldToScreen( int32_t const width, int32_t const height, Vector2f const& point ) const;

   Vector2f const& GetCenter() const;
   void SetCenter( Vector2f const& center );

   float GetScale() const;
   void SetScale( float const scale );


   void DrawFractal();
   void SetSize( uint32_t const width, uint32_t const height );
   DrawBuffer const & GetDrawBuffer() const;

#if DRAW_ESCAPE()
   void DrawEscape( HDC dc, int32_t const x, int32_t const y ) const;
#endif

private:
   Vector2f mCenter{ Vector2f( 0.f, 0.f ) };
   float mScale{ 1.f };
   uint32_t mMaxIterations{ 255 };

   uint32_t mWidth{};
   uint32_t mHeight{};

   DrawBuffer mDrawBuffer;


   uint8_t mPalette[256][3] = {};
};

#endif