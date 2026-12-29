## Pleccative Explorer

This is just a simple program to see if there are in fractals in the Pleccative numbers. Pleccative numbers are a meme
created by @kittenfacerb that imagines another number axis other than positive and negative.

I put this code together fairly quickly just to explore the meme number space since I noticed that there was asymmetry 
in some of the math operations. It probably needs some clean up.

![Grid of Pleccative Space](images/VisualGrid.png)

What the z = z0*z0 + c fractal looks like

![Pleccative Fractal](images/PleccativeFractal.png)

Switches from single precision to double precision on zoom. Will switch over perturbation for deep zooms down to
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

Currently requires Visual Studio 2022 to compile.
