# Winter Wonderland

A Computer Graphics project featuring a procedural winter environment, dynamic snow system, shadow mapping, and interactive exploration.

## Features

- **Procedural Generation**: Infinite terrain, forest, and placement of objects using Perlin noise.
- **Dynamic Snow System**: Billboard-based snow particles.
- **Shadow Mapping**: Directional shadows cast by the moonlight.
- **Exploration**: Fly as a bird or walk as a bot.
- **Graphics**: OpenGL 3.3, Skybox, Texture Mapping, Phong Lighting.

## Dependencies

- **OpenGL 3.3**
- **GLFW**
- **GLAD**
- **GLM**
- **TinyGLTF**
- **STB Image**

## Build Instructions

This project uses CMake.

1.  Clone the repository.
2.  Create a build directory: `mkdir build && cd build`.
3.  Run CMake: `cmake ..`.
4.  Build the project (e.g., `make` or open the generated Visual Studio project).

## Controls

The application starts in **Bird Mode**. Toggle between modes with `G`.

### General
-   `G`: Switch between Bird and Bot mode.
-   `ESC`: Close the application.
-   `UP/DOWN`: Adjust animation playback speed.

### Bird Mode
-   `W` / `S`: Pitch Up / Down.
-   `A` / `D`: Yaw Left / Right.
-   `SPACE`: Fly Forward.
-   `LEFT SHIFT`: Fly Backward.
-   `Mouse`: Orbit camera around the bird.

### Bot Mode
-   `W`, `A`, `S`, `D`: Move the character.
-   `Mouse`: Orbit camera around the character.

## Screenshots

*(Add screenshots here)*

## License

This project is for educational purposes as part of the CSU44052 Computer Graphics course.
