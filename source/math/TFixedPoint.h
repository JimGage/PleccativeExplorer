#pragma once

#ifndef TFIXEDPOINT_H
#define TFIXEDPOINT_H

#include "math/TDynamicNumber.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <cmath>

#include <string>

#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <immintrin.h>
#include <x86intrin.h>

#ifndef __umulh
#define __umulh(a, b) (static_cast<uint64_t>((static_cast<unsigned __int128>(a) * (b)) >> 64))
#endif
#endif

namespace NFixedPoint
{
   template< typename >
   class TStorageTraits
   {
      static uint32_t const skByteCount = 1;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 2;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      using TNextType = uint16_t;
      static uint32_t const skMask = (1 << skBitCount) - 1;
   };

   template<>
   class TStorageTraits<uint8_t>
   {
   public:
      static uint32_t const skByteCount = 1;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 2;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      using TNextType = uint16_t;
      static uint32_t const skMask = (1 << skBitCount) - 1;
   };

   template<>
   class TStorageTraits<uint16_t>
   {
   public:
      static uint32_t const skByteCount = 2;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 32;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      using TNextType = uint32_t;
      static uint32_t const skMask = (1ul << skBitCount) - 1;
   };

   template<>
   class TStorageTraits<uint32_t>
   {
   public:
      static uint32_t const skByteCount = 4;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 8;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      using TNextType = uint64_t;
      static TNextType const skMask = (1ull << skBitCount)-1;
   };

   template<>
   class TStorageTraits<uint64_t>
   {
   public:
      static uint32_t const skByteCount = 8;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 8;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      using TNextType = uint64_t;
      static TNextType const skMask = ~(0ull) ;
   };

   constexpr uint32_t msb( uint32_t const value )
   {
      uint32_t result = 0;
      uint32_t remainingValue = value;
      for (int32_t i = 0; i < 32; ++i)
      {
         if ((remainingValue & 1) != 0)
         {
            result = i;
         }
         remainingValue >>= 1;
      }

      return result;
   }

   void shift_left( uint8_t* const data, uint32_t const length, uint32_t const shiftAmount );
   void shift_right( uint8_t* const data, uint32_t const length, uint32_t const shiftAmount );
   void byte_copy( uint8_t const* const src, uint8_t* const dest, uint32_t const srcLength, uint32_t const dstLength );
   void addition( uint8_t const* const lhs, uint8_t const * const rhs, uint8_t* const dest, uint32_t const length );
   // returns true if result is negative
   bool subtraction( uint8_t const* const lhs, uint8_t const * const rhs, uint8_t* const dest, uint32_t const length );

   bool load_float_single( float const f, uint8_t* const dest, uint32_t const length, uint32_t const wholeBytes );
   bool load_float_double( double const f, uint8_t* const dest, uint32_t const length, uint32_t const wholeBytes );
   float create_float_single( uint8_t const* const src, uint32_t const length, uint32_t const wholeBytes, bool const negative );
   double create_float_double( uint8_t const* const src, uint32_t const length, uint32_t const wholeBytes, bool const negative );

   bool reciprocal_approximation( uint8_t const* const src, uint8_t* const dest, uint32_t const length, uint32_t const wholeBytes );


   template< typename TStorageType >
   inline void multiply( TStorageType const * const lhs, TStorageType const * const rhs, TStorageType * const dest, uint32_t const nWords )
   {
      using storage_traits = TStorageTraits< TStorageType >;
      for (uint32_t rhsIndex = 0; rhsIndex < nWords; ++rhsIndex)
      {
         if (rhs[rhsIndex] != 0)
         {
            typename storage_traits::TNextType carry = 0;
            for (uint32_t lhsIndex = 0; lhsIndex < nWords; ++lhsIndex)
            {
               typename storage_traits::TNextType const value = static_cast<storage_traits::TNextType>(lhs[lhsIndex]) *
                  static_cast<storage_traits::TNextType>(rhs[rhsIndex]) +
                  dest[rhsIndex + lhsIndex] +
                  carry;

               dest[rhsIndex + lhsIndex] = value & storage_traits::skMask;;
               carry = value >> storage_traits::skBitCount;
            }

            // propagate the carry value
            uint32_t index = rhsIndex + nWords;
            while (carry != 0 && index < nWords * 2)
            {
               typename storage_traits::TNextType const value = dest[index] + carry;
               dest[index] = value & storage_traits::skMask;;
               carry = value >> storage_traits::skBitCount;
               index++;
            }
         }
      }
   }

   template< >
   inline void multiply( uint64_t const* const lhs, uint64_t const* const rhs, uint64_t * const dest, uint32_t const nWords )
   {
      for (uint32_t rhsIndex = 0; rhsIndex < nWords; ++rhsIndex)
      {
         if (rhs[rhsIndex] != 0)
         {
            uint64_t carry = 0;
            for (uint32_t lhsIndex = 0; lhsIndex < nWords; ++lhsIndex)
            {
               uint64_t const hiWord = __umulh( lhs[lhsIndex], rhs[rhsIndex] );
               uint64_t const lowWord = lhs[lhsIndex] * rhs[rhsIndex];

#if defined(_MSC_VER)
               uint32_t lowCarry = _addcarry_u64( 0, dest[ rhsIndex + lhsIndex ], lowWord, dest + rhsIndex + lhsIndex );
               lowCarry += _addcarry_u64( 0, dest[ rhsIndex + lhsIndex], carry, dest + rhsIndex + lhsIndex );
#else
               uint32_t lowCarry = _addcarry_u64( 0, dest[ rhsIndex + lhsIndex ], lowWord, 
                  reinterpret_cast< long long unsigned *>(dest + rhsIndex + lhsIndex ) );
               lowCarry += _addcarry_u64( 0, dest[ rhsIndex + lhsIndex], carry, 
                  reinterpret_cast< long long unsigned *>( dest + rhsIndex + lhsIndex ) );
#endif
               carry = hiWord + lowCarry;
            }

            // propagate the carry value
            uint32_t index = rhsIndex + nWords;
            while (carry != 0 && index < nWords * 2)
            {
#if defined(_MSC_VER)  
               carry = _addcarry_u64( 0, dest[index], carry, dest + index );
#else
               carry = _addcarry_u64( 0, dest[index], carry, 
                  reinterpret_cast< long long unsigned *>( dest + index ) );
#endif               
               index++;
            }
         }
      }
   }

}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType = uint8_t >
class TFixedPoint
{
public:
   static_assert(nWords > nWholeWords, "Need at least some fractional words");
   static_assert(nWholeWords > 0, "Need at least some whole words");

   using storage_traits = NFixedPoint::TStorageTraits< TStorageType >;

   static TFixedPoint FromInt32( int32_t const value );
   static TFixedPoint FromInt64( int64_t const value );
   static TFixedPoint FromFloatSingle( float const value );
   static TFixedPoint FromFloatDouble( double const value );
   
   static TFixedPoint FromRatio( TDynamicNumber<TStorageType> const & numerator,
                                 TDynamicNumber<TStorageType> const & denominator );

   static TFixedPoint Zero() { return TFixedPoint(); }
   static TFixedPoint One() 
   { 
      TFixedPoint dest;
      dest.mInternalData[nWords - nWholeWords] = 1;
      return dest;
   }

   int32_t AsInt32() const;
   int64_t AsInt64() const;
   float AsFloatSingle() const;
   double AsFloatDouble() const;

   std::string ToString( uint32_t const maxDecimals = 0) const;

   // allow implicit conversion from floating point
   TFixedPoint( float const value )
   {
      if (NFixedPoint::load_float_double( value, InternalByteData(),
                                    nWords * storage_traits::skByteCount,
                                    nWholeWords * storage_traits::skByteCount ))
      {
         mNegative = true;
      }
   }

   TFixedPoint( double const value )
   {
      if (NFixedPoint::load_float_double( value, InternalByteData(),
                                    nWords * storage_traits::skByteCount,
                                    nWholeWords * storage_traits::skByteCount ))
      {
         mNegative = true;
      }
   }

   bool IsNegative() const { return mNegative; }
   bool IsZero() const
   {
      for ( uint32_t index = 0; index < nWords; ++index )
      {
         if ( mInternalData[index] != 0 )
         {
            return false;
         }
      }
      return true;
   }

   void ScaleByPowerOfTwo( int32_t const shiftAmount )
   {
      uint64_t const bitCount =
         static_cast<uint64_t>( nWords ) * storage_traits::skBitCount;
      if ( shiftAmount > 0 )
      {
         if ( static_cast<uint64_t>( shiftAmount ) >= bitCount )
         {
            std::fill( mInternalData, mInternalData + nWords, TStorageType( 0 ) );
            mNegative = false;
            return;
         }
         ShiftLeft( static_cast<uint32_t>( shiftAmount ) );
      }
      else if ( shiftAmount < 0 )
      {
         uint64_t const rightShift = static_cast<uint64_t>( -static_cast<int64_t>( shiftAmount ) );
         if ( rightShift >= bitCount )
         {
            std::fill( mInternalData, mInternalData + nWords, TStorageType( 0 ) );
            mNegative = false;
            return;
         }
         ShiftRight( static_cast<uint32_t>( rightShift ) );
      }
   }

   TFixedPoint operator+( TFixedPoint const& rhs ) const
   {
      TFixedPoint result;
      if (IsNegative() != rhs.IsNegative())
      {
         if (IsNegative())
         {
            result.mNegative =
               NFixedPoint::subtraction( reinterpret_cast< uint8_t const *>(rhs.mInternalData), 
                         reinterpret_cast< uint8_t const *>(mInternalData),
                         reinterpret_cast< uint8_t *>(result.mInternalData), nWords * storage_traits::skByteCount );
         }
         else
         {
            result.mNegative =
               NFixedPoint::subtraction( reinterpret_cast<uint8_t const*>(mInternalData),
                            reinterpret_cast<uint8_t const*>(rhs.mInternalData),
                            reinterpret_cast<uint8_t*>(result.mInternalData), nWords * storage_traits::skByteCount );
         }
      }
      else
      {
         result.mNegative = mNegative;
         NFixedPoint::addition( reinterpret_cast<uint8_t const*>(mInternalData),
                   reinterpret_cast<uint8_t const*>(rhs.mInternalData),
                   reinterpret_cast<uint8_t*>(result.mInternalData), nWords * storage_traits::skByteCount );
      }

      return result;
   }

   TFixedPoint operator-( TFixedPoint const& rhs ) const 
   {
      TFixedPoint result;
      if (IsNegative() == rhs.IsNegative())
      {
         if (IsNegative())
         {
            result.mNegative =
               NFixedPoint::subtraction( reinterpret_cast<uint8_t const*>(rhs.mInternalData),
                                         reinterpret_cast<uint8_t const*>(mInternalData),
                                         reinterpret_cast<uint8_t*>(result.mInternalData), nWords * storage_traits::skByteCount );
         }
         else
         {
            result.mNegative =
               NFixedPoint::subtraction( reinterpret_cast<uint8_t const*>(mInternalData),
                                         reinterpret_cast<uint8_t const*>(rhs.mInternalData),
                                         reinterpret_cast<uint8_t*>(result.mInternalData), nWords * storage_traits::skByteCount );
         }
      }
      else
      {
         result.mNegative = mNegative;
         NFixedPoint::addition( reinterpret_cast<uint8_t const*>(mInternalData),
                   reinterpret_cast<uint8_t const*>(rhs.mInternalData),
                   reinterpret_cast<uint8_t*>(result.mInternalData), nWords * storage_traits::skByteCount );
      }

      return result;
   }

   TFixedPoint operator-() const
   {
      TFixedPoint result = *this;
      result.mNegative = !mNegative;
      return result;
   }

   TFixedPoint operator*( TFixedPoint const& rhs ) const
   {
      TStorageType intermediateResults[nWords * 2] = { 0 };
      NFixedPoint::multiply( mInternalData, rhs.mInternalData, intermediateResults, nWords );

      // offset to the bottom of the buffer
      TFixedPoint result( intermediateResults + (nWords - nWholeWords) );
      result.mNegative = IsNegative() != rhs.IsNegative();
      return result;
   }

   TFixedPoint Reciprocal() const
   {
      TFixedPoint approximation;

      approximation.mNegative = mNegative;

      NFixedPoint::reciprocal_approximation( GetInternalByteData(), approximation.InternalByteData(), nWords * storage_traits::skByteCount, nWholeWords * storage_traits::skByteCount );

      TFixedPoint const kOne = TFixedPoint::One();

      // now run Newton-Raphson

      constexpr uint32_t skMaxIterations = NFixedPoint::msb( nWords * storage_traits::skBitCount ) - 1;

      for (int32_t i = 0; i < skMaxIterations; ++i)
      {
         TFixedPoint const divValue = (approximation * *this);
         TFixedPoint const error = kOne - divValue;
         TFixedPoint const delta = approximation * error;
         approximation = approximation + delta;
      }

      approximation.mNegative = IsNegative();

      return approximation;
   }

   TFixedPoint operator/(TFixedPoint const & rhs) const
   {
      return *this * rhs.Reciprocal();
   }

   bool operator<( TFixedPoint const& rhs ) const
   {
      bool const isZero = IsZero();
      bool const rhsIsZero = rhs.IsZero();
      if ( isZero )
      {
         return !rhs.IsNegative() && !rhsIsZero;
      }
      if ( rhsIsZero )
      {
         return IsNegative();
      }
      if ( IsNegative() != rhs.IsNegative() )
      {
         return IsNegative();
      }

      for ( uint32_t i = nWords; i != 0; --i )
      {
         uint32_t const index = i - 1;
         if ( mInternalData[index] != rhs.mInternalData[index] )
         {
            return IsNegative()
               ? mInternalData[index] > rhs.mInternalData[index]
               : mInternalData[index] < rhs.mInternalData[index];
         }
      }
      return false;
   }

   bool operator>( TFixedPoint const& rhs ) const
   {
      return rhs < *this;
   }

   bool operator==( TFixedPoint const& rhs ) const
   {
      for (uint32_t i = 0; i < nWords; ++i)
      {
         if (mInternalData[i] != rhs.mInternalData[i])
         {
            return false;
         }
      }

      return IsZero() || mNegative == rhs.mNegative;
   }

   bool operator!=( TFixedPoint const& rhs ) const
   {
      return !operator==( rhs );
   }

   bool operator>=( TFixedPoint const& rhs ) const
   {
      return !operator<( rhs );
   }

   bool operator<=( TFixedPoint const& rhs ) const
   {
      return !operator>( rhs );
   }

   TStorageType * InternalData() { return mInternalData; }
   int32_t const GetInternalByteSize() const { return storage_traits::skByteCount * nWords; }
   uint8_t * InternalByteData() { return reinterpret_cast<uint8_t *>(mInternalData); }
   uint8_t const * GetInternalByteData() const { return reinterpret_cast<uint8_t const *>(mInternalData); }

   void ShiftLeft( uint32_t const shiftAmount )
   {
      NFixedPoint::shift_left( reinterpret_cast<uint8_t *>(mInternalData), storage_traits::skByteCount * nWords, shiftAmount );
   }

   void ShiftRight( uint32_t const shiftAmount )
   {
      NFixedPoint::shift_right( reinterpret_cast<uint8_t *>(mInternalData), storage_traits::skByteCount * nWords, shiftAmount );
   }

private:
   explicit TFixedPoint( TStorageType const* const data )
   {
      NFixedPoint::byte_copy( reinterpret_cast<uint8_t const *>(data), InternalByteData(), nWords * storage_traits::skByteCount, nWords * storage_traits::skByteCount );
   }

   explicit TFixedPoint() = default;

   TStorageType mInternalData[nWords]{ 0 };

   bool mNegative{ false };
   bool mNotANumber{ false };
   bool mInfinite{ false };
};

//------------------------------------------------------------------------------------------------------------
// inlined implementation

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline TFixedPoint< nWords, nWholeWords, TStorageType> TFixedPoint< nWords, nWholeWords, TStorageType>::FromRatio(
   TDynamicNumber<TStorageType> const & numerator,
   TDynamicNumber<TStorageType> const & denominator )
{
   using TInteger = TDynamicNumber<TStorageType>;
   if ( denominator.IsZero() )
   {
      throw std::invalid_argument( "Ratio denominator must not be zero." );
   }

   uint32_t const fractionalWords = nWords - nWholeWords;
   typename TInteger::TMantissa scaleMantissa( fractionalWords + 1, 0 );
   scaleMantissa[fractionalWords] = 1;
   TInteger const scale( NDynamicNumber::ESign::Positive,
                         NDynamicNumber::EClassification::RealNumber,
                         std::move( scaleMantissa ) );

   TInteger const scaledNumerator = numerator * scale;
   TInteger const scaledValue = scaledNumerator / denominator;
   if ( scaledValue.GetWordCount() > nWords )
   {
      throw std::overflow_error( "Ratio value is outside the fixed-point range." );
   }

   TFixedPoint result;
   scaledValue.CopyMagnitudeTo( result.mInternalData, nWords );
   result.mNegative = !scaledValue.IsZero() && scaledValue.IsNegative();
   return result;
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline TFixedPoint< nWords, nWholeWords, TStorageType> TFixedPoint< nWords, nWholeWords, TStorageType>::FromInt32( int32_t const value )
{
   TFixedPoint<nWords, nWholeWords, TStorageType> result;

   uint32_t const absValue = value < 0
      ? uint32_t( 0 ) - static_cast<uint32_t>( value )
      : static_cast<uint32_t>( value );
   result.mNegative = value < 0;

   int32_t const offset = (nWords - nWholeWords)* storage_traits::skByteCount;
   NFixedPoint::byte_copy( reinterpret_cast<uint8_t const *>(&absValue), result.InternalByteData() + offset, 4, nWholeWords * storage_traits::skByteCount);
   return result;
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline TFixedPoint< nWords, nWholeWords, TStorageType> TFixedPoint< nWords, nWholeWords, TStorageType>::FromInt64( int64_t const value )
{
   TFixedPoint<nWords, nWholeWords, TStorageType> result;

   uint64_t const absValue = value < 0
      ? uint64_t( 0 ) - static_cast<uint64_t>( value )
      : static_cast<uint64_t>( value );
   result.mNegative = value < 0;

   int32_t const offset = (nWords - nWholeWords) * storage_traits::skByteCount;
   NFixedPoint::byte_copy( reinterpret_cast<uint8_t const *>(&absValue), result.InternalByteData() + offset, 8, nWholeWords * storage_traits::skByteCount );
   return result;
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline TFixedPoint< nWords, nWholeWords, TStorageType> TFixedPoint< nWords, nWholeWords, TStorageType>::FromFloatSingle( float const value )
{
   TFixedPoint<nWords, nWholeWords, TStorageType> result;
   if (NFixedPoint::load_float_single( value, result.InternalByteData(),
                                 nWords * storage_traits::skByteCount,
                                 nWholeWords * storage_traits::skByteCount ))
   {
      result.mNegative = true;
   }
   return result;
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline TFixedPoint< nWords, nWholeWords, TStorageType> TFixedPoint< nWords, nWholeWords, TStorageType>::FromFloatDouble( double const value )
{
   TFixedPoint<nWords, nWholeWords, TStorageType> result;
   if (NFixedPoint::load_float_double( value, result.InternalByteData(),
                                 nWords * storage_traits::skByteCount,
                                 nWholeWords * storage_traits::skByteCount ))
   {
      result.mNegative = true;
   }
   return result;
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
std::string TFixedPoint< nWords, nWholeWords, TStorageType>::ToString( uint32_t const maxDecimals ) const
{
   TFixedPoint const ten = FromInt32( 10 );
   TFixedPoint const tenth = ten.Reciprocal();
   TFixedPoint wholeNumber = *this;
   TFixedPoint fractionalNumber = *this;
   TFixedPoint smallNumber = Zero();

   wholeNumber.mNegative = false;
   fractionalNumber.mNegative = false;

   // The whole number and fractional number will be used
   // separately 
   for (int32_t i = 0; i < nWords - nWholeWords; ++i)
   {
      wholeNumber.mInternalData[i] = 0;
      // number specifically for checking for values less than 1
      smallNumber.mInternalData[i] = storage_traits::skMask;
   }

   // 
   for (int32_t i = nWords - nWholeWords; i < nWords; ++i)
   {
      fractionalNumber.mInternalData[i] = 0;
   }

   std::string result;
   result.reserve( 50 );

   do
   {
      wholeNumber = wholeNumber * tenth;

      uint16_t const fractionalValue = wholeNumber.mInternalData[nWords - nWholeWords - 1] >> (storage_traits::skBitCount - 8);
      // force a round up (1/10 can't really be represented accurately)
      uint16_t const numeral = ((fractionalValue + 1) * 10) >> 8;

      if (numeral == 10)
      {
         result += '0';
         TFixedPoint tiny;
         tiny.mInternalData[0] = storage_traits::skMask; // force a round up (1/10 can't really be represented accurately)
         wholeNumber = wholeNumber + tiny;
      }
      else
      {
         result += '0' + numeral;
      }

      wholeNumber.mInternalData[nWords - nWholeWords - 1] = 0;
   } while (wholeNumber > smallNumber);

   if (IsNegative())
   {
      result += '-';
   }

   std::reverse( result.begin(), result.end() );

   result += '.';

   if (maxDecimals == 0)
   {
      // print fractional values until precision runs out
      for (int32_t i = 0; i < 100 && (fractionalNumber != TFixedPoint::Zero()); ++i)
      {
         fractionalNumber = fractionalNumber * ten;
         TStorageType const numeral = fractionalNumber.mInternalData[nWords - nWholeWords];
         result += '0' + static_cast<uint8_t>(numeral);
         fractionalNumber.mInternalData[nWords - nWholeWords] = 0;
      }
   }
   else
   {
      for (uint32_t i = 0; i < maxDecimals; ++i)
      {
         fractionalNumber = fractionalNumber * ten;
         TStorageType const numeral = fractionalNumber.mInternalData[nWords - nWholeWords];
         result += '0' + static_cast<uint8_t>(numeral);
         fractionalNumber.mInternalData[nWords - nWholeWords] = 0;
      }
   }

   return result;
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline int32_t TFixedPoint< nWords, nWholeWords, TStorageType>::AsInt32() const
{
   int32_t value = 0;

   int32_t const offset = (nWords - nWholeWords) * storage_traits::skByteCount;
   NFixedPoint::byte_copy( GetInternalByteData() + offset, reinterpret_cast<uint8_t *>(&value), nWholeWords * storage_traits::skByteCount, 4 );

   if (IsNegative())
   {
      return -value;
   }
   return value;
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline int64_t TFixedPoint< nWords, nWholeWords, TStorageType>::AsInt64() const
{
   int64_t value = 0;

   int32_t const offset = (nWords - nWholeWords) * storage_traits::skByteCount;
   NFixedPoint::byte_copy( GetInternalByteData() + offset, reinterpret_cast<uint8_t *>(&value), nWholeWords * storage_traits::skByteCount, 8 );

   if (IsNegative())
   {
      return -value;
   }
   return value;
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline float TFixedPoint< nWords, nWholeWords, TStorageType>::AsFloatSingle() const
{
   return NFixedPoint::create_float_single( GetInternalByteData(), nWords * storage_traits::skByteCount, nWholeWords * storage_traits::skByteCount, mNegative );
}

template< uint32_t nWords, uint32_t nWholeWords, typename TStorageType >
inline double TFixedPoint< nWords, nWholeWords, TStorageType>::AsFloatDouble() const
{
   return NFixedPoint::create_float_double( GetInternalByteData(), nWords * storage_traits::skByteCount, nWholeWords * storage_traits::skByteCount, mNegative );
}

#endif

