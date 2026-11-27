#pragma once

#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/quaternion.hpp"
#include <algorithm>
/*
FinalCamera class will represent out main API to work with the 3D Camera.
The class itself stores the reference to an instance of the CameraPositionerInterace
class, which will represent a polymorphic implementation of the underlying camera model.

Reference copy: adds SetLookAt()/GetForward() so fixed camera poses can be applied.
*/
namespace VerceScene
{

class CameraPositionerInterace
{
public:
    virtual ~CameraPositionerInterace() = default;
    virtual glm::mat4 GetViewMatrix() const = 0;
    virtual glm::vec3 GetPosition() const = 0;
};

class FinalCamera final
{
public:
    explicit FinalCamera(CameraPositionerInterace &pCameraPositioner)
    : mPositioner(pCameraPositioner)
    {
    }

    glm::mat4 GetViewMatrix() const { return mPositioner.GetViewMatrix(); }
    glm::vec3 GetPosition() const { return mPositioner.GetPosition(); }
private:
    CameraPositionerInterace& mPositioner;
};

class CameraPositioner_FirstPerson final : public CameraPositionerInterace
{
public:
    struct Movement
    {
        bool mFrw = false;
        bool mBkw = false;
        bool mLeft = false;
        bool mRight = false;
        bool mUp = false;
        bool mDown = false;
        bool mFast = false;
    } movement_;

    float mMouseSpeed = 4.f;
    float mAcceleration = 150.f;
    float mDamping = .2f;
    float mMaxSpeed = 10.f;
    float mFastCoef = 10.f;

private:
    glm::vec2 mMousePos = glm::vec2(0);
    glm::vec3 mCameraPosition = glm::vec3(0.f, 10.f, 10.f);
    glm::quat mCameraOrientation = glm::quat(glm::vec3(0));
    glm::vec3 mMoveSpeed = glm::vec3(0);
public:
    CameraPositioner_FirstPerson() = default;

    CameraPositioner_FirstPerson(const glm::vec3& pPos, const glm::vec3& pTarget, const glm::vec3& pUp)
    : mCameraPosition(pPos), mCameraOrientation(glm::quat_cast(glm::mat3(glm::lookAt(pPos, pTarget, pUp)))) {}

    void Update(double pDeltaSeconds, const glm::vec2& pMousePos, bool pMousePressed)
    {
        if(pMousePressed)
        {
            const glm::vec2 delta = pMousePos - mMousePos;
            const glm::quat qPitch = glm::angleAxis(mMouseSpeed * delta.y, glm::vec3(1.f, 0.f, 0.f)); // camera-local X
            const glm::quat qYaw   = glm::angleAxis(mMouseSpeed * delta.x, glm::vec3(0.f, 1.f, 0.f)); // world Y
            mCameraOrientation = glm::normalize(qPitch * mCameraOrientation * qYaw);
        }
        mMousePos = pMousePos;

        const glm::mat4 viewMat = glm::mat4_cast(mCameraOrientation);
        const glm::vec3 lForward = -glm::vec3(viewMat[0][2], viewMat[1][2], viewMat[2][2]);
        const glm::vec3 lRight = glm::vec3(viewMat[0][0], viewMat[1][0], viewMat[2][0]);
        const glm::vec3 lUp = glm::cross(lRight, lForward);

        glm::vec3 accel(0.f);
        if(movement_.mFrw) accel += lForward;
        if(movement_.mBkw) accel -= lForward;

        if(movement_.mRight) accel += lRight;
        if(movement_.mLeft) accel -= lRight;

        if(movement_.mUp) accel += lUp;
        if(movement_.mDown) accel -= lUp;

        if(movement_.mFast) accel *= mFastCoef;

        if(accel == glm::vec3(0))
        {
            mMoveSpeed -= mMoveSpeed * std::min((1.f / mDamping) * static_cast<float>(pDeltaSeconds), 1.f);
        } else {
            mMoveSpeed += accel * mAcceleration * static_cast<float>(pDeltaSeconds);
            const float maxSpeed = movement_.mFast ? mMaxSpeed * mFastCoef : mMaxSpeed;
            if(glm::length(mMoveSpeed) > maxSpeed)
                mMoveSpeed = glm::normalize(mMoveSpeed) * maxSpeed;
        }
        mCameraPosition += mMoveSpeed * static_cast<float>(pDeltaSeconds);
    }

    virtual glm::mat4 GetViewMatrix() const override
    {
        const glm::mat4 t = glm::translate(glm::mat4(1.f), -mCameraPosition);
        const glm::mat4 r = glm::mat4_cast(mCameraOrientation);
        return r * t;
    }

    virtual glm::vec3 GetPosition() const override
    {
        return mCameraPosition;
    }

    glm::vec3 GetForward() const
    {
        const glm::mat4 r = glm::mat4_cast(mCameraOrientation);
        return -glm::vec3(r[0][2], r[1][2], r[2][2]);
    }

    void SetPosition(const glm::vec3& pNewPos)
    {
        mCameraPosition = pNewPos;
    }

    // Fixed poses: orientation from lookAt, velocity cleared so the pose is exact on the next frame.
    void SetLookAt(const glm::vec3& pPos, const glm::vec3& pTarget, const glm::vec3& pUp = glm::vec3(0.f, 1.f, 0.f))
    {
        mCameraPosition = pPos;
        mCameraOrientation = glm::quat_cast(glm::mat3(glm::lookAt(pPos, pTarget, pUp)));
        mMoveSpeed = glm::vec3(0.f);
    }

    void ResetMouseRotation(const glm::vec2& pMouse)
    {
        mMousePos = pMouse;
    }
};

}
