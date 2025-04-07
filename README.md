# team-02

# How to play game
- Use WASD, or arrow keys to move
- W, Up arrow key, or SPACE to jump
- Left-Shift to switch worlds
- Goal of game is to go through the different maps and make it to the end of the levels
- Other:
  - R - Restart level
  - T - see tutorial again
  - ESC - If you're in game, then it will go to Pause Menu. If you're on the Main Menu, then it will exit the game. If you are reading a readable, it will let you stop reading.
# Milestone 4:
## Playability:
- With collected playtesting data, it seems that in general people take well over 45 minutes to complete the entire game
- All levels are handcrafted with different puzzles for each, and every one of them that builds on previously shown mechanics

## Stability:
- Game resolution is maintained, and scalable on the back end.

**Test plan - a list of player or game actions and their excepted outcomes.**
- found in: team-02/docs/test-plan.docx

**Bug list (preliminary) - Google Sheets or Microsoft Excel spreadsheet.**
- found in: team-02/docs/bug-report.xlsx
- All bugs of p3 or greater have been resolved

## User Experience:
- Playtesting was done on players with no prior knowledge of the game. The game was changed based on player feedback regarding if they felt too confused
- Added Pause Menu/Pause button
- Added new tutorial text that informs player of the R to restart feature. Tutorial text also disappears once the player has pressed the corresponding keys.
- Player's level progression is also saved. On the level select screen, greyed out buttons show levels that haven't been unlocked yet. Once the player unlocks the level, the button will be selectable.


## Robustness:
- Memory tests were taken with the local visual studio diagnostic tool, with marginal to little variance in allocation across long runtimes, and many calls to restart the program.
- Tabbing out, minimizing the window, and such do not cause issues as the gap between two frames has been limited
- No performance bottlenecks at the moment, even when testing on battery saver mode on laptop(no gpu) and on super demanding level (up to 3000 vent particles being spawned)
- Removed all in frame print statements for optimization


**Demo Video**
- Uploaded to Canvas. Also available [here](https://drive.google.com/file/d/1Q9IXrWNK5DavQOF49zPvWVgfc33OCakc/view?usp=sharing)

## Creative Elements:
**[1] Game Balance**
- Template of playtesting report can be found in team-02/docs/playtest.docx.
- To allow for us to share our game exe with other remotely, we changed our code to not use a [static Project Path](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/02f7c2cb357d67dae96485bcac8472bf9ef567af/src/common.hpp#L33-L39) so that the game can be shared with anyone so long as they have visual studio installed.
- We have also created a bat file in team-02/chronoshift.bat that makes it easy for players to run our games.
- Based on us reviewing player gameplay and realising that there are many instances where players wanted to jump but were already falling off of a ledge, we decided to implement a coyote time mechanic where players will not be falling and can still jump within the first 0.11 seconds after they get off a ledge. This value was chosen after lots of player feedback and seeing what value was both high enough that it made the player’s noticeably less likely to press jump after they have started falling, but not so much that the player realised that this mechanic was in place.
- To guide players through our levels, readable terminals were placed, with lights centered at their positions, so that players could deduce the expected path for them through these challenging levels.
- Since we are introducing some branching paths where the harder branch is used as a bonus level for more lore content, we decided to add lights in the intended areas to guide players towards the mainline progression of the game.
- The moving platforms were a major source of diffuculty for players, and since we wanted to keep the difficulty of timing in the game, we decided to add rail background arts for the platforms so that player can know the extent of the platforms' movement in both worlds.
- Additionally, according to player feedback, we adjusted the difficulty of some levels that were seen as too challenging, such as Level 19.
  - We have worked through many iterations of this level, from adjusting light positions, to adjusting the number of vents, and adding more moving platforms near the end of the level.
  - We saw players struggle with the mechanic of jumping and then shifting, due to how quickly they have to react. Now, we have made it so that coyote time applies to the vents as well, where the vents blowing down wont affect the player’s vertical velocity during coyote time. We still want to preserve the difficulty and core mechanic of the level since we believe it to be one of our most interesting levels, but at the same time make it simpler for players.
- To make playtesting easier, we made changes to the existing codebase that allows us to export the build to playtesters by having the root directory be queried on initialization. This allows us to playtest with a lot more people, however this does still require playtesters install visual studio, and the game development in c++ devkit.
- It will now display text telling the player that they can press R to restart their current level if they are stuck if it was detected that the player had not moved for more than 10 seconds. This was done because while we included the command to restart early on in a tutorial, the player would never have to use the restart command that early on as they could not soft lock themselves until much later. As such, this way it dynamically allows the message to show up when the player actually needs it. The 10 second time is also long enough so that it wouldn't trigger during normal playing.
  - That section is now replaced with a tutorial telling the player they could press Escape to pause, as this is an important feature, and the ability to restart the level is in the pause menu.

**[2] 2.5D Graphics**
- Lights are added to the scenes as either stationary lights, or on emmisives such as the moving carts.
  - light positions are provided to a [new shader](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/02f7c2cb357d67dae96485bcac8472bf9ef567af/shaders/lightAffected.fs.glsl) that calculates both the attenuation and normal map lightings based on light positions.
  - Light positions are fed to these shaders through a [new buffer](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/02f7c2cb357d67dae96485bcac8472bf9ef567af/src/render_system.hpp#L172C1-L173C1), and these positions are updated in the new [lights system](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/02f7c2cb357d67dae96485bcac8472bf9ef567af/src/light_system.cpp).
    - The positions of the lights on moving carts are also updated at the start of this sytsem.
- Attenuation is applied to certain elements in the scene so that there is a falloff effect to the lights being placed in the scene.
  - The idea of using a smooth step function to more smoothly blend the attenuation dropoff while maintaining a bright center first came through this paper: Hopkins, M. A., Wiedebach, G., Cesare, K., Bishop, J., Knoop, E., & Bächer, M. (2024). Interactive design of stylized walking gaits for robotic characters. ACM Transactions on Graphics, 43(4), 1–16. doi:10.1145/3658227 
- Normal Maps are added to the player (spherical normal map) and the moving platforms (custom square normal map)
  - Normals maps were generated using this [website](https://cpetry.github.io/NormalMap-Online/)
  - To add more normals to the normal map, the image was resized with the following [website](https://convert-my-image.com/ImageConverter)
  - Normal rendering code was inspired by this [Article](https://github.com/mattdesl/lwjgl-basics/wiki/ShaderLesson6#GeneratingNormals)

## Other Elements:
**[1] UI - Pause Menu**
- Text rendering
    - [Rendering Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/8827aadcdd8a54af37551be40924c59da99708ce/src/render_system.cpp#L838-L870)
- Implmented button components
    - [Creating Pause Menu](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/8827aadcdd8a54af37551be40924c59da99708ce/src/world_system.cpp#L699-L716)
    - [Creating Pause Menu Buttons](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/8827aadcdd8a54af37551be40924c59da99708ce/src/world_init.cpp#L428-L454)
    - [Pause Menu Button Handling](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/8827aadcdd8a54af37551be40924c59da99708ce/src/world_system.cpp#L1638-L1680)

![image](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/2296e8698e2c4dc2ad4691746e4fab9336175e81/docs/pause_menu.png)

**[2] UI - Pause Button**
- Added pause button to the top left of the screen

![pauseButton](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/5605951c764d1e4d7c2eda6d4bbf50eacb457c03/docs/pause_button.png)

**[3] Ending - in Engine Animation**
- Added a final animation and credits at the end of the game

**[4] Remaining Background Assets**
- All levels now have their respective background asset incorporated into the game

# Milestone 3:
## Playability:
- From past experiences during cross play sessions, the average player takes over 10 minutes to complete the entire game, and we have only added levels since then.

## Robustness:
- Memory tests were taken with the local visual studio diagnostic tool, with marginal to little variance in allocation across long runtimes, and many calls to restart the program.
- Tabbing out, minimizing the window, and such do not cause issues as the gap between two frames has been limited
- No performance bottlenecks at the moment, even when testing on battery saver mode on laptop(no gpu)

## Stability
- Game resolution is maintained, and scalable on the back end.

**Test plan - a list of player or game actions and their excepted outcomes.**
- found in: team-02/docs/test-plan.docx

**Bug list (preliminary) - Google Sheets or Microsoft Excel spreadsheet.**
- found in: team-02/docs/bug-report.xlsx

**Demo Video**
- Uploaded to Canvas. Also available [here](https://drive.google.com/file/d/10y1EqtUHe9rKZUh_45TpPxmO3mk9h-8p/view?usp=sharing)

## Creative Elements:
Advanced Feature:

**[1] Particle System**

- Walking Particles:
  - To make the future world more distinct and desolate, dirt particles are kicked up when the player walks in the future world
  - Falling at fast enough speeds also creates dirt particles on impact
- Vent Particles
  - As a bonus gameplay feature, and to make the best use out of our particle system, we have created vents
  - Vents can either blow the player up or down
  - Particles will move in the direction that the vent is blowing

- Code:
  - shaders: custom particle [fragment](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/main/shaders/particle.fs.glsl) and [vertex](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/main/shaders/particle.vs.glsl) shaders to use instanced rendering and maximize performance.
  - [Buffers and rendering calls](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/39bbd19a1c320437b4230ac9b2f65b94c83a7e4a/src/render_system.cpp#L401C1-L524C2): instanced rendering is done through a particle buffer that stores the size, position, and color of the particles
  - [Particle System](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/main/src/particle_system.cpp) used move and scale particles, as well as feed the particle information to the particle buffers for the instanced rendering
  - [Particles](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/39bbd19a1c320437b4230ac9b2f65b94c83a7e4a/src/world_system.cpp#L247C1-L282C4) will be created if the player is walking on the ground in the future world.
  - [Particles](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/39bbd19a1c320437b4230ac9b2f65b94c83a7e4a/src/world_system.cpp#L291C2-L331C3) will be created if the player has fallen in the future world, the speed and number of particles spawned is dependant on the final speed of the player before falling.
  - [Vents will spawn particles](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/39bbd19a1c320437b4230ac9b2f65b94c83a7e4a/src/particle_system.cpp#L29C3-L51C4) in the past world. The number of particles spawned, color of the particles, initial size of the particles, and final size of the particles will be random.

Basic Features:

**[2] Story Elements: Readables**

- Readables:
  - To give the reader more information about the world, added readables
  - Player can press "E" near terminals to read text, and press "E" until all text has been read
  - Text displays on a text box, which only appears when in `GAME_SCREEN_ID::READABLE_DISPLAY`

- Code:
  - Read the next three lines of text from the text file: [read_next_readable_line](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/b22dd108c7937fc755905e2b825d451d0470aec0/src/world_system.cpp#L881-L922)
  - Press "E" to read: [on_key](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/b22dd108c7937fc755905e2b825d451d0470aec0/src/world_system.cpp#L1186-L1231)

**[3] Reloadability: Saving/Loading**
- save game state (level, player position) upon exiting game
  - [save](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/77eef2a82989d4fc4ea1376849408cf9c98ba2c1/src/world_system.cpp#L1167-L1178)
- user is able to resume a previous game by pressing the resume button in the main menu
  - [resume](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/77eef2a82989d4fc4ea1376849408cf9c98ba2c1/src/world_system.cpp#L1540-L1561)
  
## Other Elements:
**[1] UI - Main Menu**
- Integrated FreeType fonts to implement text rendering
    - [Rendering Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/d0829d8920db37cf585c0a88d0b289864dbaa650/src/render_system.cpp#L658-L700)
- Implmented button components
    - [Creating Main Menu](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/d0829d8920db37cf585c0a88d0b289864dbaa650/src/world_system.cpp#L653-L673)
    - [Creating Main Menu Buttons](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/d0829d8920db37cf585c0a88d0b289864dbaa650/src/world_init.cpp#L393-L421)
    - [Main Menu Button Handling](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/d0829d8920db37cf585c0a88d0b289864dbaa650/src/world_system.cpp#L1444-L1512)

![image](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/assets/11448/c5c4a7c8-3da8-40cf-9fea-581a3fd10b84)

**[2] UI - Level Select**
- Integrated FreeType fonts to implement text rendering
  - [Rendering Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/aa8b63e1733b3f61a0e63bcb7a49ed7b8f5ef19f/src/render_system.cpp#L701-L726)
- Implemented button components
  - [Creating Level Select Screen](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/aa8b63e1733b3f61a0e63bcb7a49ed7b8f5ef19f/src/world_system.cpp#L619-L651)
  - [Creating Level Select Buttons](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/aa8b63e1733b3f61a0e63bcb7a49ed7b8f5ef19f/src/world_init.cpp#L354-L391)
  - [Level Button Handling](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/d455265faea5385b081f230c2e385f4590b3a603/src/world_system.cpp#L1391-L1439)

![level_select_image](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/77eef2a82989d4fc4ea1376849408cf9c98ba2c1/docs/level_select.png)

**[3] Sound System**
- Added sfx for clicking buttons in UI
- Added sfx when player impacts ground after jumping/falling

# Milestone 2:
## Required Elements:
**[1] Improved Game AI**
- Created a Finite State Machine
- AI tries to detect player in the IDLE state
- When AI detects player, and the player remains in range, it shifts to the MOVING_IN_RANGE state and starts moving towards player
- From the MOVING_IN_RANGE state, if the player goes out of range, it will shift to the MOVING_OUT_OF_RANGE state and move towards the last detected position
- Once AI has finished moving, and it no longer detects the player, it will shift to the IDLE state
- ![FSM Diagram](docs/FSM.png)
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/9872a80332e355b258b5d8fe68f4f83a0e03b787/src/ai_system.cpp#L9-L91)

**[2] Sprite Animation**
- The player character has 8 different animated sprites that are animated by giving offsets to a sprite sheet.
- The selected animation is related to the current state of the player (idle, walking, jumping, falling)
- There are two different versions of the animation, one for the past world, one for the future world
- [Code 1](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/shaders/textured.fs.glsl#L25C1-L28C2)
- [Code 2](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/render_system.cpp#L255C3-L268C19)
- [Code 3](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/world_system.cpp#L192C2-L252C3)
- [Code 4](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/world_system.cpp#L295C1-L347C3)

**[3] Assets**

Since the last milestone, we have added the following assets:
- 8 animated sprites of the player, which will likely be the final version
  - [Declared Here](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/render_system.hpp#L34C1-L41C53)
  - [Loaded Here](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/render_system_init.cpp#L68C2-L93C18)
- Textured sprite for the moving platforms
  - [Declared Here](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/render_system.hpp#L42C1-L42C49)
  - [Loaded Here](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/render_system_init.cpp#L68C2-L93C18)
- Pre-rendered backgrounds for levels 0-6, which are different for the two different time periods
  - found in data/textures/Backgrounds
  - [Declared Here](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/render_system.hpp#L52C2-L67C4)
  - [Loaded Here](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/render_system_init.cpp#L95C1-L117C18)

**[4] Mesh-based Collision Detection & Resolution**
- ![Mesh-based Collision](docs/mesh_collision.png)
- [Detection Code] https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/92a272c007ed7e4f401a6370ccc73da17a39c628/src/physics_system.cpp#L32-L134
    - Used to check if line segments intersect: https://www.geeksforgeeks.org/check-if-two-given-line-segments-intersect/ 
    - Resource used: https://cseweb.ucsd.edu/classes/wi17/cse169-a/slides/CSE169_12.pdf
- [Resolution Code] https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/92a272c007ed7e4f401a6370ccc73da17a39c628/src/world_system.cpp#L566-L778

**[5] Gameplay tutorial**
- Created tutorial text on maps 0 and 1 to teach basic controls
- As the early maps are already designed to teach the player the basics, there is no specific tutorial area
- Plan to remove the text upon action completion in future milestones
- https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/6930e18b4a0f4e52e8943440b3cdffd705f92d53/src/world_system.cpp#L846-L869

**[6] FPS Counter**
- FPS counter is currently displayed at the top of the window.
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/27b0b58a8200841cfac3f311440ae6251929ba8b/src/world_system.cpp#L152C1-L153C145)

**[7 - 9] Playability & Stability**
- It takes over two minutes for the level designer to complete every map, so a first-time player should easily exceed two minutes of non-repetitive gameplay.

**[10] Updated Test Plan**
- found in: team-02/docs/test-plan.docx
  
**[11] Updated bug list**
  - found in: team-02/docs/bug-report.xlsx
    
**[12] Demo Video**
- Uploaded in Canvas
- Also available [here](https://drive.google.com/file/d/1zZMqR3mt5JFS9cRLmTLI_rON-oD8bNbp/view?usp=sharing)

## Creative Elements:
Basic Features:

**1. Input Buffer**
- Actions such as jumping and shifting are stored within an input buffer for a few frames. The action will then happen even if the player let go already. 
- Added input buffering so that we can design challenge levels with very precise jumping
- In some levels, the player will need to shift and jump multiple times in quick succession, so we added input buffering to make the game more forgiving
- [Code 1](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/9872a80332e355b258b5d8fe68f4f83a0e03b787/src/world_system.cpp#L870-L905)
- [Code 2](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/9872a80332e355b258b5d8fe68f4f83a0e03b787/src/world_system.cpp#L988-L1047)

**2. Sound System**
- Distinct sfx has been added for these player actions:
    - Walking
    - Jumping
    - Shifting to the past
    - Shifting to the future
    - Shifting and getting stuck
    - Moving between levels
- These are in addition to the looping background music (pre-existing)
- Music/sfx is managed by the SoundSystem
    - [SoundSystem](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/3eb11b67ff46854f8c9e9e525c7f004fe504c538/src/sound_system.cpp#L1-L137)

## Do Not Grade: ##
We have implemented a basic particle system so far, but we do not wish to have it graded yet for this milestone.
We have implemented an in engine map editing tool that we do not wish to have graded for this milestone (if it could be graded at all).
We have implemented a dithering effect that will appear on the screen if the player shifts inside a solid block.

# Milestone 1:
## Required Elements:
**[1] Textured geometry**
- Player character is rendered as a textured geometry
- Texture is read and loaded in [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/2ee8be3b8a98b65902322eb60e8245c2147880e7/src/render_system_init.cpp#L66-L92)
- Texture is binded to the shaders in [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/2ee8be3b8a98b65902322eb60e8245c2147880e7/src/render_system.cpp#L167-L170)
- Rendered using the shaders `textured.fs.glsl` and `textured.vs.glsl`

**[2] Basic 2D transformations**
- The player character entity can move around (translation)
- The tile entities can be placed at set location (translation)
- The player character and tile sizes are based on specified size (scale)
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/2ee8be3b8a98b65902322eb60e8245c2147880e7/src/render_system.cpp#L104-L107)

**[3] Key-frame/state interpolation**
- Two Linear interpolation function defined to take in two values, and lerp between them.
-  - [Code][(https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/006305ad3f1491a76ed593cee9a2e08429a540bc/src/common.cpp#L60-L70)
- Linear interpolation functions are used to lerp between the vignette zoom in location and the vignette zoom in size when you complete a level.
- - [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/006305ad3f1491a76ed593cee9a2e08429a540bc/src/world_system.cpp#L854-L893)

**[4] Keyboard/mouse control**
- Move left using the A key or the left arrow key
- Move right using the D key or the right arrow key
- Jump using the W key, the up arrow key, or SPACE
- Switch worlds using Left-Shift
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/28edb8f70d6f0167e448384486ef4d1b36796b7d/src/world_system.cpp#L337-L439)

**[5] Random/coded action**
- Tiles can move back and forth between two grid points using linear interpolation
- Moving platform added to `MAP0-LEVEL-04`
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/fe93f4d5e2c1519d44e3f6f404f7c60f183f69d6/src/world_system.cpp#L900-L920)

**[6] Well-defined game-space boundaries**
- Player won't walk off the screen or fall through the level
- [Code](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/ba5c9fe2c292d079fcebb1cdb0c4d7085b93d3b4/src/physics_system.cpp#L89-L107)

**[7] Simple collision detection & resolution (e.g. between square sprites)**
- Player stays on ground and platforms
- Player stops moving when colliding with obstacles
- [Detection Code] https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/f2b0a3c1f1e51c047faf5b53457c137ce0bf6979/src/physics_system.cpp#L16-L30
- [Resolution Code] https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/f2b0a3c1f1e51c047faf5b53457c137ce0bf6979/src/world_system.cpp#L981-L1178

**[8] Stable frame rate and minimal game lag.**
- Tests were conducted on different system settings on RenderDoc.
- 144 fps on max local system settings (using gpu, allowing full clock speed of cpu) (capped by vsync) with no drops in frame rate
- 30 fps on minimum local system settings (no gpu, battery eco–mode) with no drops in frame rate

**[9]	No crashes, glitches, or unpredictable behaviour.**
- a part of our bug reporting and fixing efforts, for more details check: team-02/docs/bug-report.xlsx

**[10]	Test plan - a list of player or game actions and their excepted outcomes.**
- found in: team-02/docs/test-plan.docx

**[11] Bug list (preliminary) - Google Sheets or Microsoft Excel spreadsheet.**
- found in: team-02/docs/bug-report.xlsx

**[12] Demonstration video (3 min. max) showcasing assignment required and creative features.**
- [M1 Video](https://drive.google.com/file/d/11xOW_-_5MlbAEh3hipIntRENSIUzDsAD/view?usp=sharing)


## Creative Elements:
Basic Features:

**1. Basic physics**
- Added a system that applies gravity to all entities that have a Gravity component.
- Implementation is found in [`physics_system.cpp`](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/16abbb3f5b09ec47983b8370d52eaa818df66528/src/physics_system.cpp#L30-L40)
  
**2. Simple Rendering Effects**
- Added a [chromatic abberation effect](https://en.wikipedia.org/wiki/Chromatic_aberration) for whenever a player shifts between the past world and the future world.
- Implementation is found in the new `WorldShift` function in the [vignette.fs.glsl](https://github.students.cs.ubc.ca/CPSC427-2024W-T2/team-02/blob/2ee8be3b8a98b65902322eb60e8245c2147880e7/shaders/vignette.fs.glsl#L26-L34)

## Do Not Grade: ##
We have implemented a basic particle system so far, but we do not wish to have it graded yet for this milestone.
We have also created an input buffer so that player inputs a few frames before the input is valid are still considered (pressing jump a few frames before being on the ground will make the player jump the first frame they are on the ground). We have not checked if this can serve as a bonus feature yet, so we do not wish for this feature to be graded for this milestone.
