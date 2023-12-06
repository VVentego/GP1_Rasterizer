#pragma once

#include <cstdint>
#include <vector>
#include "DataTypes.h"
#include "Camera.h"

struct SDL_Window;
struct SDL_Surface;

namespace dae
{
	class Texture;
	struct Mesh;
	struct Vertex;
	class Timer;
	class Scene;
	class BRDFs;

	class Renderer final
	{
	public:
		Renderer(SDL_Window* pWindow);
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer(Renderer&&) noexcept = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer& operator=(Renderer&&) noexcept = delete;

		void Update(Timer* pTimer);
		void Render();
		ColorRGB PixelShading(const Mesh& mesh, const int index, const Vector2& interpolatedUV, const Vector3& interpolatedNormal, const Vector3& interpolatedTangent, const Vector3& interpolatedViewDirection);

		bool SaveBufferToImage() const;

		void VertexTransformationFunction(std::vector<Mesh>& mesh) const;

		void NDCToScreenSpace(const std::vector <Vertex_Out>& vertices_in, std::vector<Vector2>& screenSpace_out) const;

		void ToggleDepthBuffer();
		void ChangeRenderingMode();
		void SetRotation();
		void ToggleNormalMaps();
	private:
		SDL_Window* m_pWindow{};

		SDL_Surface* m_pFrontBuffer{ nullptr };
		SDL_Surface* m_pBackBuffer{ nullptr };
		uint32_t* m_pBackBufferPixels{};

		Mesh m_pVehicleMesh{};
		Texture* m_pVehicleDiffuse{ nullptr };
		Texture* m_pVehicleGloss{ nullptr };
		Texture* m_pVehicleNormal{ nullptr };
		Texture* m_pVehicleSpecular{ nullptr };

		std::vector<Mesh> meshes_world{};

		float* m_pDepthBufferPixels{};

		Camera m_Camera{};

		int m_Width{};
		int m_Height{};
		float m_AspectRatio{};

		enum RenderingState
		{
			Combined,
			ObservedArea,
			Specular,
			Diffuse
		};

		bool m_DoRotate{ true };
		bool m_UseNormalMaps{ true };
		RenderingState m_RenderingMode{ Combined };
		int m_RenderingModeInt{};
		bool m_UseDepthBuffer{ false };

		ColorRGB GetRadiance(const Light& light, const Vector3& target);
	};
}

