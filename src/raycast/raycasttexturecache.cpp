#include "raycasttexturecache.h"
#include "bitmap.h"
#include <ruby.h>
#include <vector>
#include "etc.h"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_rect.h>
#include <SDL_surface.h>
#include <cstring>
#include "exception.h"

RaycastCachedTexture::RaycastCachedTexture(Bitmap* bmp, VALUE ruby) : bitmap(bmp),rubySelf(ruby) {
	if (bmp){
		width = bmp->width();
		height = bmp->height();
		SDL_Surface *surface = bmp->surface();
		if (surface){
			SDL_Surface *conv = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ABGR8888, 0);
			int pitch;
			if (conv){
				pixels.resize(width*height);
				for (int y = 0; y < height; y++){
					const Uint32 *row = reinterpret_cast<const Uint32*>(static_cast<const Uint8*>(conv->pixels) + y * conv->pitch);
					std::memcpy(&pixels[y*width], row, width*sizeof(Uint32));
				}
				SDL_FreeSurface(conv);
			} else {
				pixels.reserve(width*height);
				int pitch = surface->pitch / 4;
				Uint32 *p = static_cast<Uint32*>(surface->pixels);
				for (int y = 0; y < height; y++){
					for (int x = 0; x < width; x++){
						pixels.push_back(p[x+y*pitch]);
					}
				}
			}
		} else {
			pixels.resize(width*height);
			bmp->getRaw(pixels.data(),pixels.size()*sizeof(Uint32));
		}
	}
}

RaycastCachedTexture::RaycastCachedTexture(const Color &c, VALUE ruby) : rubySelf(ruby){
	color = Color(c.red,c.green,c.blue,c.alpha);
	pixels.push_back(((int(color.alpha + 0.5) & 0xFF) << 24) | (int(color.red + 0.5) & 0xFF) | ((int(color.green + 0.5) & 0xFF) << 8) | ((int(color.blue + 0.5) & 0xFF) << 16));
}
	
bool RaycastCachedTexture::isBitmap() const{
	return !isColor();
}

bool RaycastCachedTexture::isColor() const{
	return !bitmap;
}

Uint32 RaycastCachedTexture::getPixel(int x, int y) const{
	if (isColor())
		return pixels.at(0);
	if (x < 0 || x >= width || y < 0 || y >= height)
		throw Exception(Exception::ArgumentError, "Pixel (%d, %d) out of bounds for size %d x %d",x,y,width,height);
	return pixels.at(x + y*width);
}

bool RaycastCachedTexture::operator==(const RaycastCachedTexture& o) const{
	return width == o.width && height == o.height && isColor() == o.isColor() && 
		((isColor() && color == o.color) || (isBitmap() && bitmap == o.bitmap));
}

bool RaycastTextureCacheKey::operator==(const RaycastTextureCacheKey &other) const{
	return h == other.h && s == other.s && l == other.l && invert == other.invert;
}

bool RaycastTextureCacheKey::isNormal() const{
	return h == 0 && s == 100000000 && l == 0 && !invert;
}

inline void combineHash(std::size_t &hash, std::size_t value) noexcept{
	hash ^= value + 0x9e3779b97f4a7c15ULL + (hash << 6) + (hash >> 2);
}

std::size_t RaycastTextureCacheKeyHash::operator()(const RaycastTextureCacheKey& key) const noexcept{
	std::size_t hash = std::hash<int>{}(key.h);
	combineHash(hash,std::hash<int>{}(key.s));
	combineHash(hash,std::hash<int>{}(key.l));
	combineHash(hash,std::hash<bool>{}(key.invert));
	return hash;
}

