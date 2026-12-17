#pragma once

#ifndef VECTOR2I_H
#define VECTOR2I_H

#include <stdint.h>

class Vector2i final
{
public:
   explicit Vector2i( int32_t const x, int32_t const y );

   static Vector2i Zero();
   static Vector2i One();

   int32_t GetX() const;
   int32_t GetY() const;

   Vector2i operator+( Vector2i const& rhs ) const;
   Vector2i operator-( Vector2i const& rhs ) const;
   Vector2i operator*( int32_t const rhs ) const;
   Vector2i operator/( int32_t const rhs ) const;

   Vector2i& operator+=( Vector2i const& rhs );
   Vector2i& operator-=( Vector2i const& rhs );
   Vector2i& operator*=( int32_t const rhs );
   Vector2i& operator/=( int32_t const rhs );

   Vector2i operator-() const;

   bool operator==( Vector2i const& rhs ) const;
   bool operator!=( Vector2i const& rhs ) const;

private:
   int32_t mX;
   int32_t mY;
};

#endif
