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

   virtual void SetCenter( [[maybe_unused]] HighPrecisionFloat const & x, 
                           [[maybe_unused]] HighPrecisionFloat const & y, 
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


template< typename TDataType >
class MandelbrotFractalDeep final : public IFractal<TDataType>
{
public:
   using THighComplex = TComplex2< HighPrecisionFloat >;
   using TLowComplex = TComplex2< TDataType >;

   virtual void SetCenter( HighPrecisionFloat const & x, HighPrecisionFloat const & y, uint32_t const maxIteration ) override
   {
      mReferenceOrbits.clear();
      mReferenceOrbits.reserve( maxIteration );

      THighComplex z = THighComplex::Zero();
      THighComplex c = THighComplex( x, y );

      for ( uint32_t i = 0; i < maxIteration; ++i )
      {
         double const realDouble = z.GetRealValue().AsFloatDouble();
         double const imaginaryDouble = z.GetImaginaryValue().AsFloatDouble();

         TDataType const realValue = TDataType( realDouble );
         TDataType const imaginaryValue = TDataType( imaginaryDouble );

         if ( !std::isfinite( realValue ) || !std::isfinite( imaginaryValue ) )
         {
            mHasFullRange = false;
            break;
         }

         mReferenceOrbits.push_back( TLowComplex( realValue, imaginaryValue ) );

         z = z * z + c;
      }
   }

   virtual uint32_t GetIterationCount( TDataType const x, TDataType const y, uint32_t const maxIteration ) const override
   {
      TDataType const kTwo = TDataType( 2.0 );

      TDataType const deltaCReal = x;
      TDataType const deltaCImaginary = y;
      TDataType deltaReal = TDataType( 0 );
      TDataType deltaImaginary = TDataType( 0 );

      for ( uint32_t iteration = 1; iteration < mReferenceOrbits.size(); ++iteration )
      {
         TDataType const referenceReal = mReferenceOrbits[iteration-1].GetRealValue();
         TDataType const referenceImaginary = mReferenceOrbits[iteration-1].GetImaginaryValue();

         TDataType const referenceRealTwo = referenceReal * kTwo;
         TDataType const referenceImaginaryTwo = referenceImaginary * kTwo;

         TDataType const nextDeltaReal = (referenceRealTwo * deltaReal - referenceImaginaryTwo * deltaImaginary) +
            (deltaReal * deltaReal - deltaImaginary * deltaImaginary) + deltaCReal;
         TDataType const nextDeltaImaginary = (referenceRealTwo * deltaImaginary + referenceImaginaryTwo * deltaReal) +
            (TDataType( 2 ) * deltaReal * deltaImaginary) + deltaCImaginary;

         deltaReal = nextDeltaReal;
         deltaImaginary = nextDeltaImaginary;

         TDataType const realValue = mReferenceOrbits[iteration].GetRealValue() + deltaReal;
         TDataType const imaginaryValue = mReferenceOrbits[iteration].GetImaginaryValue() + deltaImaginary;

         if ( (realValue * realValue + imaginaryValue * imaginaryValue) > 4 )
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

private:
   std::vector< TLowComplex > mReferenceOrbits;
   bool mHasFullRange{ true };
};

#endif

