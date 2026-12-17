#include "PleccativeFractal.h"

#include "ComplexPf.h"
#include "Vector2i.h"

#include <cmath>
#include <numbers>

#define SHOW_AXES() 0

namespace
{
   constexpr float kStartLeft = -4.f;
   constexpr float kStartRight = 4.f;
   constexpr float kStartTop = -4.f;
   constexpr float kStartBottom = 4.f;
}

//---------------------------------------------------------------------------------------------------------------------

PleccativeFractal::PleccativeFractal()
   : mCenter( (kStartLeft + kStartRight) / 2.f,
              (kStartTop + kStartBottom) / 2.f )
   , mScale( kStartRight - kStartLeft )
{
   for (int32_t i = 0; i < 256; ++i)
   {
      if (i & 1)
      {
         mPalette[i][0] = 255 - static_cast<uint8_t>(i*3);
         mPalette[i][1] = 255 - static_cast<uint8_t>(i*2);
         mPalette[i][2] = 255 - static_cast<uint8_t>(i);
      }
      else
      {
         mPalette[i][0] = 255 - static_cast<uint8_t>( i * 3 + 20);
         mPalette[i][1] = 255 - static_cast<uint8_t>(i * 2 + 20);
         mPalette[i][2] = 255 - static_cast<uint8_t>(i + 20);
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

Vector2f PleccativeFractal::ScreenToField( int32_t const x, int32_t const y ) const
{
   return ScreenToField( mWidth, mHeight, x, y );
}

//---------------------------------------------------------------------------------------------------------------------

Vector2f PleccativeFractal::ScreenToField( int32_t const width, int32_t const height, int32_t const x, int32_t const y ) const
{
   float const ratio = static_cast<float>(width) / height;
   float const hScale = width < height ? mScale : mScale * ratio;
   float const vScale = width < height ? mScale / ratio : mScale;

   float const left = mCenter.GetX() - hScale * 0.5f;
   float const top = mCenter.GetY() - vScale * 0.5f;

   float const hDelta = hScale / width;
   float const vDelta = vScale / height;

   return Vector2f( hDelta * x + left, vDelta * y + top );
}

//---------------------------------------------------------------------------------------------------------------------

Vector2i PleccativeFractal::FieldToScreen( Vector2f const& point ) const
{
   return FieldToScreen( mWidth, mHeight, point );
}

//---------------------------------------------------------------------------------------------------------------------

Vector2i PleccativeFractal::FieldToScreen( int32_t const width, int32_t const height, Vector2f const& point ) const
{
   float const ratio = static_cast<float>(width) / height;
   float const hScale = width < height ? mScale : mScale * ratio;
   float const vScale = width < height ? mScale / ratio : mScale;

   float const left = mCenter.GetX() - hScale * 0.5f;
   float const top = mCenter.GetY() - vScale * 0.5f;

   float const hDelta = width / hScale;
   float const vDelta = height / vScale;

   return Vector2i( static_cast<int32_t>( (point.GetX() - left) * hDelta ),
                    static_cast<int32_t>( (point.GetY() - top) * vDelta ) );
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::DrawFractal()
{
   float const ratio = static_cast<float>(mWidth) / mHeight;
   float const hScale = mWidth < mHeight ? mScale : mScale * ratio;
   float const vScale = mWidth < mHeight ? mScale / ratio : mScale;

   float const left = mCenter.GetX() - hScale * 0.5f;
   float const top = mCenter.GetY() - vScale * 0.5f;

   float const hDelta = hScale / mWidth;
   float const vDelta = vScale / mHeight;

   for (uint32_t j = 0; j < mHeight; ++j)
   {
      for (uint32_t i = 0; i < mWidth; ++i)
      {
#if SHOW_AXES()
         float const x = hDelta * i + left;
         float const y = vDelta * j + top;

         ComplexPf const c = ComplexPf::FromVector2f( Vector2f( x, y ) );

         mDrawBuffer.SetPixel( i, j, 
                               static_cast<uint8_t>( 25 * std::floor( c.GetPositive() )), 
                               static_cast<uint8_t>( 25 * std::floor( c.GetOmegative() )), 
                               static_cast<uint8_t>( 25 * std::floor( c.GetPleccative() ) ));

#else
         float const x = hDelta * i + left;
         float const y = vDelta * j + top;
         ComplexPf const c = ComplexPf::FromVector2f( Vector2f( x, y ) );
         ComplexPf z = ComplexPf::Zero();

         uint32_t iteration = 0;
         for (; iteration < mMaxIterations; ++iteration)
         {
            z = z * z + c;
            // why 9? because of the 1.5x multiplier?
            // (2 * 1.5) ^2 = 9
            // I will try and figure this out later
            if (z.MagSquared() > 9.f)
            {
               break;
            }
         }

         if (iteration == mMaxIterations)
         {
            mDrawBuffer.SetPixel( i, j, 0, 0, 0 );
         }
         else
         {
            mDrawBuffer.SetPixel( i, j, mPalette[iteration & 255][0], mPalette[iteration & 255][1], mPalette[iteration & 255][2] );
         }

#endif
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

#if DRAW_ESCAPE()
void PleccativeFractal::DrawEscape( HDC dc, int32_t const x, int32_t const y ) const
{
   HPEN pen = ::CreatePen( PS_SOLID, 1, RGB( 63, 63, 128 ) );
   HBRUSH brush = ::CreateSolidBrush( RGB( 255, 255, 200 ) );
   ::SelectObject( dc, pen );
   ::SelectObject( dc, brush );

   ComplexPf const c = ComplexPf::FromVector2f( ScreenToField( x, y ) );
   ComplexPf z = c;

   
   for ( uint32_t iteration = 0; iteration < 255; ++iteration)
   {
      Vector2i const drawPosition = FieldToScreen( z.ToVector2f() );
      if (iteration == 0)
      {
         ::MoveToEx( dc, drawPosition.GetX(), drawPosition.GetY(), nullptr );
      }
      else
      {
         ::LineTo( dc, drawPosition.GetX(), drawPosition.GetY() );
      }

      z = z * z + c;

       if (z.AsNormalized().Magnitude() > 100.f)
       {
          break;
       }
   }

   {
      Vector2i const drawPosition = FieldToScreen( c.ToVector2f() );

      int32_t const radius = 5;

      int32_t x1 = drawPosition.GetX() - radius;
      int32_t y1 = drawPosition.GetY() - radius;
      int32_t x2 = drawPosition.GetX() + radius;
      int32_t y2 = drawPosition.GetY() + radius;

      ::Ellipse( dc, x1, y1, x2, y2 );
   }

   ::DeleteObject( pen );
   ::DeleteObject( brush );
}
#endif

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::SetSize( uint32_t const width, uint32_t const height )
{
   mWidth = width;
   mHeight = height;
   mDrawBuffer.SetSize( width, height );
}

//---------------------------------------------------------------------------------------------------------------------

DrawBuffer const & PleccativeFractal::GetDrawBuffer() const
{
   return mDrawBuffer;
}

//---------------------------------------------------------------------------------------------------------------------

Vector2f const& PleccativeFractal::GetCenter() const
{
   return mCenter;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::SetCenter( Vector2f const& center )
{
   mCenter = center;
}

//---------------------------------------------------------------------------------------------------------------------

float PleccativeFractal::GetScale() const
{
   return mScale;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::SetScale( float const scale )
{
   mScale = scale;
}

//---------------------------------------------------------------------------------------------------------------------
