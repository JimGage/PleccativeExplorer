#pragma once

#ifndef VECTOR2F_H
#define VECTOR2F_H

#include <stdint.h>

class Vector2f final
{
public:
   explicit Vector2f( float const x, float const y );

   // builders
   static Vector2f Zero();
   static Vector2f One();

   // accessors
   float GetX() const;
   float GetY() const;

   float& operator[]( size_t const index );
   float operator[]( size_t const index ) const;

   // transforming accessors
   // get a right right rotated orthogonal vector
   Vector2f GetRight();
   // get a left rotated orthogonal vector
   Vector2f GetLeft();

   Vector2f AsNormalized() const;

   float GetMagnitudeSquared() const;
   float GetMagnitude() const;

   static float DotProduct( Vector2f const& lhs, Vector2f const& rhs );

   // operations
   Vector2f operator-() const;
   Vector2f operator+() const;
   Vector2f operator+( Vector2f const& rhs )const;
   Vector2f operator-( Vector2f const& rhs )const;
   Vector2f ByElementMultiply( Vector2f const& rhs ) const;
   Vector2f ByElementDivide( Vector2f const& rhs ) const;

   Vector2f operator*( float const rhs ) const;
   Vector2f operator/( float const rhs ) const;

   Vector2f& operator+=( Vector2f const& rhs );
   Vector2f& operator-=( Vector2f const& rhs );

   Vector2f& operator*=( float const rhs );
   Vector2f& operator/=( float const rhs );

private:
   float mX{};
   float mY{};
};


#endif