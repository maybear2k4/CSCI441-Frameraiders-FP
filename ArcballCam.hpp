#ifndef ARCBALL_CAM_HPP
#define ARCBALL_CAM_HPP

#include <CSCI441/PerspectiveCamera.hpp>

class ArcballCam : public CSCI441::PerspectiveCamera
{
    public:

        // constructor
        ArcballCam(GLfloat minRadius = 1.0f, GLfloat maxRadius = 10.0f, GLfloat aspectRatio = 1.0f, GLfloat fovy = glm::quarter_pi<GLfloat>(), GLfloat nearClipPlane = 0.001f, GLfloat farClipPlane = 1000.0f);

        // memory management
        ArcballCam(const ArcballCam&) = default;
        ArcballCam& operator=(const ArcballCam&) = default;
        ArcballCam(ArcballCam&&) = default;
        ArcballCam& operator=(ArcballCam&&) = default;
        ~ArcballCam() override = default;

        // movement
        void moveForward(GLfloat movementFactor) override;
        void moveBackward(GLfloat movementFactor) override;

        // orientation
        void recomputeOrientation() override;

    private:

        // helpers
        void _updateViewMatrix();
        void _clampRadius();

        // radius private variables
        GLfloat _minRadius;
        GLfloat _maxRadius;

};

inline ArcballCam::ArcballCam(GLfloat minRadius, GLfloat maxRadius, GLfloat aspectRatio, GLfloat fovy, GLfloat nearClipPlane, GLfloat farClipPlane)
    : PerspectiveCamera(aspectRatio, fovy, nearClipPlane, farClipPlane)
{
    _minRadius = minRadius;
    _maxRadius = maxRadius;
    recomputeOrientation();
}

void ArcballCam::_updateViewMatrix()
{
    setPosition(mCameraLookAtPoint + mCameraDirection);
    computeViewMatrix();
}

void ArcballCam::_clampRadius()
{
    mCameraRadius = glm::clamp(mCameraRadius, _minRadius, _maxRadius);
}

void ArcballCam::moveForward(GLfloat movementFactor)
{
    mCameraRadius -= movementFactor;
    _clampRadius();
    recomputeOrientation();
}

void ArcballCam::moveBackward(GLfloat movementFactor)
{
    mCameraRadius += movementFactor;
    _clampRadius();
    recomputeOrientation();
}

void ArcballCam::recomputeOrientation()
{
    mCameraDirection.x = glm::sin(mCameraTheta) * glm::sin(mCameraPhi) * mCameraRadius;
    mCameraDirection.y = glm::cos(mCameraPhi) * -mCameraRadius;
    mCameraDirection.z = glm::cos(mCameraTheta) * glm::sin(mCameraPhi) * -mCameraRadius;
    _updateViewMatrix();
}

#endif