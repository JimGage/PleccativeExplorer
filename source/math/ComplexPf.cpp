#include "math/ComplexPf.h"

#include "math/Vector2f.h"

#include <cmath>

namespace
{
   constexpr float skSqrtThreeOverTwo = 0.866025403784438646763f;

   Vector2f const kPositiveCartesianDirection( 1.f, 0.f );
   Vector2f const kOmegativeCartesianDirection( -0.5f, skSqrtThreeOverTwo );
   Vector2f const kPleccativeCartesianDirection( -0.5f, -skSqrtThreeOverTwo );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPf ComplexPf::Zero()
{
   return ComplexPf( 0.f, 0.f, 0.f );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPf ComplexPf::Positive()
{
   return ComplexPf( 1.f, 0.f, 0.f );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPf ComplexPf::Omegative()
{
   return ComplexPf( 0.f, 1.f, 0.f );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPf ComplexPf::Pleccative()
{
   return ComplexPf( 0.f, 0.f, 1.f );
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPf ComplexPf::FromVector2f( Vector2f const& value )
{
   float const positive = Vector2f::DotProduct( value, kPositiveCartesianDirection );
   float const omegative = Vector2f::DotProduct( value, kOmegativeCartesianDirection );
   float const pleccative = Vector2f::DotProduct( value, kPleccativeCartesianDirection );

   // why the adjustment? Probably because we're going from 2D to 1.5D?
   constexpr float skAdjustmentFactor = 1.f / 1.5f;

   return ComplexPf( positive, omegative, pleccative ).AsNormalized().AsNormalized() * skAdjustmentFactor;
}

//---------------------------------------------------------------------------------------------------------------------

Vector2f ComplexPf::ToVector2f() const
{
   return kPositiveCartesianDirection * mPositive 
      + kOmegativeCartesianDirection * mOmegative 
      + kPleccativeCartesianDirection * mPleccative;
}

//---------------------------------------------------------------------------------------------------------------------

ComplexPf ComplexPf::AsNormalized() const
{
   float const * const pValues = &mPositive;

   int32_t minIndex = 0;

   for (int32_t i = 1; i < 3; ++i)
   {
      if (pValues[i] < pValues[minIndex])
      {
         minIndex = i;
      }
   }

   return ComplexPf( mPositive - pValues[minIndex],
                     mOmegative - pValues[minIndex],
                     mPleccative - pValues[minIndex] );
}

//---------------------------------------------------------------------------------------------------------------------

float ComplexPf::GetMagnitude() const
{
   return std::sqrt( mPositive * mPositive + mOmegative * mOmegative + mPleccative * mPleccative );
}

//---------------------------------------------------------------------------------------------------------------------

float ComplexPf::GetMagnitudeSquared() const
{
   return mPositive * mPositive + mOmegative * mOmegative + mPleccative * mPleccative;
}

//---------------------------------------------------------------------------------------------------------------------
