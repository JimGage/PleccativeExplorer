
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
inline TFixedFloat<nWords, nWholeWords, TStorageType>::TFixedFloat( int64_t const intValue )
   : mMantissa( TFixed::Zero() )
{
   *this = FromScaledMantissa( TFixed::FromInt64(intValue), 0 );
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

   int32_t const commonExponent = std::max( mExponent, rhs.mExponent );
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

   typename TInteger::TMantissa words( static_cast<size_t>( wordIndex + 1 ), TStorageType( 0 ) );
   words.back() = static_cast<TStorageType>( TStorageType( 1 ) << ( bitIndex % wordBits ) );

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
   double const decimalOrder =
      static_cast<double>( decimalScale ) +
      static_cast<double>( significantDigits ) - 1.0;
   double const log2Ten = 3.32192809488736234787;
   if ( decimalOrder * log2Ten >
        static_cast<double>(std::numeric_limits<int32_t>::max()) + 2.0 )
   {
      return Infinite( negative );
   }
   if ( (decimalOrder + 1.0) * log2Ten <
        static_cast<double>( std::numeric_limits<int32_t>::min() ) - 2.0 )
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

template<uint32_t nWords, uint32_t nWholeWords, typename TStorageType>
inline TFixedFloat<nWords, nWholeWords, TStorageType> TFixedFloat<nWords, nWholeWords, TStorageType>::SquareRoot() const
{
   // There's two tables here because the initial guess can be a bit off depending on if the
   // initial exponent was even or odd. Table entries are only 128 entries long since the most
   // significant bit is always 1.

   // Generated with
   // for ( int32_t i = 0; i < 128; ++i )
   // {
   //    double const squareValueFloat = 1.f + (i / 128.0);
   //    double const squareRootValueFloat = std::sqrt( squareValueFloat / 2 );
   //    uint32_t const intValue = static_cast<uint32_t>( squareRootValueFloat * 4096.0 + 0.5 );
   // 
   //    printf( "0x%04X, ", intValue );
   //    if ( (i & 7) == 7 ) printf( "\n" );
   // }
   constexpr static uint16_t skApproximateSquareRootTable0[128] =
   {
      0x0B50, 0x0B5C, 0x0B67, 0x0B72, 0x0B7D, 0x0B88, 0x0B93, 0x0B9E,
      0x0BA9, 0x0BB4, 0x0BBF, 0x0BCA, 0x0BD5, 0x0BE0, 0x0BEB, 0x0BF5,
      0x0C00, 0x0C0B, 0x0C15, 0x0C20, 0x0C2A, 0x0C35, 0x0C3F, 0x0C4A,
      0x0C54, 0x0C5F, 0x0C69, 0x0C73, 0x0C7D, 0x0C88, 0x0C92, 0x0C9C,
      0x0CA6, 0x0CB0, 0x0CBA, 0x0CC4, 0x0CCE, 0x0CD8, 0x0CE2, 0x0CEC,
      0x0CF6, 0x0D00, 0x0D0A, 0x0D14, 0x0D1D, 0x0D27, 0x0D31, 0x0D3B,
      0x0D44, 0x0D4E, 0x0D57, 0x0D61, 0x0D6B, 0x0D74, 0x0D7E, 0x0D87,
      0x0D91, 0x0D9A, 0x0DA3, 0x0DAD, 0x0DB6, 0x0DBF, 0x0DC9, 0x0DD2,
      0x0DDB, 0x0DE4, 0x0DEE, 0x0DF7, 0x0E00, 0x0E09, 0x0E12, 0x0E1B,
      0x0E24, 0x0E2D, 0x0E36, 0x0E3F, 0x0E48, 0x0E51, 0x0E5A, 0x0E63,
      0x0E6C, 0x0E75, 0x0E7E, 0x0E87, 0x0E8F, 0x0E98, 0x0EA1, 0x0EAA,
      0x0EB2, 0x0EBB, 0x0EC4, 0x0ECC, 0x0ED5, 0x0EDE, 0x0EE6, 0x0EEF,
      0x0EF7, 0x0F00, 0x0F09, 0x0F11, 0x0F1A, 0x0F22, 0x0F2A, 0x0F33,
      0x0F3B, 0x0F44, 0x0F4C, 0x0F54, 0x0F5D, 0x0F65, 0x0F6D, 0x0F76,
      0x0F7E, 0x0F86, 0x0F8E, 0x0F97, 0x0F9F, 0x0FA7, 0x0FAF, 0x0FB7,
      0x0FBF, 0x0FC8, 0x0FD0, 0x0FD8, 0x0FE0, 0x0FE8, 0x0FF0, 0x0FF8,
   };

   // Generated with
   // for ( int32_t i = 0; i < 128; ++i )
   // {
   //    double const squareValueFloat = 1.f + (i / 128.0);
   //    double const squareRootValueFloat = std::sqrt( squareValueFloat );
   //    uint32_t const intValue = static_cast<uint32_t>( squareRootValueFloat * 4096.0 + 0.5 );
   // 
   //    printf( "0x%04X, ", intValue );
   //    if ( (i & 7) == 7 ) printf( "\n" );
   // }
   constexpr static uint16_t skApproximateSquareRootTable1[128] =
   {
      0x1000, 0x1010, 0x1020, 0x1030, 0x1040, 0x104F, 0x105F, 0x106F,
      0x107E, 0x108E, 0x109D, 0x10AC, 0x10BC, 0x10CB, 0x10DA, 0x10E9,
      0x10F8, 0x1108, 0x1117, 0x1125, 0x1134, 0x1143, 0x1152, 0x1161,
      0x1170, 0x117E, 0x118D, 0x119B, 0x11AA, 0x11B8, 0x11C7, 0x11D5,
      0x11E3, 0x11F2, 0x1200, 0x120E, 0x121C, 0x122A, 0x1239, 0x1247,
      0x1255, 0x1263, 0x1270, 0x127E, 0x128C, 0x129A, 0x12A8, 0x12B5,
      0x12C3, 0x12D1, 0x12DE, 0x12EC, 0x12F9, 0x1307, 0x1314, 0x1322,
      0x132F, 0x133C, 0x134A, 0x1357, 0x1364, 0x1371, 0x137E, 0x138B,
      0x1399, 0x13A6, 0x13B3, 0x13C0, 0x13CD, 0x13D9, 0x13E6, 0x13F3,
      0x1400, 0x140D, 0x141A, 0x1426, 0x1433, 0x1440, 0x144C, 0x1459,
      0x1465, 0x1472, 0x147E, 0x148B, 0x1497, 0x14A4, 0x14B0, 0x14BD,
      0x14C9, 0x14D5, 0x14E1, 0x14EE, 0x14FA, 0x1506, 0x1512, 0x151E,
      0x152A, 0x1537, 0x1543, 0x154F, 0x155B, 0x1567, 0x1573, 0x157F,
      0x158A, 0x1596, 0x15A2, 0x15AE, 0x15BA, 0x15C6, 0x15D1, 0x15DD,
      0x15E9, 0x15F4, 0x1600, 0x160C, 0x1617, 0x1623, 0x162E, 0x163A,
      0x1645, 0x1651, 0x165C, 0x1668, 0x1673, 0x167F, 0x168A, 0x1695,
   };

   uint32_t const byteOffset = (nWords - nWholeWords) * TFixed::storage_traits::skByteCount;
   uint8_t const * const pMantissaByteData = mMantissa.GetInternalByteData();

   uint16_t const mantissaByte = pMantissaByteData[byteOffset - 1];

   TFixed mantissa = TFixed::FromInt32( mExponent & 1 ?
      skApproximateSquareRootTable1[mantissaByte & 0x7f] :
      skApproximateSquareRootTable0[mantissaByte & 0x7f] );

   constexpr int32_t skTableEntryPrecision = 12;
   mantissa.ShiftRight( skTableEntryPrecision );

   TFixedFloat const oneHalf = TFixedFloat::FromInt32( 1 ) / TFixedFloat::FromInt32( 2 );

   TFixedFloat approximation = FromScaledMantissa( mantissa, mExponent / 2 );

   // the precision doubles with each iteration, while each entry has 12 bits of precision, the initial value
   // didn't so can't shave off too many iterations
   constexpr uint32_t skMaxIterations = NFixedPoint::msb( nWords * TFixed::storage_traits::skBitCount / 8 ) - 1;

   // Newton-Raphson iteration
   for ( int32_t i = 0; i < skMaxIterations; ++i )
   {
      TFixedFloat const checkValue = *this / approximation; 
      approximation = oneHalf * (approximation + checkValue);
   }

   return approximation;
}

//---------------------------------------------------------------------------------------------------------------------

