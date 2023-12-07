//External includes
#include "SDL.h"
#include "SDL_surface.h"

//Project includes
#include "Renderer.h"
#include "Maths.h"
#include "Texture.h"
#include "Utils.h"
#include <iostream>
#include "BRDFs.h"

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
	m_Camera.Initialize(45.f, { .0f, 5.f, -64.f }, m_AspectRatio);

	if (!Utils::ParseOBJ("../_resources/vehicle.obj", m_pVehicleMesh.vertices, m_pVehicleMesh.indices))
		std::cout << "Model failed to load!" << std::endl;

	m_pVehicleMesh.primitiveTopology = PrimitiveTopology::TriangleList;
	m_pVehicleDiffuse = Texture::LoadFromFile("../_resources/vehicle_diffuse.png");
	m_pVehicleGloss = Texture::LoadFromFile("../_resources/vehicle_gloss.png");
	m_pVehicleNormal = Texture::LoadFromFile("../_resources/vehicle_normal.png");
	m_pVehicleSpecular = Texture::LoadFromFile("../_resources/vehicle_specular.png");

	m_pVehicleMesh.diffuse_texture = m_pVehicleDiffuse;
	m_pVehicleMesh.glossiness_map = m_pVehicleGloss;
	m_pVehicleMesh.normal_map = m_pVehicleNormal;
	m_pVehicleMesh.specular_map = m_pVehicleSpecular;

	meshes_world.push_back(m_pVehicleMesh);
}

Renderer::~Renderer()
{
	delete[] m_pDepthBufferPixels;
	delete m_pVehicleDiffuse;
	delete m_pVehicleGloss;
	delete m_pVehicleNormal;
	delete m_pVehicleSpecular;

	m_pVehicleDiffuse = nullptr;
	m_pVehicleGloss = nullptr;
	m_pVehicleNormal = nullptr;
	m_pVehicleSpecular = nullptr;
}

void Renderer::Update(Timer* pTimer)
{
	m_Camera.Update(pTimer);

	if(m_DoRotate)
	{
		const auto yawAngle = (cos(pTimer->GetTotal()) + 1.f) / 2.f * PI_2;
		Matrix rotationTransform = Matrix::CreateRotationY(yawAngle);
		Matrix scaleTransform = Matrix::CreateScale({ 1.f, 1.f, 1.f });
		Matrix translationTransform = Matrix::CreateTranslation({ 0.f, 0.f, 50.f });

		meshes_world[0].worldMatrix = { scaleTransform * rotationTransform * translationTransform };
	}
}

void Renderer::Render()
{
	//@START
	VertexTransformationFunction(meshes_world);

	SDL_FillRect(m_pBackBuffer, NULL, 6579300);
	SDL_LockSurface(m_pBackBuffer);
	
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

	ColorRGB finalColor{ };
	const ColorRGB& ambient{ .03f, .03f, .03f };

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
			
			const Vector3& v0World{ meshes_world[t].vertices_out[meshes_world[t].indices[i0]].position };
			const Vector3& v1World{ meshes_world[t].vertices_out[meshes_world[t].indices[i1]].position };
			const Vector3& v2World{ meshes_world[t].vertices_out[meshes_world[t].indices[i2]].position };

			//frustrum culling
			if(v0World.x < -1 || v0World.x > 1 || v0World.y < -1 || v0World.y > 1) continue;
			if(v1World.x < -1 || v1World.x > 1 || v1World.y < -1 || v1World.y > 1) continue;
			if(v2World.x < -1 || v2World.x > 1 || v2World.y < -1 || v2World.y > 1) continue;

			//if triangles are outside bounding boxes don't check them
			//Boundingbox
			int leftBound{ int(std::min(std::min(v0.x, v1.x), v2.x)) - 1 };
			int rightBound{ int(std::max(std::max(v0.x, v1.x), v2.x)) + 1};
			int topBound{ int(std::min(std::min(v0.y, v1.y), v2.y)) - 1};
			int bottomBound{ int(std::max(std::max(v0.y, v1.y), v2.y)) + 1};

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
					float wCoord2 = w2 / v2W;

					//Final depth value
					float depth = 1.f / (z0 + z1 + z2);

					//Final w value
					float finalW = 1.f / (wCoord0 + wCoord1 + wCoord2);

					const int pixelIndex{ py * m_Width + px };

					if (depth < 0 || depth > 1) continue;

					if (depth < m_pDepthBufferPixels[pixelIndex])
					{
						m_pDepthBufferPixels[pixelIndex] = depth;

						const Vector2& vertexUv0{ meshes_world[t].vertices_out[meshes_world[t].indices[i0]].uv };
						const Vector2& vertexUv1{ meshes_world[t].vertices_out[meshes_world[t].indices[i1]].uv };
						const Vector2& vertexUv2{ meshes_world[t].vertices_out[meshes_world[t].indices[i2]].uv };

						const Vector2& uV1 = ((vertexUv0 * w0) / v0W);
						const Vector2& uV2 = ((vertexUv1 * w1) / v1W);
						const Vector2& uV3 = ((vertexUv2 * w2) / v2W);

						const Vector2& interpolatedUV = (uV1 + uV2 + uV3) * finalW;

						const Vector3& interpolatedNormal
						{
							(((meshes_world[t].vertices_out[meshes_world[t].indices[i0]].normal * w0) / v0W) +
							((meshes_world[t].vertices_out[meshes_world[t].indices[i1]].normal * w1) / v1W) +
							((meshes_world[t].vertices_out[meshes_world[t].indices[i2]].normal * w2) / v2W)) *
							finalW
						};
						const Vector3& interpolatedTangent
						{
							(((meshes_world[t].vertices_out[meshes_world[t].indices[i0]].tangent * w0) / v0W) +
							((meshes_world[t].vertices_out[meshes_world[t].indices[i1]].tangent * w1) / v1W) +
							((meshes_world[t].vertices_out[meshes_world[t].indices[i2]].tangent * w2) / v2W)) *
							finalW
						};
						const Vector3& interpolatedViewDirection
						{
							(((meshes_world[t].vertices_out[meshes_world[t].indices[i0]].viewDirection * w0) / v0W) +
							((meshes_world[t].vertices_out[meshes_world[t].indices[i1]].viewDirection * w1) / v1W) +
							((meshes_world[t].vertices_out[meshes_world[t].indices[i2]].viewDirection * w2) / v2W)) *
							finalW
						};

						finalColor = PixelShading(meshes_world[t], i0, interpolatedUV,
							interpolatedNormal.Normalized(), interpolatedTangent.Normalized(), interpolatedViewDirection.Normalized()) + ambient;

						depth = Remap(depth, .985f, 1.f, 0.f, 1.f);
						if (m_UseDepthBuffer) finalColor = ColorRGB{ depth, depth, depth };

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

ColorRGB dae::Renderer::PixelShading(const Mesh& mesh, const int index, const Vector2& interpolatedUV, const Vector3& interpolatedNormal, const Vector3& interpolatedTangent, const Vector3& interpolatedViewDirection)
{
	Light directionalLight{ };
	directionalLight.direction = { .557f, -.557f, .557f };

	Vector3 normal{ interpolatedNormal };

	float lambertCosLaw{};
	float shininess{ 25.f };

	if (m_UseNormalMaps)
	{
		const Vector3& tangent{ interpolatedTangent };

		const Vector3& binormal{ Vector3::Cross(normal, tangent) };
		const Matrix& tangentSpaceAxis{ tangent, binormal, normal, Vector3::Zero };
		
		ColorRGB normalMapRawColor{ mesh.normal_map->Sample(interpolatedUV) };
		normalMapRawColor = 2.f * normalMapRawColor - colors::White;

		const Vector3& normalMapValue{ normalMapRawColor.r, normalMapRawColor.g, normalMapRawColor.b };

		normal = tangentSpaceAxis.TransformVector(normalMapValue);
	}

	lambertCosLaw = Vector3::Dot(normal, -directionalLight.direction.Normalized());
	lambertCosLaw = Clamp(lambertCosLaw, 0.f, 1.f);

	ColorRGB result{};
	switch (m_RenderingMode)
	{
	case RenderingState::Combined:
		result = dae::BRDF::Lambert(7.f, mesh.diffuse_texture->Sample(interpolatedUV)) +
			dae::BRDF::Phong(mesh.specular_map->Sample(interpolatedUV), mesh.glossiness_map->Sample(interpolatedUV), shininess, -directionalLight.direction.Normalized(), interpolatedViewDirection, normal);
		return ColorRGB { result * lambertCosLaw };
		break;
	case RenderingState::ObservedArea:
		return ColorRGB { lambertCosLaw, lambertCosLaw, lambertCosLaw };
		break;
	case RenderingState::Specular:
		result = dae::BRDF::Phong(mesh.specular_map->Sample(interpolatedUV), mesh.glossiness_map->Sample(interpolatedUV), shininess, -directionalLight.direction.Normalized(), interpolatedViewDirection, normal);
		return ColorRGB{ result * lambertCosLaw };
		break;
	case RenderingState::Diffuse:
		result = dae::BRDF::Lambert(7.f, mesh.diffuse_texture->Sample(interpolatedUV));
		return ColorRGB{ result * lambertCosLaw };
		break;
	}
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

			//normals transformation
			m.vertices_out[i].normal = m.worldMatrix.TransformVector(m.vertices[i].normal);
			m.vertices_out[i].normal = m.vertices_out[i].normal.Normalized();

			//tangent tranformation
			m.vertices_out[i].tangent = m.worldMatrix.TransformVector(m.vertices[i].tangent);
			m.vertices_out[i].tangent = m.vertices_out[i].tangent.Normalized();

			//perspective divide
			m.vertices_out[i].position.x /= m.vertices_out[i].position.w;
			m.vertices_out[i].position.y /= m.vertices_out[i].position.w;
			m.vertices_out[i].position.z /= m.vertices_out[i].position.w;
			m.vertices_out[i].position.w = m.vertices_out[i].position.w;

			m.vertices_out[i].uv = m.vertices[i].uv;
			m.vertices[i].viewDirection = m.vertices_out[i].viewDirection = m.vertices[i].position - m_Camera.origin;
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
	if (static_cast<int>(m_RenderingMode) < 3)
	{
		m_RenderingMode = static_cast<RenderingState>(++m_RenderingModeInt);
	}

	else
	{
		m_RenderingModeInt = 0;
		m_RenderingMode = static_cast<RenderingState>(m_RenderingModeInt);
	}

	switch(m_RenderingMode)
	{
	case RenderingState::Combined:
		std::cout << "Rendering mode is now: Combined" << std::endl;
		break;
	case RenderingState::ObservedArea:
		std::cout << "Rendering mode is now: ObservedArea" << std::endl;
		break;
	case RenderingState::Specular:
		std::cout << "Rendering mode is now: Specular" << std::endl;
		break;
	case RenderingState::Diffuse:
		std::cout << "Rendering mode is now: Diffuse" << std::endl;
		break;
	}
}

void dae::Renderer::ToggleDepthBuffer()
{
	m_UseDepthBuffer = !m_UseDepthBuffer;
	std::string status{};

	(m_UseDepthBuffer) ? status = "true" : status = "false";

	std::cout << "Depth Buffer toggled: " << status << std::endl;
}

void dae::Renderer::SetRotation() 
{
	m_DoRotate = !m_DoRotate; 
	std::string status{};

	(m_DoRotate) ? status = "true" : status = "false";

	std::cout << "Rotation toggled: " << status << std::endl;
}

void dae::Renderer::ToggleNormalMaps()
{
	m_UseNormalMaps = !m_UseNormalMaps;
	std::string status{};

	(m_UseNormalMaps) ? status = "true" : status = "false";

	std::cout << "Normal map toggled: " << status << std::endl;
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}

inline ColorRGB Renderer::GetRadiance(const Light& light, const Vector3& target)
{
	ColorRGB finalColor{};
	switch (light.type)
	{
	case LightType::Directional:
		finalColor = light.color * light.intensity;
		break;
	case LightType::Point:
		Vector3 directionVector = light.origin - target;

		finalColor = light.color * (light.intensity / Vector3::Dot(directionVector, directionVector));
	}
	return finalColor;
}