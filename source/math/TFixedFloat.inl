
//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType>::TFixedFloat()
   : mMantissa( TFixed::Zero() )
{
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType>::TFixedFloat( TFixed const & mantissa, int32_t const exponent )
   : mMantissa( TFixed::Zero() )
{
   *this = FromScaledMantissa( mantissa, exponent );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::Zero()
{
   return TFixedFloat();
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::One()
{
   return FromFixedPoint( TFixed::One() );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::FromInt32( int32_t const value )
{
   return FromFixedPoint( TFixed::FromInt32( value ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::FromInt64( int64_t const value )
{
   return FromFixedPoint( TFixed::FromInt64( value ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::FromFloatDouble( double const value )
{
   if ( std::isnan( value ) )
   {
      return NotANumber();
   }
   if ( std::isinf( value ) )
   {
      return Infinite( std::signbit( value ) );
   }
   return FromFixedPoint( TFixed::FromFloatDouble( value ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::FromFixedPoint( TFixed const & value )
{
   return FromScaledMantissa( value, 0 );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline typename TFixedFloat<nWords, nWholeWords, TStorageType>::TFixed const & TFixedFloat<nWords, nWholeWords, TStorageType>::Mantissa() const
{
   return mMantissa;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline int32_t TFixedFloat<nWords, nWholeWords, TStorageType>::Exponent() const
{
   return mExponent;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::IsZero() const
{
   return mClassification == EClassification::RealNumber && mMantissa.IsZero();
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::IsNegative() const
{
   return mClassification != EClassification::NotANumber &&
      !mMantissa.IsZero() && mMantissa.IsNegative();
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline double TFixedFloat<nWords, nWholeWords, TStorageType>::AsFloatDouble() const
{
   if ( mClassification == EClassification::NotANumber )
   {
      return std::numeric_limits<double>::quiet_NaN();
   }
   if ( mClassification == EClassification::Infinite )
   {
      return IsNegative()
         ? -std::numeric_limits<double>::infinity()
         : std::numeric_limits<double>::infinity();
   }
   return std::ldexp( mMantissa.AsFloatDouble(), mExponent );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline typename TFixedFloat<nWords, nWholeWords, TStorageType>::EClassification
TFixedFloat<nWords, nWholeWords, TStorageType>::GetClassification() const
{
   return mClassification;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::operator-() const
{
   if ( mClassification == EClassification::NotANumber )
   {
      return NotANumber();
   }
   if ( mClassification == EClassification::Infinite )
   {
      return Infinite( !IsNegative() );
   }
   return TFixedFloat( -mMantissa, mExponent, NormalizedTag{} );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::operator+( TFixedFloat const & rhs ) const
{
   if ( mClassification == EClassification::NotANumber ||
        rhs.mClassification == EClassification::NotANumber )
   {
      return NotANumber();
   }
   if ( mClassification == EClassification::Infinite )
   {
      if ( rhs.mClassification == EClassification::Infinite &&
           IsNegative() != rhs.IsNegative() )
      {
         return NotANumber();
      }
      return *this;
   }
   if ( rhs.mClassification == EClassification::Infinite )
   {
      return rhs;
   }
   if ( IsZero() )
   {
      return rhs;
   }
   if ( rhs.IsZero() )
   {
      return *this;
   }

   int32_t const commonExponent = ( std::max )( mExponent, rhs.mExponent );
   TFixed lhsMantissa = mMantissa;
   TFixed rhsMantissa = rhs.mMantissa;
   ScaleDown( lhsMantissa, static_cast<int64_t>( commonExponent ) - mExponent );
   ScaleDown( rhsMantissa, static_cast<int64_t>( commonExponent ) - rhs.mExponent );
   return FromScaledMantissa( lhsMantissa + rhsMantissa, commonExponent );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::operator-( TFixedFloat const & rhs ) const
{
   return *this + ( -rhs );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::operator*( TFixedFloat const & rhs ) const
{
   if ( mClassification == EClassification::NotANumber ||
        rhs.mClassification == EClassification::NotANumber )
   {
      return NotANumber();
   }
   if ( mClassification == EClassification::Infinite ||
        rhs.mClassification == EClassification::Infinite )
   {
      if ( IsZero() || rhs.IsZero() )
      {
         return NotANumber();
      }
      return Infinite( IsNegative() != rhs.IsNegative() );
   }
   if ( IsZero() || rhs.IsZero() )
   {
      return Zero();
   }
   int64_t const exponent = static_cast<int64_t>( mExponent ) + rhs.mExponent;
   return FromScaledMantissa( mMantissa * rhs.mMantissa, exponent );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::operator/( TFixedFloat const & rhs ) const
{
   if ( mClassification == EClassification::NotANumber ||
        rhs.mClassification == EClassification::NotANumber )
   {
      return NotANumber();
   }
   if ( mClassification == EClassification::Infinite &&
        rhs.mClassification == EClassification::Infinite )
   {
      return NotANumber();
   }
   if ( rhs.mClassification == EClassification::Infinite )
   {
      return Zero();
   }
   if ( rhs.IsZero() )
   {
      return IsZero()
         ? NotANumber()
         : Infinite( IsNegative() != rhs.IsNegative() );
   }
   if ( mClassification == EClassification::Infinite )
   {
      return Infinite( IsNegative() != rhs.IsNegative() );
   }
   if ( IsZero() )
   {
      return Zero();
   }
   int64_t const exponent = static_cast<int64_t>( mExponent ) - rhs.mExponent;
   return FromScaledMantissa( mMantissa / rhs.mMantissa, exponent );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::operator==( TFixedFloat const & rhs ) const
{
   if ( mClassification == EClassification::NotANumber ||
        rhs.mClassification == EClassification::NotANumber ||
        mClassification != rhs.mClassification )
   {
      return false;
   }
   if ( mClassification == EClassification::Infinite )
   {
      return IsNegative() == rhs.IsNegative();
   }
   return mExponent == rhs.mExponent && mMantissa == rhs.mMantissa;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::operator!=( TFixedFloat const & rhs ) const
{
   return !( *this == rhs );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::operator<( TFixedFloat const & rhs ) const
{
   if ( mClassification == EClassification::NotANumber ||
        rhs.mClassification == EClassification::NotANumber )
   {
      return false;
   }
   if ( mClassification == EClassification::Infinite )
   {
      return rhs.mClassification == EClassification::Infinite
         ? IsNegative() && !rhs.IsNegative()
         : IsNegative();
   }
   if ( rhs.mClassification == EClassification::Infinite )
   {
      return !rhs.IsNegative();
   }
   if ( IsZero() || rhs.IsZero() )
   {
      return IsZero()
         ? !rhs.IsZero() && !rhs.IsNegative()
         : IsNegative();
   }
   if ( IsNegative() != rhs.IsNegative() )
   {
      return IsNegative();
   }
   if ( mExponent != rhs.mExponent )
   {
      return IsNegative() ? mExponent > rhs.mExponent : mExponent < rhs.mExponent;
   }
   TFixed const lhsMagnitude = IsNegative() ? -mMantissa : mMantissa;
   TFixed const rhsMagnitude = rhs.IsNegative() ? -rhs.mMantissa : rhs.mMantissa;
   return IsNegative()
      ? lhsMagnitude > rhsMagnitude
      : lhsMagnitude < rhsMagnitude;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::operator>( TFixedFloat const & rhs ) const
{
   return rhs < *this;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::operator<=( TFixedFloat const & rhs ) const
{
   if ( mClassification == EClassification::NotANumber ||
        rhs.mClassification == EClassification::NotANumber )
   {
      return false;
   }
   return !( rhs < *this );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::operator>=( TFixedFloat const & rhs ) const
{
   if ( mClassification == EClassification::NotANumber ||
        rhs.mClassification == EClassification::NotANumber )
   {
      return false;
   }
   return !( *this < rhs );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType>::TFixedFloat( TFixed const & mantissa, int32_t const exponent, NormalizedTag )
   : mMantissa( mantissa )
   , mExponent( mantissa.IsZero() ? 0 : exponent )
{
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline uint64_t TFixedFloat<nWords, nWholeWords, TStorageType>::BitLength( TInteger const & value )
{
   if ( value.IsZero() )
   {
      return 0;
   }

   size_t const wordCount = value.GetWordCount();
   std::vector<TStorageType> words( wordCount, 0 );
   value.CopyMagnitudeTo( words.data(), words.size() );
   TStorageType highWord = words.back();
   uint32_t highBits = 0;
   while ( highWord != 0 )
   {
      ++highBits;
      highWord >>= 1;
   }

   uint64_t const wordBits = std::numeric_limits<TStorageType>::digits;
   if ( wordCount - 1 > ( std::numeric_limits<uint64_t>::max() - highBits ) / wordBits )
   {
      return std::numeric_limits<uint64_t>::max();
   }
   return static_cast<uint64_t>( wordCount - 1 ) * wordBits + highBits;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline typename TFixedFloat<nWords, nWholeWords, TStorageType>::TInteger TFixedFloat<nWords, nWholeWords, TStorageType>::PowerOfTwo( uint64_t const bitIndex )
{
   uint64_t const wordBits = std::numeric_limits<TStorageType>::digits;
   uint64_t const wordIndex = bitIndex / wordBits;
   typename TInteger::TMantissa words(
      static_cast<size_t>( wordIndex + 1 ), TStorageType( 0 ) );
   words.back() = static_cast<TStorageType>(
      TStorageType( 1 ) << ( bitIndex % wordBits ) );
   return TInteger( NDynamicNumber::ESign::Positive,
                    NDynamicNumber::EClassification::RealNumber,
                    std::move( words ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline typename TFixedFloat<nWords, nWholeWords, TStorageType>::TInteger TFixedFloat<nWords, nWholeWords, TStorageType>::PowerOfTen( uint64_t exponent )
{
   TInteger result = TInteger::One();
   TInteger base = TInteger::FromInt32( 10 );
   while ( exponent != 0 )
   {
      if ( ( exponent & 1 ) != 0 )
      {
         result *= base;
      }
      exponent >>= 1;
      if ( exponent != 0 )
      {
         base *= base;
      }
   }
   return result;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::FromIntegerRatio( TInteger numerator, TInteger denominator )
{
   if ( numerator.GetClassification() != NDynamicNumber::EClassification::RealNumber ||
        denominator.GetClassification() != NDynamicNumber::EClassification::RealNumber )
   {
      return NotANumber();
   }
   if ( denominator.IsZero() )
   {
      return numerator.IsZero()
         ? NotANumber()
         : Infinite( numerator.IsNegative() != denominator.IsNegative() );
   }
   if ( numerator.IsZero() )
   {
      return Zero();
   }

   bool const negative = numerator.IsNegative() != denominator.IsNegative();
   if ( numerator.IsNegative() )
   {
      numerator = -numerator;
   }
   if ( denominator.IsNegative() )
   {
      denominator = -denominator;
   }

   uint64_t const numeratorBits = BitLength( numerator );
   uint64_t const denominatorBits = BitLength( denominator );
   if ( numeratorBits == std::numeric_limits<uint64_t>::max() ||
        denominatorBits == std::numeric_limits<uint64_t>::max() )
   {
      return NotANumber();
   }

   int64_t bitDifference;
   if ( numeratorBits >= denominatorBits )
   {
      uint64_t const difference = numeratorBits - denominatorBits;
      if ( difference > static_cast<uint64_t>( std::numeric_limits<int32_t>::max() ) )
      {
         return Infinite( negative );
      }
      bitDifference = static_cast<int64_t>( difference );
   }
   else
   {
      uint64_t const difference = denominatorBits - numeratorBits;
      uint64_t const underflowLimit =
         static_cast<uint64_t>( std::numeric_limits<int32_t>::max() ) + 1;
      if ( difference > underflowLimit )
      {
         return Zero();
      }
      bitDifference = -static_cast<int64_t>( difference );
   }
   if ( bitDifference < std::numeric_limits<int32_t>::min() ||
        bitDifference > std::numeric_limits<int32_t>::max() )
   {
      return bitDifference < std::numeric_limits<int32_t>::min()
         ? Zero()
         : Infinite( negative );
   }

   bool atOrAbovePower;
   if ( bitDifference >= 0 )
   {
      TInteger const threshold = denominator * PowerOfTwo(
         static_cast<uint64_t>( bitDifference ) );
      atOrAbovePower = numerator >= threshold;
   }
   else
   {
      TInteger const scaledNumerator = numerator * PowerOfTwo(
         static_cast<uint64_t>( -bitDifference ) );
      atOrAbovePower = scaledNumerator >= denominator;
   }

   int64_t const exponent = bitDifference + ( atOrAbovePower ? 1 : 0 );
   int32_t storedExponent;
   if ( !CheckedExponent( exponent, storedExponent ) )
   {
      return exponent < std::numeric_limits<int32_t>::min()
         ? Zero()
         : Infinite( negative );
   }
   if ( exponent >= 0 )
   {
      denominator *= PowerOfTwo( static_cast<uint64_t>( exponent ) );
   }
   else
   {
      numerator *= PowerOfTwo( static_cast<uint64_t>( -exponent ) );
   }

   TFixed mantissa = TFixed::FromRatio( numerator, denominator );
   if ( negative )
   {
      mantissa = -mantissa;
   }
   return TFixedFloat( mantissa, storedExponent, NormalizedTag{} );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline bool TFixedFloat<nWords, nWholeWords, TStorageType>::CheckedExponent(
   int64_t const exponent,
   int32_t & storedExponent )
{
   if ( exponent < std::numeric_limits<int32_t>::min() ||
        exponent > std::numeric_limits<int32_t>::max() )
   {
      return false;
   }
   storedExponent = static_cast<int32_t>( exponent );
   return true;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline void TFixedFloat<nWords, nWholeWords, TStorageType>::ScaleDown( TFixed & value, int64_t const amount )
{
   if ( amount <= 0 )
   {
      return;
   }
   uint64_t const precisionBits =
      static_cast<uint64_t>( nWords ) * TFixed::storage_traits::skBitCount;
   if ( static_cast<uint64_t>( amount ) >= precisionBits ||
        amount > std::numeric_limits<int32_t>::max() )
   {
      value = TFixed::Zero();
      return;
   }
   value.ScaleByPowerOfTwo( -static_cast<int32_t>( amount ) );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::FromScaledMantissa( TFixed mantissa, int64_t exponent )
{
   if ( mantissa.IsZero() )
   {
      return Zero();
   }

   TFixed const one = TFixed::One();
   TFixed half = one;
   half.ScaleByPowerOfTwo( -1 );
   while ( true )
   {
      TFixed const magnitude = mantissa.IsNegative() ? -mantissa : mantissa;
      if ( magnitude < one )
      {
         break;
      }
      mantissa.ScaleByPowerOfTwo( -1 );
      if ( exponent == std::numeric_limits<int64_t>::max() )
      {
         return Infinite( mantissa.IsNegative() );
      }
      ++exponent;
   }
   while ( true )
   {
      TFixed const magnitude = mantissa.IsNegative() ? -mantissa : mantissa;
      if ( magnitude >= half )
      {
         break;
      }
      mantissa.ScaleByPowerOfTwo( 1 );
      if ( exponent == std::numeric_limits<int64_t>::min() )
      {
         return Zero();
      }
      --exponent;
   }

   int32_t storedExponent;
   if ( !CheckedExponent( exponent, storedExponent ) )
   {
      return exponent < std::numeric_limits<int32_t>::min()
         ? Zero()
         : Infinite( mantissa.IsNegative() );
   }
   return TFixedFloat( mantissa, storedExponent, NormalizedTag{} );
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::NotANumber()
{
   TFixedFloat result;
   result.mClassification = EClassification::NotANumber;
   return result;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::Infinite( bool const negative )
{
   TFixedFloat result;
   result.mClassification = EClassification::Infinite;
   result.mMantissa = negative ? -TFixed::One() : TFixed::One();
   return result;
}

//---------------------------------------------------------------------------------------------------------------------

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::FromString( std::string const & value )
{
   if ( value.empty() )
   {
      return NotANumber();
   }

   size_t index = 0;
   bool negative = false;
   if ( value[index] == '+' || value[index] == '-' )
   {
      negative = value[index] == '-';
      ++index;
   }

   TInteger coefficient = TInteger::Zero();
   TInteger const ten = TInteger::FromInt32( 10 );
   bool sawDigit = false;
   bool sawDecimalPoint = false;
   bool startedSignificantDigits = false;
   uint64_t fractionalDigits = 0;
   uint64_t significantDigits = 0;
   for ( ; index < value.size(); ++index )
   {
      char const character = value[index];
      if ( character == 'e' || character == 'E' )
      {
         break;
      }
      if ( character == '.' )
      {
         if ( sawDecimalPoint )
         {
            return NotANumber();
         }
         sawDecimalPoint = true;
         continue;
      }
      if ( character < '0' || character > '9' )
      {
         return NotANumber();
      }

      sawDigit = true;
      if ( sawDecimalPoint )
      {
         if ( fractionalDigits == std::numeric_limits<uint64_t>::max() )
         {
            return NotANumber();
         }
         ++fractionalDigits;
      }
      uint32_t const digit = static_cast<uint32_t>(character - '0');
      if ( startedSignificantDigits )
      {
         if ( significantDigits == std::numeric_limits<uint64_t>::max() )
         {
            return NotANumber();
         }
         ++significantDigits;
      }
      else if ( digit != 0 )
      {
         startedSignificantDigits = true;
         significantDigits = 1;
      }
      if ( !coefficient.IsZero() || digit != 0 )
      {
         coefficient = coefficient * ten + TInteger::FromInt32( static_cast<int32_t>(digit) );
      }
   }

   if ( !sawDigit )
   {
      return NotANumber();
   }

   int64_t decimalExponent = 0;
   if ( index < value.size() )
   {
      ++index;
      bool exponentNegative = false;
      if ( index < value.size() && (value[index] == '+' || value[index] == '-') )
      {
         exponentNegative = value[index] == '-';
         ++index;
      }
      if ( index == value.size() )
      {
         return NotANumber();
      }

      uint64_t exponentMagnitude = 0;
      uint64_t const exponentLimit = exponentNegative
         ? static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1
         : static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
      for ( ; index < value.size(); ++index )
      {
         char const character = value[index];
         if ( character < '0' || character > '9' )
         {
            return NotANumber();
         }
         uint32_t const digit = static_cast<uint32_t>( character - '0' );
         if ( exponentMagnitude > (exponentLimit - digit) / 10 )
         {
            return NotANumber();
         }
         exponentMagnitude = exponentMagnitude * 10 + digit;
      }
      if ( exponentNegative )
      {
         decimalExponent = exponentMagnitude == exponentLimit
            ? std::numeric_limits<int64_t>::min()
            : -static_cast<int64_t>(exponentMagnitude);
      }
      else
      {
         decimalExponent = static_cast<int64_t>(exponentMagnitude);
      }
   }

   if ( coefficient.IsZero() )
   {
      return Zero();
   }

   if ( fractionalDigits > static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) )
   {
      return NotANumber();
   }

   int64_t const fractionalScale = static_cast<int64_t>(fractionalDigits);
   if ( decimalExponent < std::numeric_limits<int64_t>::min() + fractionalScale )
   {
      return Zero();
   }
   int64_t const decimalScale = decimalExponent - fractionalScale;
   long double const decimalOrder =
      static_cast<long double>( decimalScale ) +
      static_cast<long double>( significantDigits ) - 1.0L;
   long double const log2Ten = 3.32192809488736234787L;
   if ( decimalOrder * log2Ten >
        static_cast<long double>(std::numeric_limits<int32_t>::max()) + 2.0L )
   {
      return Infinite( negative );
   }
   if ( (decimalOrder + 1.0L) * log2Ten <
        static_cast<long double>( std::numeric_limits<int32_t>::min() ) - 2.0L )
   {
      return Zero();
   }

   TInteger denominator = TInteger::One();
   if ( decimalScale >= 0 )
   {
      coefficient *= PowerOfTen( static_cast<uint64_t>( decimalScale ) );
   }
   if ( negative )
   {
      coefficient = -coefficient;
   }
   if ( decimalScale < 0 )
   {
      if ( decimalScale == std::numeric_limits<int64_t>::min() )
      {
         return Zero();
      }
      denominator = PowerOfTen( static_cast<uint64_t>( -decimalScale ) );
   }
   return FromIntegerRatio( coefficient, denominator );
}

//---------------------------------------------------------------------------------------------------------------------
