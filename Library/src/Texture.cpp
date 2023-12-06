#include "Texture.h"
#include "Vector2.h"
#include <SDL_image.h>

#include <iostream>

namespace dae
{
	Texture::Texture(SDL_Surface* pSurface) :
		m_pSurface{ pSurface },
		m_pSurfacePixels{ (uint32_t*)pSurface->pixels }
	{
	}

	Texture::~Texture()
	{
		if (m_pSurface)
		{
			SDL_FreeSurface(m_pSurface);
			m_pSurface = nullptr;
		}
	}

	Texture* Texture::LoadFromFile(const std::string& path)
	{
		//TODO
		//Load SDL_Surface using IMG_LOAD
		//Create & Return a new Texture Object (using SDL_Surface)
		SDL_Surface* temp { IMG_Load(path.c_str()) };
		SDL_Surface* optimisedSurface{ nullptr };

		optimisedSurface = SDL_ConvertSurface(temp, temp->format, 0);

		SDL_FreeSurface(temp);

		return new Texture(optimisedSurface);
	}

	ColorRGB Texture::Sample(const Vector2& uv) const
	{
		//TODO
		//Sample the correct texel for the given uv
		
		const float u{ std::ranges::clamp(uv.x, .0f, 1.f) };
		const float v{ std::ranges::clamp(uv.y, .0f, 1.f) };

		const int texCoordX{ static_cast<int>(m_pSurface->w * u + .5f) };
		const int texCoordY{ static_cast<int>(m_pSurface->h * v + .5f) };

		const int pixelIndex{ texCoordY * m_pSurface->w + texCoordX};

		Uint8 r{};
		Uint8 g{};
		Uint8 b{};

		SDL_GetRGB(m_pSurfacePixels[pixelIndex], m_pSurface->format, &r, &g, &b);

		float red{ static_cast<float>(r) };
		float green{ static_cast<float>(g) };
		float blue{ static_cast<float>(b) };

		red /= 255.f;
		green /= 255.f;
		blue /= 255.f;

		return ColorRGB{ red, green, blue };
	}
}