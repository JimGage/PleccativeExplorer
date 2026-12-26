#pragma once

#ifndef TDYNAMICNUMBER_H
#define TDYNAMICNUMBER_H

#include <vector>

#include <stdint.h>

namespace NDynamicNumber
{
   enum class ESign : int8_t
   {
      Positive,
      Negative,

      Count,
      Invalid = -1
   };

   enum class EClassification : int8_t
   {
      RealNumber,
      Infinite,
      NotANumber,

      Count,
      Invalid = -1
   };

   template< typename >
   class TStorageTraits
   {
   public:
      using TNextType = uint16_t;
      static uint32_t const skByteCount = 1;
      static uint32_t const skLogBitCount = 3;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 2;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      static uint32_t const skMask = (1 << skBitCount) - 1;
   };

   template<>
   class TStorageTraits<uint8_t>
   {
   public:
      using TNextType = uint16_t;
      static uint32_t const skByteCount = 1;
      static uint32_t const skLogBitCount = 3;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 2;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      static uint32_t const skMask = (1 << skBitCount) - 1;
   };

   template<>
   class TStorageTraits<uint16_t>
   {
   public:
      using TNextType = uint32_t;
      static uint32_t const skByteCount = 2;
      static uint32_t const skLogBitCount = 4;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 32;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      static uint32_t const skMask = (1ul << skBitCount) - 1;
   };

   template<>
   class TStorageTraits<uint32_t>
   {
   public:
      using TNextType = uint64_t;
      static uint32_t const skByteCount = 4;
      static uint32_t const skLogBitCount = 5;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 8;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      static TNextType const skMask = (1ull << skBitCount) - 1;
   };

   template<>
   class TStorageTraits<uint64_t>
   {
   public:
      using TNextType = uint64_t;
      static uint32_t const skByteCount = 8;
      static uint32_t const skLogBitCount = 6;
      static uint32_t const skBitCount = skByteCount * 8;
      static uint32_t const skNextTypeByteCount = 8;
      static uint32_t const skNextTypeBitCount = skNextTypeByteCount * 8;
      static TNextType const skMask = ~(0ull);
   };

   void shift_left( uint8_t * const data, uint32_t const length, uint32_t const shiftAmount );
   void shift_right( uint8_t * const data, uint32_t const length, uint32_t const shiftAmount );
   void byte_copy( uint8_t const * const src, uint8_t * const dest, uint32_t const srcLength, uint32_t const dstLength );
   void addition( uint8_t const * const lhs, uint8_t const * const rhs, uint8_t * const dest, uint32_t const length );
   // returns true if result is negative
   bool subtraction( uint8_t const * const lhs, uint8_t const * const rhs, uint8_t * const dest, uint32_t const length );

   // places carry into last position dest needs to be at least length + 1
   void addition_c( uint8_t const * const lhs, uint8_t const * const rhs, uint8_t * const dest, uint32_t const length, uint32_t const destLength );
   bool subtraction_c( uint8_t const * const lhs, uint8_t const * const rhs, uint8_t * const dest, uint32_t const length, uint32_t const destLength );

   float create_float( uint8_t const * const src, uint32_t const length, int32_t const exponent, bool const negative );
   double create_double( uint8_t const * const src, uint32_t const length, int32_t const exponent, bool const negative );

   // dest storage type size needs to be leftWords + rightWords
   template< typename TStorageType >
   void multiply( TStorageType const * const lhs,
                  uint32_t const leftWords,
                  TStorageType const * const rhs,
                  uint32_t const rightWords,
                  TStorageType * const dest );

   // trim down to the smallest memory representation
   template< typename TStorageType >
   void normalize_for_memory( std::vector< TStorageType > & mantissa );

   template< typename TStorageType >
   bool gte( TStorageType const * const lhs,
             TStorageType const * const rhs,
             uint32_t const wordCount );

   template< typename TStorageType >
   void slow_div_mod( TStorageType const * const dividend,
                      TStorageType const * const divisor,
                      TStorageType * const quotient,
                      TStorageType * const remainder,
                      int32_t const wordCount );


   // find the most significant bit
   template <typename TStorageType >
   constexpr uint32_t msb( TStorageType const value )
   {
      uint32_t result = 0;
      TStorageType remainingValue = value;
      for ( int32_t i = 0; i < TStorageTraits<TStorageType>::skBitCount; ++i )
      {
         if ( (remainingValue & 1) != 0 )
         {
            result = i;
         }
         remainingValue >>= 1;
      }

      return result;
   }

   // find the most significant bit
   template <typename TStorageType >
   constexpr uint32_t lsb( TStorageType const value )
   {
      TStorageType remainingValue = value;
      for ( int32_t i = 0; i < TStorageTraits<TStorageType>::skBitCount; ++i )
      {
         if ( (remainingValue & 1) != 0 )
         {
            return i;
         }
         remainingValue >>= 1;
      }

      return 0; // no significant bit
   }
   
}

// class with arbitrary precision and size

template<typename TStorageType = uint8_t >
class TDynamicNumber
{
public:

   // public types
   using TMantissa = std::vector< TStorageType >;
   using storage_traits = NDynamicNumber::TStorageTraits< TStorageType >;

   // constructors
   explicit TDynamicNumber( NDynamicNumber::ESign const sign, 
                            TMantissa const& mantissa );
   explicit TDynamicNumber( NDynamicNumber::ESign const sign,
                            NDynamicNumber::EClassification const classification,
                            TMantissa const& mantissa );

   explicit TDynamicNumber( NDynamicNumber::ESign const sign,
                            NDynamicNumber::EClassification const classification,
                            TMantissa && mantissa );

   TDynamicNumber(TDynamicNumber const & dynamicNumber) = default;
   TDynamicNumber(TDynamicNumber && dynamicNumber);

   TDynamicNumber & operator=( TDynamicNumber const & ) = default;

   // builders
   static TDynamicNumber FromInt32( int32_t const integer );
   static TDynamicNumber FromInt64( int64_t const integer );
   static TDynamicNumber FromFloatSingle( float const realValue );
   static TDynamicNumber FromFloatDouble( double const realValue );

   int32_t AsInt32() const;
   int64_t AsInt64() const;
   float AsFloatSingle() const;
   double AsFloatDouble() const;

   static TDynamicNumber One();
   static TDynamicNumber Zero();
   static TDynamicNumber NaN();
   static TDynamicNumber Infinite();

   bool IsNegative() const;
   bool IsZero() const;
   NDynamicNumber::ESign GetSign() const;
   NDynamicNumber::EClassification GetClassification() const;
   size_t GetWordCount() const;
   void CopyMagnitudeTo( TStorageType * const destination, size_t const destinationWordCount ) const;

   // operators
   TDynamicNumber operator-() const;
   TDynamicNumber operator+( TDynamicNumber const & rhs ) const;
   TDynamicNumber operator-( TDynamicNumber const & rhs ) const;
   TDynamicNumber operator*( TDynamicNumber const & rhs ) const;
   TDynamicNumber operator/( TDynamicNumber const & rhs ) const;
   TDynamicNumber operator%( TDynamicNumber const & rhs ) const;

   TDynamicNumber& operator+=( TDynamicNumber const & rhs );
   TDynamicNumber& operator-=( TDynamicNumber const & rhs );
   TDynamicNumber& operator*=( TDynamicNumber const & rhs );
   TDynamicNumber& operator/=( TDynamicNumber const & rhs );
   TDynamicNumber& operator%=( TDynamicNumber const & rhs );

   bool operator==( TDynamicNumber const & rhs ) const;
   bool operator!=( TDynamicNumber const & rhs ) const;
   bool operator<( TDynamicNumber const & rhs ) const;
   bool operator>( TDynamicNumber const & rhs ) const;
   bool operator<=( TDynamicNumber const & rhs ) const;
   bool operator>=( TDynamicNumber const & rhs ) const;

   static TDynamicNumber gcd( TDynamicNumber const & lhs, TDynamicNumber const & rhs );

private:

   TMantissa                       mMantissa{ {0} };
   NDynamicNumber::ESign           mSign{ NDynamicNumber::ESign::Positive };
   NDynamicNumber::EClassification mClassification;
};

#include "TDynamicNumber.inl"

#endif
