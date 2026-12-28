#pragma once

#ifndef PLECCATIVEMANDELBROTFRACTAL_H
#define PLECCATIVEMANDELBROTFRACTAL_H

#include "application/IFractal.h"
#include "math/TComplexPleccative.h"

#include <numeric>

template< typename TDataType >
class PleccativeMandelbrotFractal final : public IFractal< TDataType >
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

template< typename TDataType >
class PleccativeMandelbrotFractalPerturbate final : public IFractal<TDataType>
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
      if (!mReferenceOrbits.empty() && mReferenceOrbits.size() == maxIteration)
      {
         // don't rebuild if the current center is pretty close to the old one
         if ((mCenterOffset - pleccativeCenter).GetMagnitudeSquared() < (scale * scale * skFour) )
         {
            return;
         }
      }

      mCenterOffset = pleccativeCenter;
      mReferenceOrbits.clear();
      GenerateOrbits( mCenterOffset, maxIteration, mReferenceOrbits );

      if ( mReferenceOrbits.size() < maxIteration )
      {
         THighComplex const newCenter = FindMinibrot( mCenterOffset, maxIteration );
         GenerateOrbits( newCenter, maxIteration, mReferenceOrbits );
         mCenterOffset = newCenter;
      }
   }

   virtual uint32_t GetIterationCount( HighPrecisionComplex const & position, uint32_t const maxIteration ) const override
   {
      THighComplex const highDeltaC = THighComplex::FromVector( position.GetRealValue(), position.GetImaginaryValue() ) - mCenterOffset;
      TLowComplex const deltaC = TLowComplex( TDataType( highDeltaC.GetPositive().AsFloatDouble() ),
                                              TDataType( highDeltaC.GetOmegative().AsFloatDouble() ),
                                              TDataType( highDeltaC.GetPleccative().AsFloatDouble() ) );
      TLowComplex deltaZ = TLowComplex::Zero();

      for ( uint32_t iteration = 1; iteration < mReferenceOrbits.size(); ++iteration )
      {
         TLowComplex const orbitReference = mReferenceOrbits[iteration - 1];
         TLowComplex const nextDeltaZ = orbitReference * deltaZ * TDataType( 2.0 ) + deltaZ * deltaZ + deltaC;
         deltaZ = nextDeltaZ;
         TLowComplex const z = mReferenceOrbits[iteration] + deltaZ;

         if ( z.GetMagnitudeSquared() > 9 )
         {
            if (iteration + 5 > mReferenceOrbits.size())
            {
               break;
            }

            return iteration;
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

   THighComplex FindMinibrot( THighComplex const & center,
                              uint32_t const maxIteration,
                              int32_t const maxNewtonSteps = 50 ) const
   {
      int32_t period = 1;

      // find period
      {
         THighComplex z = THighComplex::Zero();
         HighPrecisionFloat minDist = HighPrecisionFloat::FromInt32( 2000000000 );

         for ( uint32_t n = 1; n < maxIteration; ++n )
         {
            z = z * z + center;

            HighPrecisionFloat const distSquared = z.GetMagnitudeSquared();
            if ( distSquared > HighPrecisionFloat::FromInt32( 2000000000 ) )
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
      HighPrecisionFloat const kEpsilon = HighPrecisionFloat::FromFloatDouble( 1.0e-80 );
      THighComplex c = center;

      for ( int32_t step = 0; step < maxNewtonSteps; ++step )
      {
         THighComplex z = THighComplex::Zero();
         THighComplex dz = THighComplex::Zero();

         // calculate radius and derivative
         for ( size_t n = 0; n < period; ++n )
         {
            dz = z * dz * kTwo + THighComplex::Positive();
            z = z * z + c;
         }

         if ( dz.GetPositive().IsZero() && dz.GetOmegative().IsZero() &&
              dz.GetPleccative().IsZero() )
         {
            break;
         }

#if 0
         THighComplex const delta = z / dz;
#else
         // I still need to do some work to figure out how to do pleccative divides, for
         // now I'm converting over to complex space to do the divide and then converting
         // back
         TComplex2<HighPrecisionFloat> const zComplex( z.AsVector2().x, z.AsVector2().y );
         TComplex2<HighPrecisionFloat> const dzComplex( dz.AsVector2().x, dz.AsVector2().y );
         TComplex2<HighPrecisionFloat> const deltaComplex = zComplex / dzComplex;
         THighComplex const delta = THighComplex::FromVector( deltaComplex.GetRealValue(), deltaComplex.GetImaginaryValue() );
#if 0
         THighComplex const deltax = z / dz;

         double z0 = z.GetPositive().AsFloatDouble();
         double z1 = z.GetOmegative().AsFloatDouble();
         double z2 = z.GetPleccative().AsFloatDouble();

         double dz0 = dz.GetPositive().AsFloatDouble();
         double dz1 = dz.GetOmegative().AsFloatDouble();
         double dz2 = dz.GetPleccative().AsFloatDouble();

         double delta0 = delta.GetPositive().AsFloatDouble();
         double delta1 = delta.GetOmegative().AsFloatDouble();
         double delta2 = delta.GetPleccative().AsFloatDouble();

         double delta20 = deltax.GetPositive().AsFloatDouble();
         double delta21 = deltax.GetOmegative().AsFloatDouble();
         double delta22 = deltax.GetPleccative().AsFloatDouble();

         (z0); (z1); (z2); (dz0); (dz1); (dz2); (delta0); (delta1); (delta2); (delta20); (delta21); (delta22);
#endif

#endif
         c = c - delta;

         if ( delta.GetMagnitudeSquared() < kEpsilon )
         {
            break;
         }
      }

      return c;
   }

   std::vector< TLowComplex > mReferenceOrbits;
   THighComplex mCenterOffset{ THighComplex::Zero() };
};
#endif
