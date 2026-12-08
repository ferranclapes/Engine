#pragma once

#include "Module.h"

class ModuleCamera : public Module
{
public:
	bool init() override;
	void update() override;

	void resize(unsigned new_width, unsigned new_height) override;

	void setFOV(float fov) { xfov = fov; }
	void setAspectRatio(float aspectRatio) { this->aspectRatio = aspectRatio; }
	void setPlaneDistances(float nearPlane, float farPlane) { 
		this->nearPlane = nearPlane; 
		this->farPlane = farPlane; 
	}
	void setCameraSpeed(float speed) { cameraSpeed = speed; }
	void setPosition(const Vector3& newPosition);
	void setRotation(const Quaternion& newRotation);
	void setLookAt(const Vector3& target, const Vector3& up = Vector3::Up);

	float getFOV() const { return xfov; }
	float getNearPlane() const { return nearPlane; }
	float getFarPlane() const { return farPlane; }
	float getCameraSpeed() const { return cameraSpeed; }

	Matrix getProjectionMatrix() const;
	Matrix getViewMatrix() const { return viewMatrix; }

private:
	Vector3 position;
	Quaternion rotation;

	Matrix cameraMatrix;
	Matrix viewMatrix;

	float nearPlane = 0.1f;
	float farPlane = 100.0f;
	float xfov = XMConvertToRadians(45.0f);
	float aspectRatio = 1.0f;

	float cameraSpeed = 5.0f;
	float mouseSensitivity = 0.001f;
	float lastMouseX = 0.0f;
	float lastMouseY = 0.0f;
	float maxElevation = XMConvertToRadians(89.0f);

	float zoomStep = 1.0f;
	int lastScrollWheel = 0;

	//Temporary focus/orbit point. Will later be replaced by the selected geometry in the scene.
	Vector3 focusPoint = Vector3::Zero;
	float focusDistance = 5.0f;

	UINT64 lastMilis;

private:
	void updateMatrices();
};

