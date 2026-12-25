#pragma once

#ifndef PLECCATIVEFRACTAL_H
#define PLECCATIVEFRACTAL_H

#include "application/DrawBuffer.h"
#include "math/Vector2d.h"
#include "math/Vector2f.h"

#include "application/IFractal.h"

#include <memory>
#include <vector>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

// set to 1 to see pleccative axes
#define SHOW_AXES() 0

class Vector2i;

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

class PleccativeFractal final
{
public:

   PleccativeFractal();
   ~PleccativeFractal();

   Vector2d ScreenToField( int32_t const x, int32_t const y ) const;
   Vector2i FieldToScreen( Vector2d const& point ) const;

   Vector2d ScreenToField( int32_t const width, int32_t const height, int32_t const x, int32_t const y ) const;
   Vector2i FieldToScreen( int32_t const width, int32_t const height, Vector2d const& point ) const;

   Vector2d const& GetCenter() const;
   void SetCenter( Vector2d const& center );

   double GetScale() const;
   void SetScale( double const scale );

   void SetMode( EMode const mode );
   EMode GetMode() const;
   void SetJuliaValue( Vector2d const& juliaValue );

   void DrawFractal();
   void SetSize( uint32_t const width, uint32_t const height );
   DrawBuffer const & GetDrawBuffer() const;

    std::vector< Vector2d > GenerateEscape( Vector2d const & point ) const;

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
   Vector2d mCenter{ Vector2d( 0.0, 0.0 ) };
   double mScale{ 1.f };
   uint32_t mMaxIterations{ 1024 * 1 };
   uint32_t mPixelSize{ 8 };
   EMode mMode{ EMode::PleccativeMandelbrot };
   Vector2d mJuliaValue{ Vector2d( 0.0, 0.0 ) };

   // buffer info
   uint32_t mWidth{};
   uint32_t mHeight{};

   DrawBuffer mDrawBuffer;

   constexpr static uint32_t skPaletteSize = 1024;
   uint8_t mPalette[skPaletteSize][3] = {};

   std::unique_ptr< IFractal< float > > mpFractalLow;
   std::unique_ptr< IFractal< double > > mpFractalHigh;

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