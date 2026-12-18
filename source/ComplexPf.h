#pragma once

#ifndef COMPLEXPF_H
#define COMPLEXPF_H

class Vector2f;

class ComplexPf final
{
public:
   explicit ComplexPf( float const positive, float const omegative, float const pleccative );

   static ComplexPf Zero();
   static ComplexPf Positive();
   static ComplexPf Omegative();
   static ComplexPf Pleccative();
   static ComplexPf FromVector2f( Vector2f const& value );

   float GetPositive() const;
   float GetOmegative() const;
   float GetPleccative() const;

   Vector2f ToVector2f() const;

   ComplexPf operator-() const;
   ComplexPf operator+( ComplexPf const& rhs ) const;
   ComplexPf operator-( ComplexPf const& rhs ) const;
   ComplexPf operator*( ComplexPf const& rhs ) const;

   ComplexPf operator*( float const rhs ) const;

   // will ensure that there is no negative values and there is at least one
   // value that is 0, I don't know if this is a good name for this operation
   ComplexPf AsNormalized() const;

   float GetMagnitude() const;
   float GetMagnitudeSquared() const;

private:
   float mPositive{};     // +
   float mOmegative{};    // -
   float mPleccative{};   // |
};

inline ComplexPf::ComplexPf( float const positive, float const omegative, float const pleccative )
   : mPositive( positive )
   , mOmegative( omegative )
   , mPleccative( pleccative )
{
}

inline float ComplexPf::GetPositive() const
{
   return mPositive;
}

inline float ComplexPf::GetOmegative() const
{
   return mOmegative;
}

inline float ComplexPf::GetPleccative() const
{
   return mPleccative;
}

inline ComplexPf ComplexPf::operator-() const
{
   return ComplexPf( mOmegative + mPleccative,
                     mPositive + mPleccative,
                     mPositive + mOmegative ).AsNormalized();
}

inline ComplexPf ComplexPf::operator+( ComplexPf const& rhs ) const
{
   return ComplexPf( mPositive + rhs.mPositive,
                     mOmegative + rhs.mOmegative,
                     mPleccative + rhs.mPleccative ).AsNormalized();
}

inline ComplexPf ComplexPf::operator-( ComplexPf const& rhs ) const
{
   return ComplexPf( mPositive + rhs.mOmegative + rhs.mPleccative,
                     mOmegative + rhs.mPositive + rhs.mPleccative,
                     mPleccative + rhs.mPositive + rhs.mOmegative ).AsNormalized();
}

inline ComplexPf ComplexPf::operator*( ComplexPf const& rhs ) const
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

   return ComplexPf( mPositive * rhs.mPositive + mOmegative * rhs.mPleccative + mPleccative * rhs.mOmegative,
                     mPositive * rhs.mOmegative + mOmegative * rhs.mPositive + mPleccative * rhs.mPleccative,
                     mPositive * rhs.mPleccative + mOmegative * rhs.mOmegative + mPleccative * rhs.mPositive ).AsNormalized();
}

inline ComplexPf ComplexPf::operator*( float const rhs ) const
{
   return ComplexPf( mPositive * rhs, mOmegative * rhs, mPleccative * rhs );
}

#endif

