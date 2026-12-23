#include "math/ComplexPd.h"

#include "math/Vector2d.h"

#include <cmath>

namespace
{
   constexpr double skSqrtThreeOverTwo = 0.866025403784438646763f;

   Vector2d const kPositiveCartesianDirection( 1.f, 0.f );
   Vector2d const kOmegativeCartesianDirection( -0.5f, skSqrtThreeOverTwo );
   Vector2d const kPleccativeCartesianDirection( -0.5f, -skSqrtThreeOverTwo );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPd ComplexPd::Zero()
{
   return ComplexPd( 0.f, 0.f, 0.f );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPd ComplexPd::Positive()
{
   return ComplexPd( 1.f, 0.f, 0.f );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPd ComplexPd::Omegative()
{
   return ComplexPd( 0.f, 1.f, 0.f );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPd ComplexPd::Pleccative()
{
   return ComplexPd( 0.f, 0.f, 1.f );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPd ComplexPd::FromVector2d( Vector2d const& value )
{
   double const positive = Vector2d::DotProduct( value, kPositiveCartesianDirection );
   double const omegative = Vector2d::DotProduct( value, kOmegativeCartesianDirection );
   double const pleccative = Vector2d::DotProduct( value, kPleccativeCartesianDirection );

   // why the adjustment? Probably because we're going from 2D to 1.5D?
   constexpr double skAdjustmentFactor = 1.f / 1.5f;

   return ComplexPd( positive, omegative, pleccative ).AsNormalized().AsNormalized() * skAdjustmentFactor;
}

//---------------------------------------------------------------------------------------------------------------------

Vector2d ComplexPd::ToVector2d() const
{
   return kPositiveCartesianDirection * mPositive
      + kOmegativeCartesianDirection * mOmegative
      + kPleccativeCartesianDirection * mPleccative;
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPd ComplexPd::AsNormalized() const
{
   double const* const pValues = &mPositive;

   int32_t minIndex = 0;

   for (int32_t i = 1; i < 3; ++i)
   {
      if (pValues[i] < pValues[minIndex])
      {
         minIndex = i;
      }
   }

   return ComplexPd( mPositive - pValues[minIndex],
                     mOmegative - pValues[minIndex],
                     mPleccative - pValues[minIndex] );
}

//---------------------------------------------------------------------------------------------------------------------

double ComplexPd::GetMagnitude() const
{
   return std::sqrt( mPositive * mPositive + mOmegative * mOmegative + mPleccative * mPleccative );
}

//---------------------------------------------------------------------------------------------------------------------

double ComplexPd::GetMagnitudeSquared() const
{
   return mPositive * mPositive + mOmegative * mOmegative + mPleccative * mPleccative;
}

//---------------------------------------------------------------------------------------------------------------------
