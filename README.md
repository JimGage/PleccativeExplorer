## Pleccative Explorer

This is just a simple program to see if there are in fractals in the Pleccative numbers. Pleccative numbers are a meme
created by @kittenfacerb that imagines another number axis other than positive and negative.

I put this code together fairly quickly just to explore the meme number space since I noticed that there was asymmetry 
in some of the math operations. It probably needs some clean up.

![Grid of Pleccative Space](images/VisualGrid.png)

What the z = z0*z0 + c fractal looks like

![Pleccative Fractal](images/PleccativeFractal.png)

Comparison between Mandelbrot set using Pleccative Complex numbers and Regular Complex numbers

![Pleccative Comparison](images/Comparison.png)

The most likely difference between the two is that taking the absolute value of a complex values results in a consistent
length for all directions, but the pleccative length conforms to a hexagon.


## Zoom

Switches from single precision to double precision on zoom. Will switch over to perturbation for deep zooms down to
1e-250 on the Mandelbrot sets. The Julia set still suffers from precision issues below 1e-13.

## Usage

- Left mouse click and drag to move
- Mouse wheel to zoom
- Press + to zoom in
- Press - to zoom out
- Press 1 for the Pleccative Mandelbrot set
- Press 2 for the Complex Mandelbrot set
- Press 3 for the Pleccative Mandelbrot set where the escape distance is calculated in cartesian coordinates
- Press 4 for the Pleccative Julia set
- Press 5 for the Complex Juila set
- Right click to set the Julia value(pick a good spot from the Mandelbrot set)

## Requirements

Currently requires Visual Studio 2022 or Visual Studio 2026 to compile on Windows.

## Linux

Building under linux


Get the source

```
github clone https://github.com/JimGage/PleccativeExplorer.git
```

Configure CMake

```
cd PleccativeExplorer
cmake -B build -S .
```

Build

```
cmake --build build --config Release
```

Execute

```
./build/PleccativeExplorer
```

## Limitations

This is all CPU driven so it will slow down considerably on deep zooms. There's a lot of stuff that I could
have done to make things faster like vectorization of the inner loops and iteration skipping.

## Acknowledgements

It's been nearly 30 years since I was in a classroom to study mathematics. Everything I've learned about
Pleccatives I got from this video: https://www.youtube.com/shorts/RP6hlKQOuzw

Once I had everything working, to optimize deep zoom times I took a look at this project: https://github.com/Divetoxx/Mandelbrot

## Disclaimer

I'm not a mathematician or a fractal researcher so there could be issues or errors in my code. I did the
best I could in the limited free time that I have and my limited knowledge of the subject matter. The
Pleccative field seems to be evolving so my approach may be out dated.
