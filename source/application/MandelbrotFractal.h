#pragma once

#ifndef MANDELBROTFRACTAL_H
#define MANDELBROTFRACTAL_H

#include "application/IFractal.h"
#include "math/TComplex2.h"

#include <numeric>

template< typename TDataType >
class MandelbrotFractal final : public IFractal< TDataType >
{
public:
   using TComplex = TComplex2< TDataType >;

   virtual void SetConstant( [[maybe_unused]] HighPrecisionFloat const & x,
                             [[maybe_unused]] HighPrecisionFloat const & y ) override
   {
   }

   virtual void SetCenter( [[maybe_unused]] HighPrecisionFloat const & x,
                           [[maybe_unused]] HighPrecisionFloat const & y,
                           [[maybe_unused]] HighPrecisionFloat const & scale,
                           [[maybe_unused]] uint32_t const maxIteration ) override
   {
   }

   virtual uint32_t GetIterationCount( TDataType const x, TDataType const y, uint32_t const maxIteration ) const override
   {
      TComplex const c( x, y );
      TComplex z( TDataType( 0 ), TDataType( 0 ) );

      for ( uint32_t iteration = 0; iteration < maxIteration; ++iteration )
      {
         z = z * z + c;

         if ( ( z.GetRealValue() * z.GetRealValue() + z.GetImaginaryValue() * z.GetImaginaryValue() ) > TDataType( 4 ) )
         {
            return iteration;
         }
      }

      return maxIteration;
   }

   virtual bool HasFullRange() const override
   {
      return true;
   }
};

//---------------------------------------------------------------------------------------------------------------------

// https://medium.com/@michaelstebel/how-perturbation-theory-and-the-taylor-series-make-extreme-fractal-zooms-possible-2dfa9515b8cc
// https://philthompson.me/2022/Perturbation-Theory-and-the-Mandelbrot-set.html
// https://en.wikibooks.org/wiki/Fractals/perturbation

template< typename TDataType >
class MandelbrotFractalDeep final : public IFractal<TDataType>
{
public:
   using THighComplex = TComplex2< HighPrecisionFloat >;
   using TLowComplex = TComplex2< TDataType >;

   virtual void SetConstant( [[maybe_unused]] HighPrecisionFloat const & x,
                             [[maybe_unused]] HighPrecisionFloat const & y ) override
   {
   }

   virtual void SetCenter( HighPrecisionFloat const & x, 
                           HighPrecisionFloat const & y, 
                           [[maybe_unused]]HighPrecisionFloat const & scale,
                           uint32_t const maxIteration ) override
   {
      mCenterOffset = TLowComplex::Zero();
      THighComplex const center( x, y );
      mReferenceOrbits.clear();
      GenerateOrbits( center, maxIteration, mReferenceOrbits );

      if ( mReferenceOrbits.size() < maxIteration )
      {
         THighComplex const newCenter = FindMinibrot( center, maxIteration );
         GenerateOrbits( newCenter, maxIteration, mReferenceOrbits );
         THighComplex const centerDelta = newCenter - center;
         mCenterOffset = TLowComplex( TDataType( centerDelta.GetRealValue().AsFloatDouble() ),
                                      TDataType( centerDelta.GetImaginaryValue().AsFloatDouble() ) );
      }
   }

   virtual uint32_t GetIterationCount( TDataType const x, TDataType const y, uint32_t const maxIteration ) const override
   {
      TLowComplex const deltaC( x - mCenterOffset.GetRealValue(), y - mCenterOffset.GetImaginaryValue() );
      TLowComplex deltaZ = TLowComplex::Zero();

      for ( uint32_t iteration = 1; iteration < mReferenceOrbits.size(); ++iteration )
      {
         TLowComplex const orbitReference = mReferenceOrbits[iteration - 1];
         TLowComplex const nextDeltaZ = orbitReference * deltaZ * TDataType( 2.0 ) + deltaZ * deltaZ + deltaC;
         deltaZ = nextDeltaZ;
         TLowComplex const z = mReferenceOrbits[iteration] + deltaZ;

         if ( z.GetMagnitudeSquared() > 4 )
         {
            return iteration;
         }
      }

      return maxIteration;
   }

   virtual bool HasFullRange() const override
   {
      return mHasFullRange;
   }

private:

   void GenerateOrbits( THighComplex const & center,
                        uint32_t const maxIteration,
                        std::vector< TLowComplex > & orbits ) const
   {
      orbits.clear();
      THighComplex z = THighComplex::Zero();
      THighComplex c = center;

      for ( uint32_t i = 0; i < maxIteration; ++i )
      {
         double const realDouble = z.GetRealValue().AsFloatDouble();
         double const imaginaryDouble = z.GetImaginaryValue().AsFloatDouble();

         TDataType const realValue = TDataType( realDouble );
         TDataType const imaginaryValue = TDataType( imaginaryDouble );

         if ( !std::isfinite( realValue ) || !std::isfinite( imaginaryValue ) )
         {
            break;
         }

         orbits.push_back( TLowComplex( realValue, imaginaryValue ) );

         z = z * z + c;
      }
   }

   THighComplex FindMinibrot( THighComplex const & center,
                              uint32_t const maxIteration,
                              int32_t const maxNewtonSteps = 50 ) const
   {
      int32_t period = 1;
      
      // find period
      {
         THighComplex z = THighComplex::Zero();
         HighPrecisionFloat minDist = HighPrecisionFloat::FromInt32( 10000 );

         for ( uint32_t n = 1; n < maxIteration; ++n )
         {
            z = z * z + center;

            HighPrecisionFloat const distSquared = z.GetMagnitudeSquared();
            if ( distSquared > HighPrecisionFloat::FromInt32( 1000000 ) )
            {
               break;
            }

            if ( distSquared < minDist )
            {
               period = n;
               minDist = distSquared;
            }
         }
      }

      // use newton's method to find local minimum
      HighPrecisionFloat const kTwo = HighPrecisionFloat::FromInt32( 2 );
      HighPrecisionFloat const kEpsilon = HighPrecisionFloat::FromFloatDouble( 1.0e-60 );
      THighComplex c = center;

      for ( int32_t step = 0; step < maxNewtonSteps; ++step )
      {
         THighComplex z = THighComplex::Zero();
         THighComplex dz = THighComplex::Zero();

         // calculate radius and derivative
         for ( size_t n = 0; n < period; ++n )
         {
            dz = z * dz * kTwo + THighComplex::R();
            z = z * z + c;
         }

         if ( dz.GetImaginaryValue().IsZero() && dz.GetRealValue().IsZero() )
         {
            break;
         }

         THighComplex const delta = z / dz;
         c = c - delta;

         if ( delta.GetMagnitudeSquared() < kEpsilon )
         {
            break;
         }
      }

      return c;
   }

   std::vector< TLowComplex > mReferenceOrbits;
   TLowComplex mCenterOffset{ TLowComplex::Zero() };
   bool mHasFullRange{ true };
};

#endif

