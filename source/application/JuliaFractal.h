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

   virtual void SetConstant( HighPrecisionComplex const& constant ) override
   {
      mConstant = TComplex( TDataType( constant.GetRealValue().AsFloatDouble() ),
                            TDataType( constant.GetImaginaryValue().AsFloatDouble() ) );
   }

   virtual void SetCenter( [[maybe_unused]] HighPrecisionComplex const& center,
                           [[maybe_unused]] HighPrecisionFloat const& scale,
                           [[maybe_unused]] uint32_t const maxIteration ) override
   {
   }

   virtual uint32_t GetIterationCount( HighPrecisionComplex const & position, uint32_t const maxIteration ) const override
   {
      TComplex const c = mConstant;
      TComplex z( TDataType( position.GetRealValue().AsFloatDouble() ), TDataType( position.GetImaginaryValue().AsFloatDouble() ) );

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

private:
   TComplex mConstant{ TComplex::Zero() };
};


#endif