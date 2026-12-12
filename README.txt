1. Your Name / email

2. Guild Name / Guild Members
    Frameraiders / May Koch, Jake Staples, Kale Carlson, Erin Harl

3. Assignment Number / Project Title
    FP - The Mythril Set

4. A brief, high level description of what the program is / does
    A haunted courtyard with bushes and ghosts! Control the hero to reach the safe zone (circle on the ground) while advoiding the haunted creatures hunting you down in the maze!

5. A usage section, explaining how to run the program, which keys perform which actions, etc.
    W/A/S/D                 - Controls movement of the hero
    F                       - Enable/disable first person viewport
    Arrow Keys              - Controls camera direction and turns the hero
    Spacebar                - Zooms in
    Shift-Spacebar          - Zooms out
    Click-and-Drag          - Alternative camera direction controls
    Shift-Click-and-Drag    - Alternative camera zoom controls

6. Instructions on compiling your code
    Make sure to edit CMakeLists.txt and change the working directory to the parent directory
    Open the source directory in CLion and compile/run within the application.

7. Notes about bugs, implementation details, etc. if necessary
    The frog enemies sometimes spawn inside the hedge.
    Some very minor camera bugs under specific circumstances, generally works well.

8. A description of the file format that your program reads as input
    For map information, we retrieve data from a text file where the first two numbers on the first line are the dimensions of the map,
    and remaining lines are map information based on the dimensions. Textures are PNG or JPEG image files retrieved as such.

9. A rough distribution of responsibilities / contributions of each student
    May - Added ghost enemies, set up player with collision system and constant spotlight on character, edited map
    Kale - Added frog enemies, made phong shader
    Jake - Added skull enemies with geometric shader particles, made first person camera with viewport, edited map
    Erin - Added star enemies, made the flashlight function on figure eight ish bezier curve
    
10. How long did this assignment take you?
    This final project took roughly two weeks to complete.

11. How much did the lab help you for this assignment? 1-10 (1 - did not help at all, 10 - this was exactly the same as the lab)
    The labs were very helpful for this lab when it came to Bezier curves, collision, etc.; 10/10.

12. How fun was this assignment? 1-10 (1 - discontinue this assignment, 10 - I wish I had more time to make it even better)
    We all generally enjoyed working on this final; 8/10.