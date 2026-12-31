
#include "application/FractalGenerator.h"
#include "application/DrawBufferX11.h"

#include "math/Vector2i.h"
#include "math/TFixedFloat.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <chrono>
#include <iostream>
#include <cstdlib>
#include <string>
#include <memory>
#include <poll.h>

int main()
{
    // window stuff
    Display* display = XOpenDisplay(nullptr);
    if (display == nullptr) {
        std::cerr << "Failed to open X display" << std::endl;
        return EXIT_FAILURE;
    }

    int32_t const screen = DefaultScreen(display);
    Window const window = XCreateSimpleWindow(display, RootWindow(display, screen),
                                              100, 100, 800, 600, 1,
                                              BlackPixel(display, screen),
                                              WhitePixel(display, screen));
    XSelectInput(display, window, 
        ExposureMask | 
        KeyPressMask | 
        ButtonPressMask | 
        ButtonReleaseMask |
        PointerMotionMask |
        LeaveWindowMask |
        StructureNotifyMask);

    XSizeHints hints
    {
        .flags = PMinSize,
        .min_width = 320,
        .base_height = 240
    };

    XSetWMNormalHints(display, window, &hints);
    XStoreName(display, window, "Pleccative Explorer" );
    Atom wm_delete = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &wm_delete, 1);    

    XMapWindow(display, window);

    Visual * const pVisual = DefaultVisual(display, screen);
    int32_t const depth = DefaultDepth(display, screen);
    GC gc = XCreateGC(display, window, 0, nullptr);

    // mouse stuff
    HighPrecisionComplex lastMousePosition = HighPrecisionComplex::Zero();
    bool leftMouseDown = false;
    bool rightMouseDown = false;

    {
        // fractal generator
        FractalGenerator fractalGenerator( std::shared_ptr<DrawBuffer>( new DrawBufferX11(display, window, pVisual, depth) ) );
        bool running = true;

        constexpr std::chrono::milliseconds redrawInterval{20};
        std::chrono::steady_clock::time_point nextRedraw = std::chrono::steady_clock::now() + redrawInterval;

        pollfd xConnection{ConnectionNumber(display), POLLIN, 0};

        while ( running )
        {
            std::chrono::steady_clock::time_point const now = std::chrono::steady_clock::now();
            std::chrono::milliseconds const redrawDelay = std::chrono::duration_cast<std::chrono::milliseconds>(nextRedraw - now);
            int32_t const pollTimeout = redrawDelay.count() > 0 ? redrawDelay.count() : 0;

            int32_t const pollResult = poll(&xConnection, 1, pollTimeout);
            if ( pollResult < 0 && errno != EINTR )
            {
                std::cerr << "Failed to wait for X events" << std::endl;
                running = false;
                continue;
            }

            while ( running && XPending(display) > 0 )
            {
                XEvent event{};
                XNextEvent(display, &event);

                switch ( event.type )
                {
                case Expose:
                    if ( event.xexpose.count == 0 )
                    {
                        fractalGenerator.GetDrawBuffer().Present( &gc );
                    }
                    break;

                case ConfigureNotify:
                    if ( event.xconfigure.width != fractalGenerator.GetWidth() ||
                              event.xconfigure.height != fractalGenerator.GetHeight() )
                    {
                        fractalGenerator.SetSize( event.xconfigure.width, event.xconfigure.height );
                    }
                    break;

                case ButtonPress:
                    // scroll wheel
                    if ( event.xbutton.button == Button4 || event.xbutton.button == Button5 )
                    {
                        int32_t const x = event.xbutton.x;
                        int32_t const y = event.xbutton.y;

                        HighPrecisionFloat const oldScale = fractalGenerator.GetScale();
                        HighPrecisionFloat newScale = oldScale;

                        if ( event.xbutton.button == Button4 )
                        {
                            // Zoom in
                            newScale = oldScale * HighPrecisionFloat::FromFloatDouble( 0.9 );
                        }
                        else
                        {
                            // Zoom out
                            newScale = oldScale * HighPrecisionFloat::FromFloatDouble( 1.1 );
                        }

                        HighPrecisionComplex const mousePos = fractalGenerator.ScreenToField( x, y );

                        HighPrecisionFloat const scaleRatio = newScale / oldScale;

                        HighPrecisionComplex const oldCenter( fractalGenerator.GetCenter() );
                        HighPrecisionComplex const newCenter = ((oldCenter - mousePos) * scaleRatio) + mousePos;

                        fractalGenerator.SetCenter( newCenter );
                        fractalGenerator.SetScale( newScale );
                    }
                    else if ( event.xbutton.button == Button1 )
                    {
                        leftMouseDown = true;
                        rightMouseDown = false;
                        lastMousePosition = fractalGenerator.ScreenToField( event.xbutton.x, event.xbutton.y );
                    }
                    else if ( event.xbutton.button == Button3 )
                    {
                        if ( leftMouseDown == false )
                        {
                            rightMouseDown = true;
                            fractalGenerator.SetJuliaValue( fractalGenerator.ScreenToField( event.xmotion.x, event.xmotion.y ) );
                        }
                    }

                    break;
                case ButtonRelease:
                    if ( event.xbutton.button == Button1 )
                    {
                        leftMouseDown = false;
                    }
                    else if ( event.xbutton.button == Button3 )
                    {
                        rightMouseDown = false;
                    }
                    break;
                case MotionNotify:
                    if ( leftMouseDown)
                    {
                        HighPrecisionComplex const currentPosition = fractalGenerator.ScreenToField( event.xmotion.x, event.xmotion.y );
                        HighPrecisionComplex const delta = currentPosition - lastMousePosition;
                        fractalGenerator.SetCenter( fractalGenerator.GetCenter() - delta );
                        lastMousePosition = fractalGenerator.ScreenToField( event.xmotion.x, event.xmotion.y );
                    }
                    else if ( rightMouseDown )
                    {
                        fractalGenerator.SetJuliaValue( fractalGenerator.ScreenToField( event.xmotion.x, event.xmotion.y ) );
                    }
                    break;
                case FocusOut:
                    leftMouseDown = false;
                    rightMouseDown = false;
                    break;

                case KeyPress:
                {
                    KeySym keySym = XLookupKeysym(&event.xkey, 0);
                    if ( keySym == XK_1 )
                    {
                        fractalGenerator.SetMode( EMode::PleccativeMandelbrot );
                    }
                    else if ( keySym == XK_2 )
                    {
                        fractalGenerator.SetMode( EMode::ComplexMandelbrot );
                    }
                    else if ( keySym == XK_3 )
                    {
                        fractalGenerator.SetMode( EMode::PleccativeMandelbrotCartesianLength );
                    }
                    else if ( keySym == XK_4 )
                    {
                        fractalGenerator.SetMode( EMode::PleccativeJulia );
                    }
                    else if ( keySym == XK_5 )
                    {
                        fractalGenerator.SetMode( EMode::ComplexJulia );
                    }
                    else if ( keySym == XK_plus || keySym == XK_equal )
                    {
                        HighPrecisionFloat const oldScale = fractalGenerator.GetScale();
                        HighPrecisionFloat const newScale = oldScale * HighPrecisionFloat::FromFloatDouble( 0.95 );
                        fractalGenerator.SetScale( newScale );
                    }
                    else if ( keySym == XK_minus || keySym == XK_underscore )
                    {
                        HighPrecisionFloat const oldScale = fractalGenerator.GetScale();
                        HighPrecisionFloat const newScale = oldScale * HighPrecisionFloat::FromFloatDouble( 1.0526315789473684 ); // 1 / 0.95
                        fractalGenerator.SetScale( newScale );
                    }
                    else if ( keySym == XK_Escape )
                    {
                        running = false;
                    }
                }
                break;

                case ClientMessage:
                    if ( static_cast<Atom>(event.xclient.data.l[0]) == wm_delete )
                    {
                        running = false;
                    }
                    break;

                default:
                    break;
                }
            }

            std::chrono::steady_clock::time_point const redrawTime = std::chrono::steady_clock::now();
            if ( redrawTime >= nextRedraw )
            {
                fractalGenerator.DrawFractal();
                fractalGenerator.GetDrawBuffer().Present(&gc);

                do
                {
                    nextRedraw += redrawInterval;
                }
                while ( nextRedraw <= redrawTime );
            }
        }
    }

    XFreeGC(display, gc);
    XDestroyWindow(display, window);
    XCloseDisplay(display);
    return EXIT_SUCCESS;
}