#include "application/DrawBufferX11.h"

#include <X11/Xutil.h>

#include <algorithm>
#include <cstdint>

DrawBufferX11::DrawBufferX11( Display* const pDisplay, 
                            Window const window, 
                            Visual* const pVisual, 
                            uint32_t const depth )
    : mpDisplay( pDisplay )
    , mWindow( window )
    , mpVisual( pVisual )
    , mDepth( depth )
{
}

//---------------------------------------------------------------------------------------------------------------------

DrawBufferX11::~DrawBufferX11()
{
    CleanUp();
}

//---------------------------------------------------------------------------------------------------------------------

void DrawBufferX11::SetSize( int32_t const width, int32_t const height )
{
    CleanUp();

    mWidth = width;
    mHeight = height;

    mpXImage = XCreateImage( mpDisplay, 
                             mpVisual, 
                             mDepth, 
                             ZPixmap,
                             0,
                             nullptr, 
                             mWidth,
                             mHeight,
                             32,
                             0);

    mpBitmapBuffer = new uint8_t[ mpXImage->bytes_per_line * mHeight ];

    mpXImage->data = reinterpret_cast<char *>( mpBitmapBuffer );
    std::fill( mpBitmapBuffer, mpBitmapBuffer + mpXImage->bytes_per_line * mHeight, 0 );
}

//---------------------------------------------------------------------------------------------------------------------

void DrawBufferX11::Present( void* deviceContext ) const
{
    GC * const pGC = static_cast<GC *>( deviceContext );
    XPutImage( mpDisplay,
               mWindow,
               *pGC, 
               mpXImage, 
               0, 
               0, 
               0, 
               0,
              mWidth,
              mHeight);
    XFlush(mpDisplay);
}

//---------------------------------------------------------------------------------------------------------------------

void DrawBufferX11::CleanUp()
{
    if (mpXImage != nullptr)
    {
        mpXImage->data = nullptr;
        XDestroyImage(mpXImage);
        mpXImage = nullptr;
    }

    delete[] mpBitmapBuffer;
    mpBitmapBuffer = nullptr;
}

//---------------------------------------------------------------------------------------------------------------------

