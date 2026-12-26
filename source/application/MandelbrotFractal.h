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

template< typename TDataType >
class MandelbrotFractalDeep final : public IFractal<TDataType>
{
public:
   using THighComplex = TComplex2< HighPrecisionFloat >;
   using TLowComplex = TComplex2< TDataType >;

   virtual void SetCenter( HighPrecisionFloat const & x, 
                           HighPrecisionFloat const & y, 
                           HighPrecisionFloat const & scale,
                           uint32_t const maxIteration ) override
   {
      mCenterOffset = TLowComplex::Zero();
      mReferenceOrbits.clear();
      GenerateOrbits( THighComplex( x, y ), maxIteration, mReferenceOrbits );

      if ( mReferenceOrbits.size() < maxIteration * 4 / 3 )
      {
         mHasFullRange = false;
         std::vector< TLowComplex > alternateOrbits;
         // need to search for a better center location
         for ( double searchY = -0.5; searchY <= 0.5; searchY += 0.125 )
         {
            for ( double searchX = -0.5; searchX <= 0.5; searchX += 0.125 )
            {
               HighPrecisionFloat const deltaX = HighPrecisionFloat::FromFloatDouble( searchX ) * scale;
               HighPrecisionFloat const deltaY = HighPrecisionFloat::FromFloatDouble( searchY ) * scale;
               HighPrecisionFloat const newX = x + deltaX;
               HighPrecisionFloat const newY = y + deltaY;

               GenerateOrbits( THighComplex( newX, newY ), maxIteration, alternateOrbits );

               if ( alternateOrbits.size() > mReferenceOrbits.size() )
               {
                  mReferenceOrbits = std::move( alternateOrbits );
                  mCenterOffset = TLowComplex( TDataType( deltaX.AsFloatDouble() ),
                                               TDataType( deltaY.AsFloatDouble() ) );
               }

               if ( mReferenceOrbits.size() > maxIteration * 4 / 3 )
               {
                  mHasFullRange = false;
                  break;
               }
            }

            if ( mReferenceOrbits.size() > maxIteration * 4 / 3 )
            {
               break;
            }
         }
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

         if ( (z.GetRealValue() * z.GetRealValue() + z.GetImaginaryValue() * z.GetImaginaryValue()) > 4 )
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

   std::vector< TLowComplex > mReferenceOrbits;
   TLowComplex mCenterOffset{ TLowComplex::Zero() };
   bool mHasFullRange{ true };
};

#endif

