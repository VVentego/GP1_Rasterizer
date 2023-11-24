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
	m_Camera.Initialize(60.f, { .0f,.0f,-10.f }, m_AspectRatio);

	if (!Utils::ParseOBJ("resources/tuktuk.obj", m_pTukTukMesh.vertices, m_pTukTukMesh.indices))
		std::cout << "Model failed to load!" << std::endl;

	m_pTukTukMesh.primitiveTopology = PrimitiveTopology::TriangleList;

	meshes_world.push_back(m_pTukTukMesh);

	m_pTexture = Texture::LoadFromFile("resources/tuktuk.png");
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
	//std::vector<Mesh> meshes_world
	//{
	//	Mesh
	//	{
	//		{
	//			Vertex{ { -3.f, 3.f, -2.f }, { colors::White }, { 0.f, 0.f } },
	//				Vertex{ { 0.f, 3.f, -2.f } , {colors::White}, {.5f, .0f} },
	//				Vertex{ { 3.f, 3.f, -2.f } , {colors::White}, {1.f, 0.f} },
	//				Vertex{ { -3.f, 0.f, -2.f }, {colors::White}, {0.f, .5f} },
	//				Vertex{ { 0.f, 0.f, -2.f } , {colors::White}, {.5f, .5f} },
	//				Vertex{ { 3.f, 0.f, -2.f } , {colors::White}, {1.f, .5f} },
	//				Vertex{ { -3.f, -3.f, -2.f } , {colors::White}, {.0f, 1.f} },
	//				Vertex{ { 0.f, -3.f, -2.f }, {colors::White}, {.5f, 1.f} },
	//				Vertex{ { 3.f, -3.f, -2.f }, {colors::White}, {1.f, 1.f} }
	//		},
	//		{
	//		3, 0, 4, 1, 5, 2,
	//		2, 6,
	//		6, 3, 7, 4, 8, 5,
	//		},
	//		PrimitiveTopology::TriangleStrip
	//	},

	//	/*Mesh
	//	{
	//		{
	//		Vertex{ { -3.f, 3.f, -2.f } },
	//		Vertex{ { 0.f, 3.f, -2.f } },
	//		Vertex{ { 3.f, 3.f, -2.f } },
	//		Vertex{ { -3.f, 0.f, -2.f } },
	//		Vertex{ { 0.f, 0.f, -2.f } },
	//		Vertex{ { 3.f, 0.f, -2.f } },
	//		Vertex{ { -3.f, -3.f, -2.f } },
	//		Vertex{ { 0.f, -3.f, -2.f } },
	//		Vertex{ { 3.f, -3.f, -2.f } }
	//	},
	//		{
	//		3, 0, 1,	1, 4, 3,	 4, 1, 2,
	//		2, 5, 4,	6, 3, 4,	 4, 7, 6,
	//		7, 4, 5,	5, 8, 7
	//	},
	//	PrimitiveTopology::TriangleList
	//	}*/
	//};

	VertexTransformationFunction(meshes_world);

	SDL_FillRect(m_pBackBuffer, NULL, 6579300);

	std::fill_n(m_pDepthBufferPixels, m_Width * m_Height, FLT_MAX);

	std::vector<std::vector<Vector2>> meshesScreenSpace{};
	if (meshesScreenSpace.size() != meshes_world.size())
	{
		meshesScreenSpace.resize(meshes_world.size());
	}

	for (size_t i{}; i < meshes_world.size(); ++i)
	{
		NDCToScreenSpace(meshes_world[i].vertices_out, meshesScreenSpace[i]);
	}
	//Lock BackBuffer
	SDL_LockSurface(m_pBackBuffer);

	ColorRGB finalColor{ 0.f,0.f,0.f };

	for (size_t t{}; t < meshesScreenSpace.size(); ++t)
	{
		for (size_t i{}; i < (meshes_world[t].primitiveTopology == PrimitiveTopology::TriangleList ? meshes_world[t].indices.size() / 3 : meshes_world[t].indices.size() - 2); ++i)
		{
			size_t i0{}, i1{}, i2{};

			if (meshes_world[t].primitiveTopology == PrimitiveTopology::TriangleStrip)
			{
				if (i % 2 == 0)
				{
					i0 = i;
					i1 = i + 1;
					i2 = i + 2;
				}
				else
				{
					i0 = i;
					i1 = i + 2;
					i2 = i + 1;
				}
			}
			else
			{
				i0 = i * 3;
				i1 = i * 3 + 1;
				i2 = i * 3 + 2;
			}

			const Vector2& v0{ meshesScreenSpace[t][meshes_world[t].indices[i0]] };
			const Vector2& v1{ meshesScreenSpace[t][meshes_world[t].indices[i1]] };
			const Vector2& v2{ meshesScreenSpace[t][meshes_world[t].indices[i2]] };

			//if triangles are outside bounding boxes don't check them
			//Boundingbox
			int leftBound{ int(std::min(std::min(v0.x, v1.x), v2.x)) };
			int rightBound{ int(std::max(std::max(v0.x, v1.x), v2.x)) };
			int topBound{ int(std::min(std::min(v0.y, v1.y), v2.y)) };
			int bottomBound{ int(std::max(std::max(v0.y, v1.y), v2.y)) };

			leftBound = std::clamp(leftBound, 0, m_Width - 1);
			rightBound = std::clamp(rightBound, 0, m_Width - 1);
			topBound = std::clamp(topBound, 0, m_Height - 1);
			bottomBound = std::clamp(bottomBound, 0, m_Height - 1);

			for (int px{ leftBound }; px < rightBound; ++px)
			{
				for (int py{ topBound }; py < bottomBound; ++py)
				{
					const Vector2& pixel{ px + .5f, py + .5f };

					const Vector2& edgeV0V1 = v1 - v0;
					const Vector2& edgeV1V2 = v2 - v1;
					const Vector2& edgeV2V0 = v0 - v2;

					const float areaTriangle{ Vector2::Cross(edgeV2V0, edgeV0V1) };

					if (abs(areaTriangle) <= FLT_EPSILON) continue;

					Vector2 p2{ pixel - v0 };
					const float v2Weight = Vector2::Cross(edgeV0V1, p2);

					if (v2Weight < 0) continue;

					p2 = pixel - v1;
					const float v0Weight = Vector2::Cross(edgeV1V2, p2);

					if (v0Weight < 0) continue;

					p2 = pixel - v2;
					const float v1Weight = Vector2::Cross(edgeV2V0, p2);

					if (v1Weight < 0) continue;

					const float w0 = v0Weight / areaTriangle;
					const float w1 = v1Weight / areaTriangle;
					const float w2 = v2Weight / areaTriangle;

					//original z values
					const float v0Z{ meshes_world[t].vertices_out[meshes_world[t].indices[i0]].position.z };
					const float v1Z{ meshes_world[t].vertices_out[meshes_world[t].indices[i1]].position.z };
					const float v2Z{ meshes_world[t].vertices_out[meshes_world[t].indices[i2]].position.z };

					//viewspace w values
					const float v0W{ meshes_world[t].vertices_out[meshes_world[t].indices[i0]].position.w };
					const float v1W{ meshes_world[t].vertices_out[meshes_world[t].indices[i1]].position.w };
					const float v2W{ meshes_world[t].vertices_out[meshes_world[t].indices[i2]].position.w };

					//Interpolated z values
					float z0 = w0 / v0Z;
					float z1 = w1 / v1Z;
					float z2 = w2 / v2Z;

					//Interpolated w values
					float wCoord0 = w0 / v0W;
					float wCoord1 = w1 / v1W;
					float wCoord3 = w2 / v2W;

					//Final depth value
					float depth = 1.f / (z0 + z1 + z2);

					//Final w value
					float finalW = 1.f / (wCoord0 + wCoord1 + wCoord3);

					const int pixelIndex{ py * m_Width + px };
					if (depth < m_pDepthBufferPixels[pixelIndex])
					{
						m_pDepthBufferPixels[pixelIndex] = depth;

						const Vector2& vertexUv0{ meshes_world[t].vertices_out[meshes_world[t].indices[i0]].uv };
						const Vector2& vertexUv1{ meshes_world[t].vertices_out[meshes_world[t].indices[i1]].uv };
						const Vector2& vertexUv2{ meshes_world[t].vertices_out[meshes_world[t].indices[i2]].uv };

						Vector2 uV1 = ((vertexUv0 / v0W) * w0);
						Vector2 uV2 = ((vertexUv1 / v1W) * w1);
						Vector2 uV3 = ((vertexUv2 / v2W) * w2);

						Vector2 interpolatedUV = (uV1 + uV2 + uV3) * finalW;

						switch (m_RenderingMode)
						{
						case RenderingState::Color:
							finalColor = m_pTexture->Sample(interpolatedUV);

							//Update Color in Buffer
							finalColor.MaxToOne();
							break;
						case RenderingState::DepthBuffer:
							float remappedDepth = Remap(depth, 0.f, 1.f, 0.1f, .8f);
							finalColor = { remappedDepth, remappedDepth, remappedDepth };
							finalColor.MaxToOne();
							break;
						}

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

void Renderer::VertexTransformationFunction(std::vector<Mesh>& mesh) const
{

	for(Mesh& m : mesh)
	{
	
		const Matrix worldViewProjection = m.worldMatrix * m_Camera.viewMatrix * m_Camera.projectionMatrix;
		
		if (m.vertices_out.size() < m.vertices.size())
			m.vertices_out.resize(m.vertices.size());

		//Todo > W1 Projection Stage
		for (uint64_t i{}; i < m.vertices.size(); ++i)
		{
			Vector4 vertexIn{ m.vertices[i].position.x,
			m.vertices[i].position.y,
			m.vertices[i].position.z,
			1 };

			m.vertices_out[i].position = worldViewProjection.TransformPoint(vertexIn);
			m.vertices_out[i].color = m.vertices[i].color;

			//aspect ratio
			//m.vertices_out[i].position.x /= m_AspectRatio * m_Camera.fov;
			//m.vertices_out[i].position.y /= m_Camera.fov;

			//perspective divide
			if (m.vertices_out[i].position.w != 0)
			{
				m.vertices_out[i].position.x /= m.vertices_out[i].position.w;
				m.vertices_out[i].position.y /= m.vertices_out[i].position.w;
				m.vertices_out[i].position.z /= m.vertices_out[i].position.w;
				m.vertices_out[i].position.w = m.vertices_out[i].position.w;
			}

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

void dae::Renderer::ChangeRenderingMode()
{
	switch (m_RenderingMode)
	{
	case RenderingState::Color:
		m_RenderingMode = DepthBuffer;
		break;
	case RenderingState::DepthBuffer:
		m_RenderingMode = Color;
		break;
	}
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}