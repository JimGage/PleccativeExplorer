#pragma once

#ifndef TCOMPLEXPLECCATIVE_H
#define TCOMPLEXPLECCATIVE_H

template <typename TDataType>
struct Vector2
{
   TDataType x;
   TDataType y;
};

template <typename TDataType>
class TComplexPleccative
{
public:
   constexpr TComplexPleccative( TDataType const positive, TDataType const omegative, TDataType const pleccative );

   static TComplexPleccative Zero();
   static TComplexPleccative Positive();
   static TComplexPleccative Omegative();
   static TComplexPleccative Pleccative();
   static TComplexPleccative FromVector( TDataType const & x, TDataType const & y );

   TDataType GetPositive() const;
   TDataType GetOmegative() const;
   TDataType GetPleccative() const;

   Vector2<TDataType> AsVector2() const;

   TComplexPleccative operator-() const;
   TComplexPleccative operator+( TComplexPleccative const & rhs ) const;
   TComplexPleccative operator-( TComplexPleccative const & rhs ) const;
   TComplexPleccative operator*( TComplexPleccative const & rhs ) const;
   TComplexPleccative operator/( TComplexPleccative const & rhs ) const;

   TComplexPleccative operator*( TDataType const rhs ) const;
   TComplexPleccative operator/( TDataType const rhs ) const;

   // will ensure that at least one axis is zero, should also ensure that
   // no axis value will be negative, I don't know if this is a good name
   // for this operation
   TComplexPleccative AsNormalized() const;

   TDataType GetMagnitudeSquared() const;

   TComplexPleccative GetConjugate() const;

private:
   static TDataType OneTData() { return TDataType( 1 ); }
   static TDataType ZeroTData() { return TDataType( 0 ); }

   TDataType mPositive{ZeroTData()};     // +
   TDataType mOmegative{ZeroTData()};    // -
   TDataType mPleccative{ZeroTData()};   // |
};

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
constexpr TComplexPleccative<TDataType>::TComplexPleccative( TDataType const positive, TDataType const omegative, TDataType const pleccative )
   : mPositive( positive )
   , mOmegative( omegative )
   , mPleccative( pleccative )
{
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::Zero()
{
   return TComplexPleccative( ZeroTData(), ZeroTData(), ZeroTData() );
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::Positive()
{
   return TComplexPleccative( OneTData(), ZeroTData(), ZeroTData() );
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::Omegative()
{
   return TComplexPleccative( ZeroTData(), OneTData(), ZeroTData() );
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::Pleccative()
{
   return TComplexPleccative( ZeroTData(), ZeroTData(), OneTData() );
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::FromVector( TDataType const & x, TDataType const & y )
{
   static TDataType const skSquareRootThreeOverTwo = std::sqrt( TDataType( 3 ) ) / TDataType( 2 );
   static TDataType const skHalf = TDataType( -1 ) / TDataType( 2 );
   static TDataType const skAdjustmentFactor = TDataType( 2 ) / TDataType( 3 );

   return TComplexPleccative( x,
                              skHalf * x + skSquareRootThreeOverTwo * y,
                              skHalf * x - skSquareRootThreeOverTwo * y ).AsNormalized() * skAdjustmentFactor;
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline Vector2<TDataType> TComplexPleccative<TDataType>::AsVector2() const
{
   static TDataType const skSquareRootThreeOverTwo = std::sqrt( TDataType( 3 ) ) / TDataType( 2 );
   static TDataType const skHalf = TDataType( -1 ) / TDataType( 2 );

   return Vector2
   {
      .x = mPositive + skHalf * mOmegative + skHalf * mPleccative,
      .y = skSquareRootThreeOverTwo * mOmegative - skSquareRootThreeOverTwo * mPleccative
   };
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TDataType TComplexPleccative<TDataType>::GetPositive() const
{
   return mPositive;
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TDataType TComplexPleccative<TDataType>::GetOmegative() const
{
   return mOmegative;
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TDataType TComplexPleccative<TDataType>::GetPleccative() const
{
   return mPleccative;
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::operator-() const
{
   return TComplexPleccative( mOmegative + mPleccative,
                              mPositive + mPleccative,
                              mPositive + mOmegative ).AsNormalized();
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::operator+( TComplexPleccative const & rhs ) const
{
   return TComplexPleccative( mPositive + rhs.mPositive,
                              mOmegative + rhs.mOmegative,
                              mPleccative + rhs.mPleccative ).AsNormalized();
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::operator-( TComplexPleccative const & rhs ) const
{
   return TComplexPleccative( mPositive + rhs.mOmegative + rhs.mPleccative,
                              mOmegative + rhs.mPositive + rhs.mPleccative,
                              mPleccative + rhs.mPositive + rhs.mOmegative ).AsNormalized();
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::operator*( TComplexPleccative const & rhs ) const
{
   // From https://www.youtube.com/shorts/RP6hlKQOuzw
   // | * | = -
   // - * - = |
   // | * - = +
   // + * + = +
   // + * | = |
   // + * - = -

   // In Clifford/Geometry algebra basis form 

   // +  = e1   - = e2  | = e3
   // e1 * e1 = e1
   // e1 * e2 = e2
   // e1 * e3 = e3
   // e2 * e2 = e3
   // e3 * e3 = e2
   // e2 * e3 = e1

   //  (A e1 + B e2 + C e3) ( D e1 + E e2 + F e3 )

   // A D e1 e1 + A E e1 e2 + A F e1 e3
   // B D e2 e1 + B E e2 e2 + B F e2 e3
   // C D e3 e1 + C E e3 e2 + C F e3 e3

   // A D e1 + A E e2 + A F e3
   // B D e2 + B E e3 + B F e1
   // C D e3 + C E e1 + C F e2

   // A D e1 + A E e2 + A F e3
   // B D e2 + B E e3 + B F e1
   // C D e3 + C E e1 + C F e2

   // e1 = AD + BF + CE
   // e2 = AD + BD + CF
   // e3 = AF + BE + CD

   return TComplexPleccative( mPositive * rhs.mPositive + mOmegative * rhs.mPleccative + mPleccative * rhs.mOmegative,
                              mPositive * rhs.mOmegative + mOmegative * rhs.mPositive + mPleccative * rhs.mPleccative,
                              mPositive * rhs.mPleccative + mOmegative * rhs.mOmegative + mPleccative * rhs.mPositive ).AsNormalized();
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::operator/( TComplexPleccative const & rhs ) const
{
   TComplexPleccative const conjugate = rhs.GetConjugate();

   return (( *this * conjugate) / conjugate.GetMagnitudeSquared());
}


//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::operator*( TDataType const rhs ) const
{
   return TComplexPleccative( mPositive * rhs, mOmegative * rhs, mPleccative * rhs );
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::operator/( TDataType const rhs ) const
{
   return TComplexPleccative( mPositive / rhs, mOmegative / rhs, mPleccative / rhs );
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::AsNormalized() const
{
   TDataType const * const pValues = &mPositive;

   int32_t minIndex = 0;

   for ( int32_t i = 1; i < 3; ++i )
   {
      if ( pValues[i] < pValues[minIndex] )
      {
         minIndex = i;
      }
   }

   return TComplexPleccative( mPositive - pValues[minIndex],
                              mOmegative - pValues[minIndex],
                              mPleccative - pValues[minIndex] );
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TDataType TComplexPleccative<TDataType>::GetMagnitudeSquared() const
{
   return mPositive * mPositive +
      mOmegative * mOmegative +
      mPleccative * mPleccative;
}

//---------------------------------------------------------------------------------------------------------------------

template <typename TDataType>
inline TComplexPleccative<TDataType> TComplexPleccative<TDataType>::GetConjugate() const
{
   //return TComplexPleccative( mPositive, -mOmegative, -mPleccative ).AsNormalized();
   return TComplexPleccative( mPositive, mPleccative, mOmegative ).AsNormalized();
}

#endif