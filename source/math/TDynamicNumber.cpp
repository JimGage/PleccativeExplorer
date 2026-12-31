#include "math/TDynamicNumber.h"

#include <algorithm>
#include <cstring>
#include <cstdint>
#include <immintrin.h>

namespace
{
   template< typename TDataType >
   void shift_left_1( TDataType * const data, uint32_t const length )
   {
      static int32_t const skBitCount = sizeof( TDataType ) * 8;
      for ( uint32_t i = length - 1; i > 0; --i )
      {
         data[i] = data[i] << 1 | (data[i - 1] >> (skBitCount - 1));
      }

      data[0] <<= 1;
   }

   void shift_left_32( uint32_t * const data, uint32_t const length )
   {
      for ( uint32_t i = length - 1; i > 0; --i )
      {
         data[i] = data[i - 1];
      }

      data[0] = 0;
   }

   void shift_left_32( uint16_t * const data, uint32_t const length )
   {
      for ( uint32_t i = length - 2; i > 1; --i )
      {
         data[i] = data[i - 2];
      }
      data[1] = 0;
      data[0] = 0;
   }

   void shift_left_32( uint8_t * const data, uint32_t const length )
   {
      for ( uint32_t i = length - 4; i > 3; --i )
      {
         data[i] = data[i - 4];
      }
      data[3] = 0;
      data[2] = 0;
      data[1] = 0;
      data[0] = 0;
   }

   void shift_left_16( uint16_t * const data, uint32_t const length )
   {
      for ( uint32_t i = length - 1; i > 0; --i )
      {
         data[i] = data[i - 1];
      }

      data[0] = 0;
   }

   void shift_left_16( uint8_t * const data, uint32_t const length )
   {
      for ( uint32_t i = length - 2; i > 1; --i )
      {
         data[i] = data[i - 2];
      }

      data[1] = 0;
      data[0] = 0;
   }

   void shift_left_8( uint8_t * const data, uint32_t const length )
   {
      for ( uint32_t i = length - 1; i > 0; --i )
      {
         data[i] = data[i - 1];
      }

      data[0] = 0;
   }

   template< typename TDataType >
   void shift_right_1( TDataType * const data, uint32_t const length )
   {
      static int32_t const skBitCount = sizeof( TDataType ) * 8;
      for ( uint32_t i = 0; i < length - 1; ++i )
      {
         data[i] = data[i] >> 1 | ((data[i + 1] & 1) << (skBitCount - 1));
      }
      data[length - 1] = (data[length - 1] >> 1);
   }

   void shift_right_8( uint8_t * const data, uint32_t const length )
   {
      for ( uint32_t i = 0; i < length - 1; ++i )
      {
         data[i] = data[i + 1];
      }
      data[length - 1] = 0;
   }

   // dest can be rhs or lhs
   template< typename type >
   void internal_addition( type const * const lhs, type const * const rhs, type * const dest, uint32_t const length )
   {
      using storage_traits = NDynamicNumber::TStorageTraits< type >;

      typename storage_traits::TNextType carry = 0;

      for ( uint32_t i = 0; i < length; ++i )
      {
         typename storage_traits::TNextType value = static_cast<storage_traits::TNextType>(lhs[i]) + rhs[i] + carry;
         dest[i] = value & storage_traits::skMask;
         carry = (value >> storage_traits::skBitCount) & 1;
      }
   }

   template<>
   void internal_addition( uint64_t const * const lhs, uint64_t const * const rhs, uint64_t * const dest, uint32_t const length )
   {
      uint8_t carry = 0;

      for ( uint32_t i = 0; i < length; ++i )
      {
#if defined(_MSC_VER)
         carry = _addcarryx_u64( static_cast<uint8_t>(carry), lhs[i], rhs[i], &dest[i] );
#else
         carry = _addcarryx_u64( static_cast<uint8_t>(carry), lhs[i], rhs[i], 
            reinterpret_cast< long long unsigned *>( &dest[i] ) );
#endif
      }
   }

   // dest can be rhs or lhs
   template< typename type >
   void internal_addition_c( type const * const lhs, type const * const rhs, type * const dest, uint32_t const length, uint32_t const destLength )
   {
      using storage_traits = NDynamicNumber::TStorageTraits< type >;

      typename storage_traits::TNextType carry = 0;

      for ( uint32_t i = 0; i < length; ++i )
      {
         typename storage_traits::TNextType value = static_cast<storage_traits::TNextType>(lhs[i]) + rhs[i] + carry;
         dest[i] = value & storage_traits::skMask;
         carry = (value >> storage_traits::skBitCount) & 1;
      }

      for ( uint32_t i = length; i < destLength; ++i )
      {
         typename storage_traits::TNextType value = static_cast<storage_traits::TNextType>(dest[i] + carry);
         dest[i] = value & storage_traits::skMask;
         carry = (value >> storage_traits::skBitCount) & 1;
      }
   }

   template<>
   void internal_addition_c( uint64_t const * const lhs, uint64_t const * const rhs, uint64_t * const dest, uint32_t const length, uint32_t const destLength )
   {
      uint8_t carry = 0;

      for ( uint32_t i = 0; i < length; ++i )
      {
#if defined(_MSC_VER)
         carry = _addcarryx_u64( static_cast<uint8_t>(carry), lhs[i], rhs[i], &dest[i] );
#else
         carry = _addcarryx_u64( static_cast<uint8_t>(carry), lhs[i], rhs[i], 
            reinterpret_cast< long long unsigned *>( &dest[i] ) );
#endif         
      }

      for ( uint32_t i = length; i < destLength; ++i )
      {
#if defined(_MSC_VER)
         carry = _addcarryx_u64( static_cast<uint8_t>(carry), 0, dest[i], &dest[i]);
#else
         carry = _addcarryx_u64( static_cast<uint8_t>(carry), 0, dest[i], 
            reinterpret_cast< long long unsigned *>( &dest[i] ) );
#endif
      }
   }

   // dest can be src
   void twos_compliment( uint8_t const * const src, uint8_t * const dest, uint32_t const length )
   {
      // invert
      for ( uint32_t i = 0; i < length; ++i )
      {
         dest[i] = ~src[i];
      }

      // add one
      uint16_t carry = 1;
      for ( uint32_t i = 0; i < length; ++i )
      {
         uint16_t const value = dest[i] + carry;
         dest[i] = value & 0xff;
         carry = (value >> 8) & 1;
      }
   }

   void twos_compliment_c( uint8_t const * const src, uint8_t * const dest, uint32_t const length, uint32_t const destLength )
   {
      // invert
      for ( uint32_t i = 0; i < length; ++i )
      {
         dest[i] = ~src[i];
      }

      for ( uint32_t i = length; i < destLength; ++i )
      {
         dest[i] = 0xff;
      }

      // add one
      uint16_t carry = 1;
      for ( uint32_t i = 0; i < destLength; ++i )
      {
         uint16_t const value = dest[i] + carry;
         dest[i] = value & 0xff;
         carry = (value >> 8) & 1;
      }
   }


   int32_t find_msb( uint8_t const * const data, uint32_t const length )
   {
      int32_t msb = length * 8;

      // find the first byte
      for ( int32_t i = length - 1; i >= 0; --i )
      {
         msb -= 8;

         if ( data[i] != 0 )
         {
            uint8_t byteData = data[i];
            // find the top bit
            while ( byteData > 1 )
            {
               byteData >>= 1;
               msb++;
            }
            return msb;
         }
      }

      return 0;
   }
}

//---------------------------------------------------------------------------------------------------------------------

void NDynamicNumber::shift_left( uint8_t * const data, uint32_t const length, uint32_t const shiftAmount )
{
   uint32_t remainingShift = shiftAmount;
   while ( remainingShift > 0 )
   {
      if ( remainingShift > 32 )
      {
         if ( (length & 3) == 0 )
         {
            shift_left_32( reinterpret_cast<uint32_t *>(data), length / 4 );
         }
         else if ( (length & 1) == 0 )
         {
            shift_left_32( reinterpret_cast<uint16_t *>(data), length / 2 );
         }
         else
         {
            shift_left_32( data, length );
         }

         remainingShift -= 32;
      }
      else if ( remainingShift > 16 )
      {
         if ( (length & 1) == 0 )
         {
            shift_left_16( reinterpret_cast<uint16_t *>(data), length / 2 );
         }
         else
         {
            shift_left_16( data, length );
         }

         remainingShift -= 16;
      }
      else if ( remainingShift > 8 )
      {
         shift_left_8( data, length );
         remainingShift -= 8;
      }
      else
      {
         if ( (length & 3) == 0 )
         {
            shift_left_1( reinterpret_cast<uint32_t *>(data), length / 4 );
         }
         else if ( (length & 1) == 0 )
         {
            shift_left_1( reinterpret_cast<uint16_t *>(data), length / 2 );
         }
         else
         {
            shift_left_1( data, length );
         }

         remainingShift--;
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

void NDynamicNumber::shift_right( uint8_t * const data, uint32_t const length, uint32_t const shiftAmount )
{
   uint32_t remainingShift = shiftAmount;
   while ( remainingShift > 0 )
   {
      if ( remainingShift > 8 )
      {
         shift_right_8( data, length );
         remainingShift -= 8;
      }
      else
      {
         if ( (length & 3) == 0 )
         {
            shift_right_1( reinterpret_cast<uint32_t *>(data), length / 4 );
         }
         else if ( (length & 1) == 0 )
         {
            shift_right_1( reinterpret_cast<uint16_t *>(data), length / 2 );
         }
         else
         {
            shift_right_1( data, length );
         }

         remainingShift--;
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

void NDynamicNumber::byte_copy( uint8_t const * const src, uint8_t * const dest, uint32_t const srcLength, uint32_t const dstLength )
{
   if ( srcLength >= dstLength )
   {
      ::memcpy( dest, src, dstLength );
   }
   else
   {
      ::memcpy( dest, src, srcLength );
   }
}

//---------------------------------------------------------------------------------------------------------------------

void NDynamicNumber::addition( uint8_t const * const lhs, uint8_t const * const rhs, uint8_t * const dest, uint32_t const length )
{
   if ( (length & 3) == 0 )
   {
      internal_addition( reinterpret_cast<uint32_t const *>(lhs),
                         reinterpret_cast<uint32_t const *>(rhs),
                         reinterpret_cast<uint32_t *>(dest), length / 4 );
   }
   else if ( (length & 1) == 0 )
   {
      internal_addition( reinterpret_cast<uint16_t const *>(lhs),
                         reinterpret_cast<uint16_t const *>(rhs),
                         reinterpret_cast<uint16_t *>(dest), length / 2 );
   }
   else
   {
      internal_addition( lhs, rhs, dest, length );
   }
}

//---------------------------------------------------------------------------------------------------------------------

bool NDynamicNumber::subtraction( uint8_t const * const lhs, uint8_t const * const rhs, uint8_t * const dest, uint32_t const length )
{
   twos_compliment( rhs, dest, length );
   internal_addition( lhs, dest, dest, length );

   if ( (dest[length - 1] & 0x80 ) == 0x80 )
   {
      twos_compliment( dest, dest, length );
      return true;
   }
   return false;
}

//---------------------------------------------------------------------------------------------------------------------

void NDynamicNumber::addition_c( uint8_t const * const lhs, uint8_t const * const rhs, uint8_t * const dest, uint32_t const length, uint32_t const destLength )
{
   for ( uint32_t i = length; i < destLength; ++i )
   {
      dest[i] = 0;
   }

   if ( (length & 3) == 0 && (destLength & 3) == 0 )
   {
      internal_addition_c( reinterpret_cast<uint32_t const *>(lhs),
                         reinterpret_cast<uint32_t const *>(rhs),
                         reinterpret_cast<uint32_t *>(dest), length / 4, destLength / 4 );
   }
   else if ( (length & 1) == 0 && (destLength & 1) == 0 )
   {
      internal_addition_c( reinterpret_cast<uint16_t const *>(lhs),
                         reinterpret_cast<uint16_t const *>(rhs),
                         reinterpret_cast<uint16_t *>(dest), length / 2, destLength / 2 );
   }
   else
   {
      internal_addition_c( lhs, rhs, dest, length, destLength );
   }
}

//---------------------------------------------------------------------------------------------------------------------

bool NDynamicNumber::subtraction_c( uint8_t const * const lhs, uint8_t const * const rhs, uint8_t * const dest, uint32_t const length, uint32_t const destLength )
{
   twos_compliment_c( rhs, dest, length, destLength );
   internal_addition_c( lhs, dest, dest, length, destLength );

   if ( (dest[destLength - 1] & 0x80) == 0x80 )
   {
      twos_compliment( dest, dest, destLength );
      return true;
   }
   return false;
}

//---------------------------------------------------------------------------------------------------------------------

float NDynamicNumber::create_float( uint8_t const * const src, uint32_t const length, int32_t const exponent, bool const negative )
{
   if ( length == 0 )
   {
      return 0.f;
   }

   // single precision has a single bit for sign
   // an 8 bit exponent offset by 127
   // 24 bit significand with a single unrepresented bit
   int32_t resultExponent = exponent + length * 8;
   uint32_t resultMantissa = 0;

   for ( int32_t i = length - 1; i >= 0; --i )
   {
      if ( src[i] != 0 )
      {
         for ( int32_t j = 0; j < 4 && i >= 0; ++j, --i )
         {
            resultMantissa <<= 8;
            resultMantissa |= src[i];
            resultExponent -= 8;
         }
         break;
      }
      else if ( i == 0 )
      {
         // didn't find any bits set
         return 0.f;
      }
      resultExponent -= 8;
   }

   //printf( "  info: length: %d result exponent: %d result mantissa: %x\n", length, resultExponent, resultMantissa );

   if ( resultMantissa == 0 )
   {
      return 0.f;
   }

   // normalize
   resultExponent += 23;

   while ( resultMantissa < 0x00800000 )
   {
      resultMantissa <<= 1;
      resultExponent--;
   }


   while ( resultMantissa > 0x00ffffff )
   {
      resultMantissa >>= 1;
      resultExponent++;
   }

   uint32_t const intValue = (static_cast<uint32_t>(resultExponent + 127) << 23) | (resultMantissa & 0x007fffff);

   //printf( "     %x\n ", intValue );
   if ( negative )
   {
      return -*reinterpret_cast<float const *>(&intValue);
   }
   return *reinterpret_cast<float const *>(&intValue);
}

//---------------------------------------------------------------------------------------------------------------------

double NDynamicNumber::create_double( uint8_t const * const src, uint32_t const length, int32_t const exponent, bool const negative )
{
   if ( length == 0 )
   {
      return 0.0;
   }

   // double precision has a single bit for sign
   // an 11 bit exponent offset by 1023
   // 52 bit significand with a single unrepresented bit
   int32_t resultExponent = exponent + length * 8;
   uint64_t resultMantissa = 0;

   for ( int32_t i = length - 1; i >= 0; --i )
   {
      if ( src[i] != 0 )
      {
         for ( int32_t j = 0; j < 8 && i >= 0; ++j, --i )
         {
            resultMantissa <<= 8;
            resultMantissa |= src[i];
            resultExponent -= 8;
         }
         break;
      }
      else if ( i == 0 )
      {
         // didn't find any bits set
         return 0.f;
      }
      resultExponent -= 8;
   }

   if ( resultMantissa == 0 )
   {
      return 0.f;
   }

   // normalize
   resultExponent += 52;

   while ( resultMantissa < 0x0010000000000000ull )
   {
      resultMantissa <<= 1;
      resultExponent--;
   }


   while ( resultMantissa > 0x001fffffffffffffull )
   {
      resultMantissa >>= 1;
      resultExponent++;
   }

   uint64_t const intValue = (static_cast<uint64_t>(resultExponent + 1023) << 52) | (resultMantissa & 0x000fffffffffffffull);

   //printf( "     %llx\n ", intValue );

   if ( negative )
   {
      return -*reinterpret_cast<double const *>(&intValue);
   }
   return *reinterpret_cast<double const *>(&intValue);
}
