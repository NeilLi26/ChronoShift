# team-02

## Required Elements:
**[4] Keyboard/mouse control**
- Move left using the A key or the left arrow key
- Move right using the D key or the right arrow key
- Jump using the W key, the up arrow key, or SPACE
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/28edb8f70d6f0167e448384486ef4d1b36796b7d/src/world_system.cpp#L337-L439)

## Creative Elements:
Basic Features:

**1. Basic physics**
- Added a system that applies gravity to all entities that have a Gravity component.
- Implementation is found in [`physics_system.cpp`](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/16abbb3f5b09ec47983b8370d52eaa818df66528/src/physics_system.cpp#L30-L40)

**1. Basic physics**
- Added a system that applies gravity to all entities that have a Gravity component.
- Implementation is found in [`physics_system.cpp`](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/16abbb3f5b09ec47983b8370d52eaa818df66528/src/physics_system.cpp#L30-L40)
  
**Simple Rendering Effects**
- Added a [chromatic abberation effect](https://en.wikipedia.org/wiki/Chromatic_aberration) for whenever a player shifts between the past world and the future world.
- Implementation is found in the new `WorldShift` function in the vignette.fs.glsl
