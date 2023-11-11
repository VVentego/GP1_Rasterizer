//External includes
#include "SDL.h"
#include "SDL_surface.h"

//Project includes
#include "Renderer.h"
#include "Maths.h"
#include "Texture.h"
#include "Utils.h"

using namespace dae;

Renderer::Renderer(SDL_Window* pWindow) :
	m_pWindow(pWindow)
{
	//Initialize
	SDL_GetWindowSize(pWindow, &m_Width, &m_Height);

	//Create Buffers
	m_pFrontBuffer = SDL_GetWindowSurface(pWindow);
	m_pBackBuffer = SDL_CreateRGBSurface(0, m_Width, m_Height, 32, 0, 0, 0, 0);
	m_pBackBufferPixels = (uint32_t*)m_pBackBuffer->pixels;

	//m_pDepthBufferPixels = new float[m_Width * m_Height];

	//Initialize Camera
	m_Camera.Initialize(60.f, { .0f,.0f,-10.f });
}

Renderer::~Renderer()
{
	//delete[] m_pDepthBufferPixels;
}

void Renderer::Update(Timer* pTimer)
{
	m_Camera.Update(pTimer);
}

void Renderer::Render()
{
	//@START

	//define triangle - vertices in NDC space
	std::vector<Vertex> vertices_dc
	{
		{{0.f, .5f, 1.f}},
		{{ .5f, -.5f, 1.f }},
		{{ -.5f, -.5f, 1.f }},
	};
	
	std::vector<Vertex> vertices_world
	{
		{{0.f, 2.f, 0.f}},
		{{1.f, .0f, .0f}},
		{{-1.f, 0.f, .0f}},
	};

	VertexTransformationFunction(vertices_dc, vertices_world);

	//Lock BackBuffer
	SDL_LockSurface(m_pBackBuffer);

	ColorRGB finalColor{ 0.f,0.f,0.f };

	//RENDER LOGIC
	for (int px{}; px < m_Width; ++px)
	{
		for (int py{}; py < m_Height; ++py)
		{
			float gradient = px / static_cast<float>(m_Width);
			gradient += py / static_cast<float>(m_Width);
			gradient /= 2.0f;

			const Vector3& pixel{ px + .5f, py + .5f, 1.f };

			const Vector3 edgeV0V1 = vertices_world[1].position - vertices_world[0].position;
			const Vector3 edgeV0V2 = vertices_world[2].position - vertices_world[0].position;
			Vector3 normal = Vector3::Cross(edgeV0V1, edgeV0V2).Normalized();

				const Vector3& P{ pixel - vertices_world[0].position };

				Vector3 e{ vertices_world[1].position - vertices_world[0].position};
				Vector3 p2{ P - vertices_world[0].position};

				if (Vector3::Dot(Vector3::Cross(e, p2), normal) < 0) finalColor = { 0,0,0 };

				e = vertices_world[2].position - vertices_world[1].position;
				p2 = P - vertices_world[1].position;

				if (Vector3::Dot(Vector3::Cross(e, p2), normal) < 0) finalColor = { 0,0,0 };

				e = vertices_world[0].position - vertices_world[2].position;
				p2 = P - vertices_world[2].position;

				if (Vector3::Dot(Vector3::Cross(e, p2), normal) < 0) finalColor = { 0,0,0 };

				else finalColor = { 1.f, 1.f, 1.f };
			//ColorRGB finalColor{ gradient, gradient, gradient };

			//Update Color in Buffer
			finalColor.MaxToOne();

			m_pBackBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBackBuffer->format,
				static_cast<uint8_t>(finalColor.r * 255),
				static_cast<uint8_t>(finalColor.g * 255),
				static_cast<uint8_t>(finalColor.b * 255));
		}
	}

	//@END
	//Update SDL Surface
	SDL_UnlockSurface(m_pBackBuffer);
	SDL_BlitSurface(m_pBackBuffer, 0, m_pFrontBuffer, 0);
	SDL_UpdateWindowSurface(m_pWindow);
}

void Renderer::VertexTransformationFunction(const std::vector<Vertex>& vertices_in, std::vector<Vertex>& vertices_out) const
{
	Matrix viewMatrix = m_Camera.viewMatrix;

	if(vertices_out.size() < vertices_in.size())
	vertices_out.resize(vertices_in.size());

	//Todo > W1 Projection Stage
	for (uint64_t i{}; i < vertices_in.size(); ++i)
	{
		vertices_out[i].position = viewMatrix.TransformPoint(vertices_in[i].position);

		//perspective divide
		vertices_out[i].position.x = vertices_in[i].position.x / vertices_in[i].position.z;
		vertices_out[i].position.y = vertices_in[i].position.y / vertices_in[i].position.z;
		vertices_out[i].position.z = vertices_in[i].position.z;

		//aspect ratio
		vertices_out[i].position.x /= m_AspectRatio * m_Camera.fov;
		vertices_out[i].position.y /= m_Camera.fov;

		vertices_out[i].position.x = ((vertices_out[i].position.x + 1) / 2) * m_Width;
		vertices_out[i].position.y = ((1 - vertices_out[i].position.y) / 2) * m_Height;
	}

}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}
