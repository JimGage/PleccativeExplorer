#pragma once

#ifndef IFRACTAL_H
#define IFRACTAL_H

#include "math/TFixedFloat.h"
#include "math/TComplex2.h"

using HighPrecisionFloat = TFixedFloat< 10, 4, uint64_t >;
using HighPrecisionComplex = TComplex2< HighPrecisionFloat >;

template< typename TDataType >
class IFractal
{
public:
   virtual ~IFractal() = default;

   virtual void SetConstant( HighPrecisionComplex const & constant ) = 0;
   virtual void SetCenter( HighPrecisionComplex const & center, HighPrecisionFloat const & scale, uint32_t const maxIteration ) = 0;
   virtual uint32_t GetIterationCount( HighPrecisionComplex const & position, uint32_t const maxIteration ) const = 0;
};

#endif

