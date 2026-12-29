#pragma once

#ifndef PLECCATIVEMANDELBROTFRACTAL_H
#define PLECCATIVEMANDELBROTFRACTAL_H

#include "application/IFractal.h"
#include "math/TComplexPleccative.h"

#include <numeric>

template< typename TDataType >
class PleccativeMandelbrotFractal final : public IFractal
{
public:
   using TComplex = TComplexPleccative< TDataType >;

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
      TComplex const c = TComplex::FromVector( TDataType( position.GetRealValue().AsFloatDouble() ), TDataType( position.GetImaginaryValue().AsFloatDouble() ));
      TComplex z = TComplex::Zero();

      for ( uint32_t iteration = 0; iteration < maxIteration; ++iteration )
      {
         z = z * z + c;
         // why 9? because of the 1.5x multiplier?
         // (2 * 1.5) ^2 = 9
         // I will try and figure this out later
         if ( z.GetMagnitudeSquared() > 9.f )
         {
            return iteration;
         }
      }

      return maxIteration;
   }
};

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
class PleccativeMandelbrotFractalPerturbate final : public IFractal
{
public:
   using THighComplex = TComplexPleccative< HighPrecisionFloat >;
   using TLowComplex = TComplexPleccative< TDataType >;

   virtual void SetConstant( [[maybe_unused]] HighPrecisionComplex const& constant ) override
   {
   }

   virtual void SetCenter( HighPrecisionComplex const & center,
                           HighPrecisionFloat const & scale,
                           uint32_t const maxIteration ) override
   {
      static HighPrecisionFloat const skFour = HighPrecisionFloat::FromInt32( 4 );
      THighComplex const pleccativeCenter = THighComplex::FromVector( center.GetRealValue(), center.GetImaginaryValue() );
      if (!mReferenceOrbits.empty() && 
           mReferenceOrbits.size() == maxIteration &&
           (mCenterOffset - pleccativeCenter).GetMagnitudeSquared() < (scale * scale * skFour))
      {
         return;
      }

      mCenterOffset = pleccativeCenter;
      mReferenceOrbits.clear();
      GenerateOrbits( mCenterOffset, maxIteration, mReferenceOrbits );
   }

   virtual uint32_t GetIterationCount( HighPrecisionComplex const & position, uint32_t const maxIteration ) const override
   {
      THighComplex const highDeltaC = THighComplex::FromVector( position.GetRealValue(), position.GetImaginaryValue() ) - mCenterOffset;
      TLowComplex const deltaC = TLowComplex( TDataType( highDeltaC.GetPositive().AsFloatDouble() ),
                                              TDataType( highDeltaC.GetOmegative().AsFloatDouble() ),
                                              TDataType( highDeltaC.GetPleccative().AsFloatDouble() ) );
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
         if ( zSquared > 9 )
         {
            return iteration;
         }

         // rebase
         if (referenceIndex >= mReferenceOrbits.size() ||
              zSquared < deltaZ.GetMagnitudeSquared())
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
         double const positiveDouble = z.GetPositive().AsFloatDouble();
         double const omegativeDouble = z.GetOmegative().AsFloatDouble();
         double const pleccativeDouble = z.GetPleccative().AsFloatDouble();

         TDataType const positiveValue = TDataType( positiveDouble );
         TDataType const omegativeValue = TDataType( omegativeDouble );
         TDataType const pleccativeValue = TDataType( pleccativeDouble );

         if ( !std::isfinite( positiveValue ) || !std::isfinite( omegativeValue ) || !std::isfinite( pleccativeValue ) )
         {
            break;
         }

         orbits.push_back( TLowComplex( positiveValue, omegativeValue, pleccativeValue ) );

         z = z * z + c;
      }
   }

   std::vector< TLowComplex > mReferenceOrbits;
   THighComplex mCenterOffset{ THighComplex::Zero() };
};
#endif
