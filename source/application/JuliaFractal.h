#pragma once

#ifndef JULIAFRACTAL_H
#define JULIAFRACTAL_H

#include "application/IFractal.h"
#include "math/TComplex2.h"

#include <numeric>

template< typename TDataType >
class JuliaFractal final : public IFractal< TDataType >
{
public:
   using TComplex = TComplex2< TDataType >;

   virtual void SetConstant( HighPrecisionFloat const & x,
                             HighPrecisionFloat const & y ) override
   {
      mConstant = TComplex( TDataType( x.AsFloatDouble() ) , TDataType( y.AsFloatDouble() ) );
   }

   virtual void SetCenter( [[maybe_unused]] HighPrecisionFloat const & x,
                           [[maybe_unused]] HighPrecisionFloat const & y,
                           [[maybe_unused]] HighPrecisionFloat const & scale,
                           [[maybe_unused]] uint32_t const maxIteration ) override
   {
   }

   virtual uint32_t GetIterationCount( TDataType const x, TDataType const y, uint32_t const maxIteration ) const override
   {
      TComplex const c = mConstant;
      TComplex z( x, y );

      for ( uint32_t iteration = 0; iteration < maxIteration; ++iteration )
      {
         z = z * z + c;

         if ( (z.GetRealValue() * z.GetRealValue() + z.GetImaginaryValue() * z.GetImaginaryValue()) > TDataType( 4 ) )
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
   TComplex mConstant{ TComplex::Zero() };
};


#endif