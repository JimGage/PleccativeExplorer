#pragma once

#ifndef FRACTALGENERATOR_H
#define FRACTALGENERATOR_H

#include "application/DrawBuffer.h"
#include "application/IFractal.h"
#include "math/TComplex2.h"

#include <memory>
#include <vector>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

// set to 1 to see pleccative axes
#define SHOW_AXES() 0

class Vector2i;

using HighPrecisionComplex = TComplex2< HighPrecisionFloat >;

struct WorkArea
{
   uint32_t mHStart = 0;
   uint32_t mHEnd = 0;
   uint32_t mVStart = 0;
   uint32_t mVEnd = 0;

   double mXValue = 0.f;
   double mXDelta = 0.f;
   double mYValue = 0.f;
   double mYDelta = 0.f;

   std::atomic<bool> mDone{ false };
};

enum class EMode
{
   PleccativeMandelbrot,
   ComplexMandelbrot,
   PleccativeMandelbrotCartesianLength,
   PleccativeJulia,
   ComplexJulia
};

class FractalGenerator final
{
public:

   FractalGenerator();
   ~FractalGenerator();

   HighPrecisionComplex ScreenToField( int32_t const x, int32_t const y ) const;
   Vector2i FieldToScreen( HighPrecisionComplex const& point ) const;

   HighPrecisionComplex ScreenToField( int32_t const width, int32_t const height, int32_t const x, int32_t const y ) const;
   Vector2i FieldToScreen( int32_t const width, int32_t const height, HighPrecisionComplex const& point ) const;

   HighPrecisionComplex const& GetCenter() const;
   void SetCenter( HighPrecisionComplex const& center );

   HighPrecisionFloat GetScale() const;
   void SetScale( HighPrecisionFloat const scale );

   void SetMode( EMode const mode );
   EMode GetMode() const;
   void SetJuliaValue( HighPrecisionComplex const& juliaValue );

   void DrawFractal();
   void SetSize( uint32_t const width, uint32_t const height );
   DrawBuffer const & GetDrawBuffer() const;

#if 0
    std::vector< Vector2d > GenerateEscape( Vector2d const & point ) const;
#endif

private:

   uint32_t GetIterationCount( double const x, double const y ) const;

   // thread functions
   WorkArea* NextWorkArea();
   void ThreadFunction();
   bool IsDone() const;
   void CancelAllJobs();
   void CancelAllJobsAndWait();

   //-----------------------------------------
   // fractal info
   HighPrecisionComplex mCenter{ HighPrecisionComplex::Zero()};
   HighPrecisionFloat mScale{ HighPrecisionFloat::FromFloatDouble( 1.0 ) };
   uint32_t mMaxIterations{ 1024 * 90 };
   uint32_t mPixelSize{ 8 };
   EMode mMode{ EMode::PleccativeMandelbrot };
   HighPrecisionComplex mJuliaValue{ HighPrecisionComplex::Zero()};

   // buffer info
   uint32_t mWidth{};
   uint32_t mHeight{};

   DrawBuffer mDrawBuffer;

   constexpr static uint32_t skPaletteSize = 1024;
   uint8_t mPalette[skPaletteSize][3] = {};

   std::unique_ptr< IFractal< double > > mpFractal;

   // threading control
   std::mutex mJobMutex;
   std::vector< std::shared_ptr< WorkArea > > mWorkAreas;
   std::vector< std::thread > mThreads;

   std::atomic<uint32_t> mCurrentWorkArea;
   std::atomic<bool> mShutdown = false;
   std::atomic<bool> mCancelJobs = false;
   std::condition_variable mSleepControl;
   std::mutex mSleepControlMutex;
};

#endif