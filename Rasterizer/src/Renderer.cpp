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

	m_pTexture = Texture::LoadFromFile("resources/uv_grid_2.png");
	//OptimiseTriangleIndex(meshes_world[i].indices);
}

Renderer::~Renderer()
{
	delete[] m_pDepthBufferPixels;
	delete m_pTexture;

	m_pTexture = nullptr;
}

void Renderer::Update(Timer* pTimer)
{
	m_Camera.Update(pTimer);
}

void Renderer::Render()
{
	//@START

	/*define triangle - vertices in NDC space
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
	};*/
	//Define Mesh
	std::vector<Mesh> meshes_world
	{
		Mesh
		{
			{
				Vertex{ { -3.f, 3.f, -2.f }, { colors::White }, { 0.f, 0.f } },
					Vertex{ { 0.f, 3.f, -2.f } , {colors::White}, {.5f, .0f} },
					Vertex{ { 3.f, 3.f, -2.f } , {colors::White}, {1.f, 0.f} },
					Vertex{ { -3.f, 0.f, -2.f }, {colors::White}, {0.f, .5f} },
					Vertex{ { 0.f, 0.f, -2.f } , {colors::White}, {.5f, .5f} },
					Vertex{ { 3.f, 0.f, -2.f } , {colors::White}, {1.f, .5f} },
					Vertex{ { -3.f, -3.f, -2.f} , {colors::White}, {1.f, .5f} },
					Vertex{ { 0.f, -3.f, -2.f }, {colors::White}, {.5f, 1.f} },
					Vertex{ { 3.f, -3.f, -2.f }, {colors::White}, {1.f, 1.f} }
			},
			{
			3, 0, 4, 1, 5, 2,
			2, 6,
			6, 3, 7, 4, 8, 5,
			},
			PrimitiveTopology::TriangleStrip
		},

		/*Mesh
		{
			{
			Vertex{ { -3.f, 3.f, -2.f } },
			Vertex{ { 0.f, 3.f, -2.f } },
			Vertex{ { 3.f, 3.f, -2.f } },
			Vertex{ { -3.f, 0.f, -2.f } },
			Vertex{ { 0.f, 0.f, -2.f } },
			Vertex{ { 3.f, 0.f, -2.f } },
			Vertex{ { -3.f, -3.f, -2.f } },
			Vertex{ { 0.f, -3.f, -2.f } },
			Vertex{ { 3.f, -3.f, -2.f } }
		},
			{
			3, 0, 1,	1, 4, 3,	 4, 1, 2,
			2, 5, 4,	6, 3, 4,	 4, 7, 6,
			7, 4, 5,	5, 8, 7
		},
		PrimitiveTopology::TriangleList
		}*/
	};

	VertexTransformationFunction(meshes_world);

	SDL_FillRect(m_pBackBuffer, NULL, 6579300);

	std::fill_n(m_pDepthBufferPixels, m_Width * m_Height, FLT_MAX);

	std::vector<std::vector<Vector2>> triangleScreenSpace{};
	if (triangleScreenSpace.size() != meshes_world.size())
	{
		triangleScreenSpace.resize(meshes_world.size());
	}

	for (size_t i{}; i < meshes_world.size(); ++i)
	{
		NDCToScreenSpace(meshes_world[i].vertices_out, triangleScreenSpace[i]);
	}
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
			for (size_t t{}; t < triangleScreenSpace.size(); ++t)
			{
				if (!BoundingBoxTest(triangleScreenSpace[t], pixel)) continue;

				if (meshes_world[t].primitiveTopology == PrimitiveTopology::TriangleStrip)
				{
					for (int i{}; i < meshes_world[t].indices.size() - 2; ++i)
					{
						if (i % 2 == 0)
						{
							const Vector2& edgeV0V1 = triangleScreenSpace[t][meshes_world[t].indices[i + 1]] - triangleScreenSpace[t][meshes_world[t].indices[i]];
							const Vector2& edgeV1V2 = triangleScreenSpace[t][meshes_world[t].indices[i + 2]] - triangleScreenSpace[t][meshes_world[t].indices[i + 1]];
							const Vector2& edgeV2V0 = triangleScreenSpace[t][meshes_world[t].indices[i]] - triangleScreenSpace[t][meshes_world[t].indices[i + 2]];

							Vector2 p2{ pixel - triangleScreenSpace[t][meshes_world[t].indices[i]] };
							const float v2Weight = Vector2::Cross(edgeV0V1, p2);

							if (v2Weight <= 0) continue;

							p2 = pixel - triangleScreenSpace[t][meshes_world[t].indices[i + 1]];
							const float v0Weight = Vector2::Cross(edgeV1V2, p2);

							if (v0Weight <= 0) continue;

							p2 = pixel - triangleScreenSpace[t][meshes_world[t].indices[i + 2]];
							const float v1Weight = Vector2::Cross(edgeV2V0, p2);

							if (v1Weight <= 0) continue;

							const float totalTriangleArea{ v0Weight + v1Weight + v2Weight };
							float w0 = v0Weight / totalTriangleArea;
							float w1 = v1Weight / totalTriangleArea;
							float w2 = v2Weight / totalTriangleArea;

							//Interpolated z values
							float z1 = w0 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i]].position.z);
							float z2 = w1 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].position.z);
							float z3 = w2 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].position.z);

							//Final depth value
							float depth = 1.f / (z1 + z2 + z3);

							const int pixelIndex{ py * m_Width + px };
							if (depth < m_pDepthBufferPixels[pixelIndex])
							{
								m_pDepthBufferPixels[pixelIndex] = depth;

								Vector2 uV1 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i]].position.z) * w0);
								Vector2 uV2 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].position.z) * w1);
								Vector2 uV3 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].position.z) * w2);

								Vector2 interpolatedUV = (uV1 + uV2 + uV3) * depth;

								finalColor = m_pTexture->Sample(interpolatedUV);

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
							const Vector2& edgeV0V1 = triangleScreenSpace[t][meshes_world[t].indices[i + 2]] - triangleScreenSpace[t][meshes_world[t].indices[i]];
							const Vector2& edgeV1V2 = triangleScreenSpace[t][meshes_world[t].indices[i + 1]] - triangleScreenSpace[t][meshes_world[t].indices[i + 2]];
							const Vector2& edgeV2V0 = triangleScreenSpace[t][meshes_world[t].indices[i]] - triangleScreenSpace[t][meshes_world[t].indices[i + 1]];

							Vector2 p2{ pixel - triangleScreenSpace[t][meshes_world[t].indices[i]] };
							const float v2Weight = Vector2::Cross(edgeV0V1, p2);

							if (v2Weight <= 0) continue;

							p2 = pixel - triangleScreenSpace[t][meshes_world[t].indices[i + 2]];
							const float v0Weight = Vector2::Cross(edgeV1V2, p2);

							if (v0Weight <= 0) continue;

							p2 = pixel - triangleScreenSpace[t][meshes_world[t].indices[i + 1]];
							const float v1Weight = Vector2::Cross(edgeV2V0, p2);

							if (v1Weight <= 0) continue;

							const float totalTriangleArea{ v0Weight + v1Weight + v2Weight };
							float w0 = v0Weight / totalTriangleArea;
							float w1 = v1Weight / totalTriangleArea;
							float w2 = v2Weight / totalTriangleArea;

							//Interpolated z values
							float z1 = w0 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i]].position.z);
							float z2 = w1 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].position.z);
							float z3 = w2 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].position.z);

							//Final depth value
							float depth = 1.f / (z1 + z2 + z3);

							const int pixelIndex{ py * m_Width + px };
							if (depth < m_pDepthBufferPixels[pixelIndex])
							{
								m_pDepthBufferPixels[pixelIndex] = depth;

								Vector2 uV1 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i]].position.z) * w0);
								Vector2 uV2 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].position.z) * w1);
								Vector2 uV3 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].position.z) * w2);

								Vector2 interpolatedUV = (uV1 + uV2 + uV3) * depth;

								finalColor = m_pTexture->Sample(interpolatedUV);

								//Update Color in Buffer
								finalColor.MaxToOne();

								m_pBackBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBackBuffer->format,
									static_cast<uint8_t>(finalColor.r * 255),
									static_cast<uint8_t>(finalColor.g * 255),
									static_cast<uint8_t>(finalColor.b * 255));
							}
						}


						//float depth = pixelBarycentric.z;

						//const int pixelIndex{ py * m_Width + px };
						//if (depth < m_pDepthBufferPixels[pixelIndex])
						//{
						//	m_pDepthBufferPixels[pixelIndex] = depth;

						//	Vector2 interpolatedUV{};
						//	if (i % 2 == 0) interpolatedUV = meshes_world[t].vertices_out[meshes_world[t].indices[i]].uv * w0 + meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].uv * w1 + meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].uv * w2;

						//	else interpolatedUV = meshes_world[t].vertices_out[meshes_world[t].indices[i]].uv * w0 + meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].uv * w1 + meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].uv * w2;

						//	finalColor = m_pTexture->Sample(interpolatedUV);

						//	//Update Color in Buffer
						//	finalColor.MaxToOne();

						//	m_pBackBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBackBuffer->format,
						//		static_cast<uint8_t>(finalColor.r * 255),
						//		static_cast<uint8_t>(finalColor.g * 255),
						//		static_cast<uint8_t>(finalColor.b * 255));
						//}
					}
				}

				if (meshes_world[t].primitiveTopology == PrimitiveTopology::TriangleList)
				{
					for (int i{}; i < meshes_world[t].indices.size() - 2; i += 3)
					{
						const Vector2& edgeV0V1 = triangleScreenSpace[t][meshes_world[t].indices[i + 1]] - triangleScreenSpace[t][meshes_world[t].indices[i]];
						const Vector2& edgeV1V2 = triangleScreenSpace[t][meshes_world[t].indices[i + 2]] - triangleScreenSpace[t][meshes_world[t].indices[i + 1]];
						const Vector2& edgeV2V0 = triangleScreenSpace[t][meshes_world[t].indices[i]] - triangleScreenSpace[t][meshes_world[t].indices[i + 2]];

						Vector2 p2{ pixel - triangleScreenSpace[t][meshes_world[t].indices[i]] };
						const float v2Weight = Vector2::Cross(edgeV0V1, p2);

						if (v2Weight < 0) continue;

						p2 = pixel - triangleScreenSpace[t][meshes_world[t].indices[i + 1]];
						const float v0Weight = Vector2::Cross(edgeV1V2, p2);

						if (v0Weight < 0) continue;

						p2 = pixel - triangleScreenSpace[t][meshes_world[t].indices[i + 2]];
						const float v1Weight = Vector2::Cross(edgeV2V0, p2);

						if (v1Weight < 0) continue;

						const float totalTriangleArea{ v0Weight + v1Weight + v2Weight };
						const float w0 = v0Weight / totalTriangleArea;
						const float w1 = v1Weight / totalTriangleArea;
						const float w2 = v2Weight / totalTriangleArea;

						//Interpolated z values
						float z1 = w0 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i]].position.z);
						float z2 = w1 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].position.z);
						float z3 = w2 * (1.f / meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].position.z);

						//Final depth value
						float depth = 1.f / (z1 + z2 + z3);


						const int pixelIndex{ py * m_Width + px };

						if (depth < m_pDepthBufferPixels[pixelIndex])
						{
							m_pDepthBufferPixels[pixelIndex] = depth;

							Vector2 uV1 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i]].position.z) * w0);
							Vector2 uV2 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i + 1]].position.z) * w1);
							Vector2 uV3 = ((meshes_world[t].vertices_out[meshes_world[t].indices[i + 2]].uv / meshes_world[t].vertices_out[meshes_world[t].indices[i  + 2]].position.z) * w2);

							Vector2 interpolatedUV = (uV1 + uV2 + uV3) * depth;

							finalColor = m_pTexture->Sample(interpolatedUV);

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
	}

	//@END
	//Update SDL Surface
	SDL_UnlockSurface(m_pBackBuffer);
	SDL_BlitSurface(m_pBackBuffer, 0, m_pFrontBuffer, 0);
	SDL_UpdateWindowSurface(m_pWindow);
}

void Renderer::VertexTransformationFunction(std::vector<Mesh>& mesh) const
{
	for(Mesh& m : mesh)
	{
		if (m.vertices_out.size() < m.vertices.size())
			m.vertices_out.resize(m.vertices.size());

		//Todo > W1 Projection Stage
		for (uint64_t i{}; i < m.vertices.size(); ++i)
		{
			m.vertices_out[i].position = m_Camera.viewMatrix.TransformPoint(m.vertices[i].position);
			m.vertices_out[i].color = m.vertices[i].color;

			//aspect ratio
			m.vertices_out[i].position.x /= m_AspectRatio * m_Camera.fov;
			m.vertices_out[i].position.y /= m_Camera.fov;

			//perspective divide
			if (m.vertices_out[i].position.z != 0)
			{
				m.vertices_out[i].position.x = m.vertices_out[i].position.x / m.vertices_out[i].position.z;
				m.vertices_out[i].position.y = m.vertices_out[i].position.y / m.vertices_out[i].position.z;
			}

			m.vertices_out[i].position.z = m.vertices_out[i].position.z;
			m.vertices_out[i].uv = m.vertices[i].uv;
		}
	}
}

void Renderer::NDCToScreenSpace(const std::vector <Vertex_Out>& vertices_in, std::vector<Vector2>& screenSpace_out) const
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

//void Renderer::OptimiseTriangleIndex(std::vector<int>& triangleIndices)
//{
//	std::vector<int> temp;
//	int triangleCount{ 1 };
//	const size_t triangleVecSize{ meshes_world[i].indices.size() };
//	for (size_t i{ 3 }; i < triangleVecSize; i += 3)
//	{
//		if (triangleCount % 2 == 0)
//		{
//			++triangleCount;
//			continue;
//		}
//
//		std::swap(triangleIndices[i + 1], triangleIndices[i + 2]);
//
//		++triangleCount;
//	}
//
//	temp.reserve(triangleVecSize);
//	for (size_t i{}; i < triangleVecSize; i += 3)
//	{
//		if (i + 3 >= meshes_world[i].indices.size())
//		{
//			temp.emplace_back(triangleIndices[i]);
//			temp.emplace_back(triangleIndices[i + 1]);
//			temp.emplace_back(triangleIndices[i + 2]);
//			break;
//		}
//
//		if (triangleIndices[i + 1] == triangleIndices[i + 3] &&
//			triangleIndices[i + 2] == triangleIndices[i + 4])
//		{
//			temp.emplace_back(triangleIndices[i]);
//			continue;
//		}
//
//
//		if (triangleIndices[i + 1] == triangleIndices[i + 4] &&
//			triangleIndices[i + 2] == triangleIndices[i + 5])
//		{
//			temp.emplace_back(triangleIndices[i]);
//			continue;
//		}
//
//		temp.emplace_back(triangleIndices[i]);
//		temp.emplace_back(triangleIndices[i + 1]);
//		temp.emplace_back(triangleIndices[i + 2]);
//	}
//	triangleIndices.clear();
//	triangleIndices.resize(temp.size());
//	triangleIndices = temp;
//}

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