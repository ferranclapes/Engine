#include "Globals.h"

#include "ModuleCamera.h"

#include "Application.h"
#include "ModuleD3D12.h"
#include "Keyboard.h"
#include "Mouse.h"

bool ModuleCamera::init() {
	position = Vector3(1.0f, 1.0f, 10.0f);
	setLookAt(Vector3::Zero, Vector3::Up);

	updateMatrices();

	ModuleD3D12* d3d12 = app->getD3D12();
	aspectRatio = float(d3d12->getWindowWidth()) / float(d3d12->getWindowHeight());

	lastScrollWheel = Mouse::Get().GetState().scrollWheelValue;

	lastMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	return true;
}

void ModuleCamera::update()
{
	Mouse& mouse = Mouse::Get();
	const Mouse::State& mouseState = mouse.GetState();
	Keyboard& keyboard = Keyboard::Get();
	const Keyboard::State& keyboardState = keyboard.GetState();

	UINT64 currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	UINT64 deltaMilis = currentMilis - lastMilis;
	lastMilis = currentMilis;


	if (mouseState.rightButton) {

		float deltaSec = deltaMilis * 0.001f;
		float speed = cameraSpeed * deltaSec * ((keyboardState.LeftShift || keyboardState.RightShift) ? 2.0f : 1.0f);

		float yawAngle = 0.0f;
		float pitchAngle = 0.0f;
		yawAngle -= float(mouseState.x - lastMouseX) * mouseSensitivity;
		pitchAngle -= float(mouseState.y - lastMouseY) * mouseSensitivity;
		if (yawAngle != 0.0f)
		{
			setRotation(rotation * Quaternion::CreateFromAxisAngle(Vector3::Up, yawAngle));
		}
		if (pitchAngle != 0.0f)
		{
			Vector3 candidate = Vector3::Transform(cameraMatrix.Forward(), Matrix::CreateFromAxisAngle(cameraMatrix.Right(), pitchAngle));
			const float elevation = std::asin(candidate.y / candidate.Length());
			if (std::abs(elevation) <= maxElevation) {
				setRotation(rotation * Quaternion::CreateFromAxisAngle(cameraMatrix.Right(), pitchAngle));
			}
		}


		Vector3 direction = Vector3::Zero;
		if (keyboardState.W) direction += cameraMatrix.Forward();
		if (keyboardState.S) direction -= cameraMatrix.Forward();
		if (keyboardState.A) direction -= cameraMatrix.Right();
		if (keyboardState.D) direction += cameraMatrix.Right();
		if (keyboardState.Q) direction += cameraMatrix.Up();
		if (keyboardState.E) direction -= cameraMatrix.Up();

		if (direction.LengthSquared() > 0.0f) {
			direction.Normalize();
			setPosition(position + direction * speed);
		}

	}
	else if (mouseState.leftButton)
	{
		if (keyboardState.LeftAlt)
		{
			Vector3 offset = position - focusPoint;

			const float yawAngle = float(mouseState.x - lastMouseX) * mouseSensitivity;
			offset = Vector3::Transform(offset, Matrix::CreateFromAxisAngle(Vector3::Up, yawAngle));

			Vector3 right = offset.Cross(Vector3::Up);
			right.Normalize();

			const float pitchAngle = float(mouseState.y - lastMouseY) * mouseSensitivity;
			const Vector3 candidate = Vector3::Transform(offset, Matrix::CreateFromAxisAngle(right, pitchAngle));
			const float elevation = std::asin(candidate.y / candidate.Length());
			if (std::abs(elevation) <= maxElevation) offset = candidate;

			position = focusPoint + offset;
			setLookAt(focusPoint, Vector3::Up);
		}
	}

	if (keyboardState.F)
	{
		Vector3 dir = (position - focusPoint);
		dir.Normalize();
		setPosition(focusPoint + dir * focusDistance);
		setLookAt(focusPoint, Vector3::Up);
	}

	const int scrollDelta = mouseState.scrollWheelValue - lastScrollWheel;
	lastScrollWheel = mouseState.scrollWheelValue;
	if (scrollDelta != 0) {
		const float notches = float(scrollDelta) / float(WHEEL_DELTA);
		setPosition(position + cameraMatrix.Forward() * notches * zoomStep);
	}

	lastMouseX = mouseState.x;
	lastMouseY = mouseState.y;
}


void ModuleCamera::resize(unsigned new_width, unsigned new_height)
{
	if (new_width == 0 || new_height == 0) return;
	aspectRatio = float(new_width) / float(new_height);
}

Matrix ModuleCamera::getProjectionMatrix() const {
	const float yfov = 2.0f * std::atan(std::tan(xfov * 0.5f) / aspectRatio);
	return Matrix::CreatePerspectiveFieldOfView(yfov, aspectRatio, nearPlane, farPlane);
}

void ModuleCamera::setPosition(const Vector3& newPosition) {
	this->position = newPosition;
	updateMatrices();
}

void ModuleCamera::setRotation(const Quaternion& newRotation) {
	this->rotation = newRotation;
	updateMatrices();
}

void ModuleCamera::setLookAt(const Vector3& target, const Vector3& up) {
	Matrix look = Matrix::CreateLookAt(position, target, up);
	rotation = Quaternion::CreateFromRotationMatrix(look.Invert());
	updateMatrices();
}

void ModuleCamera::updateMatrices() {
	cameraMatrix = Matrix::CreateFromQuaternion(rotation);
	cameraMatrix.Translation(position);
	viewMatrix = cameraMatrix.Invert();
}