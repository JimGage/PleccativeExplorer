
#include <utility>

#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <immintrin.h>
#include <x86intrin.h>

#ifndef __umulh
#define __umulh(a, b) (static_cast<uint64_t>((static_cast<unsigned __int128>(a) * (b)) >> 64))
#endif
#endif

//---------------------------------------------------------------------------------------------------------------------

template< typename TStorageType >
inline void NDynamicNumber::normalize_for_memory( std::vector< TStorageType > & mantissa )
{
   // trim off the top
   while ( mantissa.size() > 1 )
   {
      if ( mantissa.back() == 0 )
      {
         mantissa.pop_back();
      }
      else
      {
         break;
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TStorageType >
inline void NDynamicNumber::multiply( TStorageType const * const lhs,
                                      uint32_t const leftWords,
                                      TStorageType const * const rhs,
                                      uint32_t const rightWords,
                                      TStorageType * const dest )
{
   using storage_traits = TStorageTraits< TStorageType >;
   for ( uint32_t rhsIndex = 0; rhsIndex < rightWords; ++rhsIndex )
   {
      if ( rhs[rhsIndex] != 0 )
      {
         typename storage_traits::TNextType carry = 0;
         for ( uint32_t lhsIndex = 0; lhsIndex < leftWords; ++lhsIndex )
         {
            typename storage_traits::TNextType const value = static_cast<storage_traits::TNextType>(lhs[lhsIndex]) *
               static_cast<storage_traits::TNextType>(rhs[rhsIndex]) +
               dest[rhsIndex + lhsIndex] +
               carry;

            dest[rhsIndex + lhsIndex] = value & storage_traits::skMask;;
            carry = value >> storage_traits::skBitCount;
         }

         // propagate the carry value
         uint32_t index = rhsIndex + leftWords;
         while ( carry != 0 && index < (leftWords + rightWords) )
         {
            typename storage_traits::TNextType const value = dest[index] + carry;
            dest[index] = value & storage_traits::skMask;;
            carry = value >> storage_traits::skBitCount;
            index++;
         }
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

template< >
inline void NDynamicNumber::multiply( uint64_t const * const lhs,
                                      uint32_t const leftWords,
                                      uint64_t const * const rhs,
                                      uint32_t const rightWords,
                                      uint64_t * const dest )
{
   for ( uint32_t rhsIndex = 0; rhsIndex < rightWords; ++rhsIndex )
   {
      if ( rhs[rhsIndex] != 0 )
      {
         uint64_t carry = 0;
         for ( uint32_t lhsIndex = 0; lhsIndex < leftWords; ++lhsIndex )
         {
            uint64_t const hiWord = __umulh( lhs[lhsIndex], rhs[rhsIndex] );
            uint64_t const lowWord = lhs[lhsIndex] * rhs[rhsIndex];

#if defined(_MSC_VER)
            uint32_t lowCarry = _addcarry_u64( 0, dest[rhsIndex + lhsIndex], lowWord, dest + rhsIndex + lhsIndex );
            lowCarry += _addcarry_u64( 0, dest[rhsIndex + lhsIndex], carry, dest + rhsIndex + lhsIndex );
#else
            uint32_t lowCarry = _addcarry_u64( 0, dest[rhsIndex + lhsIndex], lowWord, 
               reinterpret_cast< long long unsigned *>(dest + rhsIndex + lhsIndex ) );
            lowCarry += _addcarry_u64( 0, dest[rhsIndex + lhsIndex], carry, 
               reinterpret_cast< long long unsigned *>(dest + rhsIndex + lhsIndex ) );
#endif
            carry = hiWord + lowCarry;
         }

         // propagate the carry value
         uint32_t index = rhsIndex + leftWords;
         while ( carry != 0 && index < (leftWords + rightWords) )
         {
#if defined(_MSC_VER)
            carry = _addcarry_u64( 0, dest[index], carry, dest + index );
#else            
            carry = _addcarry_u64( 0, dest[index], carry, 
               reinterpret_cast< long long unsigned *>(dest + index ) );
#endif
            index++;
         }
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TStorageType >
inline bool NDynamicNumber::gte( TStorageType const * const lhs,
                                 TStorageType const * const rhs,
                                 uint32_t const wordCount )
{
   for ( int32_t index = wordCount; index != 0; --index )
   {
      if ( lhs[index - 1] != rhs[index - 1] )
      {
         if ( lhs[index - 1] < rhs[index - 1] )
         {
            return false;
         }
         break;
      }
   }

   return true;
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TStorageType >
inline void NDynamicNumber::slow_div_mod( TStorageType const * const dividend,
                                          TStorageType const * const divisor,
                                          TStorageType * const quotient,
                                          TStorageType * const remainder,
                                          int32_t const wordCount )
{

   using storage_traits = TStorageTraits< TStorageType >;

   // could be an alloca
   std::vector< TStorageType > negativeDivisor;
   negativeDivisor.reserve( wordCount );

   for ( int32_t i = 0; i < wordCount; ++i )
   { 
      negativeDivisor.push_back( ~divisor[i] );
   }

   // build a two's compliment value
   uint16_t carry = 1;
   uint8_t * const byteNegativeDivisor = reinterpret_cast<uint8_t *>(negativeDivisor.data());

   for ( uint32_t i = 0; i < wordCount * storage_traits::skByteCount; ++i )
   {
      uint16_t const value = byteNegativeDivisor[i] + carry;
      byteNegativeDivisor[i] = value & 0xff;
      carry = value >> 8;
   }

   for ( uint32_t i = 0; i < wordCount * storage_traits::skBitCount; ++i)
   {
      shift_left( reinterpret_cast<uint8_t *>(remainder),
                     static_cast<int32_t>(wordCount * storage_traits::skByteCount),
                     1 );
      uint32_t const offset = wordCount * storage_traits::skBitCount - i - 1;
      uint32_t const bitOffset = offset & ((1<<storage_traits::skLogBitCount)-1);
      uint32_t const byteOffset = offset >> storage_traits::skLogBitCount;
      remainder[0] |= (dividend[byteOffset] >> bitOffset) & 1;
      if ( gte( remainder, divisor, wordCount ) )
      {
         addition( reinterpret_cast<uint8_t const*>(remainder), 
                   byteNegativeDivisor, 
                   reinterpret_cast<uint8_t *>(remainder), wordCount * storage_traits::skByteCount );
         quotient[byteOffset] |= 1ll << bitOffset;
      }
   }
}

//---------------------------------------------------------------------------------------------------------------------
//
//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType>::TDynamicNumber( NDynamicNumber::ESign const sign,
                                                     TMantissa const& mantissa )
   : mMantissa( mantissa )
   , mSign( sign )
   , mClassification( NDynamicNumber::EClassification::RealNumber )
{
   NDynamicNumber::normalize_for_memory( mMantissa );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType>::TDynamicNumber( NDynamicNumber::ESign const sign,
                                                     NDynamicNumber::EClassification const classification,
                                                     TMantissa const& mantissa )
   : mMantissa( mantissa )
   , mSign( sign )
   , mClassification( classification )
{
   if ( mClassification == NDynamicNumber::EClassification::RealNumber )
   {
      NDynamicNumber::normalize_for_memory( mMantissa );
   }
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType>::TDynamicNumber( NDynamicNumber::ESign const sign,
                                                     NDynamicNumber::EClassification const classification,
                                                     TMantissa && mantissa )
   : mMantissa( std::move( mantissa ) )
   , mSign( sign )
   , mClassification( classification )
{
   if ( mClassification == NDynamicNumber::EClassification::RealNumber )
   {
      NDynamicNumber::normalize_for_memory( mMantissa );
   }
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType>::TDynamicNumber( TDynamicNumber && dynamicNumber )
   : mMantissa( std::move( dynamicNumber.mMantissa ) )
   , mSign( dynamicNumber.mSign )
   , mClassification( dynamicNumber.mClassification )
{
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::FromInt32( int32_t const integer )
{
   constexpr int32_t skLocalByteCount = 4;
   int32_t const requiredSize = ((storage_traits::skByteCount - 1) + skLocalByteCount) / 
                                storage_traits::skByteCount;

   TMantissa mantissa( requiredSize, 0 );

   int64_t const localInteger = integer > 0 ? integer : -integer;
   NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(&localInteger),
              reinterpret_cast<uint8_t *>(mantissa.data()) ,
              skLocalByteCount,
              skLocalByteCount );

   return TDynamicNumber< TStorageType >( integer < 0 ? NDynamicNumber::ESign::Negative : NDynamicNumber::ESign::Positive,
                                          NDynamicNumber::EClassification::RealNumber,
                                          std::move( mantissa ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::FromInt64( int64_t const integer )
{
   constexpr int32_t skLocalByteCount = 8;
   int32_t const requiredSize = ((storage_traits::skByteCount - 1) + skLocalByteCount) /
                                storage_traits::skByteCount;

   TMantissa mantissa( requiredSize, 0 );

   int64_t const localInteger = integer > 0 ? integer : -integer;
   NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(&localInteger),
              reinterpret_cast<uint8_t *>(mantissa.data()),
              skLocalByteCount,
              skLocalByteCount );

   return TDynamicNumber< TStorageType >( integer < 0 ? NDynamicNumber::ESign::Negative : NDynamicNumber::ESign::Positive,
                                          NDynamicNumber::EClassification::RealNumber,
                                          std::move( mantissa ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::FromFloatSingle( float const realValue )
{
   uint32_t const intValue = *reinterpret_cast<uint32_t const *>(&realValue);

   bool const sign = (intValue & 0x80000000) != 0;
   int32_t const exponent = ((intValue >> 23) & 0xff) - 127;
   uint32_t const mantissa = (intValue & 0x007fffff) | 0x00800000;

   constexpr int32_t skLocalByteCount = 4;
   int32_t requiredSize = ((storage_traits::skByteCount - 1) + skLocalByteCount) /
      storage_traits::skByteCount;

   int32_t const shiftExponent = exponent - 23;

   if ( shiftExponent > 0 )
   {
      requiredSize += (shiftExponent + storage_traits::skBitCount - 1) / storage_traits::skBitCount;
   }

   TMantissa targetMantissa( requiredSize, 0 );

   NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(&mantissa),
                              reinterpret_cast<uint8_t *>(targetMantissa.data()),
                              skLocalByteCount,
                              skLocalByteCount );

   if ( shiftExponent < 0 )
   {
      NDynamicNumber::shift_right( reinterpret_cast<uint8_t *>(targetMantissa.data()),
                                   static_cast<int32_t>(targetMantissa.size() * storage_traits::skByteCount),
                                  -shiftExponent );
   }
   else
   {
      NDynamicNumber::shift_left( reinterpret_cast<uint8_t *>(targetMantissa.data()),
                                  static_cast<int32_t>(targetMantissa.size() * storage_traits::skByteCount),
                                  shiftExponent );
   }

   return TDynamicNumber< TStorageType >( sign ? NDynamicNumber::ESign::Negative : NDynamicNumber::ESign::Positive,
                                          NDynamicNumber::EClassification::RealNumber,
                                          std::move( targetMantissa ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::FromFloatDouble( double const realValue )
{
   uint64_t const intValue = *reinterpret_cast<uint64_t const *>(&realValue);

   bool const sign = (intValue & 0x8000000000000000ull) != 0;
   int32_t const exponent = ((intValue >> 52) & 0x07ff) - 1023;
   uint64_t const mantissa = (intValue & 0x000fffffffffffffull) | 0x0010000000000000ull;

   constexpr int32_t skLocalByteCount = 8;
   int32_t requiredSize = ((storage_traits::skByteCount - 1) + skLocalByteCount) /
      storage_traits::skByteCount;

   int32_t const shiftExponent = exponent - 52;

   if ( shiftExponent > 0 )
   {
      requiredSize += (shiftExponent + storage_traits::skBitCount - 1) / storage_traits::skBitCount;
   }

   TMantissa targetMantissa( requiredSize, 0 );

   NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(&mantissa),
                              reinterpret_cast<uint8_t *>(targetMantissa.data()),
                              skLocalByteCount,
                              skLocalByteCount );

   if ( shiftExponent < 0 )
   {
      NDynamicNumber::shift_right( reinterpret_cast<uint8_t *>(targetMantissa.data()),
                                   static_cast<int32_t>(targetMantissa.size() * storage_traits::skByteCount),
                                   -shiftExponent );
   }
   else
   {
      NDynamicNumber::shift_left( reinterpret_cast<uint8_t *>(targetMantissa.data()),
                                   static_cast<int32_t>(targetMantissa.size() * storage_traits::skByteCount),
                                   shiftExponent );
   }

   return TDynamicNumber< TStorageType >( sign ? NDynamicNumber::ESign::Negative : NDynamicNumber::ESign::Positive,
                                          NDynamicNumber::EClassification::RealNumber,
                                          std::move( targetMantissa ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline int32_t TDynamicNumber<TStorageType>::AsInt32() const
{
   int32_t result = 0;

   constexpr int32_t skLocalByteCount = 4;

   int32_t const bitsPerIteration = storage_traits::skBitCount;
   int32_t bitsRemaining = skLocalByteCount * 8;
   int32_t leftShift = 0;
   int32_t offset = 0;

   while ( offset < mMantissa.size() && bitsRemaining > 0 )
   {
      result |= static_cast<int32_t>(mMantissa[offset]) << leftShift;
      bitsRemaining -= bitsPerIteration;
      leftShift += bitsPerIteration;
      offset++;
   }

   result &= 0x7fffffff;

   if ( IsNegative() )
   {
      return -result;
   }

   return result;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline int64_t TDynamicNumber<TStorageType>::AsInt64() const
{
   int64_t result = 0;

   constexpr int32_t skLocalByteCount = 8;

   int32_t const bitsPerIteration = storage_traits::skBitCount;
   int32_t bitsRemaining = skLocalByteCount * 8;
   int32_t leftShift = 0;
   int32_t offset = 0;

   while ( offset < mMantissa.size() && bitsRemaining > 0 )
   {
      result |= static_cast<int64_t>(mMantissa[offset]) << leftShift;
      bitsRemaining -= bitsPerIteration;
      leftShift += bitsPerIteration;
      offset++;
   }

   result &= 0x7fffffffffffffffll;

   if ( IsNegative() )
   {
      return -result;
   }

   return result;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline float TDynamicNumber<TStorageType>::AsFloatSingle() const
{
   return NDynamicNumber::create_float( reinterpret_cast<uint8_t const * const>(mMantissa.data()),
                                         static_cast<uint32_t>(mMantissa.size() * storage_traits::skByteCount),
                                         0,
                                         mSign == NDynamicNumber::ESign::Negative );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline double TDynamicNumber<TStorageType>::AsFloatDouble() const
{
   return NDynamicNumber::create_double( reinterpret_cast<uint8_t const * const>(mMantissa.data()),
                                         static_cast<uint32_t>(mMantissa.size() * storage_traits::skByteCount),
                                         0,
                                         mSign == NDynamicNumber::ESign::Negative );

}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::One()
{
   return TDynamicNumber< TStorageType >( NDynamicNumber::ESign::Positive,
                                          NDynamicNumber::EClassification::RealNumber,
                                          { 1 } );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::Zero()
{
   return TDynamicNumber< TStorageType >( NDynamicNumber::ESign::Positive,
                                          NDynamicNumber::EClassification::RealNumber,
                                          { 0 } );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::NaN()
{
   return TDynamicNumber< TStorageType >( NDynamicNumber::ESign::Positive,
                                          NDynamicNumber::EClassification::NotANumber,
                                          {} );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::Infinite()
{
   return TDynamicNumber< TStorageType >( NDynamicNumber::ESign::Positive,
                                          NDynamicNumber::EClassification::Infinite,
                                          {} );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline bool TDynamicNumber<TStorageType>::IsNegative() const
{
   return mSign == NDynamicNumber::ESign::Negative;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline bool TDynamicNumber<TStorageType>::IsZero() const
{
   if ( mClassification != NDynamicNumber::EClassification::RealNumber )
   {
      return false;
   }

   for ( TStorageType const value : mMantissa )
   {
      if ( value != 0 )
      {
         return false;
      }
   }
   return true;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline NDynamicNumber::ESign TDynamicNumber<TStorageType>::GetSign() const
{
   return mSign;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline NDynamicNumber::EClassification TDynamicNumber<TStorageType>::GetClassification() const
{
   return mClassification;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
size_t TDynamicNumber<TStorageType>::GetWordCount() const
{
   return mMantissa.size();
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline void TDynamicNumber<TStorageType>::CopyMagnitudeTo(
   TStorageType * const destination,
   size_t const destinationWordCount ) const
{
   for ( size_t index = 0; index < destinationWordCount; ++index )
   {
      destination[index] = index < mMantissa.size() ? mMantissa[index] : 0;
   }
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::operator-() const
{
   if ( IsNegative() )
   {
      return TDynamicNumber<TStorageType>( NDynamicNumber::ESign::Positive,
                                           mClassification,
                                           mMantissa );
   }
   else
   {
      return TDynamicNumber<TStorageType>( NDynamicNumber::ESign::Negative,
                                           mClassification,
                                           mMantissa );
   }
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::operator+( TDynamicNumber const & rhs ) const
{
   if ( mClassification == NDynamicNumber::EClassification::NotANumber ||
        rhs.mClassification == NDynamicNumber::EClassification::NotANumber )
   {
      return NaN();
   }

   TMantissa mantissa{};
   NDynamicNumber::ESign sign = NDynamicNumber::ESign::Positive;

   // can just add directly?
   if ( mMantissa.size() == rhs.mMantissa.size() )
   {
      // initialize
      mantissa.resize( mMantissa.size() + 1, 0 );

      if ( IsNegative() != rhs.IsNegative() )
      {
         if ( IsNegative() )
         {
            bool const negative =
               NDynamicNumber::subtraction_c( reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                                            reinterpret_cast<uint8_t const *>(mMantissa.data()),
                                            reinterpret_cast<uint8_t *>(mantissa.data()), 
                                            static_cast<uint32_t>(rhs.mMantissa.size() * storage_traits::skByteCount ),
                                              static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount ));
            if ( negative )
            {
               sign = NDynamicNumber::ESign::Negative;
            }
         }
         else
         {
            bool const negative =
               NDynamicNumber::subtraction_c( reinterpret_cast<uint8_t const *>(mMantissa.data()),
                                            reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                                            reinterpret_cast<uint8_t *>(mantissa.data()), 
                                            static_cast<uint32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                                            static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
            if ( negative )
            {
               sign = NDynamicNumber::ESign::Negative;
            }
         }
      }
      else
      {
         sign = mSign;
         NDynamicNumber::addition_c( reinterpret_cast<uint8_t const *>(mMantissa.data()),
                                   reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                                   reinterpret_cast<uint8_t *>(mantissa.data()), 
                                   static_cast<uint32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                                   static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
      }
   }
   else
   {
      size_t const requiredWords = std::max( mMantissa.size(), rhs.mMantissa.size() );

      TMantissa leftMantissa( requiredWords, 0 );
      TMantissa rightMantissa( requiredWords, 0 );

      NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(mMantissa.data()),
                                 reinterpret_cast<uint8_t *>(leftMantissa.data()),
                                 static_cast<int32_t>(mMantissa.size() * storage_traits::skByteCount),
                                 static_cast<int32_t>(requiredWords * storage_traits::skByteCount) );

      NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                                 reinterpret_cast<uint8_t *>(rightMantissa.data()),
                                 static_cast<int32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                                 static_cast<int32_t>(requiredWords * storage_traits::skByteCount) );

      mantissa.resize( requiredWords + 1, 0 );

      if ( IsNegative() != rhs.IsNegative() )
      {
         if ( IsNegative() )
         {
            bool const negative =
               NDynamicNumber::subtraction_c( reinterpret_cast<uint8_t const *>(rightMantissa.data()),
                                            reinterpret_cast<uint8_t const *>(leftMantissa.data()),
                                            reinterpret_cast<uint8_t *>(mantissa.data()),
                                            static_cast<uint32_t>(requiredWords * storage_traits::skByteCount),
                                            static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
            if ( negative )
            {
               sign = NDynamicNumber::ESign::Negative;
            }
         }
         else
         {
            bool const negative =
               NDynamicNumber::subtraction_c( reinterpret_cast<uint8_t const *>(leftMantissa.data()),
                                            reinterpret_cast<uint8_t const *>(rightMantissa.data()),
                                            reinterpret_cast<uint8_t *>(mantissa.data()),
                                            static_cast<uint32_t>(requiredWords * storage_traits::skByteCount),
                                            static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
            if ( negative )
            {
               sign = NDynamicNumber::ESign::Negative;
            }
         }
      }
      else
      {
         sign = mSign;
         NDynamicNumber::addition_c( reinterpret_cast<uint8_t const *>(leftMantissa.data()),
                                   reinterpret_cast<uint8_t const *>(rightMantissa.data()),
                                   reinterpret_cast<uint8_t *>(mantissa.data()),
                                   static_cast<uint32_t>(requiredWords * storage_traits::skByteCount),
                                   static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
      }
   }

   return TDynamicNumber( sign, std::move( mantissa ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::operator-( TDynamicNumber const & rhs ) const
{
   if ( mClassification == NDynamicNumber::EClassification::NotANumber ||
        rhs.mClassification == NDynamicNumber::EClassification::NotANumber )
   {
      return NaN();
   }

   TMantissa mantissa{};
   NDynamicNumber::ESign sign = NDynamicNumber::ESign::Positive;

   // can just add directly?
   if ( mMantissa.size() == rhs.mMantissa.size() )
   {
      // initialize
      mantissa.resize( mMantissa.size() + 1, 0 );

      if ( IsNegative() == rhs.IsNegative() )
      {
         if ( IsNegative() )
         {
            bool const negative =
               NDynamicNumber::subtraction_c(reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                                            reinterpret_cast<uint8_t const *>(mMantissa.data()),
                                            reinterpret_cast<uint8_t *>(mantissa.data()),
                                            static_cast<uint32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                                            static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
            if ( negative )
            {
               sign = NDynamicNumber::ESign::Negative;
            }
         }
         else
         {
            bool const negative =
               NDynamicNumber::subtraction_c( reinterpret_cast<uint8_t const *>(mMantissa.data()),
                                            reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                                            reinterpret_cast<uint8_t *>(mantissa.data()),
                                            static_cast<uint32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                                            static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
            if ( negative )
            {
               sign = NDynamicNumber::ESign::Negative;
            }
         }
      }
      else
      {
         sign = mSign;
         NDynamicNumber::addition_c( reinterpret_cast<uint8_t const *>(mMantissa.data()),
                                   reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                                   reinterpret_cast<uint8_t *>(mantissa.data()),
                                   static_cast<uint32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                                   static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
      }
   }
   else
   {
      size_t const requiredWords = std::max( mMantissa.size(), rhs.mMantissa.size() );

      TMantissa leftMantissa( requiredWords, 0 );
      TMantissa rightMantissa( requiredWords, 0 );

      NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(mMantissa.data()),
                                 reinterpret_cast<uint8_t *>(leftMantissa.data()),
                                 static_cast<int32_t>(mMantissa.size() * storage_traits::skByteCount),
                                 static_cast<int32_t>(requiredWords * storage_traits::skByteCount) );

      NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                                 reinterpret_cast<uint8_t *>(rightMantissa.data()),
                                 static_cast<int32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                                 static_cast<int32_t>(requiredWords * storage_traits::skByteCount) );

      mantissa.resize( requiredWords + 1, 0 );

      if ( IsNegative() == rhs.IsNegative() )
      {
         if ( IsNegative() )
         {
            bool const negative =
               NDynamicNumber::subtraction_c( reinterpret_cast<uint8_t const *>(rightMantissa.data()),
                                            reinterpret_cast<uint8_t const *>(leftMantissa.data()),
                                            reinterpret_cast<uint8_t *>(mantissa.data()),
                                            static_cast<uint32_t>(requiredWords * storage_traits::skByteCount),
                                            static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
            if ( negative )
            {
               sign = NDynamicNumber::ESign::Negative;
            }
         }
         else
         {
            bool const negative =
               NDynamicNumber::subtraction_c( reinterpret_cast<uint8_t const *>(leftMantissa.data()),
                                            reinterpret_cast<uint8_t const *>(rightMantissa.data()),
                                            reinterpret_cast<uint8_t *>(mantissa.data()),
                                            static_cast<uint32_t>(requiredWords * storage_traits::skByteCount),
                                            static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );
            if ( negative )
            {
               sign = NDynamicNumber::ESign::Negative;
            }
         }
      }
      else
      {
         sign = mSign;
         NDynamicNumber::addition_c( reinterpret_cast<uint8_t const *>(leftMantissa.data()),
                                   reinterpret_cast<uint8_t const *>(rightMantissa.data()),
                                   reinterpret_cast<uint8_t *>(mantissa.data()),
                                   static_cast<uint32_t>(requiredWords * storage_traits::skByteCount),
                                   static_cast<uint32_t>(mantissa.size() * storage_traits::skByteCount) );

      }
   }

   return TDynamicNumber( sign, std::move( mantissa ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::operator*( TDynamicNumber const & rhs ) const
{
   if ( mClassification == NDynamicNumber::EClassification::NotANumber ||
        rhs.mClassification == NDynamicNumber::EClassification::NotANumber )
   {
      return NaN();
   }

   TMantissa mantissa( mMantissa.size() + rhs.mMantissa.size(), 0 );
   
   NDynamicNumber::ESign sign = mSign == rhs.mSign ? NDynamicNumber::ESign::Positive : NDynamicNumber::ESign::Negative;

   NDynamicNumber::multiply( mMantissa.data(),
                             static_cast<uint32_t>(mMantissa.size()),
                             rhs.mMantissa.data(),
                             static_cast<uint32_t>(rhs.mMantissa.size()),
                             mantissa.data() );

   return TDynamicNumber( sign,
                          std::move( mantissa ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::operator/( TDynamicNumber const & rhs ) const
{
   if ( mClassification == NDynamicNumber::EClassification::NotANumber ||
        rhs.mClassification == NDynamicNumber::EClassification::NotANumber )
   {
      return NaN();
   }

   size_t const mantissaSize = std::max( mMantissa.size(), rhs.mMantissa.size() ) + 1;

   TMantissa divisorMantissa( mantissaSize, 0 );
   TMantissa dividendMantissa( mantissaSize, 0 );

   NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(mMantissa.data()),
                              reinterpret_cast<uint8_t *>(divisorMantissa.data()),
                              static_cast<int32_t>(mMantissa.size() * storage_traits::skByteCount),
                              static_cast<int32_t>(mantissaSize * storage_traits::skByteCount) );

   NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                              reinterpret_cast<uint8_t *>(dividendMantissa.data()),
                              static_cast<int32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                              static_cast<int32_t>(mantissaSize * storage_traits::skByteCount) );

   TMantissa quotient( mantissaSize, 0 );
   TMantissa remainder( mantissaSize, 0 );

   NDynamicNumber::ESign sign = mSign == rhs.mSign ? NDynamicNumber::ESign::Positive : NDynamicNumber::ESign::Negative;

   NDynamicNumber::slow_div_mod( divisorMantissa.data(), 
                                 dividendMantissa.data(), 
                                 quotient.data(), 
                                 remainder.data(), 
                                 static_cast<int32_t>(mantissaSize) );

   return TDynamicNumber( sign, std::move( quotient ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::operator%( TDynamicNumber const & rhs ) const
{
   if ( mClassification == NDynamicNumber::EClassification::NotANumber ||
        rhs.mClassification == NDynamicNumber::EClassification::NotANumber )
   {
      return NaN();
   }

   size_t const mantissaSize = std::max( mMantissa.size(), rhs.mMantissa.size() ) + 1;

   TMantissa divisorMantissa( mantissaSize, 0 );
   TMantissa dividendMantissa( mantissaSize, 0 );

   NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(mMantissa.data()),
                              reinterpret_cast<uint8_t *>(divisorMantissa.data()),
                              static_cast<int32_t>(mMantissa.size() * storage_traits::skByteCount),
                              static_cast<int32_t>(mantissaSize * storage_traits::skByteCount) );

   NDynamicNumber::byte_copy( reinterpret_cast<uint8_t const *>(rhs.mMantissa.data()),
                              reinterpret_cast<uint8_t *>(dividendMantissa.data()),
                              static_cast<int32_t>(rhs.mMantissa.size() * storage_traits::skByteCount),
                              static_cast<int32_t>(mantissaSize * storage_traits::skByteCount) );

   TMantissa quotient( mantissaSize, 0 );
   TMantissa remainder( mantissaSize, 0 );

   NDynamicNumber::ESign sign = mSign == rhs.mSign ? NDynamicNumber::ESign::Positive : NDynamicNumber::ESign::Negative;

   NDynamicNumber::slow_div_mod( divisorMantissa.data(),
                                 dividendMantissa.data(),
                                 quotient.data(),
                                 remainder.data(),
                                 static_cast<int32_t>(mantissaSize) );

   return TDynamicNumber( sign, std::move( remainder ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType>& TDynamicNumber<TStorageType>::operator+=( TDynamicNumber const & rhs )
{
   *this = *this + rhs;
   return *this;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType>& TDynamicNumber<TStorageType>::operator-=( TDynamicNumber const & rhs )
{
   *this = *this - rhs;
   return *this;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType>& TDynamicNumber<TStorageType>::operator*=( TDynamicNumber const & rhs )
{
   *this = *this * rhs;
   return *this;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> & TDynamicNumber<TStorageType>::operator/=( TDynamicNumber const & rhs )
{
   *this = *this / rhs;
   return *this;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> & TDynamicNumber<TStorageType>::operator%=( TDynamicNumber const & rhs )
{
   *this = *this % rhs;
   return *this;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline bool TDynamicNumber<TStorageType>::operator==( TDynamicNumber const & rhs ) const
{
   if ( mClassification != NDynamicNumber::EClassification::RealNumber ||
        rhs.mClassification != NDynamicNumber::EClassification::RealNumber )
   {
      return false;
   }

   if ( mMantissa.size() != rhs.mMantissa.size() )
   {
      return false;
   }

   for ( size_t index = 0; index < mMantissa.size(); ++index )
   {
      if ( mMantissa[index] != rhs.mMantissa[index] )
      {
         return false;
      }
   }

   return true;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline bool TDynamicNumber<TStorageType>::operator!=( TDynamicNumber const & rhs ) const
{
   return !operator==( rhs );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline bool TDynamicNumber<TStorageType>::operator<( TDynamicNumber const & rhs ) const
{
   if ( mClassification != NDynamicNumber::EClassification::RealNumber ||
        rhs.mClassification != NDynamicNumber::EClassification::RealNumber )
   {
      return false;
   }

   if ( mMantissa.size() != rhs.mMantissa.size() )
   {
      return mMantissa.size() < rhs.mMantissa.size();
   }

   for ( size_t index = mMantissa.size(); index != 0; --index )
   {
      if ( mMantissa[index - 1] != rhs.mMantissa[index - 1] )
      {
         if ( mMantissa[index - 1] < rhs.mMantissa[index - 1] )
         {
            return true;
         }
         break;
      }
   }

   return false;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline bool TDynamicNumber<TStorageType>::operator>( TDynamicNumber const & rhs ) const
{
   if ( mClassification != NDynamicNumber::EClassification::RealNumber ||
        rhs.mClassification != NDynamicNumber::EClassification::RealNumber )
   {
      return false;
   }

   if ( mMantissa.size() != rhs.mMantissa.size() )
   {
      return mMantissa.size() > rhs.mMantissa.size();
   }

   for ( size_t index = mMantissa.size(); index != 0; --index )
   {
      if ( mMantissa[index - 1] != rhs.mMantissa[index - 1] )
      {
         if ( mMantissa[index - 1] > rhs.mMantissa[index - 1] )
         {
            return true;
         }
         break;
      }
   }

   return false;
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline bool TDynamicNumber<TStorageType>::operator<=( TDynamicNumber const & rhs ) const
{
   return !operator>( TDynamicNumber( rhs ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline bool TDynamicNumber<TStorageType>::operator>=( TDynamicNumber const & rhs ) const
{
   return !operator<( TDynamicNumber( rhs ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<typename TStorageType>
inline TDynamicNumber<TStorageType> TDynamicNumber<TStorageType>::gcd( TDynamicNumber const & lhs, TDynamicNumber const & rhs )
{
   if ( lhs.IsZero() )
   {
      return rhs;
   }

   if ( rhs.IsZero() )
   {
      return lhs;
   }

   if ( lhs < rhs )
   {
      return gcd( lhs, rhs % lhs );
   }

   return gcd( rhs, lhs % rhs );
}

//---------------------------------------------------------------------------------------------------------------------
