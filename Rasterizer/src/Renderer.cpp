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
	m_AspectRatio = static_cast<float>(m_Width) / m_Height;

	//Create Buffers
	m_pFrontBuffer = SDL_GetWindowSurface(pWindow);
	m_pBackBuffer = SDL_CreateRGBSurface(0, m_Width, m_Height, 32, 0, 0, 0, 0);
	m_pBackBufferPixels = (uint32_t*)m_pBackBuffer->pixels;

	m_pDepthBufferPixels = new float[m_Width * m_Height];

	//Initialize Camera
	m_Camera.Initialize(60.f, { .0f,.0f,-10.f });
}

Renderer::~Renderer()
{
	delete[] m_pDepthBufferPixels;
}

void Renderer::Update(Timer* pTimer)
{
	m_Camera.Update(pTimer);
}

void Renderer::Render()
{
	//@START

	//define triangle - vertices in NDC space
	std::vector<Vertex> vertices_ndc
	{
		{ { 0.f, .5f, 1.f }, { 1, 0, 0 } },
		{ { .5f, -.5f, 1.f }, { 0, 1, 0 } },
		{ { -.5f, -.5f, 1.f },{ 0, 0, 1} },
	};

	std::vector<Vertex> vertices_world
	{
		{{0.f, 2.f, 0.f}},
		{ {1.f, .0f, .0f} },
		{ {-1.f, 0.f, .0f} },
	};
	
	VertexTransformationFunction(vertices_world, vertices_ndc);

	std::fill_n(m_pDepthBufferPixels, sizeof(m_pDepthBufferPixels), FLT_MAX);

	std::vector<Vector2> triangleScreenSpace{};

	NDCToScreenSpace(vertices_ndc, triangleScreenSpace);

	const Vector2& edgeV0V1 = triangleScreenSpace[1] - triangleScreenSpace[0];
	const Vector2& edgeV1V2 = triangleScreenSpace[2] - triangleScreenSpace[1];
	const Vector2& edgeV2V0 = triangleScreenSpace[0] - triangleScreenSpace[2];

	//VertexTransformationFunction(vertices_world, vertices_ndc);

	//Lock BackBuffer
	SDL_LockSurface(m_pBackBuffer);

	ColorRGB finalColor{ 0.f,0.f,0.f };

	//RENDER LOGIC
	for (int px{}; px < m_Width; ++px)
	{
		for (int py{}; py < m_Height; ++py)
		{
			//float gradient = px / static_cast<float>(m_Width);
			//gradient += py / static_cast<float>(m_Width);
			//gradient /= 2.0f;

			const Vector2& pixel{ px + .5f, py + .5f };
			
			//Vector2 e{ triangleScreenSpace[1] - triangleScreenSpace[0] };
			Vector2 p2{ pixel - triangleScreenSpace[0] };
			const float v2Weight = Vector2::Cross(edgeV0V1, p2);

			if (v2Weight < 0)
			{
				finalColor = { 0,0,0 };
				continue;
			}

			//e = triangleScreenSpace[2] - triangleScreenSpace[1];
			p2 = pixel - triangleScreenSpace[1];
			const float v0Weight = Vector2::Cross(edgeV1V2, p2);

			if (v0Weight < 0)
			{
				finalColor = { 0,0,0 };
				continue;
			}

			//e = triangleScreenSpace[0] - triangleScreenSpace[2];
			p2 = pixel - triangleScreenSpace[2];
			const float v1Weight = Vector2::Cross(edgeV2V0, p2);

			if (v1Weight < 0)
			{
				finalColor = { 0,0,0 };
				continue;
			}

			const float totalTriangleArea{ v0Weight + v1Weight + v2Weight };
			const float w0 = v0Weight / totalTriangleArea;
			const float w1 = v1Weight / totalTriangleArea;
			const float w2 = v2Weight / totalTriangleArea;

			Vector3 pixelBarycentric{ v0Weight * vertices_ndc[0].position + 
				v1Weight * vertices_ndc[1].position + 
				v2Weight * vertices_ndc[2].position};

			finalColor = { vertices_ndc[0].color.r * w0, vertices_ndc[1].color.g * w1, vertices_ndc[2].color.b * w2};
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
	if (vertices_out.size() < vertices_in.size())
		vertices_out.resize(vertices_in.size());

	//Todo > W1 Projection Stage
	for (uint64_t i{}; i < vertices_in.size(); ++i)
	{
		vertices_out[i].position = m_Camera.viewMatrix.TransformPoint(vertices_in[i].position);

		//aspect ratio
		vertices_out[i].position.x /= m_AspectRatio * m_Camera.fov;
		vertices_out[i].position.y /= m_Camera.fov;

		//perspective divide
		if(vertices_out[i].position.z != 0)
		{
			vertices_out[i].position.x = vertices_out[i].position.x / vertices_out[i].position.z;
			vertices_out[i].position.y = vertices_out[i].position.y / vertices_out[i].position.z;
		}

		vertices_out[i].position.z = 1;
	}

}

void Renderer::NDCToScreenSpace(const std::vector <Vertex>& vertices_in, std::vector<Vector2>& screenSpace_out) const
{
	if (screenSpace_out.size() < vertices_in.size())
	{
		screenSpace_out.resize(vertices_in.size());
	}

	for (uint64_t i{}; i < vertices_in.size(); ++i)
	{
		screenSpace_out[i].x = ((vertices_in[i].position.x + 1.f) / 2.f) * m_Width;
		screenSpace_out[i].y = ((1.f - vertices_in[i].position.y) / 2.f) * m_Height;
	}
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}
