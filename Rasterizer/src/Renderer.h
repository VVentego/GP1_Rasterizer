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
		ColorRGB PixelShading(const Vertex_Out& v);

		bool SaveBufferToImage() const;

		void VertexTransformationFunction(std::vector<Mesh>& mesh) const;

		void NDCToScreenSpace(const std::vector <Vertex_Out>& vertices_in, std::vector<Vector2>& screenSpace_out) const;

		void ChangeRenderingMode();
		
	private:
		SDL_Window* m_pWindow{};

		SDL_Surface* m_pFrontBuffer{ nullptr };
		SDL_Surface* m_pBackBuffer{ nullptr };
		uint32_t* m_pBackBufferPixels{};
		Mesh m_pVehicleMesh{};
		Texture* m_pTexture{ nullptr };

		std::vector<Mesh> meshes_world{};

		float* m_pDepthBufferPixels{};

		Camera m_Camera{};

		int m_Width{};
		int m_Height{};
		float m_AspectRatio{};

		enum RenderingState
		{
			Color,
			DepthBuffer
		};

		RenderingState m_RenderingMode{ Color };

	};
}
