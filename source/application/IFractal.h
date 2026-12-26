#pragma once

#ifndef IFRACTAL_H
#define IFRACTAL_H

#include "math/TFixedFloat.h"

using HighPrecisionFloat = TFixedFloat< 3, 1, uint64_t >;

template< typename TDataType >
class IFractal
{
public:
   virtual ~IFractal() = default;

   virtual void SetCenter( HighPrecisionFloat const & x, HighPrecisionFloat const & y, HighPrecisionFloat const & scale, uint32_t const maxIteration ) = 0;
   virtual uint32_t GetIterationCount( TDataType const x, TDataType const y, uint32_t const maxIteration ) const = 0;
   virtual bool HasFullRange() const = 0;
};

#endif

