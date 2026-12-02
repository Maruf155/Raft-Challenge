# 🛟 Raft Challenge

A single-player 3D river obstacle game written in **C++ with OpenGL, GLUT and GLU**.
Steer a circular raft down a dangerous river using a character who fans air with **folding fans (sensu)**.
Reach the finish line before your raft breaks!

![Gameplay screenshot](screenshots/gameplay.png)

## Features
- One raft, one cartoon character (built from OpenGL primitives)
- Physics-based movement: river current, momentum, drag, rotation
- Obstacles: bank spikes, rocks, small spiky balls, narrow passages, winding river
- Collision damage system (harder hit = more damage), durability bar
- Third-person camera that follows the raft smoothly
- Water animation, splash particles, fog
- UI: start screen, pause, timer, distance progress bar, finish screen with star rating, game over, restart

## Controls
| Key | Action |
|-----|--------|
| `W` | Fan from the back, raft moves **forward** |
| `S` | Fan from the front, raft moves **backward** |
| `A` | Fan from the right, raft moves **left** |
| `D` | Fan from the left, raft moves **right** |
| `P` / `Esc` | Pause / resume |
| `Enter` / `Space` | Start / restart |

Hold several keys at once to combine direction and spin. Mouse clicks work on the on-screen buttons.

## How to build

### Code::Blocks (Windows)
1. Create a new **Console application (C++)** project.
2. Replace `main.cpp` with `raft_challenge.cpp`.
3. Go to `Settings > Compiler > Linker settings > Link libraries` and add:
   `freeglut`, `opengl32`, `glu32`
   (if you use classic GLUT instead: `glut32`, `glu32`, `opengl32`)
4. Build and run.

### Linux
```bash
sudo apt install freeglut3-dev libglu1-mesa-dev
g++ raft_challenge.cpp -o raft_challenge -lglut -lGLU -lGL
./raft_challenge
```

## OpenGL concepts used
- Window, callbacks, double buffering: `glutCreateWindow`, `glutDisplayFunc`, `glutTimerFunc`, `glutKeyboardFunc`, `glutKeyboardUpFunc`
- 3D projection and camera: `gluPerspective`, `gluLookAt`
- Lighting, materials, fog, blending
- Shapes: `glutSolidSphere`, `glutSolidCone`, `glutSolidTorus`, `glutSolidCube`, `gluCylinder`, `gluDisk`
- Transformations: translation, rotation, scaling with the matrix stack
- 2D HUD using an orthographic projection (`gluOrtho2D`)

## Physics overview
- Each key adds an acceleration to the raft; side keys also add a small torque.
- The river current follows the curve of the river and gets stronger over time and in narrow sections.
- Drag slowly pulls the raft toward the current speed (gradual slowing).
- Circle-based collision detection with push-out and bounce; damage depends on impact speed.

## Project structure
```
raft_challenge.cpp   # whole game (single file)
README.md
screenshots/         # gameplay screenshots
```

## Future ideas
- Sound effects and music
- More levels and obstacle types (moving barriers, waterfalls)
- Power-ups (repair kit, speed boost)
- Texture-mapped water and models

## License
MIT License. See `LICENSE`.

## Author
**Your Name** - [GitHub profile](https://github.com/your-username)
