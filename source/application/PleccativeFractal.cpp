#include "application/PleccativeFractal.h"

#include "math/ComplexPf.h"
#include "math/ComplexPd.h"
#include "math/Vector2i.h"

#include "application/MandelbrotFractal.h"

#include <cmath>
#include <numbers>
#include <complex>

namespace
{
   constexpr float kStartLeft = -2.5f;
   constexpr float kStartRight = 1.5f;
   constexpr float kStartTop = -2.f;
   constexpr float kStartBottom = 2.f;
}

 #define SUPPORT_PERTURBATION() 0

//---------------------------------------------------------------------------------------------------------------------

PleccativeFractal::PleccativeFractal()
   : mCenter( (kStartLeft + kStartRight) / 2.f,
              (kStartTop + kStartBottom) / 2.f )
   , mScale( kStartRight - kStartLeft )
{
   for (int32_t i = 0; i < skPaletteSize; ++i)
   {
      double const theta = 2.f * std::numbers::pi * i / skPaletteSize;

      auto to_color_int = []( double const c )
         {
            return static_cast<uint8_t>( c * 255 );
         };

      if (i & 1)
      {
         mPalette[i][0] = 255 - to_color_int( ( 1.f + std::sin( theta * 1.f ) ) * 0.5f );
         mPalette[i][1] = 255 - to_color_int( ( 1.f + std::sin( theta * 7.f ) ) * 0.5f );
         mPalette[i][2] = 255 - to_color_int( ( 1.f + std::sin( theta * 3.f ) ) * 0.5f );
      }
      else
      {
         mPalette[i][0] = 255 - to_color_int( (1.f + std::sin( theta * 1.f + 0.2f )) * 0.5f );
         mPalette[i][1] = 255 - to_color_int( (1.f + std::sin( theta * 7.f + 0.2f )) * 0.5f );
         mPalette[i][2] = 255 - to_color_int( (1.f + std::sin( theta * 3.f + 0.2f )) * 0.5f );
      }
   }


#if SUPPORT_PERTURBATION()
   mpFractalLow = std::unique_ptr< IFractal< float > >( new MandelbrotFractalDeep< float > );
   mpFractalHigh = std::unique_ptr< IFractal< double > >( new MandelbrotFractalDeep< double > );
#else
   mpFractalLow = std::unique_ptr< IFractal< float > >( new MandelbrotFractal< float > );
   mpFractalHigh = std::unique_ptr< IFractal< double > >( new MandelbrotFractal< double > );
#endif

   // jobs
   uint32_t const numProcessors = std::thread::hardware_concurrency();

   for (uint32_t i = 0; i < numProcessors; ++i)
   {
      mThreads.emplace_back( [&]() { ThreadFunction(); } );
   }

}

//---------------------------------------------------------------------------------------------------------------------

PleccativeFractal::~PleccativeFractal()
{
   CancelAllJobsAndWait();
   mShutdown = true;
   mSleepControl.notify_all();

   // shutdown all of the threads
   for (std::thread& threadObj : mThreads)
   {
      if (threadObj.joinable())
      {
         threadObj.join();
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

uint32_t PleccativeFractal::GetIterationCount( double const x, double const y ) const
{
   // Need to look into Perturbation
   // https://medium.com/@michaelstebel/how-perturbation-theory-and-the-taylor-series-make-extreme-fractal-zooms-possible-2dfa9515b8cc
   // https://philthompson.me/2022/Perturbation-Theory-and-the-Mandelbrot-set.html
   // https://en.wikibooks.org/wiki/Fractals/perturbation


   uint32_t iteration = 0;

   if (mMode == EMode::PleccativeMandelbrot)
   {
      if (mScale < 0.0001)
      {
         ComplexPd const c = ComplexPd::FromVector2d( Vector2d( x, y ) );
         ComplexPd z = ComplexPd::Zero();

         for (; iteration < mMaxIterations; ++iteration)
         {
            z = z * z + c;
            // why 9? because of the 1.5x multiplier?
            // (2 * 1.5) ^2 = 9
            // I will try and figure this out later
            if (z.GetMagnitudeSquared() > 9.f)
            {
               break;
            }
         }
      }
      else
      {
         ComplexPf const c = ComplexPf::FromVector2f( Vector2f( static_cast<float>( x ), static_cast<float>( y ) ) );
         ComplexPf z = ComplexPf::Zero();

         for (; iteration < mMaxIterations; ++iteration)
         {
            z = z * z + c;
            // why 9? because of the 1.5x multiplier?
            // (2 * 1.5) ^2 = 9
            // I will try and figure this out later
            if (z.GetMagnitudeSquared() > 9.f)
            {
               break;
            }
         }
      }
   }
   else if (mMode == EMode::PleccativeMandelbrotCartesianLength)
   {
      if (mScale < 0.0001)
      {
         ComplexPd const c = ComplexPd::FromVector2d( Vector2d( x, y ) );
         ComplexPd z = ComplexPd::Zero();

         for (; iteration < mMaxIterations; ++iteration)
         {
            z = z * z + c;
            if (z.ToVector2d().GetMagnitudeSquared() > 4.f)
            {
               break;
            }
         }
      }
      else
      {
         ComplexPf const c = ComplexPf::FromVector2f( Vector2f( static_cast<float>(x), static_cast<float>(y) ) );
         ComplexPf z = ComplexPf::Zero();

         for (; iteration < mMaxIterations; ++iteration)
         {
            z = z * z + c;
            if (z.ToVector2f().GetMagnitudeSquared() > 4.f)
            {
               break;
            }
         }
      }
   }
   else if (mMode == EMode::ComplexMandelbrot)
   {
#if SUPPORT_PERTURBATION()
      iteration = mpFractalLow->GetIterationCount( static_cast<float>(x - mCenter.GetX()), static_cast<float>(y - mCenter.GetY()), mMaxIterations );
#else
      iteration = mpFractalLow->GetIterationCount( static_cast<float>(x), static_cast<float>(y), mMaxIterations );
#endif
   }
   else if (mMode == EMode::PleccativeJulia)
   {
      ComplexPd const c = ComplexPd::FromVector2d( mJuliaValue );
      ComplexPd z = ComplexPd::FromVector2d( Vector2d( x, y ) );

      for (; iteration < mMaxIterations; ++iteration)
      {
         z = z * z + c;
         // why 9? because of the 1.5x multiplier?
         // (2 * 1.5) ^2 = 9
         // I will try and figure this out later
         if (z.GetMagnitudeSquared() > 9.f)
         {
            break;
         }
      }
   }
   else if (mMode == EMode::ComplexJulia)
   {
      std::complex const c( mJuliaValue.GetX(), mJuliaValue.GetY());
      std::complex z( x, y );

      for (; iteration < mMaxIterations; ++iteration)
      {
         z = z * z + c;
         if (std::abs( z ) > 2.f)
         {
            break;
         }
      }
   }

   return iteration;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::ThreadFunction()
{
   while (mShutdown == false)
   {
      WorkArea* pWorkArea = NextWorkArea();

      if (pWorkArea != nullptr)
      {
         int32_t pixelSize = mPixelSize;

         double y = pWorkArea->mYValue;
         for (uint32_t j = pWorkArea->mVStart; j < pWorkArea->mVEnd; j += pixelSize, y = y + pWorkArea->mYDelta)
         {
            // break out early
            if (mCancelJobs.load() == true)
            {
               break;
            }

            double x = pWorkArea->mXValue;
            for (uint32_t i = pWorkArea->mHStart; i < pWorkArea->mHEnd; i += pixelSize, x = x + pWorkArea->mXDelta)
            {
#if SHOW_AXES()
               ComplexPf const c = ComplexPf::FromVector2f( Vector2f( static_cast<float>(x), static_cast<float>(y) ) );

               for (int32_t u = 0; u < pixelSize; ++u)
               {
                  for (int32_t v = 0; v < pixelSize; ++v)
                  {
                     mDrawBuffer.SetPixel( i + u, j + v,
                                           static_cast<uint8_t>( 5 * std::floor( c.GetPositive() ) ),
                                           static_cast<uint8_t>( 5 * std::floor( c.GetOmegative() ) ),
                                           static_cast<uint8_t>( 5 * std::floor( c.GetPleccative() ) ) );
                  }
               }
#else
               uint32_t const iteration = GetIterationCount( x, y );
               for (int32_t u = 0; u < pixelSize; ++u)
               {
                  for (int32_t v = 0; v < pixelSize; ++v)
                  {
                     if (iteration == mMaxIterations)
                     {
                        mDrawBuffer.SetPixel( i + u, j + v, 0, 0, 0 );
                     }
                     else
                     {
                        uint32_t const paletteIndex = iteration & (skPaletteSize-1);
                        mDrawBuffer.SetPixel( i + u, j + v,
                                              mPalette[paletteIndex][0],
                                              mPalette[paletteIndex][1],
                                              mPalette[paletteIndex][2]
                        );
                     }
                  }
               }
#endif
            }
         }

         pWorkArea->mDone = true;
      }
      else
      {
         if (!mShutdown)
         {
            std::unique_lock<std::mutex> lock( mSleepControlMutex );
            mSleepControl.wait( lock );
         }
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

Vector2d PleccativeFractal::ScreenToField( int32_t const x, int32_t const y ) const
{
   return ScreenToField( mWidth, mHeight, x, y );
}

//---------------------------------------------------------------------------------------------------------------------

Vector2d PleccativeFractal::ScreenToField( int32_t const width, int32_t const height, int32_t const x, int32_t const y ) const
{
   double const ratio = static_cast<double>(width) / height;
   double const hScale = width < height ? mScale : mScale * ratio;
   double const vScale = width < height ? mScale / ratio : mScale;

   double const left = mCenter.GetX() - hScale * 0.5f;
   double const top = mCenter.GetY() - vScale * 0.5f;

   double const hDelta = hScale / width;
   double const vDelta = vScale / height;

   return Vector2d( hDelta * x + left, vDelta * y + top );
}

//---------------------------------------------------------------------------------------------------------------------

Vector2i PleccativeFractal::FieldToScreen( Vector2d const& point ) const
{
   return FieldToScreen( mWidth, mHeight, point );
}

//---------------------------------------------------------------------------------------------------------------------

Vector2i PleccativeFractal::FieldToScreen( int32_t const width, int32_t const height, Vector2d const& point ) const
{
   double const ratio = static_cast<double>(width) / height;
   double const hScale = width < height ? mScale : mScale * ratio;
   double const vScale = width < height ? mScale / ratio : mScale;

   double const left = mCenter.GetX() - hScale * 0.5f;
   double const top = mCenter.GetY() - vScale * 0.5f;

   double const hDelta = width / hScale;
   double const vDelta = height / vScale;

   return Vector2i( static_cast<int32_t>( (point.GetX() - left) * hDelta ),
                    static_cast<int32_t>( (point.GetY() - top) * vDelta ) );
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::DrawFractal()
{
   if (IsDone() && mPixelSize > 1 )
   {
      mPixelSize >>= 1;

      double const ratio = static_cast<double>(mWidth) / mHeight;
      double const hScale = mWidth < mHeight ? mScale : mScale * ratio;
      double const vScale = mWidth < mHeight ? mScale / ratio : mScale;

      double const left = mCenter.GetX() - hScale * 0.5;
      double const top = mCenter.GetY() - vScale * 0.5;

      int32_t const pixelSize = mPixelSize;

      double const hDelta = (hScale / mWidth) * pixelSize;
      double const vDelta = (vScale / mHeight) * pixelSize;

      {
         std::lock_guard<std::mutex> lock( mJobMutex );

         mWorkAreas.clear();
         mCurrentWorkArea = 0;
         mCancelJobs = false;

         // more work areas make the UI more responsive, but can be slightly more expensive
         constexpr uint32_t const skJobCoreMultiplier = 6;

         uint32_t const jobCount = std::thread::hardware_concurrency() * skJobCoreMultiplier;

         uint32_t const edgeJobCount = static_cast<uint32_t>(std::max( std::sqrt( static_cast<float>(jobCount) ), 1.f ));

         uint32_t const hStepSize = std::max( 1u, (mWidth / edgeJobCount / pixelSize) * pixelSize );
         uint32_t const vStepSize = std::max( 1u, (mHeight / edgeJobCount / pixelSize) * pixelSize );

         for (uint32_t y = 0; y < mHeight; y += vStepSize)
         {
            for (uint32_t x = 0; x < mWidth; x += hStepSize)
            {
               mWorkAreas.push_back( std::make_shared< WorkArea >( x, std::min( mWidth, x + hStepSize ),
                                                                   y, std::min( mHeight, y + vStepSize ),
                                                                   (x / pixelSize) * hDelta + left, hDelta,
                                                                   (y / pixelSize) * vDelta + top, vDelta
               ) );
            }
         }

         mSleepControl.notify_all();
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

std::vector< Vector2d > PleccativeFractal::GenerateEscape( Vector2d const& point ) const
{
   std::vector< Vector2d > results;
   results.reserve( 256 );

   results.push_back( point );

   if (mMode == EMode::ComplexJulia || mMode == EMode::ComplexMandelbrot)
   {
      std::complex c( 0.0, 0.0 );
      std::complex z( 0.0, 0.0 );
      if (mMode == EMode::ComplexJulia)
      {
         c = std::complex( mJuliaValue.GetX(), mJuliaValue.GetY() );
         z = std::complex( point.GetX(), point.GetY() );
      }
      else
      {
         c = std::complex( point.GetX(), point.GetY() );
      }

      for (int32_t i = 0; i < 256; ++i)
      {
         z = z * z + c;
         results.emplace_back( z.real(), z.imag() );
         if (std::abs( z ) > 50.f)
         {
            break;
         }
      }
   }
   else
   {
      ComplexPd c = ComplexPd::Zero();
      ComplexPd z = ComplexPd::Zero();

      if (mMode == EMode::ComplexJulia)
      {
         c = ComplexPd::FromVector2d( mJuliaValue );
         z = ComplexPd::FromVector2d( point );
      }
      else
      {
         c = ComplexPd::FromVector2d( point );
      }

      for (uint32_t iteration = 0; iteration < 256; ++iteration)
      {
         z = z * z + c;
         results.push_back( z.ToVector2d() );
         if (z.GetMagnitudeSquared() > 250.f)
         {
            break;
         }
      }
   }

   return results;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::SetSize( uint32_t const width, uint32_t const height )
{
   CancelAllJobsAndWait();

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

Vector2d const& PleccativeFractal::GetCenter() const
{
   return mCenter;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::SetCenter( Vector2d const& center )
{
   CancelAllJobsAndWait();
   mCenter = center;

   mpFractalLow->SetCenter( HighPrecisionFloat::FromFloatDouble( mCenter.GetX() ),
                            HighPrecisionFloat::FromFloatDouble( mCenter.GetY() ),
                            HighPrecisionFloat::FromFloatDouble( mScale ),
                            mMaxIterations );

   mpFractalHigh->SetCenter( HighPrecisionFloat::FromFloatDouble( mCenter.GetX() ),
                             HighPrecisionFloat::FromFloatDouble( mCenter.GetY() ),
                             HighPrecisionFloat::FromFloatDouble( mScale ),
                             mMaxIterations );
}

//---------------------------------------------------------------------------------------------------------------------

double PleccativeFractal::GetScale() const
{
   return mScale;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::SetScale( double const scale )
{
   CancelAllJobsAndWait();
   mScale = scale;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::SetMode( EMode const mode )
{
   CancelAllJobsAndWait();
   mMode = mode;
}

//---------------------------------------------------------------------------------------------------------------------

EMode PleccativeFractal::GetMode() const
{
   return mMode;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::SetJuliaValue( Vector2d const& juliaValue )
{
   CancelAllJobsAndWait();
   mJuliaValue = juliaValue;
}

//---------------------------------------------------------------------------------------------------------------------

WorkArea* PleccativeFractal::NextWorkArea()
{
   std::lock_guard<std::mutex> lock( mJobMutex );

   if (!mWorkAreas.empty())
   {
      if (mCurrentWorkArea < mWorkAreas.size())
      {
         return mWorkAreas[mCurrentWorkArea++].get();
      }
   }

   return nullptr;
}

//---------------------------------------------------------------------------------------------------------------------

bool PleccativeFractal::IsDone() const
{
   for (std::shared_ptr<WorkArea> const& workArea : mWorkAreas)
   {
      if (!workArea->mDone)
      {
         return false;
      }
   }

   return true;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::CancelAllJobs()
{
   // just declare remaining jobs done
   std::lock_guard<std::mutex> lock( mJobMutex );
   while (mCurrentWorkArea < mWorkAreas.size())
   {
      mWorkAreas[mCurrentWorkArea++]->mDone = true;;
   }
   // signal that all of the jobs shouldn't finish
   mCancelJobs = true;
}

//---------------------------------------------------------------------------------------------------------------------

void PleccativeFractal::CancelAllJobsAndWait()
{
   CancelAllJobs();

   while (!IsDone())
   {
      std::this_thread::yield();
   }

   mCancelJobs = false;
   mPixelSize = 4 << 1;
}

//---------------------------------------------------------------------------------------------------------------------

