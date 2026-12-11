#ifndef A3_ENGINE_H
#define A3_ENGINE_H

#include <CSCI441/Camera.hpp>
#include <CSCI441/OpenGLEngine.hpp>
#include <CSCI441/ShaderProgram.hpp>

#include <vector>

#include "Hero.h"
#include "Ghost.h"
#include "EnemyFrog.h"
#include "Skull.h"
#include "Star.h"

class A4Engine final : public CSCI441::OpenGLEngine {
public:
    A4Engine();
    ~A4Engine() override;

    void run() override;

    //*************************************************************************************
    // Internal Event Handlers

    /// \brief handle any key events inside the engine
    /// \param KEY key as represented by GLFW_KEY_ macros
    /// \param ACTION key event action as represented by GLFW_ macros
    void handleKeyEvent(GLint KEY, GLint ACTION);

    /// \brief handle any mouse button events inside the engine
    /// \param button mouse button as represented by GLFW_MOUSE_BUTTON_ macros
    /// \param action mouse event as represented by GLFW_ macros
    void handleMouseButtonEvent(GLint button, GLint action);

    /// \brief handle any cursor movement events inside the engine
    /// \param currMousePosition the current cursor position
    void handleCursorPositionEvent(glm::vec2 currMousePosition);

protected:
    //***************************************************************************
    // Engine Setup
    void mSetupGLFW() override;
    void mSetupOpenGL() override;
    void mSetupShaders() override;
    void mSetupTextures() override;
    void mSetupBuffers() override;
    void mSetupScene() override;
    void mSetupFonts() override;
    void mSetupMap();

    //***************************************************************************
    // Engine Cleanup
    void mCleanupScene() override;
    void mCleanupBuffers() override;
    void mCleanupShaders() override;
    void mCleanupTextures() override;
    void mCleanupFonts() override;

private:
    //*************************************************************************************
    // Rendering / Drawing Functions
    /// \brief draws everything to the scene from a particular point of view
    /// \param viewMtx the current view matrix for our camera
    /// \param projMtx the current projection matrix for our camera
    void _renderScene(const glm::mat4& viewMtx, const glm::mat4& projMtx);
    /// \brief handles moving our FreeCam as determined by keyboard input
    void _updateScene();

    /// \brief checks collision with the blocks in the environment
    void _checkHeroEnvironmentCollision();
    /// \brief checks collision between ghosts
    void _checkGhostGhostCollision();
    /// \brief checks collision with ghosts and the hero
    void _checkGhostHeroCollision();
    /// \brief checks collision with enemies
    void _checkEnemyHeroCollision();
    /// \brief true if circle overlaps a wall
    bool _checkEnemyWallCollision(glm::vec2 circleCenter, float radius) const;
    /// \brief checks collision with enemies and the hero
    void _checkEnemiesCollision();

    /// \brief make the hero fall
    void _fall();

    /// \brief set the lighting parameters to the shader
    void _setLightingParameters() const;

    /// \brief precomputes the matrix uniforms CPU-side and then sends them
    /// to the GPU to be used in the shader for each vertex.  It is more efficient
    /// to calculate these once and then use the resultant product in the shader.
    /// \param modelMtx model transformation matrix
    /// \param viewMtx camera view matrix
    /// \param projMtx camera projection matrix
    void _computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

    /// \brief precomputes the matrix uniforms CPU-side and then sends them
    /// to the GPU to be used in the shader for each vertex.  It is more efficient
    /// to calculate these once and then use the resultant product in the shader.
    /// \param modelMtx model transformation matrix
    /// \param viewMtx camera view matrix
    /// \param projMtx camera projection matrix
    void _computeAndSendTextureMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

    /// \brief sends necessary information for specular lighting calculations
    /// \param cameraPos position of the camera
    /// \param highlightCol highlight color (just leave it as white)
    /// \param highlightInt highlight intensity (can be tweaked for sharper or softer highlights)
    void _sendLightingUniforms(const glm::vec3& cameraPos, const glm::vec3& highlightCol, const GLfloat& highlightInt) const;

    /// \brief gets the map coordinates of the hero
    glm::vec2 _getHeroGridCoords();

    /// \brief draws point light and sends lighting info
    /// \param pointLightPos position of the point light
    void _placePointLight(const glm::vec3& pointLightPos, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

    /// \brief draws spot light and sends lighting info
    /// \param spotLightPos position of the spot light
    /// \param spotLightDirection direction of the spot light
    void _placeSpotLight(const glm::vec3& spotLightPos, const glm::vec3& spotLightDirection, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

    /// \brief draws FPS information to screen
    /// \param fps frames per second of last frame
    /// \param fpsAvg frames per second average over last 10 frames
    void _renderTextOverlay(GLdouble fps, GLdouble fpsAvg) const;

    /// \brief evaluates a 2D cubic Bezier curve
    static glm::vec2 _evalCubicBezier(const glm::vec2& p0, const glm::vec2& p1,
                                      const glm::vec2& p2, const glm::vec2& p3, GLfloat t);
    /// \brief figure-eight flashlight sway path, t in [0,1)
    static glm::vec2 _evalFlashlightSwayCurve(GLfloat t);
    void _updateFlashlightSway(bool heroIsMoving);

    void _updatePyramidIdleTimer();
    void _renderEasterEggText() const;

    void _createStarBuffers();
    /// \brief spawns stars on reachable open cells
    void _spawnStars();
    void _updateStars();
    void _moveStarWithWallSliding(Star* pStar, const glm::vec3& step) const;
    /// \brief pushes star out unless into a wall
    void _pushStarAwayFrom(Star* pStar, glm::vec2 otherXZ, GLfloat minDistance, GLfloat share) const;
    void _drawStarBodies(const glm::mat4& viewMtx, const glm::mat4& projMtx) const;
    void _drawStarGlow(const glm::mat4& viewMtx, const glm::mat4& projMtx);

    glm::ivec2 _worldToCell(const glm::vec3& worldPos) const;
    glm::vec3 _cellCenter(GLint i, GLint j) const;
    /// \brief in bounds and not a bush
    bool _isOpenCell(GLint i, GLint j) const;
    /// \brief BFS step counts, -1 if unreachable
    void _computeMazeDistances(glm::ivec2 fromCell, std::vector<std::vector<GLint>>& distances) const;

    //***************************************************************************
    // Engine State Information

    /// \brief tracks the number of different keys that can be present as determined by GLFW
    static constexpr GLuint NUM_KEYS = GLFW_KEY_LAST;
    /// \brief boolean array tracking each key state.  if true, then the key is in a pressed or held
    /// down state.  if false, then the key is in a released state and not being interacted with
    GLboolean _keys[NUM_KEYS] = {0};

    /// \brief last location of the mouse in window coordinates
    glm::vec2 _mousePosition;
    /// \brief current state of the left mouse button
    GLint _leftMouseButtonState;

    /// \brief value off-screen to represent mouse has not begun interacting with window yet
    static constexpr GLfloat MOUSE_UNINITIALIZED = -99999.0f;

    //***************************************************************************
    // VAO & Object Information

    /// \brief map grid rows
    uint16_t _rows;
    /// \brief map grid columns
    uint16_t _columns;
    /// \brief map grid
    std::vector<std::vector<uint16_t>> _map;

    /// \brief determines in the first person view is rendered
    bool _firstPersonMode;
    /// \brief dumb idiotic variable for lazy button holding avoidance
    bool _fKeyPressed;
    /// \brief the arcball camera in our world
    CSCI441::Camera* _pArcballCam;
    /// \brief the first person camera in our world
    CSCI441::Camera* _pFirstPersonCam;

    /// \brief pair of values to store the speed the camera can move/rotate.
    /// \note x = zoom delta, y = rotational delta
    glm::vec2 _arcCameraSpeed;

    /// \brief our hero model
    Hero* _pHero;

    std::vector<Ghost*> _pGhostList;
    std::vector<EnemyFrog*> _pFrogList;
    std::vector<Skull*> _pSkullList;
    std::vector<Star*> _pStarList;

    /// \brief position of the goal
    glm::vec3 _goalPosition;

    /// \brief contains the positions of our heroes
    glm::vec3 _heroPosition;
    /// \brief
    GLfloat _heroSpeed;
    GLfloat _heroBaseHeight;
    glm::vec3 _heroSurfaceNormal;
    /// \brief if the hero is falling
    bool _heroFalling;
    /// \brief if the hero is dead
    bool _heroDead;
    /// \brief if the hero won the game
    bool _won;

    GLfloat _flashlightPhase;
    /// \brief 0 = still, 1 = full sway
    GLfloat _flashlightSwayAmount;
    glm::vec2 _flashlightOffset;
    static constexpr GLfloat FLASHLIGHT_PHASE_STEP = 0.02f;
    static constexpr GLfloat FLASHLIGHT_SIDE_SWAY = 0.08f;
    static constexpr GLfloat FLASHLIGHT_VERTICAL_SWAY = 0.05f;
    static constexpr GLfloat FLASHLIGHT_POSITION_SWAY = 0.3f;

    GLdouble _lastUpdateTime;
    GLdouble _pyramidIdleSeconds;
    /// \brief -1 until the message appears
    GLdouble _easterEggShownAt;
    bool _easterEggTriggered;
    static constexpr GLdouble EASTER_EGG_WAIT_SECONDS = 120.0;
    static constexpr GLdouble EASTER_EGG_DISPLAY_SECONDS = 4.0;

    static constexpr GLuint NUM_STARS = 2;
    static constexpr GLfloat STAR_MIN_SPAWN_DISTANCE = 60.0f;
    /// \brief maze distances from the hero's cell
    std::vector<std::vector<GLint>> _starPathDistances;
    glm::ivec2 _starPathFromCell;

    /// \brief the size of the world (controls the ground size and locations of buildings)
    static constexpr GLfloat WORLD_SIZE = 150.0f;
    static constexpr GLfloat PYRAMID_CENTER_X = 0.0f;
    static constexpr GLfloat PYRAMID_CENTER_Z = 0.0f;
    static constexpr GLfloat PYRAMID_HALF_BASE = 30.0f;
    static constexpr GLfloat PYRAMID_HEIGHT = 6.0f;
    /// \brief VAO for our ground
    GLuint _groundVAO;
    /// \brief the number of points that make up our ground object
    GLsizei _numGroundPoints;
    GLuint _pyramidVAO;
    GLsizei _numPyramidPoints;

    /// \brief creates the ground VAO
    void _createGroundBuffers();
    /// \brief creates the pyramid VAO
    void _createPyramidBuffers();

    /// \brief smart container to store information specific to each tree we wish to draw
    struct TreeData {
        /// \brief transformations to position and size the tree
        glm::mat4 modelMatrix;
        /// \brief color to draw the trunk
        glm::vec3 trunkColor;
        /// \brief the height of the tree
        GLfloat height;
        /// \brief the color of the leaves
        glm::vec3 leafColor;
    };
    /// \desc information list of all the buildings to draw
    std::vector<TreeData> _trees;
    struct BushData {
        glm::mat4 modelMatrix;
        glm::vec3 color;
    };
    std::vector<BushData> _bushes;
    struct BlockData
    {
        glm::mat4 modelMatrix;
    };
    std::vector<BlockData> _blocks;

    /// \brief generates building information to make up our scene
    void _generateEnvironment();
    GLfloat _getGroundHeight(GLfloat x, GLfloat z) const;
    glm::vec3 _getGroundNormal(GLfloat x, GLfloat z) const;
    static glm::mat4 _getSlopeTiltMtx(const glm::vec3& surfaceNormal);

    //***************************************************************************
    // Shader Information & Helper Functions

    /// \brief shader program that performs lighting
    CSCI441::ShaderProgram* _lightingShaderProgram;   // the wrapper for our shader program
    /// \brief stores the locations of all of our shader uniforms
    struct LightingShaderUniformLocations {
        /// \brief precomputed MVP matrix location
        GLint mvpMatrix;
        /// \brief the model matrix, used to find world coordinates
        GLint modelMtx;
        /// \brief material diffuse color location
        GLint materialColor;
        /// \brief light direction
        GLint lightDirection;
        /// \brief light color
        GLint lightColor;
        /// \brief normal matrix
        GLint normalMatrix;
        /// \brief position of the camera
        GLint cameraPosition;
        /// \brief highlight color (normally greyscale)
        GLint highlightColor;
        /// \brief tweak this for highlight sharpness
        GLint materialShininess;
        /// \brief the point light position
        GLint pointLightPosition;
        /// \brief the point light color
        GLint pointLightColor;
        /// \brief the spot light position
        GLint spotLightPosition;
        /// \brief the spot light color
        GLint spotLightColor;
        /// \brief the spot light direction
        GLint spotLightDirection;

    } _lightingShaderUniformLocations;
    /// \brief stores the locations of all of our shader attributes
    struct LightingShaderAttributeLocations {
        /// \brief vertex position location
        GLint vPos;
        /// \brief vNormal
        GLint vNormal;

    } _lightingShaderAttributeLocations;

    CSCI441::ShaderProgram* _billboardShaderProgram;
    struct BillboardShaderUniformLocations {
        GLint mvMatrix;
        GLint pMatrix;
        GLint image;
    } _billboardShaderUniformLocations;
    struct BillboardShaderAttributeLocations {
        GLint vPos;
    } _billboardShaderAttributeLocations;

    CSCI441::ShaderProgram* _starShaderProgram;
    struct StarShaderUniformLocations {
        GLint viewMtx;
        GLint projMtx;
        GLint glowColor;
    } _starShaderUniformLocations;
    struct StarShaderAttributeLocations {
        GLint vCenter;
        GLint vOffset;
        GLint vSize;
        GLint vAlpha;
    } _starShaderAttributeLocations;
    GLuint _starGlowVAO;
    GLuint _starGlowVBO;
    std::vector<StarParticleVertex> _starParticleScratch;
    GLuint _starMeshVAO;
    GLuint _starMeshVBO;
    GLsizei _numStarMeshPoints;

    //***************************************************************************
    // Texture Information

    /// \desc total number of textures in our scene
    static constexpr GLuint NUM_TEXTURES = 3;
    /// \desc used to index through our texture array to give named access
    enum TEXTURE_ID {
        /// \desc metal texture
        GRASS = 0,
        /// \desc sky texture
        SKY = 1,
        /// \desc flame particle texture
        FLAME = 2
    };
    /// \desc texture handles for our textures
    GLuint _texHandles[NUM_TEXTURES] = {0};

    /// \desc loads an image into CPU memory and registers it with the GPU
    /// \note sets the texture parameters and sends the data to the GPU
    /// \param FILENAME external image filename to load
    static GLuint _loadAndRegisterTexture(const char* FILENAME);

    /// \desc loads an image into CPU memory and registers it with the GPU, specifically for cube maps
    /// \note sets the texture parameters and sends the data to the GPU
    /// \param FILENAME external image filename to load
    /// \param CUBEFACE denotes which face of the cube to set
    static GLuint _loadAndRegisterCubeTexture(const char* FILENAME, const GLenum CUBEFACE);

    //***************************************************************************
    // Shader Program Information

    /// \desc shader program that performs texturing
    CSCI441::ShaderProgram* _textureShaderProgram;
    /// \desc stores the locations of all of our shader uniforms
    struct TextureShaderUniformLocations {
        /// \desc precomputed MVP matrix location
        GLint mvpMatrix;
        /// \desc tex map location
        GLint texMap;

    } _textureShaderUniformLocations;
    /// \desc stores the locations of all of our shader attributes
    struct TextureShaderAttributeLocations {
        /// \desc vertex position location
        GLint vPos;
        /// \desc vertex normal location
        /// \note not used in this lab
        GLint vNormal;
        /// \desc texture coordinate location
        GLint tCoord;

    } _textureShaderAttributeLocations;
};

//*************************************************************************************
// Callbacks
static void A3_keyboard_callback(GLFWwindow *window, int key, int scancode, int action, int mods );
static void A3_cursor_callback(GLFWwindow *window, double x, double y );
static void A3_mouse_button_callback(GLFWwindow *window, int button, int action, int mods );

#endif// A3_ENGINE_H