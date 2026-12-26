 #pragma once

#ifndef TFIXEDFLOAT_H
#define TFIXEDFLOAT_H

#include "math/TFixedPoint.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType = uint8_t>
class TFixedFloat
{
public:
   using TFixed = TFixedPoint<nWords, nWholeWords, TStorageType>;
   using TInteger = TDynamicNumber<TStorageType>;

   enum class EClassification : int8_t
   {
      RealNumber,
      Infinite,
      NotANumber,

      Count,
      Invalid = -1
   };

   TFixedFloat();

   explicit TFixedFloat( TFixed const & mantissa, int32_t const exponent );
   explicit TFixedFloat( int64_t const intValue );

   static TFixedFloat Zero();
   static TFixedFloat One();

   static TFixedFloat FromInt32( int32_t const value );
   static TFixedFloat FromInt64( int64_t const value );
   static TFixedFloat FromFloatDouble( double const value );
   static TFixedFloat FromFixedPoint( TFixed const & value );
   static TFixedFloat FromString( std::string const & value );

   TFixed const & Mantissa() const;
   int32_t Exponent() const;
   bool IsZero() const;
   bool IsNegative() const;
   double AsFloatDouble() const;
   EClassification GetClassification() const;

   TFixedFloat operator-() const;

   TFixedFloat operator+( TFixedFloat const & rhs ) const;
   TFixedFloat operator-( TFixedFloat const & rhs ) const;
   TFixedFloat operator*( TFixedFloat const & rhs ) const;
   TFixedFloat operator/( TFixedFloat const & rhs ) const;

   bool operator==( TFixedFloat const & rhs ) const;
   bool operator!=( TFixedFloat const & rhs ) const;
   bool operator<( TFixedFloat const & rhs ) const;
   bool operator>( TFixedFloat const & rhs ) const;
   bool operator<=( TFixedFloat const & rhs ) const;
   bool operator>=( TFixedFloat const & rhs ) const;

   TFixedFloat SquareRoot() const;
private:
   struct NormalizedTag
   {
   };

   TFixedFloat( TFixed const & mantissa, int32_t const exponent, NormalizedTag );

   static uint64_t BitLength( TInteger const & value );
   static TInteger PowerOfTwo( uint64_t const bitIndex );
   static TInteger PowerOfTen( uint64_t exponent );
   static TFixedFloat FromIntegerRatio( TInteger numerator, TInteger denominator );
   static bool CheckedExponent( int64_t const exponent, int32_t & storedExponent );
   static void ScaleDown( TFixed & value, int64_t const amount );
   static TFixedFloat FromScaledMantissa( TFixed mantissa, int64_t exponent );

   static TFixedFloat NotANumber();
   static TFixedFloat Infinite( bool negative );

   TFixed mMantissa;
   int32_t mExponent{ 0 };

   EClassification mClassification{ EClassification::RealNumber };
};

#include "TFixedFloat.inl"

namespace std
{
   template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
   inline TFixedFloat<nWords, nWholeWords, TStorageType> sqrt( TFixedFloat<nWords, nWholeWords, TStorageType> const & rhs )
   {
      return rhs.SquareRoot();
   }
}

#endif
