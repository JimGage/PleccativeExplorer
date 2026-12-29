#pragma once

#ifndef MANDELBROTFRACTAL_H
#define MANDELBROTFRACTAL_H

#include "application/IFractal.h"
#include "math/TComplex2.h"

#include <numeric>

template< typename TDataType >
class MandelbrotFractal final : public IFractal
{
public:
   using TComplex = TComplex2< TDataType >;

   virtual void SetConstant( [[maybe_unused]] HighPrecisionComplex const& constant ) override
   {
   }

   virtual void SetCenter( [[maybe_unused]] HighPrecisionComplex const & center,
                           [[maybe_unused]] HighPrecisionFloat const & scale,
                           [[maybe_unused]] uint32_t const maxIteration ) override
   {
   }

   virtual uint32_t GetIterationCount( HighPrecisionComplex const & position, uint32_t const maxIteration ) const override
   {
      TComplex const c( TDataType( position.GetRealValue().AsFloatDouble() ), TDataType( position.GetImaginaryValue().AsFloatDouble() ) );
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
};

//---------------------------------------------------------------------------------------------------------------------

// https://medium.com/@michaelstebel/how-perturbation-theory-and-the-taylor-series-make-extreme-fractal-zooms-possible-2dfa9515b8cc
// https://philthompson.me/2022/Perturbation-Theory-and-the-Mandelbrot-set.html
// https://en.wikibooks.org/wiki/Fractals/perturbation
//
// Do I need to start detecting glitches and rebase?
// https://mathr.co.uk/blog/2014-03-31_perturbation_glitches.html

template< typename TDataType >
class MandelbrotFractalPerturbate final : public IFractal
{
public:
   using THighComplex = HighPrecisionComplex;
   using TLowComplex = TComplex2< TDataType >;

   virtual void SetConstant( [[maybe_unused]] HighPrecisionComplex const& constant ) override
   {
   }

   virtual void SetCenter( HighPrecisionComplex const & center,
                           HighPrecisionFloat const & scale,
                           uint32_t const maxIteration ) override
   {
      static HighPrecisionFloat const skFour = HighPrecisionFloat::FromInt32( 4 );
      if (!mReferenceOrbits.empty() &&
           mReferenceOrbits.size() == maxIteration &&
           (mCenterOffset - center).GetMagnitudeSquared() < (scale * scale * skFour) )
      {
         return;
      }

      mCenterOffset = center;
      mReferenceOrbits.clear();
      GenerateOrbits( center, maxIteration, mReferenceOrbits );

   }

   virtual uint32_t GetIterationCount(HighPrecisionComplex const & position, uint32_t const maxIteration ) const override
   {
      THighComplex const highDeltaC = position - mCenterOffset;
      TLowComplex const deltaC = TLowComplex( TDataType( highDeltaC.GetRealValue().AsFloatDouble() ), 
                                              TDataType( highDeltaC.GetImaginaryValue().AsFloatDouble() ) );
      TLowComplex deltaZ = TLowComplex::Zero();

      uint32_t referenceIndex = 0;
      for ( uint32_t iteration = 0; iteration < maxIteration; ++iteration )
      {
         TLowComplex const orbitReference = mReferenceOrbits[referenceIndex];
         referenceIndex++;
         TLowComplex const nextDeltaZ = orbitReference * deltaZ * TDataType( 2.0 ) + deltaZ * deltaZ + deltaC;
         deltaZ = nextDeltaZ;
         TLowComplex const z = mReferenceOrbits[referenceIndex] + deltaZ;
         TDataType const zSquared = z.GetMagnitudeSquared();
         if ( zSquared > 4 )
         {
            return iteration;
         }

         // rebase
         if (referenceIndex >= mReferenceOrbits.size() ||
              zSquared < deltaZ.GetMagnitudeSquared() )
         {
            deltaZ = z;
            referenceIndex = 0;
         }
      }

      return maxIteration;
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

   std::vector< TLowComplex > mReferenceOrbits;
   THighComplex mCenterOffset{ THighComplex::Zero() };
};

#endif

