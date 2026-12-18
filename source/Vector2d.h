#pragma once

#ifndef VECTOR2D_H
#define VECTOR2D_H

#include <stdint.h>

class Vector2d final
{
public:
   explicit Vector2d( double const x, double const y );

   // builders
   static Vector2d Zero();
   static Vector2d One();

   // accessors
   double GetX() const;
   double GetY() const;

   double& operator[]( size_t const index );
   double operator[]( size_t const index ) const;

   // transforming accessors
   // get a right right rotated orthogonal vector
   Vector2d GetRight();
   // get a left rotated orthogonal vector
   Vector2d GetLeft();

   Vector2d AsNormalized() const;

   double GetMagnitudeSquared() const;
   double GetMagnitude() const;

   static double DotProduct( Vector2d const& lhs, Vector2d const& rhs );

   // operations
   Vector2d operator-() const;
   Vector2d operator+() const;
   Vector2d operator+( Vector2d const& rhs )const;
   Vector2d operator-( Vector2d const& rhs )const;
   Vector2d ByElementMultiply( Vector2d const& rhs ) const;
   Vector2d ByElementDivide( Vector2d const& rhs ) const;

   Vector2d operator*( double const rhs ) const;
   Vector2d operator/( double const rhs ) const;

   Vector2d& operator+=( Vector2d const& rhs );
   Vector2d& operator-=( Vector2d const& rhs );

   Vector2d& operator*=( double const rhs );
   Vector2d& operator/=( double const rhs );

private:
   double mX{};
   double mY{};
};


#endif