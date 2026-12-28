#pragma once

#ifndef TCOMPLEX2_H
#define TCOMPLEX2_H

template< typename TDataType >
class TComplex2
{
public:
   static TComplex2 Zero() { return TComplex2( ZeroTData(), ZeroTData() ); }
   static TComplex2 R() { return TComplex2( OneTData(), ZeroTData() ); }
   static TComplex2 I() { return TComplex2( ZeroTData(), OneTData()); }

   TComplex2( TDataType const & realValue, TDataType const & imaginaryValue )
      : mRealValue( realValue )
      , mImaginaryValue( imaginaryValue )
   {
   }

   TComplex2( TDataType const & realValue )
      : mRealValue( realValue )
   {
   }

   TComplex2 operator+( TDataType const & realValue ) const;
   TComplex2 operator-( TDataType const & realValue ) const;
   TComplex2 operator*( TDataType const & realValue ) const;
   TComplex2 operator/( TDataType const & realValue ) const;
   TComplex2 operator-() const;

   TComplex2 operator+( TComplex2 const & rhs ) const;
   TComplex2 operator-( TComplex2 const & rhs ) const;
   TComplex2 operator*( TComplex2 const & rhs ) const;
   TComplex2 operator/( TComplex2 const & rhs ) const;

   TDataType const & GetRealValue() const;
   TDataType const & GetImaginaryValue() const;

   TDataType GetMagnitudeSquared() const;

private:

   static TDataType OneTData(){ return TDataType( 1 ); }
   static TDataType ZeroTData(){ return TDataType( 0 ); }

   TDataType mRealValue{ ZeroTData() };
   TDataType mImaginaryValue{ ZeroTData()};
};

#include "TComplex2.inl"

#endif