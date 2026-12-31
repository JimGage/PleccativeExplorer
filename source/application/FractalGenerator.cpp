#include "application/FractalGenerator.h"

#include "application/JuliaFractal.h"
#include "application/MandelbrotFractal.h"
#include "application/PleccativeJuliaFractal.h"
#include "application/PleccativeMandelbrotFractal.h"

#include "math/ComplexPf.h"
#include "math/ComplexPd.h"
#include "math/Vector2i.h"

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

//---------------------------------------------------------------------------------------------------------------------

FractalGenerator::FractalGenerator(std::shared_ptr<DrawBuffer> const & pDrawBuffer)
   : mCenter( HighPrecisionFloat::FromFloatDouble( (kStartLeft + kStartRight) / 2.f ),
              HighPrecisionFloat::FromFloatDouble( (kStartTop + kStartBottom) / 2.f ) )
   , mScale( HighPrecisionFloat::FromFloatDouble( kStartRight - kStartLeft ) )
   , mpDrawBuffer( pDrawBuffer )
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

   // jobs
   uint32_t const numProcessors = std::max( 1u, std::thread::hardware_concurrency() - 1);

   for (uint32_t i = 0; i < numProcessors; ++i)
   {
      mThreads.emplace_back( [&]() { ThreadFunction(); } );
   }
   SetMode( mMode );
}

//---------------------------------------------------------------------------------------------------------------------

FractalGenerator::~FractalGenerator()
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

uint32_t FractalGenerator::GetIterationCount( HighPrecisionComplex const & position ) const
{
   return mpFractal->GetIterationCount( position, mMaxIterations );
}

//---------------------------------------------------------------------------------------------------------------------

void FractalGenerator::ThreadFunction()
{
   while (mShutdown == false)
   {
      WorkArea* pWorkArea = NextWorkArea();

      if (pWorkArea != nullptr)
      {
         int32_t pixelSize = mPixelSize;

         HighPrecisionFloat y = pWorkArea->mYValue;
         for (uint32_t j = pWorkArea->mVStart; j < pWorkArea->mVEnd; j += pixelSize, y = y + pWorkArea->mYDelta)
         {
            // break out early
            if (mCancelJobs.load() == true)
            {
               break;
            }

            HighPrecisionFloat x = pWorkArea->mXValue;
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
               uint32_t const iteration = GetIterationCount( HighPrecisionComplex( x, y ) );

               for (int32_t u = 0; u < pixelSize; ++u)
               {
                  for (int32_t v = 0; v < pixelSize; ++v)
                  {
                     if (iteration == mMaxIterations)
                     {
                        mpDrawBuffer->SetPixel( i + u, j + v, 0, 0, 0 );
                     }
                     else
                     {
                        uint32_t const paletteIndex = iteration & (skPaletteSize-1);
                        mpDrawBuffer->SetPixel( i + u, j + v,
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

HighPrecisionComplex FractalGenerator::ScreenToField( int32_t const x, int32_t const y ) const
{
   return ScreenToField( mWidth, mHeight, x, y );
}

//---------------------------------------------------------------------------------------------------------------------

HighPrecisionComplex FractalGenerator::ScreenToField( int32_t const width, int32_t const height, int32_t const x, int32_t const y ) const
{
   HighPrecisionFloat const ratio = HighPrecisionFloat::FromFloatDouble( static_cast<double>(width) / height );
   HighPrecisionFloat const hScale = width < height ? mScale : mScale * ratio;
   HighPrecisionFloat const vScale = width < height ? mScale / ratio : mScale;

   HighPrecisionFloat const left = mCenter.GetRealValue() - hScale * HighPrecisionFloat::FromFloatDouble( 0.5f );
   HighPrecisionFloat const top = mCenter.GetImaginaryValue() - vScale * HighPrecisionFloat::FromFloatDouble( 0.5f );

   HighPrecisionFloat const hDelta = hScale / HighPrecisionFloat::FromInt32( width );
   HighPrecisionFloat const vDelta = vScale / HighPrecisionFloat::FromInt32(height );

   return HighPrecisionComplex( hDelta * HighPrecisionFloat::FromInt32( x ) + left, 
                                vDelta * HighPrecisionFloat::FromInt32( y ) + top );
}

//---------------------------------------------------------------------------------------------------------------------

Vector2i FractalGenerator::FieldToScreen( HighPrecisionComplex const& point ) const
{
   return FieldToScreen( mWidth, mHeight, point );
}

//---------------------------------------------------------------------------------------------------------------------

Vector2i FractalGenerator::FieldToScreen( int32_t const width, int32_t const height, HighPrecisionComplex const& point ) const
{
   HighPrecisionFloat const ratio = HighPrecisionFloat::FromFloatDouble( static_cast<double>(width) / height );
   HighPrecisionFloat const hScale = width < height ? mScale : mScale * ratio;
   HighPrecisionFloat const vScale = width < height ? mScale / ratio : mScale;

   HighPrecisionFloat const left = mCenter.GetRealValue() - hScale * HighPrecisionFloat::FromFloatDouble( 0.5f );
   HighPrecisionFloat const top = mCenter.GetImaginaryValue() - vScale * HighPrecisionFloat::FromFloatDouble( 0.5f );

   HighPrecisionFloat const hDelta = hScale / HighPrecisionFloat::FromInt32( width );
   HighPrecisionFloat const vDelta = vScale / HighPrecisionFloat::FromInt32( height );

   return Vector2i( static_cast<int32_t>( ( (point.GetRealValue() - left) * hDelta ).AsFloatDouble()),
                    static_cast<int32_t>( ( (point.GetImaginaryValue() - top) * vDelta ).AsFloatDouble()) );
}

//---------------------------------------------------------------------------------------------------------------------

void FractalGenerator::DrawFractal()
{
   if (IsDone() && mPixelSize > 1 )
   {
      mPixelSize >>= 1;

      HighPrecisionFloat const ratio = HighPrecisionFloat::FromFloatDouble( static_cast<double>(mWidth) / mHeight );
      HighPrecisionFloat const hScale = mWidth < mHeight ? mScale : mScale * ratio;
      HighPrecisionFloat const vScale = mWidth < mHeight ? mScale / ratio : mScale;

      HighPrecisionFloat const left = mCenter.GetRealValue() - hScale * HighPrecisionFloat::FromFloatDouble( 0.5f );
      HighPrecisionFloat const top = mCenter.GetImaginaryValue() - vScale * HighPrecisionFloat::FromFloatDouble( 0.5f );

      HighPrecisionFloat const pixelSize = HighPrecisionFloat::FromInt32( mPixelSize );

      HighPrecisionFloat const hDelta = hScale / HighPrecisionFloat::FromInt32( mWidth ) * pixelSize;
      HighPrecisionFloat const vDelta = vScale / HighPrecisionFloat::FromInt32( mHeight ) * pixelSize;

      {
         std::lock_guard<std::mutex> lock( mJobMutex );

         mWorkAreas.clear();
         mCurrentWorkArea = 0;
         mCancelJobs = false;

         // more work areas make the UI more responsive, but can be slightly more expensive
         constexpr uint32_t const skJobCoreMultiplier = 6;

         uint32_t const jobCount = std::thread::hardware_concurrency() * skJobCoreMultiplier;

         uint32_t const edgeJobCount = static_cast<uint32_t>(std::max( std::sqrt( static_cast<float>(jobCount) ), 1.f ));

         uint32_t const hStepSize = std::max( 1u, (mWidth / edgeJobCount / mPixelSize) * mPixelSize );
         uint32_t const vStepSize = std::max( 1u, (mHeight / edgeJobCount / mPixelSize) * mPixelSize );

         for (uint32_t y = 0; y < mHeight; y += vStepSize)
         {
            for (uint32_t x = 0; x < mWidth; x += hStepSize)
            {
               HighPrecisionFloat const highPrecisionX = (HighPrecisionFloat::FromInt32( x ) / pixelSize) * hDelta + left;
               HighPrecisionFloat const highPrecisionY = (HighPrecisionFloat::FromInt32( y ) / pixelSize) * vDelta + top;

               mWorkAreas.push_back( std::make_shared< WorkArea >( x, std::min( mWidth, x + hStepSize ),
                                                                   y, std::min( mHeight, y + vStepSize ),
                                                                   highPrecisionX, hDelta,
                                                                   highPrecisionY, vDelta ) );
            }
         }

         mSleepControl.notify_all();
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

void FractalGenerator::SetSize( uint32_t const width, uint32_t const height )
{
   CancelAllJobsAndWait();

   mWidth = width;
   mHeight = height;
   mpDrawBuffer->SetSize( width, height );
}

//---------------------------------------------------------------------------------------------------------------------

DrawBuffer const & FractalGenerator::GetDrawBuffer() const
{
   return *mpDrawBuffer;
}

//---------------------------------------------------------------------------------------------------------------------

HighPrecisionComplex const& FractalGenerator::GetCenter() const
{
   return mCenter;
}

//---------------------------------------------------------------------------------------------------------------------

void FractalGenerator::SetCenter( HighPrecisionComplex const& center )
{
   CancelAllJobsAndWait();
   mCenter = center;

   mpFractal->SetCenter( mCenter,
                         mScale,
                         mMaxIterations );
}

//---------------------------------------------------------------------------------------------------------------------

HighPrecisionFloat FractalGenerator::GetScale() const
{
   return mScale;
}

//---------------------------------------------------------------------------------------------------------------------

void FractalGenerator::SetScale( HighPrecisionFloat const scale )
{
   CancelAllJobsAndWait();

   EPrecisionLevel const oldPrecisionLevel = mPrecisionLevel;

   if (scale > HighPrecisionFloat::FromFloatDouble( 2e-4 ))
   {
      mPrecisionLevel = EPrecisionLevel::Low;
      mMaxIterations = 1024 * 4;
   }
   else if (scale > HighPrecisionFloat::FromFloatDouble( 5e-13 ))
   {
      mPrecisionLevel = EPrecisionLevel::Medium;
      mMaxIterations = 1024 * 16;
   }
   else if (scale > HighPrecisionFloat::FromFloatDouble( 1e-38 ))
   {
      mPrecisionLevel = EPrecisionLevel::PerturbateLow;
      mMaxIterations = 1024 * 96;
   }
   else if (scale > HighPrecisionFloat::FromFloatDouble( 1e-250 ))
   {
      mPrecisionLevel = EPrecisionLevel::PerturbateHigh;
      mMaxIterations = 1024 * 160;
   }
   else
   {
      mPrecisionLevel = EPrecisionLevel::Deep;
      mMaxIterations = 1024 * 320;
   }

   if (mPrecisionLevel != oldPrecisionLevel)
   {
      SetMode( mMode );
   }

   mScale = scale;
}

//---------------------------------------------------------------------------------------------------------------------

void FractalGenerator::SetMode( EMode const mode )
{
   CancelAllJobsAndWait();
   mMode = mode;

   switch ( mMode )
   {
   case EMode::PleccativeMandelbrot:
      switch (mPrecisionLevel)
      {
      case EPrecisionLevel::Low:
         mpFractal = std::unique_ptr< IFractal >( new PleccativeMandelbrotFractal< float > );
         break;
      case EPrecisionLevel::Medium:
         mpFractal = std::unique_ptr< IFractal >( new PleccativeMandelbrotFractal< double > );
         break;
      case EPrecisionLevel::PerturbateLow:
         mpFractal = std::unique_ptr< IFractal >( new PleccativeMandelbrotFractalPerturbate< float > );
         break;
      case EPrecisionLevel::PerturbateHigh:
      case EPrecisionLevel::Deep:
         mpFractal = std::unique_ptr< IFractal >( new PleccativeMandelbrotFractalPerturbate< double > );
         break;
      }
      break;

   case EMode::ComplexMandelbrot:
      switch (mPrecisionLevel)
      {
      case EPrecisionLevel::Low:
         mpFractal = std::unique_ptr< IFractal >( new MandelbrotFractal< float > );
         break;
      case EPrecisionLevel::Medium:
         mpFractal = std::unique_ptr< IFractal >( new MandelbrotFractal< double > );
         break;
      case EPrecisionLevel::PerturbateLow:
         mpFractal = std::unique_ptr< IFractal >( new MandelbrotFractalPerturbate< float > );
         break;
      case EPrecisionLevel::PerturbateHigh:
      case EPrecisionLevel::Deep:
         mpFractal = std::unique_ptr< IFractal >( new MandelbrotFractalPerturbate< double > );
         break;
      }
      break;
   case EMode::PleccativeMandelbrotCartesianLength:
      // for now these are basically the same, need to come back in and make this real
      switch (mPrecisionLevel)
      {
      case EPrecisionLevel::Low:
         mpFractal = std::unique_ptr< IFractal >( new MandelbrotFractal< float > );
         break;
      case EPrecisionLevel::Medium:
         mpFractal = std::unique_ptr< IFractal >( new MandelbrotFractal< double > );
         break;
      case EPrecisionLevel::PerturbateLow:
         mpFractal = std::unique_ptr< IFractal >( new MandelbrotFractalPerturbate< float > );
         break;
      case EPrecisionLevel::PerturbateHigh:
      case EPrecisionLevel::Deep:
         mpFractal = std::unique_ptr< IFractal >( new MandelbrotFractalPerturbate< double > );
         break;
      }
      break;
   case EMode::PleccativeJulia:
      switch (mPrecisionLevel)
      {
      case EPrecisionLevel::Low:
         mpFractal = std::unique_ptr< IFractal >( new PleccativeJuliaFractal< float > );
         break;
      case EPrecisionLevel::Medium:
      case EPrecisionLevel::PerturbateLow:
      case EPrecisionLevel::PerturbateHigh:
      case EPrecisionLevel::Deep:
         mpFractal = std::unique_ptr< IFractal >( new PleccativeJuliaFractal< double > );
         break;
      }

      break;
   case EMode::ComplexJulia:
      switch (mPrecisionLevel)
      {
      case EPrecisionLevel::Low:
         mpFractal = std::unique_ptr< IFractal >( new JuliaFractal< float > );
         break;
      case EPrecisionLevel::Medium:
      case EPrecisionLevel::PerturbateLow:
      case EPrecisionLevel::PerturbateHigh:
      case EPrecisionLevel::Deep:
         mpFractal = std::unique_ptr< IFractal >( new JuliaFractal< double > );
         break;
         break;
      }
      break;
   }

   mpFractal->SetConstant( mJuliaValue );
   mpFractal->SetCenter( mCenter, mScale, mMaxIterations );
}

//---------------------------------------------------------------------------------------------------------------------

EMode FractalGenerator::GetMode() const
{
   return mMode;
}

//---------------------------------------------------------------------------------------------------------------------

void FractalGenerator::SetJuliaValue( HighPrecisionComplex const& juliaValue )
{
   CancelAllJobsAndWait();
   mJuliaValue = juliaValue;
   mpFractal->SetConstant( mJuliaValue );
   mpFractal->SetCenter( mCenter, mScale, mMaxIterations );
}

//---------------------------------------------------------------------------------------------------------------------

HighPrecisionComplex const& FractalGenerator::GetJuliaValue() const
{
   return mJuliaValue;
}

//---------------------------------------------------------------------------------------------------------------------

void FractalGenerator::SetMaxIterations( uint32_t const maxIterations )
{
   CancelAllJobsAndWait();
   mMaxIterations = maxIterations;
   mpFractal->SetCenter( mCenter, mScale, mMaxIterations );

}

//---------------------------------------------------------------------------------------------------------------------

uint32_t FractalGenerator::GetMaxIterations() const
{
   return mMaxIterations;
}

//---------------------------------------------------------------------------------------------------------------------

WorkArea* FractalGenerator::NextWorkArea()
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

bool FractalGenerator::IsDone() const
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

void FractalGenerator::CancelAllJobs()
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

void FractalGenerator::CancelAllJobsAndWait()
{
   CancelAllJobs();

   while (!IsDone())
   {
      std::this_thread::yield();
   }

   mCancelJobs = false;
   mPixelSize = 8 << 1;
}

//---------------------------------------------------------------------------------------------------------------------

