//External includes
#include "SDL.h"
#include "SDL_surface.h"

//Project includes
#include "Renderer.h"
#include "Maths.h"
#include "Texture.h"
#include "Utils.h"
#include <iostream>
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

	//OptimiseTriangleIndex(m_TriangleIndices);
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
	const std::vector<Vertex> vertices_world
	{
		{ { -3.f, 3.f, -2.f }, { 1, 1, 1 } },
		{ { 0.f, 3.f, -2.f }, { 1, 1, 1 } },
		{ { 3.f, 3.f, -2.f }, { 1, 1, 1 } },

		{ { -3.f, 0.f, -2.f }, { 1, 1, 1 } },
		{ { 0.f, 0.f, -2.f }, { 1, 1, 1 } },
		{ { 3.f, 0.f, -2.f }, { 1, 1, 1 } },
		
		{ { -3.f, -3.f, -2.f }, { 1, 1, 1 } },
		{ { 0.f, -3.f, -2.f }, { 1, 1, 1 } },
		{ { 3.f, -3.f, -2.f }, { 1, 1, 1 } },
	};

	std::vector<Vertex> vertices_ndc{};
	
	VertexTransformationFunction(vertices_world, vertices_ndc);

	SDL_FillRect(m_pBackBuffer, NULL, 6579300);

	std::fill_n(m_pDepthBufferPixels, m_Width * m_Height, FLT_MAX);

	std::vector<Vector2> triangleScreenSpace{};

	NDCToScreenSpace(vertices_ndc, triangleScreenSpace);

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
			
			//if triangles are outside bounding boxes don't check them
			if (!BoundingBoxTest(triangleScreenSpace, pixel)) continue;

			for(int i{}; i < m_TriangleIndices.size() - 2; ++i)
			{
				if (i % 2 == 0)
				{
					const Vector2& edgeV0V1 = triangleScreenSpace[m_TriangleIndices[i + 1]] - triangleScreenSpace[m_TriangleIndices[i]];
					const Vector2& edgeV1V2 = triangleScreenSpace[m_TriangleIndices[i + 2]] - triangleScreenSpace[m_TriangleIndices[i + 1]];
					const Vector2& edgeV2V0 = triangleScreenSpace[m_TriangleIndices[i]] - triangleScreenSpace[m_TriangleIndices[i + 2]];

					Vector2 p2{ pixel - triangleScreenSpace[m_TriangleIndices[i]] };
					const float v2Weight = Vector2::Cross(edgeV0V1, p2);

					if (v2Weight < 0) continue;

					p2 = pixel - triangleScreenSpace[m_TriangleIndices[i + 1]];
					const float v0Weight = Vector2::Cross(edgeV1V2, p2);

					if (v0Weight < 0) continue;

					p2 = pixel - triangleScreenSpace[m_TriangleIndices[i + 2]];
					const float v1Weight = Vector2::Cross(edgeV2V0, p2);

					if (v1Weight < 0) continue;

					const float totalTriangleArea{ v0Weight + v1Weight + v2Weight };
					const float w0 = v0Weight / totalTriangleArea;
					const float w1 = v1Weight / totalTriangleArea;
					const float w2 = v2Weight / totalTriangleArea;

					Vector3 pixelBarycentric{ v0Weight * vertices_ndc[m_TriangleIndices[i]].position +
						v1Weight * vertices_ndc[m_TriangleIndices[i + 1]].position +
						v2Weight * vertices_ndc[m_TriangleIndices[i + 2]].position };

					const float depth{ pixelBarycentric.z };

					const int pixelIndex{ py * m_Width + px };
					if (depth < m_pDepthBufferPixels[pixelIndex])
					{
						m_pDepthBufferPixels[pixelIndex] = depth;


						finalColor = { vertices_ndc[m_TriangleIndices[i]].color * w0 + vertices_ndc[m_TriangleIndices[i + 1]].color * w1 + vertices_ndc[m_TriangleIndices[i + 2]].color * w2 };

						//Update Color in Buffer
						finalColor.MaxToOne();

						m_pBackBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBackBuffer->format,
							static_cast<uint8_t>(finalColor.r * 255),
							static_cast<uint8_t>(finalColor.g * 255),
							static_cast<uint8_t>(finalColor.b * 255));
					}
				}
				else
				{
					const Vector2& edgeV0V1 = triangleScreenSpace[m_TriangleIndices[i + 2]] - triangleScreenSpace[m_TriangleIndices[i]];
					const Vector2& edgeV1V2 = triangleScreenSpace[m_TriangleIndices[i + 1]] - triangleScreenSpace[m_TriangleIndices[i + 2]];
					const Vector2& edgeV2V0 = triangleScreenSpace[m_TriangleIndices[i]] - triangleScreenSpace[m_TriangleIndices[i + 1]];

					Vector2 p2{ pixel - triangleScreenSpace[m_TriangleIndices[i]] };
					const float v2Weight = Vector2::Cross(edgeV0V1, p2);

					if (v2Weight < 0) continue;

					p2 = pixel - triangleScreenSpace[m_TriangleIndices[i + 2]];
					const float v0Weight = Vector2::Cross(edgeV1V2, p2);

					if (v0Weight < 0) continue;

					p2 = pixel - triangleScreenSpace[m_TriangleIndices[i + 1]];
					const float v1Weight = Vector2::Cross(edgeV2V0, p2);

					if (v1Weight < 0) continue;

					const float totalTriangleArea{ v0Weight + v1Weight + v2Weight };
					const float w0 = v0Weight / totalTriangleArea;
					const float w1 = v1Weight / totalTriangleArea;
					const float w2 = v2Weight / totalTriangleArea;

					Vector3 pixelBarycentric{ v0Weight * vertices_ndc[m_TriangleIndices[i]].position +
						v1Weight * vertices_ndc[m_TriangleIndices[i + 2]].position +
						v2Weight * vertices_ndc[m_TriangleIndices[i + 1]].position };

					const float depth{ pixelBarycentric.z };

					const int pixelIndex{ py * m_Width + px };
					if (depth < m_pDepthBufferPixels[pixelIndex])
					{
						m_pDepthBufferPixels[pixelIndex] = depth;


						finalColor = { vertices_ndc[m_TriangleIndices[i]].color * w0 + vertices_ndc[m_TriangleIndices[i + 2]].color * w1 + vertices_ndc[m_TriangleIndices[i + 2]].color * w2 };

						//Update Color in Buffer
						finalColor.MaxToOne();

						m_pBackBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBackBuffer->format,
							static_cast<uint8_t>(finalColor.r * 255),
							static_cast<uint8_t>(finalColor.g * 255),
							static_cast<uint8_t>(finalColor.b * 255));
					}
				}
			}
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
		vertices_out[i].color = vertices_in[i].color;

		//aspect ratio
		vertices_out[i].position.x /= m_AspectRatio * m_Camera.fov;
		vertices_out[i].position.y /= m_Camera.fov;

		//perspective divide
		if (vertices_out[i].position.z != 0)
		{
			vertices_out[i].position.x = vertices_out[i].position.x / vertices_out[i].position.z;
			vertices_out[i].position.y = vertices_out[i].position.y / vertices_out[i].position.z;
		}

		vertices_out[i].position.z = vertices_out[i].position.z;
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

void Renderer::OptimiseTriangleIndex(std::vector<int>& triangleIndices)
{
	std::vector<int> temp;
	int triangleCount{ 1 };
	const size_t triangleVecSize{ m_TriangleIndices.size() };
	for (size_t i{ 3 }; i < triangleVecSize; i += 3)
	{
		if (triangleCount % 2 == 0)
		{
			++triangleCount;
			continue;
		}

		std::swap(triangleIndices[i + 1], triangleIndices[i + 2]);

		++triangleCount;
	}

	temp.reserve(triangleVecSize);
	for (size_t i{}; i < triangleVecSize; i += 3)
	{
		if (i + 3 >= m_TriangleIndices.size())
		{
			temp.emplace_back(triangleIndices[i]);
			temp.emplace_back(triangleIndices[i + 1]);
			temp.emplace_back(triangleIndices[i + 2]);
			break;
		}

		if (triangleIndices[i + 1] == triangleIndices[i + 3] &&
			triangleIndices[i + 2] == triangleIndices[i + 4])
		{
			temp.emplace_back(triangleIndices[i]);
			continue;
		}


		if (triangleIndices[i + 1] == triangleIndices[i + 4] &&
			triangleIndices[i + 2] == triangleIndices[i + 5])
		{
			temp.emplace_back(triangleIndices[i]);
			continue;
		}

		temp.emplace_back(triangleIndices[i]);
		temp.emplace_back(triangleIndices[i + 1]);
		temp.emplace_back(triangleIndices[i + 2]);
	}
	triangleIndices.clear();
	triangleIndices.resize(temp.size());
	triangleIndices = temp;
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}

inline bool Renderer::BoundingBoxTest(const std::vector<Vector2>& vertices, const Vector2& pixel)
{
	Vector2 min{ vertices[0] }, max{ vertices[0] };

	for (Vector2 v : vertices)
	{
		min.x = std::min(v.x, min.x);
		min.y = std::min(v.y, min.y);

		max.x = std::max(v.x, max.x);
		max.y = std::max(v.y, max.y);

		if (max.x <= 0 || min.x >= m_Width - 1) return false;

		if (max.y <= 0 || min.y >= m_Height - 1) return false;
	}

	if (pixel.x < min.x || pixel.x > max.x) return false;

	if (pixel.y < min.y || pixel.y > max.y) return false;

	return true;
}