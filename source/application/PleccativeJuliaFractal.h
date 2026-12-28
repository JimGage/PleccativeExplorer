#pragma once

#ifndef PLECCATIVEJULIAFRACTAL_H
#define PLECCATIVEJULIAFRACTAL_H

#include "application/IFractal.h"
#include "math/TComplexPleccative.h"

#include <numeric>

template< typename TDataType >
class PleccativeJuliaFractal final : public IFractal< TDataType >
{
public:
   using TComplex = TComplexPleccative< TDataType >;

   virtual void SetConstant( [[maybe_unused]] HighPrecisionComplex const& constant ) override
   {
      mConstant = TComplex::FromVector( TDataType( constant.GetRealValue().AsFloatDouble() ),
                                        TDataType( constant.GetImaginaryValue().AsFloatDouble() ) );
   }

   virtual void SetCenter( [[maybe_unused]] HighPrecisionComplex const& center,
                           [[maybe_unused]] HighPrecisionFloat const& scale,
                           [[maybe_unused]] uint32_t const maxIteration ) override
   {
   }

   virtual uint32_t GetIterationCount( HighPrecisionComplex const& position, uint32_t const maxIteration ) const override
   {
      TComplex const c = mConstant;
      TComplex z = TComplex::FromVector( TDataType( position.GetRealValue().AsFloatDouble() ), TDataType( position.GetImaginaryValue().AsFloatDouble() ) );

      for (uint32_t iteration = 0; iteration < maxIteration; ++iteration)
      {
         z = z * z + c;
         // why 9? because of the 1.5x multiplier?
         // (2 * 1.5) ^2 = 9
         // I will try and figure this out later
         if (z.GetMagnitudeSquared() > 9.f)
         {
            return iteration;
         }
      }

      return maxIteration;
   }

private:
   TComplex mConstant{ TComplex::Zero() };

};




#endif