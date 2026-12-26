

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator+( TDataType const & realValue ) const
{
   return TComplex2( mRealValue + realValue, mImaginaryValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator-( TDataType const & realValue ) const
{
   return TComplex2( mRealValue - realValue, mImaginaryValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator*( TDataType const & realValue ) const
{
   return TComplex2( mRealValue * realValue, mImaginaryValue * realValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator/( TDataType const & realValue ) const
{
   return TComplex2( mRealValue / realValue, mImaginaryValue / realValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator-() const
{
   return TComplex2( -mRealValue, -mImaginaryValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator+( TComplex2 const & rhs ) const
{
   return TComplex2( mRealValue + rhs.mRealValue, mImaginaryValue + rhs.mImaginaryValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator-( TComplex2 const & rhs ) const
{
   return TComplex2( mRealValue - rhs.mRealValue, mImaginaryValue - rhs.mImaginaryValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator*( TComplex2 const & rhs ) const
{
   TDataType const realValue = mRealValue * rhs.mRealValue - mImaginaryValue * rhs.mImaginaryValue;
   TDataType const imaginaryValue = mRealValue * rhs.mImaginaryValue + mImaginaryValue * rhs.mRealValue;

   return TComplex2( realValue, imaginaryValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TComplex2<TDataType> TComplex2<TDataType>::operator/( TComplex2 const & rhs ) const
{
   TDataType const denominator = OneTData() / (rhs.mRealValue * rhs.mRealValue + rhs.mImaginaryValue * rhs.mImaginaryValue);

   TDataType const realValue =
      (mRealValue * rhs.mRealValue + mImaginaryValue * rhs.mImaginaryValue) * denominator;
   TDataType const imaginaryValue =
      (mImaginaryValue * rhs.mRealValue - mRealValue * rhs.mImaginaryValue) * denominator;

   return TComplex2( realValue, imaginaryValue );
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TDataType const & TComplex2<TDataType>::GetRealValue() const
{
   return mRealValue;
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TDataType const & TComplex2<TDataType>::GetImaginaryValue() const
{
   return mImaginaryValue;
}

//---------------------------------------------------------------------------------------------------------------------

template< typename TDataType >
inline TDataType TComplex2<TDataType>::GetMagnitudeSquared() const
{
   return mRealValue * mRealValue + mImaginaryValue * mImaginaryValue;
}
