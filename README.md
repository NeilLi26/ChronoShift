# team-02

## Required Elements:
**[4] Keyboard/mouse control**
- Move left using the A key or the left arrow key
- Move right using the D key or the right arrow key
- Jump using the W key, the up arrow key, or SPACE
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/28edb8f70d6f0167e448384486ef4d1b36796b7d/src/world_system.cpp#L337-L439)

**[5] Random/coded action**
- Tiles can move back and forth between two grid points using linear interpolation
- Moving platform added to `MAP0-LEVEL-04`
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/fe93f4d5e2c1519d44e3f6f404f7c60f183f69d6/src/world_system.cpp#L900-L920)

## Creative Elements:
Basic Features:

**1. Basic physics**
- Added a system that applies gravity to all entities that have a Gravity component.
- Implementation is found in [`physics_system.cpp`](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/16abbb3f5b09ec47983b8370d52eaa818df66528/src/physics_system.cpp#L30-L40)
  
**2. Simple Rendering Effects**
- Added a [chromatic abberation effect](https://en.wikipedia.org/wiki/Chromatic_aberration) for whenever a player shifts between the past world and the future world.
- Implementation is found in the new `WorldShift` function in the vignette.fs.glsl

## Do Not Grade: ##
We have implemented a basic particle system so far, but we do not wish to have it graded yet for this milestone.
We have also created an input buffer so that player inputs a few frames before the input is valid are still considered (pressing jump a few frames before being on the ground will make the player jump the first frame they are on the ground). We have not checked if this can serve as a bonus feature yet, so we do not wish for this feature to be graded for this milestone.
