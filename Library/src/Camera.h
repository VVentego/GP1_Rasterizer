#pragma once
#include <cassert>
#include <SDL_keyboard.h>
#include <SDL_mouse.h>

#include "Maths.h"
#include "Timer.h"

namespace dae
{
	struct Camera
	{
		Camera() = default;

		Camera(const Vector3& _origin, float _fovAngle):
			origin{_origin},
			fovAngle{_fovAngle}
		{
		}


		Vector3 origin{};
		float fovAngle{ 90.f };
		float fov{ tanf((fovAngle * TO_RADIANS) / 2.f) };

		Vector3 forward{Vector3::UnitZ};
		Vector3 up{Vector3::UnitY};
		Vector3 right{Vector3::UnitX};

		float totalPitch{};
		float totalYaw{};
		const float rotationStepSize{ .05f };
		const float movementStepSize{ .5f };

		Matrix invViewMatrix{};
		Matrix viewMatrix{};

		void Initialize(float _fovAngle = 90.f, Vector3 _origin = {0.f,0.f,0.f})
		{
			fovAngle = _fovAngle;
			fov = tanf((fovAngle * TO_RADIANS) / 2.f);

			origin = _origin;
		}

		void CalculateViewMatrix()
		{
			//TODO W1
			//ONB => invViewMatrix
			Matrix McROT = Matrix::CreateRotation(totalPitch, totalYaw, 0);

			forward = McROT.TransformVector(Vector3::UnitZ);
			forward = forward.Normalized();

			Vector3 rightNotNormalized = Vector3::Cross(Vector3::UnitY, forward);
			right = rightNotNormalized.Normalized();

			Vector3 upNotNormalized = Vector3::Cross(forward, right);
			up = upNotNormalized.Normalized();

			Matrix invViewMatrix { right, up, forward, origin };
			//Inverse(ONB) => ViewMatrix
			viewMatrix = Matrix::Inverse(invViewMatrix);
			//ViewMatrix => Matrix::CreateLookAtLH(...) [not implemented yet]
			//DirectX Implementation => https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxmatrixlookatlh
		}

		void CalculateProjectionMatrix()
		{
			//TODO W3

			//ProjectionMatrix => Matrix::CreatePerspectiveFovLH(...) [not implemented yet]
			//DirectX Implementation => https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxmatrixperspectivefovlh
		}

		void Update(Timer* pTimer)
		{
			//Camera Update Logic
			//...
			const float deltaTime = pTimer->GetElapsed();

			//Keyboard Input
			const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);

			if (pKeyboardState[SDL_SCANCODE_A])
			{
				origin -= right * (deltaTime + movementStepSize);
			}
			if (pKeyboardState[SDL_SCANCODE_D])
			{
				origin += right * (deltaTime + movementStepSize);
			}
			if (pKeyboardState[SDL_SCANCODE_W])
			{
				origin += forward * (deltaTime + movementStepSize);
			}
			if (pKeyboardState[SDL_SCANCODE_S])
			{
				origin -= forward * (deltaTime + movementStepSize);
			}

			//Mouse Input
			int mouseX{}, mouseY{};
			const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);
			if (mouseState == SDL_BUTTON(1))
			{
				if (mouseX > 0) totalYaw += rotationStepSize;
				if (mouseX < 0)	totalYaw -= rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(3))
			{
				if (mouseX > 0) totalYaw += rotationStepSize;
				if (mouseX < 0) totalYaw -= rotationStepSize;

				if (mouseY > 0) totalPitch -= rotationStepSize;
				if (mouseY < 0) totalPitch += rotationStepSize;
			}
			if (mouseState & SDL_BUTTON(SDL_BUTTON_LEFT) && mouseState & SDL_BUTTON(SDL_BUTTON_RIGHT))
			{
				if (mouseY > 0) origin += up * (deltaTime + movementStepSize);
				if (mouseY < 0) origin -= up * (deltaTime + movementStepSize);
			}
			//Update Matrices
			CalculateViewMatrix();
			CalculateProjectionMatrix(); //Try to optimize this - should only be called once or when fov/aspectRatio changes
		}
	};
}
