#include "A4Engine.h"

#include <iostream>
#include <CSCI441/FreeCam.hpp>
#include "ArcballCam.hpp"
#include <CSCI441/PerspectiveCamera.hpp>
#include <CSCI441/objects.hpp>

#include <algorithm>
#include <cstring>
#include <queue>
#include <random>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

//*************************************************************************************
// Helpers

namespace
{
    /// \brief Simple helper class to return a random number between 0.0f and 1.0f.
    class RandomGenerator
    {
    public:
        /// \brief generates a random value
        /// \returns random GLfloat within the inclusive range [0.0f, 1.0f]
        static GLfloat getRand() { return _dist(_rng); }

        // do not allow an object to be copied nor moved
        RandomGenerator(RandomGenerator&) = delete;
        RandomGenerator& operator=(RandomGenerator&) = delete;
        RandomGenerator(RandomGenerator&&) = delete;
        RandomGenerator& operator=(RandomGenerator&&) = delete;

    private:
        // do not allow an object to be externally created
        RandomGenerator()
        {
        };
        static std::mt19937 _rng;
        static std::uniform_real_distribution<GLfloat> _dist;
    };

    std::mt19937 RandomGenerator::_rng = std::mt19937(std::random_device{}());
    std::uniform_real_distribution<GLfloat> RandomGenerator::_dist = std::uniform_real_distribution<GLfloat>(
        0.0f, std::nextafter(1.0f, 2.0f));
}

//*************************************************************************************
// Public Interface

A4Engine::A4Engine()
    : CSCI441::OpenGLEngine(4, 1, 640, 480, "A3: 3D Character w/ Arcball Cam"),
      _mousePosition({MOUSE_UNINITIALIZED, MOUSE_UNINITIALIZED}),
      _leftMouseButtonState(GLFW_RELEASE),
      _firstPersonMode(true),
      _fKeyPressed(false),
      _pArcballCam(nullptr),
      _pFirstPersonCam(nullptr),
      _arcCameraSpeed({0.0f, 0.0f}),
      _pHero(nullptr),
      _heroPosition(glm::vec3(0.0f, 5.0f, 0.0f)),
      _goalPosition(glm::vec3(0.0f, 0.0f, 0.0f)),
      _heroSpeed(0.25f),
      _heroBaseHeight(5.0f),
      _heroSurfaceNormal(glm::vec3(0.0f, 1.0f, 0.0f)),
      _heroFalling(false),
      _heroDead(false),
      _won(false),
      _flashlightPhase(0.0f),
      _flashlightSwayAmount(0.0f),
      _flashlightOffset(glm::vec2(0.0f, 0.0f)),
      _groundVAO(0),
      _numGroundPoints(0),
      _pyramidVAO(0),
      _numPyramidPoints(0),
      _lightingShaderProgram(nullptr),
      _lightingShaderUniformLocations({-1, -1}),
      _lightingShaderAttributeLocations({-1}),
      _billboardShaderProgram(nullptr),
      _billboardShaderUniformLocations({-1, -1}),
      _billboardShaderAttributeLocations({-1}),
      _textureShaderProgram(nullptr),
      _textureShaderUniformLocations({-1}),
      _textureShaderAttributeLocations({-1, -1})
{
    for (auto& _key : _keys) _key = GL_FALSE;

    _lastUpdateTime = -1.0;
    _pyramidIdleSeconds = 0.0;
    _easterEggShownAt = -1.0;
    _easterEggTriggered = false;

    _starShaderProgram = nullptr;
    _starShaderUniformLocations = {-1, -1, -1};
    _starShaderAttributeLocations = {-1, -1, -1, -1};
    _starGlowVAO = 0;
    _starGlowVBO = 0;
    _starMeshVAO = 0;
    _starMeshVBO = 0;
    _numStarMeshPoints = 0;
    _starPathFromCell = glm::ivec2(-1, -1);
}

A4Engine::~A4Engine()
{
    delete _pArcballCam;
    delete _pFirstPersonCam;
    delete _lightingShaderProgram;
    delete _textureShaderProgram;
}

//*************************************************************************************
// Internal Event Handlers

void A4Engine::handleKeyEvent(const GLint KEY, const GLint ACTION)
{
    if (KEY != GLFW_KEY_UNKNOWN)
        _keys[KEY] = ((ACTION == GLFW_PRESS) || (ACTION == GLFW_REPEAT));

    if (ACTION == GLFW_PRESS)
    {
        switch (KEY)
        {
        // quit!
        case GLFW_KEY_Q:
        case GLFW_KEY_ESCAPE:
            setWindowShouldClose();
            break;

        case GLFW_KEY_R:
            mReloadShaders();
            _setLightingParameters();
            _pHero->setProgramUniformLocations(
                _lightingShaderProgram->getShaderProgramHandle(),
                _lightingShaderUniformLocations.mvpMatrix,
                _lightingShaderUniformLocations.modelMtx,
                _lightingShaderUniformLocations.normalMatrix,
                _lightingShaderUniformLocations.materialColor
            );
            for (Ghost* ghost : _pGhostList)
            {
                ghost->setProgramUniformLocations(
                _lightingShaderProgram->getShaderProgramHandle(),
                _lightingShaderUniformLocations.mvpMatrix,
                _lightingShaderUniformLocations.modelMtx,
                _lightingShaderUniformLocations.normalMatrix,
                _lightingShaderUniformLocations.materialColor
                );
            }
            for (EnemyFrog* enemyFrog : _pFrogList)
            {
                enemyFrog->setProgramUniformLocations(
                    _lightingShaderProgram->getShaderProgramHandle(),
                    _lightingShaderUniformLocations.mvpMatrix,
                     _lightingShaderUniformLocations.normalMatrix,
                     _lightingShaderUniformLocations.materialColor
                );
            }
            break;

        default: break; // suppress CLion warning
        }
    }
}

void A4Engine::handleMouseButtonEvent(const GLint button, const GLint action)
{
    // if the event is for the left mouse button
    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        // update the left mouse button's state
        _leftMouseButtonState = action;
    }
}

void A4Engine::handleCursorPositionEvent(const glm::vec2 currMousePosition)
{
    // if mouse hasn't moved in the window, prevent camera from flipping out
    if (_mousePosition.x == MOUSE_UNINITIALIZED)
    {
        _mousePosition = currMousePosition;
    }

    // if the left mouse button is being held down while the mouse is moving
    if (_leftMouseButtonState == GLFW_PRESS)
    {
        // control arcball zoom with shift click and drag
        if (_keys[GLFW_KEY_LEFT_SHIFT] || _keys[GLFW_KEY_RIGHT_SHIFT])
        {
            _pArcballCam->moveForward((currMousePosition.y - _mousePosition.y) * 0.25f);
        }
        else
        // arcball rotate with click and drag
        {
            _pArcballCam->rotate((currMousePosition.x - _mousePosition.x) * 0.005f, 0.f);
        }
    }

    // update the mouse position
    _mousePosition = currMousePosition;
}

//*************************************************************************************
// Engine Setup

void A4Engine::mSetupGLFW()
{
    CSCI441::OpenGLEngine::mSetupGLFW();

    // set our callbacks
    glfwSetKeyCallback(mpWindow, A3_keyboard_callback);
    glfwSetMouseButtonCallback(mpWindow, A3_mouse_button_callback);
    glfwSetCursorPosCallback(mpWindow, A3_cursor_callback);
}

void A4Engine::mSetupOpenGL()
{
    glEnable(GL_DEPTH_TEST); // enable depth testing
    glDepthFunc(GL_LESS); // use less than depth test

    glEnable(GL_BLEND); // enable blending
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // use one minus blending equation

    glClearColor(0.4f, 0.4f, 0.4f, 1.0f); // clear the frame buffer to gray

    CSCI441::OpenGLUtils::checkOpenGLErrors("mSetupOpenGL() done");
}

void A4Engine::mSetupShaders()
{
    // lighting shader
    _lightingShaderProgram = new CSCI441::ShaderProgram("shaders/A3.v.glsl", "shaders/A3.f.glsl");
    _lightingShaderUniformLocations.mvpMatrix = _lightingShaderProgram->getUniformLocation("mvpMatrix");
    _lightingShaderUniformLocations.modelMtx = _lightingShaderProgram->getUniformLocation("modelMtx");
    _lightingShaderUniformLocations.materialColor = _lightingShaderProgram->getUniformLocation("materialColor");
    _lightingShaderAttributeLocations.vPos = _lightingShaderProgram->getAttributeLocation("vPos");
    _lightingShaderUniformLocations.lightColor = _lightingShaderProgram->getUniformLocation("lightColor");
    _lightingShaderUniformLocations.lightDirection = _lightingShaderProgram->getUniformLocation("lightDirection");
    _lightingShaderUniformLocations.normalMatrix = _lightingShaderProgram->getUniformLocation("normalMatrix");
    _lightingShaderAttributeLocations.vNormal = _lightingShaderProgram->getAttributeLocation("vNormal");
    _lightingShaderUniformLocations.cameraPosition = _lightingShaderProgram->getUniformLocation("cameraPosition");
    _lightingShaderUniformLocations.highlightColor = _lightingShaderProgram->getUniformLocation("highlightColor");
    _lightingShaderUniformLocations.materialShininess = _lightingShaderProgram->getUniformLocation("materialShininess");
    _lightingShaderUniformLocations.pointLightPosition = _lightingShaderProgram->getUniformLocation(
        "pointLightPosition");
    _lightingShaderUniformLocations.pointLightColor = _lightingShaderProgram->getUniformLocation("pointLightColor");
    _lightingShaderUniformLocations.spotLightPosition = _lightingShaderProgram->getUniformLocation("spotLightPosition");
    _lightingShaderUniformLocations.spotLightColor = _lightingShaderProgram->getUniformLocation("spotLightColor");
    _lightingShaderUniformLocations.spotLightDirection = _lightingShaderProgram->getUniformLocation(
        "spotLightDirection");

    // particle shader
    _billboardShaderProgram = new CSCI441::ShaderProgram("shaders/particle.v.glsl", "shaders/particle.g.glsl", "shaders/particle.f.glsl");
    _billboardShaderUniformLocations.mvMatrix = _billboardShaderProgram->getUniformLocation("mvMatrix");
    _billboardShaderUniformLocations.pMatrix = _billboardShaderProgram->getUniformLocation("pMatrix");
    _billboardShaderUniformLocations.image = _billboardShaderProgram->getUniformLocation("image");
    _billboardShaderAttributeLocations.vPos = _billboardShaderProgram->getAttributeLocation("vPos");
    _billboardShaderProgram->setProgramUniform(_billboardShaderUniformLocations.image, 0);

    // star glow shader
    _starShaderProgram = new CSCI441::ShaderProgram("shaders/star.v.glsl", "shaders/star.g.glsl", "shaders/star.f.glsl");
    _starShaderUniformLocations.viewMtx = _starShaderProgram->getUniformLocation("viewMtx");
    _starShaderUniformLocations.projMtx = _starShaderProgram->getUniformLocation("projMtx");
    _starShaderUniformLocations.glowColor = _starShaderProgram->getUniformLocation("glowColor");
    _starShaderAttributeLocations.vCenter = _starShaderProgram->getAttributeLocation("vCenter");
    _starShaderAttributeLocations.vOffset = _starShaderProgram->getAttributeLocation("vOffset");
    _starShaderAttributeLocations.vSize = _starShaderProgram->getAttributeLocation("vSize");
    _starShaderAttributeLocations.vAlpha = _starShaderProgram->getAttributeLocation("vAlpha");
    _starShaderProgram->setProgramUniform(_starShaderUniformLocations.glowColor, glm::vec3(0.85f, 0.06f, 0.04f));

    // texture shader
    _textureShaderProgram = new CSCI441::ShaderProgram("shaders/texture.v.glsl", "shaders/texture.f.glsl");
    _textureShaderUniformLocations.mvpMatrix = _textureShaderProgram->getUniformLocation("mvpMatrix");
    _textureShaderUniformLocations.texMap = _textureShaderProgram->getUniformLocation("texMap");
    _textureShaderAttributeLocations.vPos = _textureShaderProgram->getAttributeLocation("vPos");
    _textureShaderAttributeLocations.tCoord = _textureShaderProgram->getAttributeLocation("tCoordAttr");
    _textureShaderProgram->setProgramUniform("texMap", 0);

    CSCI441::OpenGLUtils::checkOpenGLErrors("mSetupShaders() done");
}

void A4Engine::mSetupTextures()
{
    glGenTextures(1, &_texHandles[TEXTURE_ID::SKY]);
    glBindTexture(GL_TEXTURE_CUBE_MAP, _texHandles[TEXTURE_ID::SKY]);
    _loadAndRegisterCubeTexture("assets/textures/px.png", GL_TEXTURE_CUBE_MAP_POSITIVE_X);
    _loadAndRegisterCubeTexture("assets/textures/nx.png", GL_TEXTURE_CUBE_MAP_NEGATIVE_X);
    _loadAndRegisterCubeTexture("assets/textures/py.png", GL_TEXTURE_CUBE_MAP_POSITIVE_Y);
    _loadAndRegisterCubeTexture("assets/textures/ny.png", GL_TEXTURE_CUBE_MAP_NEGATIVE_Y);
    _loadAndRegisterCubeTexture("assets/textures/pz.png", GL_TEXTURE_CUBE_MAP_POSITIVE_Z);
    _loadAndRegisterCubeTexture("assets/textures/nz.png", GL_TEXTURE_CUBE_MAP_NEGATIVE_Z);

    glGenTextures(1, &_texHandles[TEXTURE_ID::GRASS]);
    glBindTexture(GL_TEXTURE_CUBE_MAP, _texHandles[TEXTURE_ID::GRASS]);
    _loadAndRegisterCubeTexture("assets/textures/leaves.jpg", GL_TEXTURE_CUBE_MAP_POSITIVE_X);
    _loadAndRegisterCubeTexture("assets/textures/leaves.jpg", GL_TEXTURE_CUBE_MAP_NEGATIVE_X);
    _loadAndRegisterCubeTexture("assets/textures/leaves.jpg", GL_TEXTURE_CUBE_MAP_POSITIVE_Y);
    _loadAndRegisterCubeTexture("assets/textures/leaves.jpg", GL_TEXTURE_CUBE_MAP_NEGATIVE_Y);
    _loadAndRegisterCubeTexture("assets/textures/leaves.jpg", GL_TEXTURE_CUBE_MAP_POSITIVE_Z);
    _loadAndRegisterCubeTexture("assets/textures/leaves.jpg", GL_TEXTURE_CUBE_MAP_NEGATIVE_Z);

    _texHandles[TEXTURE_ID::FLAME] = _loadAndRegisterTexture("assets/textures/flame.png");

    CSCI441::OpenGLUtils::checkOpenGLErrors("mSetupTextures() done");
}

GLuint A4Engine::_loadAndRegisterTexture(const char* FILENAME)
{
    // our handle to the GPU
    GLuint textureHandle = 0;

    // enable setting to prevent image from being upside down
    stbi_set_flip_vertically_on_load(true);

    // will hold image parameters after load
    GLint imageWidth, imageHeight, imageChannels;
    // load image from file
    GLubyte* data = stbi_load(FILENAME, &imageWidth, &imageHeight, &imageChannels, 0);

    // if data was read from file
    if (data)
    {
        const GLint STORAGE_TYPE = (imageChannels == 4 ? GL_RGBA : GL_RGB);

        glGenTextures(1, &textureHandle);

        glBindTexture(GL_TEXTURE_2D, textureHandle);

        // set texture parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        glTexImage2D(GL_TEXTURE_2D, 0, STORAGE_TYPE, imageWidth, imageHeight, 0, STORAGE_TYPE, GL_UNSIGNED_BYTE, data);

        CSCI441::LogUtils::log("[INFO]: %s texture map read in with handle %d\n", FILENAME, textureHandle);

        // release image memory from CPU - it now lives on the GPU
        stbi_image_free(data);
    }
    else
    {
        // load failed
        CSCI441::LogUtils::logError("[ERROR]: Could not load texture map \"%s\"\n", FILENAME);
    }

    // return generated texture handle
    return textureHandle;
}

GLuint A4Engine::_loadAndRegisterCubeTexture(const char* FILENAME, const GLenum CUBEFACE)
{

    // our handle to the GPU
    GLuint textureHandle = 0;

    stbi_set_flip_vertically_on_load(false);

    GLint imageWidth, imageHeight, imageChannels;
    GLubyte* data = stbi_load(FILENAME, &imageWidth, &imageHeight, &imageChannels, 0);

    if (data)
    {
        const GLint STORAGE_TYPE = (imageChannels == 4 ? GL_RGBA : GL_RGB);

        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

        glTexImage2D(CUBEFACE, 0, STORAGE_TYPE, imageWidth, imageHeight, 0, STORAGE_TYPE, GL_UNSIGNED_BYTE, data);

        GLint boundHandle = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &boundHandle);
        textureHandle = static_cast<GLuint>(boundHandle);

        CSCI441::LogUtils::log("[INFO]: %s cube map face read in with handle %d\n", FILENAME, textureHandle);

        stbi_image_free(data);
    }
    else
    {
        CSCI441::LogUtils::logError("[ERROR]: Could not load cube map face \"%s\"\n", FILENAME);
    }

    stbi_set_flip_vertically_on_load(true);

    // return generated texture handle
    return textureHandle;
}


void A4Engine::mSetupBuffers()
{
    _pHero = new Hero(_lightingShaderProgram->getShaderProgramHandle(),
                      _lightingShaderUniformLocations.mvpMatrix,
                      _lightingShaderUniformLocations.modelMtx,
                      _lightingShaderUniformLocations.normalMatrix,
                      _lightingShaderUniformLocations.materialColor);

    for (int i = 0; i < 5; i++)
    {
        Ghost* pGhost = new Ghost(_lightingShaderProgram->getShaderProgramHandle(),
                      _lightingShaderUniformLocations.mvpMatrix,
                      _lightingShaderUniformLocations.modelMtx,
                      _lightingShaderUniformLocations.normalMatrix,
                      _lightingShaderUniformLocations.materialColor);
        while (abs(pGhost->ghostPosition.x)<WORLD_SIZE/2.0f)
        {
            pGhost->ghostPosition.x = RandomGenerator::getRand() * WORLD_SIZE * 2.0f - WORLD_SIZE;
        }
        while (abs(pGhost->ghostPosition.z)<WORLD_SIZE/2.0f)
        {
            pGhost->ghostPosition.z = RandomGenerator::getRand() * WORLD_SIZE * 2.0f - WORLD_SIZE;
        }
        pGhost->setGhostForwardVector(glm::normalize(_heroPosition - pGhost->ghostPosition));
        _pGhostList.push_back(pGhost);
    }

    for (int i = 0; i < 14; i++)
    {
        EnemyFrog* pFrog = new EnemyFrog(_lightingShaderProgram->getShaderProgramHandle(),
                      _lightingShaderUniformLocations.mvpMatrix,
                      _lightingShaderUniformLocations.normalMatrix,
                      _lightingShaderUniformLocations.materialColor);
        while (abs(pFrog->_position.x)<WORLD_SIZE/2.0f)
        {
            pFrog->_position.x = RandomGenerator::getRand() * WORLD_SIZE * 2.0f - WORLD_SIZE;
        }
        while (abs(pFrog->_position.z)<WORLD_SIZE/2.0f)
        {
            pFrog->_position.z = RandomGenerator::getRand() * WORLD_SIZE * 2.0f - WORLD_SIZE;
        }
        _pFrogList.push_back(pFrog);
    }

    _pSkullList.push_back(new Skull(_lightingShaderProgram->getShaderProgramHandle(),
                                    _lightingShaderUniformLocations.mvpMatrix,
                                    _lightingShaderUniformLocations.normalMatrix,
                                    _lightingShaderUniformLocations.materialColor,
                                    _lightingShaderUniformLocations.cameraPosition,
                                    _lightingShaderUniformLocations.materialShininess,
                                    _lightingShaderUniformLocations.highlightColor,
                                    glm::vec3(60.f, 0.f, 0.f),
                                    glm::vec3(0.f, 0.f, 1.f)));


    _createGroundBuffers();

    _createPyramidBuffers();

    _createStarBuffers();

    // set the map up
    mSetupMap();

    _generateEnvironment();

    _spawnStars();

    // needed to connect our 3D Object Library to our shader
    CSCI441::setVertexAttributeLocations(_lightingShaderAttributeLocations.vPos,
                                         _lightingShaderAttributeLocations.vNormal,
                                         _textureShaderAttributeLocations.tCoord);

    CSCI441::OpenGLUtils::checkOpenGLErrors("mSetupBuffers() done");
}

void A4Engine::_createGroundBuffers()
{
    struct VertexNormal
    {
        glm::vec3 position;
        glm::vec3 normal;
    };

    constexpr VertexNormal groundQuad[4] = {
        {{-1.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}},
        {{1.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}},
        {{-1.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
        {{1.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}}
    };

    constexpr GLushort indices[4] = {0, 1, 2, 3};

    _numGroundPoints = 4;

    glGenVertexArrays(1, &_groundVAO);
    glBindVertexArray(_groundVAO);

    GLuint vbods[2]; // 0 - VBO, 1 - IBO
    glGenBuffers(2, vbods);
    glBindBuffer(GL_ARRAY_BUFFER, vbods[0]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(groundQuad), groundQuad, GL_STATIC_DRAW);

    glEnableVertexAttribArray(_lightingShaderAttributeLocations.vPos);
    glVertexAttribPointer(_lightingShaderAttributeLocations.vPos, 3, GL_FLOAT, GL_FALSE, sizeof(VertexNormal), nullptr);

    glEnableVertexAttribArray(_lightingShaderAttributeLocations.vNormal);
    glVertexAttribPointer(_lightingShaderAttributeLocations.vNormal, 3, GL_FLOAT, GL_FALSE, sizeof(VertexNormal),
                          (void*)offsetof(VertexNormal, normal));

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbods[1]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
}

void A4Engine::_createPyramidBuffers()
{
    struct VertexNormal
    {
        glm::vec3 position;
        glm::vec3 normal;
    };

    constexpr GLfloat S = 0.70710678f;

    constexpr VertexNormal pyramid[12] = {
        {{1.0f, 0.0f, -1.0f}, {S, S, 0.0f}}, {{0.0f, 1.0f, 0.0f}, {S, S, 0.0f}}, {{1.0f, 0.0f, 1.0f}, {S, S, 0.0f}},
        {{1.0f, 0.0f, 1.0f}, {0.0f, S, S}}, {{0.0f, 1.0f, 0.0f}, {0.0f, S, S}}, {{-1.0f, 0.0f, 1.0f}, {0.0f, S, S}},
        {{-1.0f, 0.0f, 1.0f}, {-S, S, 0.0f}}, {{0.0f, 1.0f, 0.0f}, {-S, S, 0.0f}},
        {{-1.0f, 0.0f, -1.0f}, {-S, S, 0.0f}},
        {{-1.0f, 0.0f, -1.0f}, {0.0f, S, -S}}, {{0.0f, 1.0f, 0.0f}, {0.0f, S, -S}}, {{1.0f, 0.0f, -1.0f}, {0.0f, S, -S}}
    };

    _numPyramidPoints = 12;

    glGenVertexArrays(1, &_pyramidVAO);
    glBindVertexArray(_pyramidVAO);

    GLuint vbod;
    glGenBuffers(1, &vbod);
    glBindBuffer(GL_ARRAY_BUFFER, vbod);
    glBufferData(GL_ARRAY_BUFFER, sizeof(pyramid), pyramid, GL_STATIC_DRAW);

    glEnableVertexAttribArray(_lightingShaderAttributeLocations.vPos);
    glVertexAttribPointer(_lightingShaderAttributeLocations.vPos, 3, GL_FLOAT, GL_FALSE, sizeof(VertexNormal), nullptr);

    glEnableVertexAttribArray(_lightingShaderAttributeLocations.vNormal);
    glVertexAttribPointer(_lightingShaderAttributeLocations.vNormal, 3, GL_FLOAT, GL_FALSE, sizeof(VertexNormal),
                          (void*)offsetof(VertexNormal, normal));
}

GLfloat A4Engine::_getGroundHeight(const GLfloat x, const GLfloat z) const
{
    const GLfloat distX = std::abs(x - PYRAMID_CENTER_X);
    const GLfloat distZ = std::abs(z - PYRAMID_CENTER_Z);

    if (distX < PYRAMID_HALF_BASE && distZ < PYRAMID_HALF_BASE)
    {
        if (distX > distZ)
        {
            return PYRAMID_HEIGHT * (1.0f - distX / PYRAMID_HALF_BASE);
        }
        return PYRAMID_HEIGHT * (1.0f - distZ / PYRAMID_HALF_BASE);
    }

    return 0.0f;
}

glm::vec3 A4Engine::_getGroundNormal(const GLfloat x, const GLfloat z) const
{
    const GLfloat offsetX = x - PYRAMID_CENTER_X;
    const GLfloat offsetZ = z - PYRAMID_CENTER_Z;

    if (std::abs(offsetX) < PYRAMID_HALF_BASE && std::abs(offsetZ) < PYRAMID_HALF_BASE)
    {
        if (std::abs(offsetX) > std::abs(offsetZ))
        {
            if (offsetX > 0.0f)
            {
                return glm::normalize(glm::vec3(PYRAMID_HEIGHT, PYRAMID_HALF_BASE, 0.0f));
            }
            return glm::normalize(glm::vec3(-PYRAMID_HEIGHT, PYRAMID_HALF_BASE, 0.0f));
        }
        if (offsetZ > 0.0f)
        {
            return glm::normalize(glm::vec3(0.0f, PYRAMID_HALF_BASE, PYRAMID_HEIGHT));
        }
        return glm::normalize(glm::vec3(0.0f, PYRAMID_HALF_BASE, -PYRAMID_HEIGHT));
    }

    return glm::vec3(0.0f, 1.0f, 0.0f);
}

glm::mat4 A4Engine::_getSlopeTiltMtx(const glm::vec3& surfaceNormal)
{
    const glm::vec3 axis = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), surfaceNormal);
    const GLfloat axisLength = glm::length(axis);

    if (axisLength < 0.0001f)
    {
        return glm::mat4(1.0f);
    }

    return glm::rotate(glm::mat4(1.0f), std::atan2(axisLength, surfaceNormal.y), axis / axisLength);
}

void A4Engine::_generateEnvironment()
{
    // generate the blocks and place the goal
    for (int i = 0; i < _rows; i++)
    {
        for (int j = 0; j < _columns; j++)
        {
            glm::mat4 modelMatrix = translate(glm::mat4(1.0f), glm::vec3(i * (WORLD_SIZE * 2.0f / _rows) - WORLD_SIZE + (WORLD_SIZE / _rows), WORLD_SIZE * 2.0f / _rows, j*(WORLD_SIZE * 2.0f / _columns) - WORLD_SIZE + (WORLD_SIZE / _columns)));
            switch (_map[i][j])
            {
            case 0:
                break;
            case 1:
                {
                    modelMatrix = scale(modelMatrix, glm::vec3(1.0f, 2.0f, 1.0f));
                    BlockData currentBlock = {modelMatrix};
                    _blocks.emplace_back(currentBlock);
                    break;
                }
            case 2:
                {
                    _goalPosition = glm::vec3(i * (WORLD_SIZE * 2.0f / _rows) - WORLD_SIZE + (WORLD_SIZE / _rows), 0.0f, j*(WORLD_SIZE * 2.0f / _columns) - WORLD_SIZE + (WORLD_SIZE / _columns));
                    break;
                }
            }
        }
    }

}

void A4Engine::mSetupScene()
{

    _pArcballCam = new ArcballCam(20.0f, 60.0f);
    _pArcballCam->setLookAtPoint(_heroPosition);
    _pArcballCam->setPhi(glm::pi<float>());
    _pArcballCam->setTheta(glm::pi<float>());
    _pArcballCam->setRadius(60.0f);
    _pArcballCam->recomputeOrientation();
    _arcCameraSpeed = glm::vec2(0.25f, 0.02f);

    _pFirstPersonCam = new CSCI441::FreeCam();
    _pFirstPersonCam->setPosition(_heroPosition + glm::vec3(0.0f, 5.0f, 0.0f));
    _pFirstPersonCam->setTheta(atan2f(_pHero->getHeroForwardVector().x, -_pHero->getHeroForwardVector().z));
    _pFirstPersonCam->setPhi(glm::pi<float>() / 2.0f);
    _pFirstPersonCam->recomputeOrientation();

    _setLightingParameters();

    CSCI441::OpenGLUtils::checkOpenGLErrors("mSetupScene() done");
}

void A4Engine::mSetupFonts()
{
    if (!CSCI441::FontUtils::loadFont("assets/fonts/DroidSansMono.ttf"))
    {
        CSCI441::LogUtils::logError("[ERROR]: Could not load font\n");
    }
    CSCI441::FontUtils::setWindowSize(mFramebufferWidth, mFramebufferHeight);
    CSCI441::FontUtils::setFontSize(2.0f / static_cast<GLfloat>(mFramebufferWidth),
                                    2.0f / static_cast<GLfloat>(mFramebufferHeight));
    CSCI441::OpenGLUtils::checkOpenGLErrors("mSetupFonts() done");
}

void A4Engine::mSetupMap()
{
    // open map file
    std::ifstream mapFile("assets/map/map.txt");
    if (!mapFile)
    {
        CSCI441::LogUtils::logError("[ERROR]: Could not load map\n");
        return;
    }

    // rows and colums
    mapFile >> _rows >> _columns;

    // fill map
    _map.resize(_rows);
    for (int i = 0; i < _rows; i++)
    {
        _map[i].resize(_columns);
        for (int j = 0; j < _columns; j++)
        {
            mapFile >> _map[i][j];
        }
    }

}

//*************************************************************************************
// Engine Cleanup

void A4Engine::mCleanupShaders()
{
    CSCI441::LogUtils::log("[INFO]: ...deleting Shaders.\n");
    delete _lightingShaderProgram;
    _lightingShaderProgram = nullptr;
    delete _textureShaderProgram;
    _textureShaderProgram = nullptr;
    delete _starShaderProgram;
    _starShaderProgram = nullptr;

    CSCI441::OpenGLUtils::checkOpenGLErrors("mCleanupShaders() done");
}

void A4Engine::mCleanupTextures()
{
    CSCI441::LogUtils::log("[INFO]: ...deleting textures\n");
    glDeleteTextures(NUM_TEXTURES, _texHandles);

    CSCI441::OpenGLUtils::checkOpenGLErrors("mCleanupTextures() done");
}

void A4Engine::mCleanupBuffers()
{
    CSCI441::LogUtils::log("[INFO]: ...deleting VAOs....\n");
    CSCI441::deleteObjectVAOs();
    glDeleteVertexArrays(1, &_groundVAO);
    glDeleteVertexArrays(1, &_pyramidVAO);
    glDeleteVertexArrays(1, &_starMeshVAO);
    glDeleteBuffers(1, &_starMeshVBO);
    glDeleteVertexArrays(1, &_starGlowVAO);
    glDeleteBuffers(1, &_starGlowVBO);

    CSCI441::LogUtils::log("[INFO]: ...deleting VBOs....\n");
    CSCI441::deleteObjectVBOs();

    CSCI441::LogUtils::log("[INFO]: ...deleting models..\n");
    delete _pHero;
    _pHero = nullptr;
    for (Ghost* ghost : _pGhostList)
    {
        delete ghost;
        ghost = nullptr;
    }
    for (EnemyFrog* frog : _pFrogList)
    {
        delete frog;
        frog = nullptr;
    }
    for (auto skull : _pSkullList) {
        delete skull;
        skull = nullptr;
    }
    for (Star* star : _pStarList)
    {
        delete star;
    }
    _pStarList.clear();

    CSCI441::OpenGLUtils::checkOpenGLErrors("mCleanupBuffers() done");
}

void A4Engine::mCleanupScene()
{
    CSCI441::LogUtils::log("[INFO]: ...deleting cameras.\n");
    delete _pArcballCam;
    _pArcballCam = nullptr;
    delete _pFirstPersonCam;
    _pFirstPersonCam = nullptr;

    CSCI441::OpenGLUtils::checkOpenGLErrors("mCleanupScene() done");
}

void A4Engine::mCleanupFonts()
{
    CSCI441::FontUtils::releaseFont();

    CSCI441::OpenGLUtils::checkOpenGLErrors("mCleanupFonts() done");
}

//*************************************************************************************
// Rendering / Drawing Functions - this is where the magic happens!

void A4Engine::_renderScene(const glm::mat4& viewMtx, const glm::mat4& projMtx)
{
    // use texture shader, just for skybox and blocks
    _textureShaderProgram->useProgram();

    const glm::mat4 skyboxModelMtx = glm::scale(glm::mat4(1.0f), glm::vec3(1000.0f, 1000.0f, 1000.0f));
    _computeAndSendTextureMatrixUniforms(skyboxModelMtx, viewMtx, projMtx);
    glBindTexture(GL_TEXTURE_CUBE_MAP, _texHandles[TEXTURE_ID::SKY]);
    CSCI441::drawSolidCubeTextured(1.0f);

    //// BEGIN DRAWING THE BLOCKS ////
    for (const auto& [modelMatrix] : _blocks)
    {
        _computeAndSendTextureMatrixUniforms(modelMatrix, viewMtx, projMtx);
        glBindTexture(GL_TEXTURE_CUBE_MAP, _texHandles[TEXTURE_ID::GRASS]);
        CSCI441::drawSolidCubeTextured(WORLD_SIZE * 2.0f / _rows);
    }
    //// END DRAWING THE BLOCKS ////

    // use our lighting shader program
    _lightingShaderProgram->useProgram();

    //// SPOT LIGHT (TIED TO CHARACTER) ////
    {
        // offset beam by Bezier sway
        const glm::vec3 forward = _pHero->getHeroForwardVector();
        const glm::vec3 right = _pHero->getHeroRightVector();
        const glm::vec3 up(0.0f, 1.0f, 0.0f);

        const glm::vec3 swayedDirection = glm::normalize(
            forward
            + right * (_flashlightOffset.x * FLASHLIGHT_SIDE_SWAY)
            + up * (_flashlightOffset.y * FLASHLIGHT_VERTICAL_SWAY));
        const glm::vec3 swayedPosition = _heroPosition
            + (right * _flashlightOffset.x + up * _flashlightOffset.y) * FLASHLIGHT_POSITION_SWAY;

        _placeSpotLight(swayedPosition, swayedDirection, glm::mat4(1.0f), viewMtx, projMtx);
    }

    //// BEGIN DRAWING THE GROUND PLANE////
    // draw the ground plane
    const glm::mat4 groundModelMtx = glm::scale(glm::mat4(1.0f), glm::vec3(WORLD_SIZE, 1.0f, WORLD_SIZE));
    _computeAndSendMatrixUniforms(groundModelMtx, viewMtx, projMtx);
    constexpr glm::vec3 groundColor(0.1f, 0.2f, 0.1f);
    _sendLightingUniforms(_pFirstPersonCam->getPosition(), glm::vec3(0.0f, 0.0f, 0.0f), 0.0f);
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.materialColor, groundColor);

    glBindVertexArray(_groundVAO);
    glDrawElements(GL_TRIANGLE_STRIP, _numGroundPoints, GL_UNSIGNED_SHORT, nullptr);
    //// END DRAWING THE GROUND PLANE ////

    //// BEGIN DRAWING THE GOAL ////
    const glm::mat4 goalModelMtx = glm::translate(glm::mat4(1.0f), _goalPosition);
    _computeAndSendMatrixUniforms(goalModelMtx, viewMtx, projMtx);
    _sendLightingUniforms(_pFirstPersonCam->getPosition(), glm::vec3(0.2f, 0.2f, 0.2f), 0.3f);
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.materialColor, glm::vec3(0.0f, 0.0f, 0.0f));
    CSCI441::drawSolidCylinder(10.0f, 10.0f, 1.0f, 16, 16);
    //// END DRAWING THE GOAL ////

    //// BEGIN DRAWING THE PYRAMID ////
    glm::mat4 pyramidMtx = glm::translate(glm::mat4(1.0f), glm::vec3(PYRAMID_CENTER_X, 0.0f, PYRAMID_CENTER_Z));
    pyramidMtx = glm::scale(pyramidMtx, glm::vec3(PYRAMID_HALF_BASE, PYRAMID_HEIGHT, PYRAMID_HALF_BASE));
    _computeAndSendMatrixUniforms(pyramidMtx, viewMtx, projMtx);
    _sendLightingUniforms(_pFirstPersonCam->getPosition(), glm::vec3(0.3f, 0.3f, 0.3f), 0.4f);

    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.materialColor,
                                              glm::vec3(0.5f, 0.5f, 0.52f));

    glBindVertexArray(_pyramidVAO);
    glDrawArrays(GL_TRIANGLES, 0, _numPyramidPoints);
    //// END DRAWING THE PYRAMID ////

    //// BEGIN DRAWING THE HERO ////
    // hero lighting
    _sendLightingUniforms(_pFirstPersonCam->getPosition(), glm::vec3(1.0f, 1.0f, 1.0f), 16.0f);
    glm::mat4 modelMtx(1.0f);
    // translate the hero to its position
    modelMtx = glm::translate(modelMtx, _heroPosition);
    modelMtx = glm::translate(modelMtx, glm::vec3(0.0f, -_heroBaseHeight, 0.0f));
    modelMtx = modelMtx * _getSlopeTiltMtx(_heroSurfaceNormal);
    modelMtx = glm::translate(modelMtx, glm::vec3(0.0f, _heroBaseHeight, 0.0f));
    // if not dead stand up the hero
    if (!_heroDead)
    {
        modelMtx = glm::rotate(modelMtx, glm::radians(90.0f), CSCI441::X_AXIS);
    }
    // make the hero bigger
    modelMtx = glm::scale(modelMtx, glm::vec3(22.0f, 22.0f, 22.0f));
    // draw our hero now
    _pHero->drawHero(modelMtx, viewMtx, projMtx);
    //// END DRAWING THE HERO ////

    //// BEGIN DRAWING THE GHOSTS ////
    for (Ghost* ghost : _pGhostList)
    {
        ghost->drawGhost(glm::mat4(1.0f), viewMtx, projMtx);
    }
    //// END DRAWING THE GHOSTS ////
    /////// BEGIN DRAWING THE FROGS ////
    for (EnemyFrog* frog : _pFrogList)
    {
        frog->drawFrog(frog->getModelMtx(), viewMtx, projMtx);
    }
    //// END DRAWING THE FROGS ////

    //// BEGIN DRAWING THE SKULLS ////
    for (auto &skull : _pSkullList) skull->drawSkull(glm::mat4(1.f), viewMtx, projMtx);

    //// BEGIN DRAWING THE STARS ////
    _drawStarBodies(viewMtx, projMtx);

    _billboardShaderProgram->useProgram();
    glDepthMask(GL_FALSE);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, _texHandles[TEXTURE_ID::FLAME]);
    for (auto &skull : _pSkullList) {
        const glm::mat4 mvMtx = viewMtx * glm::translate(glm::mat4(1.0f), skull->getPosition());
        _billboardShaderProgram->setProgramUniform( _billboardShaderUniformLocations.mvMatrix, mvMtx );
        _billboardShaderProgram->setProgramUniform( _billboardShaderUniformLocations.pMatrix, projMtx );
        GLuint vao, vbo, ibo;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ibo);
        GLushort indices[3];
        skull->computeParticleInfo(vao, vbo, ibo, _billboardShaderAttributeLocations.vPos, indices);
        glBindVertexArray(vao);

        glDrawElements( GL_POINTS, 3, GL_UNSIGNED_SHORT, (void*)0 );

        glBindVertexArray(0);
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ibo);
    }
    glDepthMask(GL_TRUE);
    //// END DRAWING THE SKULLS ////

    _drawStarGlow(viewMtx, projMtx);
    //// END DRAWING THE STARS ////

}

void A4Engine::_updateScene()
{
    _updatePyramidIdleTimer();

    // track current avatar with arcball
    _pArcballCam->setLookAtPoint(_heroPosition);
    _pArcballCam->recomputeOrientation();

    // update hero pivot
    _pHero->setHeroForwardVector(_pArcballCam->getLookAtPoint() - _pArcballCam->getPosition());

    // ghost chasing and falling
    for (Ghost* ghost : _pGhostList)
    {
        // animate and chase the player if the ghost is not dead
        if (!ghost->dead)
        {
            ghost->fly();
            ghost->chase(_heroPosition);
        }
        // if ghost is beyond the world borders then make it fall
        if (abs(ghost->ghostPosition.x) > WORLD_SIZE || abs(ghost->ghostPosition.z) > WORLD_SIZE)
        {
            ghost->falling = true;
        }
        // fall if falling
        if (ghost->falling && !ghost->dead)
        {
            ghost->ghostPosition.y -= 1.5f;
        }
        // if the ghost hits the bottom barrier then kill it
        if (ghost->ghostPosition.y < -150.0f)
        {
            ghost->dead = true;
        }
    }

    // move frogs
    for (EnemyFrog* frog : _pFrogList)
    {

        const float FROG_RADIUS = 1.0f;

        const glm::vec3 prev = frog->_position;
        frog->stepToward(_heroPosition);
        const glm::vec3 next = frog->_position;

        if (_checkEnemyWallCollision(glm::vec2(next.x, next.z), FROG_RADIUS))
        {
                frog->_position = prev;
        }
    }

    _updateStars();

    // check environment collision
    _checkHeroEnvironmentCollision();

    // check ghost-ghost collision
    //_checkGhostGhostCollision();

    // check ghost-hero collision
    //_checkGhostHeroCollision();

    // check enemies colliding with each other
    _checkEnemiesCollision();

    // check enemies colliding with hero
    _checkEnemyHeroCollision();

    for (auto &skull : _pSkullList) {
        skull->update();
        skull->move(_heroPosition);
    }

    // check if fall needs to start
    if (_heroPosition.x > WORLD_SIZE || _heroPosition.x < -WORLD_SIZE || _heroPosition.z > WORLD_SIZE || _heroPosition.z < -WORLD_SIZE)
    {
        _heroFalling = true;
    }

    // fall if falling
    if (_heroFalling)
    {
        _fall();
    }

    // if the hero is in the win zone end the game
    if (glm::length(_heroPosition - _goalPosition) < 10.0f && !_won)
    {
        _won = true;
        std::cout << "You won!" << std::endl;
    }

    // track first person cam
    _pFirstPersonCam->setPosition(_heroPosition + 3.0f * _pHero->getHeroForwardVector() + glm::vec3(0.0f, 5.0f, 0.0f));
    _pFirstPersonCam->setTheta(atan2f(_pHero->getHeroForwardVector().x, -_pHero->getHeroForwardVector().z));
    _pFirstPersonCam->recomputeOrientation();

    // fly
    if (_keys[GLFW_KEY_SPACE])
    {
        // go backward if shift held down
        if (_keys[GLFW_KEY_LEFT_SHIFT] || _keys[GLFW_KEY_RIGHT_SHIFT])
        {
            _pArcballCam->moveBackward(_arcCameraSpeed.x);
        }
        // go forward
        else
        {
            _pArcballCam->moveForward(_arcCameraSpeed.x);
        }
    }
    // animate walking
    const bool heroIsMoving = _keys[GLFW_KEY_W] || _keys[GLFW_KEY_A] || _keys[GLFW_KEY_S] || _keys[GLFW_KEY_D];
    if (heroIsMoving)
    {
        _pHero->walkForward();
    }
    _updateFlashlightSway(heroIsMoving && !_heroDead && !_heroFalling);
    // walk forward
    if (_keys[GLFW_KEY_W])
    {
        _heroPosition += _pHero->getHeroForwardVector() * _heroSpeed;
    }
    // walk backward
    if (_keys[GLFW_KEY_S])
    {
        _heroPosition += _pHero->getHeroForwardVector() * -_heroSpeed;
    }
    // height check
    if (!_heroFalling)
    {
        _heroPosition.y = _heroBaseHeight + _getGroundHeight(_heroPosition.x, _heroPosition.z);
        _heroSurfaceNormal = glm::normalize(glm::mix(
        _heroSurfaceNormal, _getGroundNormal(_heroPosition.x, _heroPosition.z), 0.2f));
    }
    // walk right
    if (_keys[GLFW_KEY_D])
    {
        _heroPosition += _pHero->getHeroRightVector() * _heroSpeed;
    }
    // walk left
    if (_keys[GLFW_KEY_A])
    {
        _heroPosition += _pHero->getHeroRightVector() * -_heroSpeed;
    }
    // right
    if (_keys[GLFW_KEY_RIGHT])
    {
        _pArcballCam->rotate(_arcCameraSpeed.y, 0.0f);
    }
    // left
    if (_keys[GLFW_KEY_LEFT])
    {
        _pArcballCam->rotate(-_arcCameraSpeed.y, 0.0f);
    }
}

bool A4Engine::_checkEnemyWallCollision(const glm::vec2 circleCenter, const float radius) const
{
    if (_rows <= 0 || _columns <= 0) return false;

    // get block dimensions
    const glm::vec2 boxSize(WORLD_SIZE * 2.0f / _rows, WORLD_SIZE * 2.0f / _columns);
    const glm::vec2 halfBlock = boxSize / 2.0f;

    // grid cell the circle is in, then check it and its neighbours
    const int gx = static_cast<int>(std::floor((circleCenter.x + WORLD_SIZE) / boxSize.x));
    const int gz = static_cast<int>(std::floor((circleCenter.y + WORLD_SIZE) / boxSize.y));

    for (int i = gx - 1; i <= gx + 1; i++)
    {
        for (int j = gz - 1; j <= gz + 1; j++)
        {
            if (i < 0 || i >= _rows || j < 0 || j >= _columns)
                continue;
            if (_map[i][j] != 1)
                continue;

            // box position and center
            const glm::vec2 boxPos(i * boxSize.x - WORLD_SIZE, j * boxSize.y - WORLD_SIZE);
            const glm::vec2 boxCenter = boxPos + halfBlock;

            // difference vector clamped
            const glm::vec2 diff = circleCenter - boxCenter;
            const glm::vec2 clamped = glm::clamp(diff, -halfBlock, halfBlock);

            // closest point on box
            const glm::vec2 closest = boxCenter + clamped;

            if (glm::length(closest - circleCenter) < radius) return true;
        }
    }
    return false;
}

void A4Engine::_checkHeroEnvironmentCollision()
{
    // pull values
    int heroGridX = _getHeroGridCoords().x;
    int heroGridZ = _getHeroGridCoords().y;
    float blockSpaceSizeX = (WORLD_SIZE * 2.0f / _rows);
    float blockSpaceSizeZ = (WORLD_SIZE * 2.0f / _columns);
    float collisionRadius = 2.0f;

    // out of world failsafe
    if (heroGridX >= _rows || heroGridX < 0 || heroGridZ >= _columns || heroGridZ < 0)
    {
        return;
    }

    // faces
    if (heroGridX < _rows - 1)
    {
        if (_map[heroGridX + 1][heroGridZ] == 1 && ((_heroPosition.x + WORLD_SIZE + collisionRadius) > (heroGridX + 1) * blockSpaceSizeX))
        {
            _heroPosition.x = (heroGridX + 1) * blockSpaceSizeX - collisionRadius - WORLD_SIZE;
        }
    }
    if (heroGridX > 0)
    {
        if (_map[heroGridX - 1][heroGridZ] == 1 && ((_heroPosition.x + WORLD_SIZE - collisionRadius) < heroGridX * blockSpaceSizeX))
        {
            _heroPosition.x = heroGridX * blockSpaceSizeX + collisionRadius - WORLD_SIZE;
        }
    }
    if (heroGridZ < _columns - 1)
    {
        if (_map[heroGridX][heroGridZ + 1] == 1 && ((_heroPosition.z + WORLD_SIZE + collisionRadius) > (heroGridZ + 1) * blockSpaceSizeZ))
        {
            _heroPosition.z = (heroGridZ + 1) * blockSpaceSizeZ - collisionRadius - WORLD_SIZE;
        }
    }
    if (heroGridZ > 0)
    {
        if (_map[heroGridX][heroGridZ - 1] == 1 && ((_heroPosition.z + WORLD_SIZE - collisionRadius) < heroGridZ * blockSpaceSizeZ))
        {
            _heroPosition.z = heroGridZ * blockSpaceSizeZ + collisionRadius - WORLD_SIZE;
        }
    }
}

void A4Engine::_checkGhostGhostCollision()
{
    for (int i = 0; i < _pGhostList.size(); i++)
    {
        for (int j = 0; j < _pGhostList.size(); j++)
        {

            // dont check marbles against themselves
            if (i == j) continue;

            // collision check based on radii and position difference
            if (glm::length(_pGhostList[i]->ghostPosition - _pGhostList[j]->ghostPosition) < 2.0f)
            {
                // unstick
                _pGhostList[i]->ghostPosition -= _pGhostList[i]->getGhostForwardVector();
                _pGhostList[j]->ghostPosition -= _pGhostList[j]->getGhostForwardVector();

                // calculate new directions, the normal vector is just based on the position difference
                glm::vec3 normalVector = glm::normalize(_pGhostList[i]->ghostPosition - _pGhostList[j]->ghostPosition);
                glm::vec3 iForwardVector = _pGhostList[i]->getGhostForwardVector() - 2 * glm::dot((_pGhostList[i]->getGhostForwardVector() - _pGhostList[j]->getGhostForwardVector()), normalVector) * normalVector;
                glm::vec3 jForwardVector = _pGhostList[j]->getGhostForwardVector() - 2 * glm::dot((_pGhostList[j]->getGhostForwardVector() - _pGhostList[i]->getGhostForwardVector()), -normalVector) * -normalVector;
                _pGhostList[i]->setGhostForwardVector(iForwardVector);
                _pGhostList[j]->setGhostForwardVector(jForwardVector);

                // move forward for smooth animation
                _pGhostList[i]->ghostPosition += _pGhostList[i]->getGhostForwardVector();
                _pGhostList[j]->ghostPosition += _pGhostList[j]->getGhostForwardVector();

            }

        }
    }
}

void A4Engine::_checkEnemiesCollision()
{
    for (EnemyFrog* frog : _pFrogList)
    {
        for (Ghost* ghost : _pGhostList)
        {
            if (ghost->dead) continue;

            glm::vec3 diff = frog->_position - ghost->ghostPosition;
            diff.y = 0.0f;
            const float dist = glm::length(diff);

            if (dist < 2.0f && dist > 0.0001f)
            {
                const glm::vec3 normal = diff / dist;

                // push both apart along the collision normal
                const float overlap = 2.0f - dist;
                frog->_position += normal * (overlap * 0.5f);
                ghost->ghostPosition -= normal * (overlap * 0.5f);

                // reflect the ghost's direction
                const glm::vec3 gf = ghost->getGhostForwardVector();
                ghost->setGhostForwardVector(gf - 2.0f * glm::dot(gf, -normal) * -normal);
            }
        }
    }

    for (size_t i = 0; i < _pFrogList.size(); i++)
    {
        for (size_t j = i + 1; j < _pFrogList.size(); j++)
        {
            EnemyFrog* a = _pFrogList[i];
            EnemyFrog* b = _pFrogList[j];

            glm::vec3 diff = a->_position - b->_position;
            diff.y = 0.0f;
            const float dist = glm::length(diff);

            if (dist < 2.0f)
            {
                // if two frogs are exactly on top of each other, pick an arbitrary direction
                const glm::vec3 normal = (dist > 0.0001f)
                    ? diff / dist
                    : glm::vec3(1.0f, 0.0f, 0.0f);

                // push both apart equally along the collision normal
                const float overlap = 2.0f - dist;
                a->_position += normal * (overlap * 0.5f);
                b->_position -= normal * (overlap * 0.5f);
            }
        }
    }

    for (int i = 0; i < _pGhostList.size(); i++)
    {
        for (int j = 0; j < _pGhostList.size(); j++)
        {

            // dont check marbles against themselves
            if (i == j) continue;

            // collision check based on radii and position difference
            if (glm::length(_pGhostList[i]->ghostPosition - _pGhostList[j]->ghostPosition) < 2.0f)
            {
                // unstick
                _pGhostList[i]->ghostPosition -= _pGhostList[i]->getGhostForwardVector();
                _pGhostList[j]->ghostPosition -= _pGhostList[j]->getGhostForwardVector();

                // calculate new directions, the normal vector is just based on the position difference
                glm::vec3 normalVector = glm::normalize(_pGhostList[i]->ghostPosition - _pGhostList[j]->ghostPosition);
                glm::vec3 iForwardVector = _pGhostList[i]->getGhostForwardVector() - 2 * glm::dot((_pGhostList[i]->getGhostForwardVector() - _pGhostList[j]->getGhostForwardVector()), normalVector) * normalVector;
                glm::vec3 jForwardVector = _pGhostList[j]->getGhostForwardVector() - 2 * glm::dot((_pGhostList[j]->getGhostForwardVector() - _pGhostList[i]->getGhostForwardVector()), -normalVector) * -normalVector;
                _pGhostList[i]->setGhostForwardVector(iForwardVector);
                _pGhostList[j]->setGhostForwardVector(jForwardVector);

                // move forward for smooth animation
                _pGhostList[i]->ghostPosition += _pGhostList[i]->getGhostForwardVector();
                _pGhostList[j]->ghostPosition += _pGhostList[j]->getGhostForwardVector();
            }
        }
    }
}

void A4Engine::_checkEnemyHeroCollision()
{
    for (Ghost* ghost : _pGhostList)
    {
        if (sqrt(pow(_heroPosition.x - ghost->ghostPosition.x, 2) + pow(_heroPosition.z - ghost->ghostPosition.z, 2)) < 2.0f && _heroDead == false  && (!ghost->falling && !ghost->dead))
        {
            _heroDead = true;
            std::cout << "A ghost killed you!" << std::endl;
        }
    }

    for (EnemyFrog* frog : _pFrogList)
    {
        if (sqrt(pow(_heroPosition.x - frog->_position.x, 2) + pow(_heroPosition.z - frog->_position.z, 2)) < 2.0f && _heroDead == false)
        {
            _heroDead = true;
            std::cout << "A frog killed you!" << std::endl;
        }
    }

    for (auto &skull : _pSkullList) {
        if (sqrt(pow(_heroPosition.x - skull->getPosition().x, 2) + pow(_heroPosition.z - skull->getPosition().z, 2)) < 3.0f && _heroDead == false) {
            _heroDead = true;
            std::cout << "A skull killed you!" << std::endl;
        }
    }

    for (const Star* star : _pStarList)
    {
        const glm::vec2 diff(_heroPosition.x - star->position.x, _heroPosition.z - star->position.z);
        if (glm::length(diff) < Star::RADIUS + 1.0f)
        {
            _heroDead = true;
        }
    }
}

void A4Engine::_checkGhostHeroCollision()
{
    for (Ghost* ghost : _pGhostList)
    {
        if (sqrt(pow(_heroPosition.x - ghost->ghostPosition.x, 2) + pow(_heroPosition.z - ghost->ghostPosition.z, 2)) < 2.0f && _heroDead == false  && (!ghost->falling && !ghost->dead))
        {
            _heroDead = true;
            std::cout << "A ghost killed you!" << std::endl;
        }
    }
}

void A4Engine::_fall()
{
    if (!_heroDead)
    {
        _heroPosition.y -= 1.5f;
    }
    if (_heroPosition.y < -150.0f && _heroDead == false)
    {
        _heroDead = true;
        std::cout << "You fell and died!" << std::endl;
    }
}

void A4Engine::_renderTextOverlay(const GLdouble fps, const GLdouble fpsAvg) const
{
    CSCI441::FontUtils::bindFont();

    const GLint top = mFramebufferHeight;

    constexpr GLuint STR_LEN = 80;
    char fpsStr[STR_LEN];
    snprintf(fpsStr, STR_LEN, "%7.3f frames/sec (Avg: %7.3f)", fps, fpsAvg);
    CSCI441::FontUtils::renderText(fpsStr, 24.f, static_cast<GLfloat>(top - 24 * 1));

    snprintf(fpsStr, STR_LEN, "%7.3f sec/frame  (Avg: %7.3f)", 1000.f / fps, 1000.f / fpsAvg);
    CSCI441::FontUtils::renderText(fpsStr, 24.f, static_cast<GLfloat>(top - 24 * 2));
}

void A4Engine::_setLightingParameters() const
{
    glm::vec3 direction = glm::vec3(0.0f, -1.0f, 0.0f);
    glm::vec3 color = (glm::vec3(0.8f, 0.8f, 1.0f));
    glProgramUniform3fv(_lightingShaderProgram->getShaderProgramHandle(),
                        _lightingShaderUniformLocations.lightDirection, 1, glm::value_ptr(direction));
    glProgramUniform3fv(_lightingShaderProgram->getShaderProgramHandle(), _lightingShaderUniformLocations.lightColor, 1,
                        glm::value_ptr(color));
}


void A4Engine::_computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx,
                                             const glm::mat4& projMtx) const
{
    // precompute the Model-View-Projection matrix on the CPU
    const glm::mat4 mvpMtx = projMtx * viewMtx * modelMtx;
    // then send it to the shader on the GPU to apply to every vertex
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.mvpMatrix, mvpMtx);
    // send model matrix
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.modelMtx, modelMtx);

    glm::mat3 normalMtx = glm::mat3(glm::transpose(glm::inverse(modelMtx)));
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.normalMatrix, normalMtx);
}

void A4Engine::_computeAndSendTextureMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx,
                                                    const glm::mat4& projMtx) const
{
    // precompute the Model-View-Projection matrix on the CPU
    const glm::mat4 mvpMtx = projMtx * viewMtx * modelMtx;
    // then send it to the shader on the GPU to apply to every vertex
    _textureShaderProgram->setProgramUniform(_textureShaderUniformLocations.mvpMatrix, mvpMtx);
}

void A4Engine::_sendLightingUniforms(const glm::vec3& cameraPos, const glm::vec3& highlightCol,
                                     const GLfloat& highlightInt) const
{
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.cameraPosition, cameraPos);
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.highlightColor, highlightCol);
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.materialShininess, highlightInt);
}

glm::vec2 A4Engine::_getHeroGridCoords()
{
    return glm::vec2((int)floor(((_heroPosition.x + WORLD_SIZE) * _rows) / (WORLD_SIZE * 2.0f)), (int)floor(((_heroPosition.z + WORLD_SIZE) * _columns) / (WORLD_SIZE * 2.0f)));
}

void A4Engine::_placePointLight(const glm::vec3& pointLightPosition, glm::mat4 modelMtx, const glm::mat4& viewMtx,
                                const glm::mat4& projMtx) const
{
    // send point light uniforms
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.pointLightPosition, pointLightPosition);
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.pointLightColor,
                                              glm::vec3(1.0f, 1.0f, 0.0f));

    // draw point light
    modelMtx = glm::translate(glm::mat4(1.0f), pointLightPosition);
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_lightingShaderProgram->getShaderProgramHandle(), _lightingShaderUniformLocations.materialColor,
                        1, glm::value_ptr(glm::vec3(1.0f, 1.0f, 0.5f)));
    CSCI441::drawSolidSphere(1.0f, 16, 16);
    modelMtx = glm::translate(modelMtx, glm::vec3(0.0f, -1.5f, 0.0f));
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_lightingShaderProgram->getShaderProgramHandle(), _lightingShaderUniformLocations.materialColor,
                        1, glm::value_ptr(glm::vec3(0.5f, 0.5f, 0.5f)));
    CSCI441::drawSolidCylinder(0.4f, 0.4f, 1.0f, 16, 16);
}

void A4Engine::_placeSpotLight(const glm::vec3& spotLightPosition, const glm::vec3& spotLightDirection,
                               glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const
{
    // send spotlight uniforms
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.spotLightPosition, spotLightPosition);
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.spotLightDirection, spotLightDirection);
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.spotLightColor,
                                              glm::vec3(1.0f, 0.5f, 1.0f));
}

glm::vec2 A4Engine::_evalCubicBezier(const glm::vec2& p0, const glm::vec2& p1,
                                     const glm::vec2& p2, const glm::vec2& p3, const GLfloat t)
{
    const GLfloat u = 1.0f - t;
    return (u * u * u) * p0
         + (3.0f * u * u * t) * p1
         + (3.0f * u * t * t) * p2
         + (t * t * t) * p3;
}

glm::vec2 A4Engine::_evalFlashlightSwayCurve(const GLfloat t)
{
    // two loops meeting smoothly at center
    static const glm::vec2 CENTER(0.0f, 0.0f);
    static const glm::vec2 R1( 1.0f,  1.0f);
    static const glm::vec2 R2( 1.0f, -1.0f);
    static const glm::vec2 L1(-1.0f,  1.0f);
    static const glm::vec2 L2(-1.0f, -1.0f);

    if (t < 0.5f)
    {
        return _evalCubicBezier(CENTER, R1, R2, CENTER, t * 2.0f);
    }
    return _evalCubicBezier(CENTER, L1, L2, CENTER, (t - 0.5f) * 2.0f);
}

void A4Engine::_updateFlashlightSway(const bool heroIsMoving)
{
    // ease sway in and out
    const GLfloat targetSway = heroIsMoving ? 1.0f : 0.0f;
    _flashlightSwayAmount = glm::mix(_flashlightSwayAmount, targetSway, 0.1f);

    if (heroIsMoving)
    {
        _flashlightPhase += FLASHLIGHT_PHASE_STEP * (_heroSpeed / 0.25f);
        _flashlightPhase -= floorf(_flashlightPhase);
    }

    _flashlightOffset = _evalFlashlightSwayCurve(_flashlightPhase) * _flashlightSwayAmount;
}

void A4Engine::_updatePyramidIdleTimer()
{
    const GLdouble now = glfwGetTime();
    GLdouble deltaTime = (_lastUpdateTime < 0.0) ? 0.0 : now - _lastUpdateTime;
    _lastUpdateTime = now;
    // ignore stalls like window dragging
    deltaTime = std::min(deltaTime, 0.25);

    const bool onPyramid = !_heroFalling
        && std::abs(_heroPosition.x - PYRAMID_CENTER_X) < PYRAMID_HALF_BASE
        && std::abs(_heroPosition.z - PYRAMID_CENTER_Z) < PYRAMID_HALF_BASE;

    if (!onPyramid)
    {
        _pyramidIdleSeconds = 0.0;
        _easterEggTriggered = false;
        return;
    }

    _pyramidIdleSeconds += deltaTime;
    if (!_easterEggTriggered && _pyramidIdleSeconds >= EASTER_EGG_WAIT_SECONDS)
    {
        _easterEggTriggered = true;
        _easterEggShownAt = now;
    }
}

void A4Engine::_renderEasterEggText() const
{
    if (_easterEggShownAt < 0.0) return;

    const GLdouble elapsed = glfwGetTime() - _easterEggShownAt;
    if (elapsed > EASTER_EGG_DISPLAY_SECONDS) return;

    const GLfloat alpha = static_cast<GLfloat>(glm::clamp(
        std::min(elapsed / 0.4, (EASTER_EGG_DISPLAY_SECONDS - elapsed) / 1.0), 0.0, 1.0));

    const char* MESSAGE = "What are you waiting for? Go!";

    // font is 20px monospace, ~12px wide
    constexpr GLfloat TEXT_SCALE = 1.5f;
    constexpr GLfloat CHAR_WIDTH = 12.0f * TEXT_SCALE;
    const GLfloat width = static_cast<GLfloat>(mFramebufferWidth);
    const GLfloat height = static_cast<GLfloat>(mFramebufferHeight);
    const GLfloat textWidth = CHAR_WIDTH * static_cast<GLfloat>(std::strlen(MESSAGE));
    const GLfloat x = std::max(8.0f, (width - textWidth) / 2.0f);
    const GLfloat y = 24.0f * TEXT_SCALE;

    glDisable(GL_DEPTH_TEST);
    CSCI441::FontUtils::bindFont();
    CSCI441::FontUtils::setFontSize(TEXT_SCALE * 2.0f / width, TEXT_SCALE * 2.0f / height);

    // drop shadow, then text
    CSCI441::FontUtils::setColor(glm::vec4(0.0f, 0.0f, 0.0f, alpha * 0.8f));
    CSCI441::FontUtils::renderText(MESSAGE, x + 2.0f, y - 2.0f);
    CSCI441::FontUtils::setColor(glm::vec4(1.0f, 0.85f, 0.85f, alpha));
    CSCI441::FontUtils::renderText(MESSAGE, x, y);

    // restore FPS overlay settings
    CSCI441::FontUtils::setColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    CSCI441::FontUtils::setFontSize(2.0f / width, 2.0f / height);
    glEnable(GL_DEPTH_TEST);
}

glm::ivec2 A4Engine::_worldToCell(const glm::vec3& worldPos) const
{
    const GLfloat cellSizeX = WORLD_SIZE * 2.0f / static_cast<GLfloat>(_rows);
    const GLfloat cellSizeZ = WORLD_SIZE * 2.0f / static_cast<GLfloat>(_columns);
    return glm::ivec2(static_cast<GLint>(std::floor((worldPos.x + WORLD_SIZE) / cellSizeX)),
                      static_cast<GLint>(std::floor((worldPos.z + WORLD_SIZE) / cellSizeZ)));
}

glm::vec3 A4Engine::_cellCenter(const GLint i, const GLint j) const
{
    const GLfloat cellSizeX = WORLD_SIZE * 2.0f / static_cast<GLfloat>(_rows);
    const GLfloat cellSizeZ = WORLD_SIZE * 2.0f / static_cast<GLfloat>(_columns);
    return glm::vec3((static_cast<GLfloat>(i) + 0.5f) * cellSizeX - WORLD_SIZE,
                     0.0f,
                     (static_cast<GLfloat>(j) + 0.5f) * cellSizeZ - WORLD_SIZE);
}

bool A4Engine::_isOpenCell(const GLint i, const GLint j) const
{
    if (i < 0 || j < 0 || i >= _rows || j >= _columns) return false;
    return _map[i][j] != 1;
}

void A4Engine::_computeMazeDistances(const glm::ivec2 fromCell, std::vector<std::vector<GLint>>& distances) const
{
    distances.assign(_rows, std::vector<GLint>(_columns, -1));
    if (!_isOpenCell(fromCell.x, fromCell.y)) return;

    // four directions so paths don't cut corners
    static const glm::ivec2 STEPS[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    std::queue<glm::ivec2> frontier;
    distances[fromCell.x][fromCell.y] = 0;
    frontier.push(fromCell);

    while (!frontier.empty())
    {
        const glm::ivec2 cell = frontier.front();
        frontier.pop();
        for (const glm::ivec2& step : STEPS)
        {
            const glm::ivec2 next = cell + step;
            if (!_isOpenCell(next.x, next.y) || distances[next.x][next.y] != -1) continue;
            distances[next.x][next.y] = distances[cell.x][cell.y] + 1;
            frontier.push(next);
        }
    }
}

void A4Engine::_createStarBuffers()
{
    struct VertexNormal
    {
        glm::vec3 position;
        glm::vec3 normal;
    };

    // star outline: arm tips alternate with inner corners
    constexpr GLfloat INNER_RADIUS = 0.9f;
    constexpr GLfloat THICKNESS = 0.9f;
    glm::vec3 outline[8];
    for (GLint k = 0; k < 8; k++)
    {
        const GLfloat angle = static_cast<GLfloat>(k) * glm::quarter_pi<GLfloat>();
        const GLfloat radius = (k % 2 == 0) ? Star::ARM_LENGTH : INNER_RADIUS;
        outline[k] = glm::vec3(std::cos(angle) * radius, std::sin(angle) * radius, 0.0f);
    }
    const glm::vec3 apexes[2] = {glm::vec3(0.0f, 0.0f, THICKNESS), glm::vec3(0.0f, 0.0f, -THICKNESS)};

    std::vector<VertexNormal> vertices;
    for (GLint k = 0; k < 8; k++)
    {
        const glm::vec3 a = outline[k];
        const glm::vec3 b = outline[(k + 1) % 8];
        for (const glm::vec3& apex : apexes)
        {
            glm::vec3 normal = glm::normalize(glm::cross(b - a, apex - a));
            // face normals outward
            if (glm::dot(normal, (a + b + apex) / 3.0f) < 0.0f) normal = -normal;
            vertices.push_back({a, normal});
            vertices.push_back({b, normal});
            vertices.push_back({apex, normal});
        }
    }
    _numStarMeshPoints = static_cast<GLsizei>(vertices.size());

    glGenVertexArrays(1, &_starMeshVAO);
    glBindVertexArray(_starMeshVAO);

    glGenBuffers(1, &_starMeshVBO);
    glBindBuffer(GL_ARRAY_BUFFER, _starMeshVBO);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(VertexNormal)),
                 vertices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(_lightingShaderAttributeLocations.vPos);
    glVertexAttribPointer(_lightingShaderAttributeLocations.vPos, 3, GL_FLOAT, GL_FALSE, sizeof(VertexNormal), nullptr);

    glEnableVertexAttribArray(_lightingShaderAttributeLocations.vNormal);
    glVertexAttribPointer(_lightingShaderAttributeLocations.vNormal, 3, GL_FLOAT, GL_FALSE, sizeof(VertexNormal),
                          (void*)offsetof(VertexNormal, normal));

    // glow particles, refilled every frame
    glGenVertexArrays(1, &_starGlowVAO);
    glGenBuffers(1, &_starGlowVBO);
}

void A4Engine::_spawnStars()
{
    if (_rows == 0 || _columns == 0) return;

    std::vector<std::vector<GLint>> reachable;
    _computeMazeDistances(_worldToCell(_heroPosition), reachable);

    // open, reachable, and away from the hero
    std::vector<glm::ivec2> candidates;
    for (GLint i = 0; i < _rows; i++)
    {
        for (GLint j = 0; j < _columns; j++)
        {
            if (_map[i][j] != 0 || reachable[i][j] < 0) continue;
            const glm::vec3 center = _cellCenter(i, j);
            const glm::vec2 fromHero(center.x - _heroPosition.x, center.z - _heroPosition.z);
            if (glm::length(fromHero) < STAR_MIN_SPAWN_DISTANCE) continue;
            candidates.emplace_back(i, j);
        }
    }

    std::shuffle(candidates.begin(), candidates.end(), std::mt19937(std::random_device{}()));
    const size_t count = std::min<size_t>(NUM_STARS, candidates.size());
    for (size_t k = 0; k < count; k++)
    {
        glm::vec3 spawn = _cellCenter(candidates[k].x, candidates[k].y);
        spawn.y = _getGroundHeight(spawn.x, spawn.z) + Star::HOVER_HEIGHT;
        _pStarList.push_back(new Star(spawn));
    }
}

void A4Engine::_moveStarWithWallSliding(Star* pStar, const glm::vec3& step) const
{
    const glm::vec2 start(pStar->position.x, pStar->position.z);

    // full move, else slide along one axis
    const glm::vec2 attempts[3] = {
        start + glm::vec2(step.x, step.z),
        start + glm::vec2(step.x, 0.0f),
        start + glm::vec2(0.0f, step.z)
    };
    for (const glm::vec2& attempt : attempts)
    {
        if (!_checkEnemyWallCollision(attempt, Star::RADIUS))
        {
            pStar->position.x = attempt.x;
            pStar->position.z = attempt.y;
            return;
        }
    }
}

void A4Engine::_pushStarAwayFrom(Star* pStar, const glm::vec2 otherXZ, const GLfloat minDistance, const GLfloat share) const
{
    const glm::vec2 starXZ(pStar->position.x, pStar->position.z);
    const glm::vec2 diff = starXZ - otherXZ;
    const GLfloat dist = glm::length(diff);
    if (dist >= minDistance) return;

    const glm::vec2 normal = (dist > 0.0001f) ? diff / dist : glm::vec2(1.0f, 0.0f);
    const glm::vec2 pushed = starXZ + normal * ((minDistance - dist) * share);

    if (!_checkEnemyWallCollision(pushed, Star::RADIUS))
    {
        pStar->position.x = pushed.x;
        pStar->position.z = pushed.y;
    }
}

void A4Engine::_updateStars()
{
    if (_pStarList.empty()) return;

    // recompute paths when hero changes cell
    const glm::ivec2 heroCell = _worldToCell(_heroPosition);
    const bool heroInMaze = _isOpenCell(heroCell.x, heroCell.y) && !_heroFalling;
    if (heroInMaze && heroCell != _starPathFromCell)
    {
        _computeMazeDistances(heroCell, _starPathDistances);
        _starPathFromCell = heroCell;
    }

    static const glm::ivec2 STEPS[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    for (Star* star : _pStarList)
    {
        star->update();

        glm::vec3 target = _heroPosition;

        // far away: step to the closer neighbour cell
        const glm::ivec2 starCell = _worldToCell(star->position);
        if (heroInMaze && _isOpenCell(starCell.x, starCell.y))
        {
            const GLint here = _starPathDistances[starCell.x][starCell.y];
            if (here > 1)
            {
                GLint best = here;
                for (const glm::ivec2& step : STEPS)
                {
                    const glm::ivec2 next = starCell + step;
                    if (!_isOpenCell(next.x, next.y)) continue;
                    const GLint d = _starPathDistances[next.x][next.y];
                    if (d >= 0 && d < best)
                    {
                        best = d;
                        target = _cellCenter(next.x, next.y);
                    }
                }
            }
        }

        _moveStarWithWallSliding(star, star->computeStep(target));
    }

    for (size_t i = 0; i < _pStarList.size(); i++)
    {
        for (size_t j = i + 1; j < _pStarList.size(); j++)
        {
            Star* a = _pStarList[i];
            Star* b = _pStarList[j];
            const glm::vec2 aXZ(a->position.x, a->position.z);
            const glm::vec2 bXZ(b->position.x, b->position.z);
            _pushStarAwayFrom(a, bXZ, Star::RADIUS * 2.0f, 0.5f);
            _pushStarAwayFrom(b, aXZ, Star::RADIUS * 2.0f, 0.5f);
        }
    }

    for (Star* star : _pStarList)
    {
        for (const Ghost* ghost : _pGhostList)
        {
            if (ghost->dead || ghost->falling) continue;
            _pushStarAwayFrom(star, glm::vec2(ghost->ghostPosition.x, ghost->ghostPosition.z), Star::RADIUS + 1.0f, 1.0f);
        }
        for (const EnemyFrog* frog : _pFrogList)
        {
            _pushStarAwayFrom(star, glm::vec2(frog->_position.x, frog->_position.z), Star::RADIUS + 1.0f, 1.0f);
        }
        for (const Skull* skull : _pSkullList)
        {
            if (skull->dying() || skull->dead()) continue;
            _pushStarAwayFrom(star, glm::vec2(skull->getPosition().x, skull->getPosition().z), Star::RADIUS + 2.5f, 1.0f);
        }

        star->position.y = _getGroundHeight(star->position.x, star->position.z) + Star::HOVER_HEIGHT;
    }
}

void A4Engine::_drawStarBodies(const glm::mat4& viewMtx, const glm::mat4& projMtx) const
{
    if (_pStarList.empty()) return;

    _sendLightingUniforms(_pFirstPersonCam->getPosition(), glm::vec3(0.6f, 0.2f, 0.2f), 24.0f);
    _lightingShaderProgram->setProgramUniform(_lightingShaderUniformLocations.materialColor,
                                              glm::vec3(0.4f, 0.02f, 0.03f));

    glBindVertexArray(_starMeshVAO);
    for (const Star* star : _pStarList)
    {
        glm::mat4 modelMtx = glm::translate(glm::mat4(1.0f), star->getDrawPosition());
        modelMtx = glm::rotate(modelMtx, star->getHeadingAngle(), CSCI441::Y_AXIS);
        _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
        glDrawArrays(GL_TRIANGLES, 0, _numStarMeshPoints);
    }
}

void A4Engine::_drawStarGlow(const glm::mat4& viewMtx, const glm::mat4& projMtx)
{
    if (_pStarList.empty() || _starShaderProgram == nullptr) return;

    _starParticleScratch.clear();
    for (const Star* star : _pStarList)
    {
        star->appendParticles(_starParticleScratch);
    }
    if (_starParticleScratch.empty()) return;

    glBindVertexArray(_starGlowVAO);
    glBindBuffer(GL_ARRAY_BUFFER, _starGlowVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(_starParticleScratch.size() * sizeof(StarParticleVertex)),
                 _starParticleScratch.data(), GL_DYNAMIC_DRAW);

    // re-point attributes in case shaders reloaded
    const auto setAttribute = [](const GLint location, const GLint components, const size_t offset)
    {
        if (location < 0) return;
        glEnableVertexAttribArray(static_cast<GLuint>(location));
        glVertexAttribPointer(static_cast<GLuint>(location), components, GL_FLOAT, GL_FALSE,
                              sizeof(StarParticleVertex), reinterpret_cast<void*>(offset));
    };
    setAttribute(_starShaderAttributeLocations.vCenter, 3, offsetof(StarParticleVertex, center));
    setAttribute(_starShaderAttributeLocations.vOffset, 2, offsetof(StarParticleVertex, offset));
    setAttribute(_starShaderAttributeLocations.vSize, 1, offsetof(StarParticleVertex, size));
    setAttribute(_starShaderAttributeLocations.vAlpha, 1, offsetof(StarParticleVertex, alpha));

    _starShaderProgram->useProgram();
    _starShaderProgram->setProgramUniform(_starShaderUniformLocations.viewMtx, viewMtx);
    _starShaderProgram->setProgramUniform(_starShaderUniformLocations.projMtx, projMtx);

    glDepthMask(GL_FALSE);
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(_starParticleScratch.size()));
    glDepthMask(GL_TRUE);

    glBindVertexArray(0);
}

void A4Engine::run()
{
    //  This is our draw loop - all rendering is done here.  We use a loop to keep the window open
    //	until the user decides to close the window and quit the program.  Without a loop, the
    //	window will display once and then the program exits.
    while (!glfwWindowShouldClose(mpWindow))
    {
        // check if the window was instructed to be closed
        glDrawBuffer(GL_BACK); // work with our back frame buffer
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // clear the current color contents and depth buffer in the window

        // Get the size of our framebuffer.  Ideally this should be the same dimensions as our window, but
        // when using a Retina display the actual window can be larger than the requested window.  Therefore,
        // query what the actual size of the window we are rendering to is.
        GLint framebufferWidth, framebufferHeight;
        glfwGetFramebufferSize(mpWindow, &framebufferWidth, &framebufferHeight);

        // update the viewport - tell OpenGL we want to render to the whole window
        glViewport(0, 0, framebufferWidth, framebufferHeight);

        // draw everything to the window
        _renderScene(_pFirstPersonCam->getViewMatrix(), _pFirstPersonCam->getProjectionMatrix());
        _renderTextOverlay(this->clockFrame(), this->fpsAverage()); // display FPS information on screen
        if (_firstPersonMode)
        {
            glViewport(0, 0, framebufferWidth / 3, framebufferHeight / 3);
            glEnable(GL_SCISSOR_TEST);
            glScissor(0, 0, framebufferWidth / 3, framebufferHeight / 3);
            glClearColor(0.4f, 0.4f, 0.4f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glDisable(GL_SCISSOR_TEST);
            _renderScene(_pArcballCam->getViewMatrix(), _pArcballCam->getProjectionMatrix());
        }

        // drawn last, above the minimap
        glViewport(0, 0, framebufferWidth, framebufferHeight);
        _renderEasterEggText();

        // if not dead or won, update scene
        if (!_heroDead && !_won)
        {
            _updateScene();
        }

        glfwSwapBuffers(mpWindow); // flush the OpenGL commands and make sure they get rendered!
        glfwPollEvents(); // check for any events and signal to redraw screen
    }
}

//*************************************************************************************
// Callbacks

void A3_keyboard_callback(GLFWwindow* window, const int key, const int scancode, const int action, const int mods)
{
    const auto engine = static_cast<A4Engine*>(glfwGetWindowUserPointer(window));

    // pass the key and action through to the engine
    engine->handleKeyEvent(key, action);
}

void A3_cursor_callback(GLFWwindow* window, const double x, const double y)
{
    const auto engine = static_cast<A4Engine*>(glfwGetWindowUserPointer(window));

    // pass the cursor position through to the engine
    engine->handleCursorPositionEvent(glm::vec2(x, y));
}

void A3_mouse_button_callback(GLFWwindow* window, const int button, const int action, const int mods)
{
    const auto engine = static_cast<A4Engine*>(glfwGetWindowUserPointer(window));

    // pass the mouse button and action through to the engine
    engine->handleMouseButtonEvent(button, action);
}