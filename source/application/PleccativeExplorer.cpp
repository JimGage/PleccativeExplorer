#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <tchar.h>

#include <stdio.h>
#include <stdint.h>

#include "application/FractalGenerator.h"

#include "math/ComplexPf.h"
#include "math/Vector2f.h"
#include "math/Vector2i.h"

#include "math/TFixedFloat.h"

//===================================================================================
// Options that you can enable or disable

// Allow the window to be resized
#define CAN_BE_RESIZED() 1

// Enable the console window to see debug output
#define ENABLE_CONSOLE() 0

// set to 1 to see escape paths for each pixel
#define DRAW_ESCAPE() 0

namespace
{
   // default settings that you can change

   // The default size of the render buffer
   uint32_t constexpr skDefaultWidth = 640;
   uint32_t constexpr skDefaultHeight = 480;

   // How long to wait between screen refreshes
   uint32_t constexpr skTimerMilliseconds = 50;
}

namespace
{
   TCHAR const* const skClassName = _T( "PleccativeTest" );
   TCHAR const* const skWindowTitle = _T( "PleccativeTest" );

   // ---------------------

   void fatal_exit( char const* const message )
   {
      TCHAR szBuf[80];
      LPVOID lpMsgBuf;
      DWORD dw = GetLastError();

      ::FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
                       NULL,
                       dw,
                       MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ),
                       (LPTSTR)&lpMsgBuf,
                       0,
                       NULL );

      wsprintf( szBuf, _T( "%s failed with error %d: %s" ), message, dw, lpMsgBuf );

      ::MessageBox( NULL, szBuf, _T( "Error" ), MB_OK );

      ::LocalFree( lpMsgBuf );
      ExitProcess( dw );
   }

   struct MouseState
   {
      HighPrecisionComplex mLastMousePosition{ HighPrecisionComplex::Zero() };
      bool mLMouseDown = false;
      bool mRMouseDown = false;
   };

   MouseState gMouseState;


   // title stuff
   TCHAR const* const skSetTitles[5] = 
   { 
      _T( "Pleccative Mandelbrot Set" ), 
      _T( "Complex Mandelbrot Set" ), 
      _T( "Pleccative Mandelbrot Set Cartesian Length" ),
      _T( "Pleccative Julia Set" ), 
      _T( "Complex Julia Set" ) 
   };

   HFONT gGlobalFont = nullptr;
   int32_t mFontTimer = 0;

   LRESULT CALLBACK WndProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam )
   {
      FractalGenerator* const pFractal = reinterpret_cast<FractalGenerator*>(::GetWindowLongPtr( hWnd, GWLP_USERDATA ));

      switch (message)
      {
      case WM_CREATE:
         ::SetTimer( hWnd, 1, skTimerMilliseconds, NULL );
         ::SetWindowLongPtr( hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(new FractalGenerator) );

         gGlobalFont = CreateFont( 24, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
                                      CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT( "Arial" ) );

         break;

      case WM_DESTROY:
         SetWindowLongPtr( hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(nullptr) );
         ::DeleteObject( gGlobalFont );
         // quit the entire application
         PostQuitMessage( 0 );
         break;

      case WM_TIMER:
         // force a repaint
         pFractal->DrawFractal();
         ::InvalidateRect( hWnd, nullptr, FALSE );
         if (mFontTimer < 100 * 1000)
         {
            mFontTimer += skTimerMilliseconds;
         }
         break;

      case WM_SHOWWINDOW:
      {
         // set the initial window size
         int32_t const winWidth = skDefaultWidth;
         int32_t const winHeight = skDefaultHeight;
         RECT rt;

         ::SetWindowPos( hWnd, NULL, 0, 0, winWidth, winHeight, SWP_NOZORDER | SWP_NOMOVE );

         // after setting the window size the client area will be too small, adjust 
         // the size of the window to take into account the window border
         ::GetClientRect( hWnd, &rt );
         int32_t const dwidth = winWidth - (rt.right - rt.left);
         int32_t const dheight = winHeight - (rt.bottom - rt.top);

         ::SetWindowPos( hWnd, NULL, 0, 0, winWidth + dwidth, winHeight + dheight, SWP_NOZORDER | SWP_NOMOVE );
      }
      break;

      case WM_SIZE:
      {
         uint32_t const width = LOWORD( lParam );
         uint32_t const height = HIWORD( lParam );
         pFractal->SetSize( width, height );
      }
      break;

      case WM_PAINT:
      {
         RECT clientRect;
         PAINTSTRUCT ps;
         HDC hdc;

         //-------------------
         hdc = ::BeginPaint( hWnd, &ps );

         pFractal->GetDrawBuffer().Present( hdc );

         ::GetClientRect( hWnd, &clientRect );

#if DRAW_ESCAPE()
         POINT pt;
         ::GetCursorPos( &pt );
         ::ScreenToClient( hWnd, &pt );

         int32_t const width = clientRect.right - clientRect.left;
         int32_t const height = clientRect.bottom - clientRect.top;

         if (pt.x > 0 && pt.x < width && pt.y > 0 && pt.y < height)
         {
            std::vector< Vector2d > points = pFractal->GenerateEscape( pFractal->ScreenToField( pt.x, pt.y ) );

            HPEN pen = ::CreatePen( PS_SOLID, 1, RGB( 63, 63, 128 ) );
            ::SelectObject( hdc, pen );
            Vector2i const start = pFractal->FieldToScreen( points.front() );
            ::MoveToEx( hdc, start.GetX(), start.GetY(), nullptr );
            for (Vector2d const& point :points)
            {
               Vector2i const newPosition = pFractal->FieldToScreen( point );
               ::LineTo( hdc, newPosition.GetX(), newPosition.GetY() );
            }
            ::DeleteObject( pen );
         }
#endif

         if (mFontTimer < 3 * 1000)
         {
            int32_t const modeIndex = static_cast<int32_t>( pFractal->GetMode() );
            ::SelectObject( hdc, gGlobalFont );
            ::SetBkMode( hdc, TRANSPARENT );

            {
               RECT position = clientRect;
               position.left += 4;
               position.top += 4;
               ::SetTextColor( hdc, RGB( 0, 0, 0 ) );
               ::DrawText( hdc,
                           skSetTitles[modeIndex],
                           static_cast<int>(_tcslen( skSetTitles[modeIndex] )),
                           &position, 
                           DT_NOCLIP );
               position.left -= 1;
               position.top -= 1;
               ::SetTextColor( hdc, RGB( 255, 255, 255 ) );
               ::DrawText( hdc,
                           skSetTitles[modeIndex],
                           static_cast<int>(_tcslen( skSetTitles[modeIndex] )),
                           &position,
                           DT_NOCLIP );

            }

         }

         ::EndPaint( hWnd, &ps );
      }
      break;

      case WM_MOUSEWHEEL:
      {
         int32_t const x = GET_X_LPARAM( lParam );
         int32_t const y = GET_Y_LPARAM( lParam );
         int32_t const wheel_delta = static_cast<int32_t>(GET_WHEEL_DELTA_WPARAM( wParam ));


         RECT rt;
         ::GetClientRect( hWnd, &rt );
         int32_t const width = (rt.right - rt.left);
         int32_t const height = (rt.bottom - rt.top);
         POINT pt = { x, y };
         ::ScreenToClient( hWnd, &pt );

         HighPrecisionComplex const mousePos = pFractal->ScreenToField( width, height, pt.x, pt.y );

         HighPrecisionFloat const oldScale = pFractal->GetScale();
         HighPrecisionFloat const newScale = oldScale * HighPrecisionFloat::FromFloatDouble(1.f - ((wheel_delta / 120.f) / 10.f));

         HighPrecisionFloat const scaleRatio = newScale / oldScale;

         HighPrecisionComplex const oldCenter( pFractal->GetCenter() );
         HighPrecisionComplex const newCenter = ((oldCenter - mousePos) * scaleRatio) + mousePos;

         pFractal->SetCenter( newCenter );
         pFractal->SetScale( newScale );
      }
      break;

      case WM_CAPTURECHANGED:
         gMouseState.mLMouseDown = false;
         break;

      case WM_MOUSEMOVE:
         if (gMouseState.mLMouseDown)
         {
            HighPrecisionComplex const currentPosition = pFractal->ScreenToField( GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) );

            HighPrecisionComplex const delta = currentPosition - gMouseState.mLastMousePosition;
            pFractal->SetCenter( pFractal->GetCenter() - delta );
            gMouseState.mLastMousePosition = pFractal->ScreenToField( GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) );
         }
         else if (gMouseState.mRMouseDown)
         {
            pFractal->SetJuliaValue( pFractal->ScreenToField( GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) ) );
         }
         break;

      case WM_LBUTTONDOWN:
         ::SetCapture( hWnd );
         gMouseState.mLastMousePosition = pFractal->ScreenToField( GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) );
         gMouseState.mLMouseDown = true;
         gMouseState.mRMouseDown = false;
         break;

      case WM_LBUTTONUP:
         ::ReleaseCapture();
         gMouseState.mLMouseDown = false;
         break;

      case WM_RBUTTONDOWN:
         pFractal->SetJuliaValue( pFractal->ScreenToField( GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) ) );
         if (gMouseState.mLMouseDown == false)
         {
            gMouseState.mRMouseDown = true;
            ::SetCapture( hWnd );
         }
         break;

      case WM_RBUTTONUP:
         if (gMouseState.mRMouseDown)
         {
            gMouseState.mRMouseDown = false;
            ::ReleaseCapture();
         }
         break;

      case WM_KEYDOWN:
         if (wParam == '1')
         {
            pFractal->SetMode( EMode::PleccativeMandelbrot );
            mFontTimer = 0;
         }
         if (wParam == '2')
         {
            pFractal->SetMode( EMode::ComplexMandelbrot );
            mFontTimer = 0;
         }
         if (wParam == '3')
         {
            pFractal->SetMode( EMode::PleccativeMandelbrotCartesianLength );
            mFontTimer = 0;
         }
         if (wParam == '4')
         {
            pFractal->SetMode( EMode::PleccativeJulia );
            mFontTimer = 0;
         }
         if (wParam == '5')
         {
            pFractal->SetMode( EMode::ComplexJulia );
            mFontTimer = 0;
         }
         if (wParam == VK_OEM_MINUS)
         {
            HighPrecisionFloat const newScale = pFractal->GetScale() / HighPrecisionFloat::FromFloatDouble( 0.95f );
            pFractal->SetScale( newScale );
         }
         if (wParam == VK_OEM_PLUS)
         {
            HighPrecisionFloat const newScale = pFractal->GetScale() * HighPrecisionFloat::FromFloatDouble( 0.95f );
            pFractal->SetScale( newScale );
         }
         break;
      }

      return DefWindowProc( hWnd, message, wParam, lParam );
   }

   // ---------------------

   void register_class( HINSTANCE hInstance )
   {
      WNDCLASSEX wcex;

      ::ZeroMemory( &wcex, sizeof( WNDCLASSEX ) );

      wcex.cbSize = sizeof( WNDCLASSEX );

      wcex.style = CS_HREDRAW | CS_VREDRAW;
      wcex.lpfnWndProc = reinterpret_cast<WNDPROC>(WndProc);
      wcex.cbClsExtra = 0;
      wcex.cbWndExtra = 0;
      wcex.hInstance = hInstance;
      wcex.hIcon = ::LoadIcon( nullptr, IDI_APPLICATION );
      wcex.hCursor = ::LoadCursor( nullptr, IDC_ARROW );
      wcex.hbrBackground = NULL;
      wcex.lpszMenuName = nullptr;
      wcex.lpszClassName = skClassName;

      if (::RegisterClassEx( &wcex ) == 0)
      {
         fatal_exit( "register_class()" );
      }
   }

   // ---------------------

   bool init_instance( HINSTANCE hInstance, int const cmdShow )
   {
      DWORD const style =
#if CAN_BE_RESIZED()
         WS_OVERLAPPEDWINDOW
#else
         (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)
#endif
         ;
      HWND const hWnd = ::CreateWindow( skClassName,
                                        skWindowTitle,
                                        style,
                                        CW_USEDEFAULT,
                                        0,
                                        CW_USEDEFAULT,
                                        0,
                                        NULL,
                                        NULL,
                                        hInstance,
                                        NULL );

      if (!hWnd)
      {
         fatal_exit( "init_instance()" );
      }
      else
      {
         ShowWindow( hWnd, cmdShow );
         UpdateWindow( hWnd );
      }

      return TRUE;
   }

   BOOL CALLBACK static_console_handler( DWORD dwCtrlType )
   {
      (dwCtrlType);
      ::PostQuitMessage( 0 );
      return FALSE;
   }
}

int APIENTRY WinMain(
   _In_ HINSTANCE hInstance,
   _In_opt_ HINSTANCE hPrevInstance,
   _In_ LPSTR     lpCmdLine,
   _In_ int       nCmdShow )
{
   (hPrevInstance);
   (lpCmdLine);

#if ENABLE_CONSOLE()
   ::AllocConsole();

   // make sure there is a graceful shutdown
   ::SetConsoleCtrlHandler( static_console_handler, true );

   // want anything going to stdout or stderr to
   // go into the console
   FILE* oldStdOut = nullptr;
   FILE* oldStdErr = nullptr;
   freopen_s( &oldStdOut, "CONOUT$", "wt", stdout );
   freopen_s( &oldStdErr, "CONOUT$", "wt", stderr );
#endif
   register_class( hInstance );

   init_instance( hInstance, nCmdShow );

   MSG msg;

   // Main message loop:
   while (GetMessage( &msg, NULL, 0, 0 ))
   {
      TranslateMessage( &msg );
      DispatchMessage( &msg );
   }

   return 0;
}