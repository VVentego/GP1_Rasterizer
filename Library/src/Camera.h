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
		const float foVStepSize{ 2.f };
		const float foVMax{ 90.f };
		const float foVMin{ 45.f };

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

			invViewMatrix = { right, up, forward, origin };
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
			const float deltaTime = pTimer->GetElapsed();

			//Camera Update Logic
			//...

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
			/*if (pKeyboardState[SDL_SCANCODE_Q])
			{
				totalRoll -= rotationStepSize;
			}
			if (pKeyboardState[SDL_SCANCODE_E])
			{
				totalRoll += rotationStepSize;
			}*/

			//Mouse Input
			int mouseX{}, mouseY{};
			const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);
			if (mouseState == SDL_BUTTON(1) && mouseX > 0)
			{
				totalYaw += rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(1) && mouseX < 0)
			{
				totalYaw -= rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(1) && mouseY > 0)
			{
				totalPitch -= rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(1) && mouseY < 0)
			{
				totalPitch += rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(2) && mouseY > 0)
			{
				fovAngle += foVStepSize;
				fov = tanf((fovAngle * static_cast<float>(M_PI) / 180.f) / 2.f);

				if (fovAngle > foVMax)
				{
					fovAngle = foVMax;
				}
			}
			if (mouseState == SDL_BUTTON(2) && mouseY < 0)
			{
				fovAngle -= foVStepSize;
				fov = tanf((fovAngle * static_cast<float>(M_PI) / 180.f) / 2.f);

				if (fovAngle < foVMin)
				{
					fovAngle = foVMin;
				}
			}
			//assert(false && "Not Implemented Yet");
			//Update Matrices
			CalculateViewMatrix();
			CalculateProjectionMatrix(); //Try to optimize this - should only be called once or when fov/aspectRatio changes
		}
	};
}
