#include "math/TFixedPoint.h"
#include <immintrin.h>
#include <cstring>

namespace
{
   template< typename TDataType >
   void shift_left_1( TDataType* const data, uint32_t const length )
   {
      static int32_t const skBitCount = sizeof( TDataType ) * 8;
      for (uint32_t i = length - 1; i > 0; --i)
      {
         data[i] = data[i] << 1 | (data[i - 1] >> (skBitCount - 1));
      }

      data[0] <<= 1;
   }

   void shift_left_32( uint32_t* const data, uint32_t const length )
   {
      for (uint32_t i = length - 1; i > 0; --i)
      {
         data[i] = data[i - 1];
      }

      data[0] = 0;
   }

   void shift_left_32( uint16_t* const data, uint32_t const length )
   {
      for (uint32_t i = length - 2; i > 1; --i)
      {
         data[i] = data[i - 2];
      }
      data[1] = 0;
      data[0] = 0;
   }

   void shift_left_32( uint8_t* const data, uint32_t const length )
   {
      for (uint32_t i = length - 4; i > 3; --i)
      {
         data[i] = data[i - 4];
      }
      data[3] = 0;
      data[2] = 0;
      data[1] = 0;
      data[0] = 0;
   }

   void shift_left_16( uint16_t* const data, uint32_t const length )
   {
      for (uint32_t i = length - 1; i > 0; --i)
      {
         data[i] = data[i - 1];
      }

      data[0] = 0;
   }

   void shift_left_16( uint8_t* const data, uint32_t const length )
   {
      for (uint32_t i = length - 2; i > 1; --i)
      {
         data[i] = data[i - 2];
      }

      data[1] = 0;
      data[0] = 0;
   }

   void shift_left_8( uint8_t* const data, uint32_t const length )
   {
      for (uint32_t i = length - 1; i > 0; --i)
      {
         data[i] = data[i - 1];
      }

      data[0] = 0;
   }

   template< typename TDataType >
   void shift_right_1( TDataType* const data, uint32_t const length )
   {
      static int32_t const skBitCount = sizeof( TDataType ) * 8;
      for (uint32_t i = 0; i < length - 1; ++i)
      {
         data[i] = data[i] >> 1 | ((data[i + 1] & 1) << (skBitCount - 1));
      }
      data[length - 1] = (data[length - 1] >> 1);
   }

   void shift_right_8( uint8_t* const data, uint32_t const length )
   {
      for (uint32_t i = 0; i < length - 1; ++i)
      {
         data[i] = data[i + 1];
      }
      data[length - 1] = 0;
   }

   // dest can be rhs or lhs
   template< typename type >
   void internal_addition( type const* const lhs, type const* const rhs, type * const dest, uint32_t const length )
   {
      using storage_traits = NFixedPoint::TStorageTraits< type >;

      typename storage_traits::TNextType carry = 0;

      for (uint32_t i = 0; i < length; ++i)
      {
         typename storage_traits::TNextType value = static_cast< storage_traits::TNextType>(lhs[i]) + rhs[i] + carry;
         dest[i] = value & storage_traits::skMask;
         carry = (value >> storage_traits::skBitCount) & 1;
      }
   }

   template<>
   void internal_addition( uint64_t const* const lhs, uint64_t const* const rhs, uint64_t * const dest, uint32_t const length )
   {
      uint8_t carry = 0;

      for (uint32_t i = 0; i < length; ++i)
      {
#if defined(_MSC_VER)
         carry = _addcarryx_u64( static_cast<uint8_t>(carry), lhs[i], rhs[i], &dest[i] );
#else
         carry = _addcarryx_u64( static_cast<uint8_t>(carry), lhs[i], rhs[i], 
            reinterpret_cast< long long unsigned *>( &dest[i] ) );
#endif
      }
   }

   // dest can be src
   void twos_compliment( uint8_t const* const src, uint8_t* const dest, uint32_t const length )
   {
      // invert
      for (uint32_t i = 0; i < length; ++i)
      {
         dest[i] = ~src[i];
      }

      // add one
      uint16_t carry = 1;
      for (uint32_t i = 0; i < length; ++i)
      {
         uint16_t const value = dest[i] + carry;
         dest[i] = value & 0xff;
         carry = (value >> 8) & 1;
      }
   }

   int32_t find_exponent( uint8_t const* const data, uint32_t const length, uint32_t const wholeBytes )
   {
      int32_t exponent = wholeBytes * 8;

      // find the first byte
      for (int32_t i = length - 1; i >= 0; --i)
      {
         exponent -= 8;

         if (data[i] != 0)
         {
            uint8_t byteData = data[i];
            // find the top bit
            while (byteData > 1)
            {
               byteData >>= 1;
               exponent++;
            }
            return exponent;
         }
      }

      return 0;
   }
}

void NFixedPoint::shift_left( uint8_t* const data, uint32_t const length, uint32_t const shiftAmount )
{
   uint32_t remainingShift = shiftAmount;
   while (remainingShift > 0)
   {
      if (remainingShift > 32)
      {
         if ((length & 3) == 0)
         {
            shift_left_32( reinterpret_cast< uint32_t * >(data), length / 4 );
         }
         else if ((length & 1) == 0)
         {
            shift_left_32( reinterpret_cast<uint16_t*>(data), length / 2);
         }
         else
         {
            shift_left_32( data, length );
         }

         remainingShift -= 32;
      }
      else if (remainingShift > 16)
      {
         if ((length & 1) == 0)
         {
            shift_left_16( reinterpret_cast<uint16_t*>(data), length / 2 );
         }
         else
         {
            shift_left_16( data, length );
         }

         remainingShift -= 16;
      }
      else if (remainingShift > 8)
      {
         shift_left_8( data, length );
         remainingShift -= 8;
      }
      else
      {
         if ((length & 3) == 0)
         {
            shift_left_1( reinterpret_cast<uint32_t*>(data), length / 4 );
         }
         else if ((length & 1) == 0)
         {
            shift_left_1( reinterpret_cast<uint16_t*>(data), length / 2 );
         }
         else
         {
            shift_left_1( data, length );
         }

         remainingShift--;
      }
   }
}

void NFixedPoint::shift_right( uint8_t* const data, uint32_t const length, uint32_t const shiftAmount )
{
   uint32_t remainingShift = shiftAmount;
   while (remainingShift > 0)
   {
      if (remainingShift > 8)
      {
         shift_right_8( data, length );
         remainingShift -= 8;
      }
      else
      {
         if ((length & 3) == 0)
         {
            shift_right_1( reinterpret_cast<uint32_t*>(data), length / 4 );
         }
         else if ((length & 1) == 0)
         {
            shift_right_1( reinterpret_cast<uint16_t*>(data), length / 2 );
         }
         else
         {
            shift_right_1( data, length );
         }

         remainingShift--;
      }
   }
}

void NFixedPoint::byte_copy( uint8_t const* const src, uint8_t* const dest, uint32_t const srcLength, uint32_t const dstLength )
{
   if (srcLength >= dstLength)
   {
      ::memcpy( dest, src, dstLength );
   }
   else
   {
      ::memcpy( dest, src, srcLength );
   }
}

void NFixedPoint::addition( uint8_t const* const lhs, uint8_t const * const rhs, uint8_t* const dest, uint32_t const length )
{
   if ((length & 3) == 0)
   {
      internal_addition( reinterpret_cast<uint32_t const*>(lhs), 
                         reinterpret_cast<uint32_t const*>(rhs),
                         reinterpret_cast<uint32_t*>(dest), length / 4 );
   }
   else if ((length & 3) == 0)
   {
      internal_addition( reinterpret_cast<uint16_t const*>(lhs),
                         reinterpret_cast<uint16_t const*>(rhs),
                         reinterpret_cast<uint16_t*>(dest), length / 4 );
   }
   else
   {
      internal_addition( lhs, rhs, dest, length );
   }
}

bool NFixedPoint::subtraction( uint8_t const* const lhs, uint8_t const * const rhs, uint8_t* const dest, uint32_t const length )
{
   twos_compliment( rhs, dest, length );
   internal_addition( lhs, dest, dest, length );

   if ((dest[length - 1] & 1) == 1)
   {
      twos_compliment( dest, dest, length );
      return true;
   }
   return false;
}

bool NFixedPoint::load_float_single( float const f, uint8_t * const dest, uint32_t const length, uint32_t const wholeBytes )
{
   uint32_t const intValue = *reinterpret_cast<uint32_t const*>(&f);

   bool const sign = (intValue & 0x80000000) != 0;
   int32_t const exponent = ((intValue >> 23) & 0xff) - 127;
   uint32_t const mantissa = (intValue & 0x007fffff) | 0x00800000;

   // need to figure out what to do about precision loss
   // load up the mantissa at the bottom
   for (uint32_t i = 0; i < 3 && i < length; ++i)
   {
      dest[i] = (mantissa >> (i * 8)) & 0xff;
   }

   // normalize to our internal fixed point position
   int32_t const shiftLeftAmount = ((length - wholeBytes) * 8 - 23 + exponent);

   if (shiftLeftAmount < 0)
   {
      shift_right( dest, length, static_cast<uint32_t>(-shiftLeftAmount) );
   }
   else
   {
      shift_left( dest, length, static_cast<uint32_t>(shiftLeftAmount) );
   }

   return (sign);
}

bool NFixedPoint::load_float_double( double const f, uint8_t * const dest, uint32_t const length, uint32_t const wholeBytes )
{
   uint64_t const intValue = *reinterpret_cast<uint64_t const*>(&f);

   bool const sign = (intValue & 0x8000000000000000ull) != 0;
   int32_t const exponent = ((intValue >> 52) & 0x07ff) - 1023;
   uint64_t const mantissa = (intValue & 0x000fffffffffffffull) | 0x0010000000000000ull;

   // need to figure out what to do about precision loss
   // 
   // load up the mantissa at the bottom
   for (uint32_t i = 0; i < 7 && i < length; ++i)
   {
      dest[i] = (mantissa >> (i * 8)) & 0xff;
   }

   // normalize to our internal fixed point position
   int32_t const shiftLeftAmount = ((length - wholeBytes) * 8 - 52 + exponent);

   if (shiftLeftAmount < 0)
   {
      shift_right( dest, length, static_cast<uint32_t>(-shiftLeftAmount) );
   }
   else
   {
      shift_left( dest, length, static_cast<uint32_t>(shiftLeftAmount) );
   }

   return sign;
}

float NFixedPoint::create_float_single(uint8_t const * const src, uint32_t const length, uint32_t const wholeBytes, bool const negative )
{
   // single precision has a single bit for sign
   // an 8 bit exponent offset by 127
   // 24 bit significand with a single unrepresented bit

   // offset by one since the decimal will be right of the top bit
   int32_t exponent = wholeBytes * 8 - 1;
   uint32_t mantissa = 0;

   // find the first byte
   for (int32_t i = length - 1; i >= 0; --i)
   {
      exponent -= 8;

      if (src[i] != 0)
      {
         // single precision has 3 bytes of mantissa, but
         // grab four since we will be shifting off the 
         // remainder
         for (int32_t j = 0; j < 4; ++j)
         {
            mantissa <<= 8;
            if (i - j >= 0)
            {
               mantissa |= src[i - j];
            }
         }
         break;
      }
      else if (i == 0)
      {
         // didn't find any bits set
         return 0.f;
      }
   }

   // find the top bit
   while (mantissa > 0x00ffffff)
   {
      mantissa >>= 1;
      exponent++;
   }

   uint32_t const intValue = (static_cast<uint32_t>(exponent + 127) << 23) | (mantissa & 0x007fffff);

   if (negative)
   {
      return -*reinterpret_cast<float const*>(&intValue);
   }
   return *reinterpret_cast<float const*>(&intValue);
}

//-----------------------------------------------------------------------------

double NFixedPoint::create_float_double( uint8_t const* const src, uint32_t const length, uint32_t const wholeBytes, bool const negative )
{
   // double precision has a single bit for sign
   // an 11 bit exponent offset by 1023
   // 52 bit significand with a single unrepresented bit

   int64_t exponent = wholeBytes * 8 - 4;
   uint64_t mantissa = 0;

   // find the first byte
   for (int32_t i = length - 1; i >= 0; --i)
   {
      exponent -= 8;

      if (src[i] != 0)
      {
         // double precision has 6.5ish bytes of mantissa, but
         // grab seven since we will be shifting off the 
         // remainder
         for (int32_t j = 0; j < 8; ++j)
         {
            mantissa <<= 8;
            if (i - j >= 0)
            {
               mantissa |= src[i - j];
            }
         }
         break;
      }
      else if (i == 0)
      {
         // didn't find any bits set
         return 0.f;
      }
   }

   // find the top bit
   while (mantissa > 0x001fffffffffffffull)
   {
      mantissa >>= 1;
      exponent++;
   }

   uint64_t const intValue = (static_cast<uint64_t>(exponent + 1023) << 52) | (mantissa & 0x000fffffffffffffull);

   if (negative)
   {
      return -*reinterpret_cast<double const*>(&intValue);
   }
   return *reinterpret_cast<double const*>(&intValue);
}


bool NFixedPoint::reciprocal_approximation( uint8_t const* const src, uint8_t* const dest, uint32_t const length, uint32_t const wholeBytes )
{
   uint8_t skReciprocalTable[256] =
   {
      // 128 entries from (1/1 -> 1/2) * 128

      // Generated using:
      // for (int32_t i = 0; i < 128; ++i)
      // {
      //    printf( " 0x%02X, ", (128 * 128) / (128 + i) );
      //    if ((i & 7) == 7) printf( "\n" );
      // }

      // The look up only needs to create 128 values
      // where the msb in an 1.7 fixed point value
      // is 1. Only half of a full table is needed since
      // denormalized numbers are not represented.

      0x80,  0x7F,  0x7E,  0x7D,  0x7C,  0x7B,  0x7A,  0x79,
      0x78,  0x77,  0x76,  0x75,  0x75,  0x74,  0x73,  0x72,
      0x71,  0x70,  0x70,  0x6F,  0x6E,  0x6D,  0x6D,  0x6C,
      0x6B,  0x6B,  0x6A,  0x69,  0x69,  0x68,  0x67,  0x67,
      0x66,  0x65,  0x65,  0x64,  0x63,  0x63,  0x62,  0x62,
      0x61,  0x60,  0x60,  0x5F,  0x5F,  0x5E,  0x5E,  0x5D,
      0x5D,  0x5C,  0x5C,  0x5B,  0x5B,  0x5A,  0x5A,  0x59,
      0x59,  0x58,  0x58,  0x57,  0x57,  0x56,  0x56,  0x55,
      0x55,  0x54,  0x54,  0x54,  0x53,  0x53,  0x52,  0x52,
      0x51,  0x51,  0x51,  0x50,  0x50,  0x4F,  0x4F,  0x4F,
      0x4E,  0x4E,  0x4E,  0x4D,  0x4D,  0x4C,  0x4C,  0x4C,
      0x4B,  0x4B,  0x4B,  0x4A,  0x4A,  0x4A,  0x49,  0x49,
      0x49,  0x48,  0x48,  0x48,  0x47,  0x47,  0x47,  0x46,
      0x46,  0x46,  0x46,  0x45,  0x45,  0x45,  0x44,  0x44,
      0x44,  0x43,  0x43,  0x43,  0x43,  0x42,  0x42,  0x42,
      0x42,  0x41,  0x41,  0x41,  0x41,  0x40,  0x40,  0x40
   };

   // need to make a proper guess, we can do this to a few bits using a look up table
   // and a bit of exponent math
   int32_t const exponent = find_exponent( src, length, wholeBytes );
   int32_t const negativeExponent = -exponent; // for division the exponent is negated, 1/x = x ^ -1
   uint32_t const shiftAmount = negativeExponent + (length - wholeBytes) * 8;

   // value is too big to hold, should return an error
   if (shiftAmount > length * 8)
   {
      return false;
   }

   // need to find a good spot in the table, want to normalize
   // to a 1.7 8 bit fixed point and then do a lookup using the
   // last 7 bits
   uint8_t tableOffset = 0;
   {
      int32_t const bitIndex = exponent + (length - wholeBytes) * 8;
      int32_t const byteIndex = (bitIndex >> 3);
      int32_t const shiftBit = exponent & 0x7;

      // get two bytes out of the array
      uint16_t bits = src[byteIndex] << 8;
      if (byteIndex > 0)
      {
         bits |= src[byteIndex - 1];
      }

      // normalize the bits
      tableOffset = (bits >> (shiftBit + 1)) & 0x7f;
   }

  dest[0] = skReciprocalTable[tableOffset];

   // normalize the value
   if (shiftAmount < 7)
   {
      shift_right(dest, length, 7 - shiftAmount );

   }
   else
   {
      shift_left(dest, length, shiftAmount - 7 );
   }

   return true;
}
