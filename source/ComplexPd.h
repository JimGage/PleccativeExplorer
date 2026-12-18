#pragma once

#ifndef COMPLEXPD_H
#define COMPLEXPD_H

class Vector2d;

class ComplexPd final
{
public:
   explicit ComplexPd( double const positive, double const omegative, double const pleccative );

   static ComplexPd Zero();
   static ComplexPd Positive();
   static ComplexPd Omegative();
   static ComplexPd Pleccative();
   static ComplexPd FromVector2d( Vector2d const& value );

   double GetPositive() const;
   double GetOmegative() const;
   double GetPleccative() const;

   Vector2d ToVector2d() const;

   ComplexPd operator-() const;
   ComplexPd operator+( ComplexPd const& rhs ) const;
   ComplexPd operator-( ComplexPd const& rhs ) const;
   ComplexPd operator*( ComplexPd const& rhs ) const;

   ComplexPd operator*( double const rhs ) const;

   // will ensure that there is no negative values and there is at least one
   // value that is 0, I don't know if this is a good name for this operation
   ComplexPd AsNormalized() const;

   double GetMagnitude() const;
   double GetMagnitudeSquared() const;

private:
   double mPositive{};     // +
   double mOmegative{};    // -
   double mPleccative{};   // |
};

inline ComplexPd::ComplexPd( double const positive, double const omegative, double const pleccative )
   : mPositive( positive )
   , mOmegative( omegative )
   , mPleccative( pleccative )
{
}

inline double ComplexPd::GetPositive() const
{
   return mPositive;
}

inline double ComplexPd::GetOmegative() const
{
   return mOmegative;
}

inline double ComplexPd::GetPleccative() const
{
   return mPleccative;
}

inline ComplexPd ComplexPd::operator-() const
{
   return ComplexPd( mOmegative + mPleccative,
                     mPositive + mPleccative,
                     mPositive + mOmegative ).AsNormalized();
}

inline ComplexPd ComplexPd::operator+( ComplexPd const& rhs ) const
{
   return ComplexPd( mPositive + rhs.mPositive,
                     mOmegative + rhs.mOmegative,
                     mPleccative + rhs.mPleccative ).AsNormalized();
}

inline ComplexPd ComplexPd::operator-( ComplexPd const& rhs ) const
{
   return ComplexPd( mPositive + rhs.mOmegative + rhs.mPleccative,
                     mOmegative + rhs.mPositive + rhs.mPleccative,
                     mPleccative + rhs.mPositive + rhs.mOmegative ).AsNormalized();
}

inline ComplexPd ComplexPd::operator*( ComplexPd const& rhs ) const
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

   return ComplexPd( mPositive * rhs.mPositive + mOmegative * rhs.mPleccative + mPleccative * rhs.mOmegative,
                     mPositive * rhs.mOmegative + mOmegative * rhs.mPositive + mPleccative * rhs.mPleccative,
                     mPositive * rhs.mPleccative + mOmegative * rhs.mOmegative + mPleccative * rhs.mPositive ).AsNormalized();
}

inline ComplexPd ComplexPd::operator*( double const rhs ) const
{
   return ComplexPd( mPositive * rhs, mOmegative * rhs, mPleccative * rhs );
}

#endif

