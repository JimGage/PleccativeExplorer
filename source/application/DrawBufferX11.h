#pragma once
#ifndef DRAWBUFFERX11_H
#define DRAWBUFFERX11_H

#include "application/DrawBuffer.h"

#include <X11/Xlib.h>

class DrawBufferX11 final : public DrawBuffer
{
public:
    explicit DrawBufferX11( Display* const pDisplay, 
                            Window const window, 
                            Visual* const pVisual, 
                            uint32_t const depth );
   virtual ~DrawBufferX11();

   virtual void SetSize( int32_t const width, int32_t const height ) override;
   virtual void Present( void* deviceContext ) const override;

private:

   void CleanUp();

   Display * mpDisplay{ nullptr };
   Window mWindow{ 0 };
   Visual * mpVisual{ nullptr };
   uint32_t mDepth{ 0 };

   XImage* mpXImage{ nullptr };
};

#endif