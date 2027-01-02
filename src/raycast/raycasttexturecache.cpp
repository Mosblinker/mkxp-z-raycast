#include "raycasttexturecache.h"
#include "raycastutils.h"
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
#include <unordered_map>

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
	pixelCache.emplace(RaycastTextureCacheKey(), pixels);
}

RaycastCachedTexture::RaycastCachedTexture(const Color &c, VALUE ruby) : rubySelf(ruby){
	color = Color(c.red,c.green,c.blue,c.alpha);
	pixels.push_back(((int(color.alpha + 0.5) & 0xFF) << 24) | (int(color.red + 0.5) & 0xFF) | ((int(color.green + 0.5) & 0xFF) << 8) | ((int(color.blue + 0.5) & 0xFF) << 16));
	pixelCache.emplace(RaycastTextureCacheKey(), pixels);
	width = 1;
	height = 1;
}
	
bool RaycastCachedTexture::isBitmap() const{
	return !isColor();
}

bool RaycastCachedTexture::isColor() const{
	return !bitmap;
}

const std::vector<Uint32>& RaycastCachedTexture::getPixels() const{
	return pixels;
}

const std::vector<Uint32>& RaycastCachedTexture::getPixels(double h, double s, double l, bool invert){
	int hFixed = int(h * 10);
	int sFixed = int(s * 10);
	int lFixed = int(l * 10);
	RaycastTextureCacheKey key = RaycastTextureCacheKey(hFixed,sFixed,lFixed,invert);
	if (key.isNormal()){
		return pixels;
	}
	auto it = pixelCache.find(key);
	if (it == pixelCache.end()){
		std::vector<Uint32> p;
		p.reserve(pixels.size());
		if (key.getNoShift() && key.invert){
			for (size_t i = 0; i < pixels.size(); i++){
				Uint32 color = pixels.at(i);
				p.push_back((~color & 0x00FFFFFF) | (color & 0xFF000000));
			}
		} else {
			double h = key.h / 10.0;
			if (h > 180)
				h -= 360;
			double s = key.s / 1000.0;
			double l = key.l / 2550.0;
			std::unordered_map<Uint32, Uint32> cache;
			for (size_t i = 0; i < pixels.size(); i++){
				Uint32 color = pixels.at(i);
				if ((color & 0xFF000000) != 0){
					if (cache.count(color))
						p.push_back(cache.at(color));
					else{
						Uint32 rgb = color;
						if (key.invert)
							rgb = (~color & 0x00FFFFFF) | (color & 0xFF000000);
						rgb = shiftHSL(rgb,h,s,l);
						cache.emplace(color, rgb);
						p.push_back(rgb);
					}
				} else {
					p.push_back(color);
				}
			}
		}
		
		auto inserted = pixelCache.emplace(key,p);
		return inserted.first->second;
	} else {
		return it->second;
	}
}

const std::vector<Uint32>& RaycastCachedTexture::getPixels(const ShiftHSL &hsl, bool invert){
	return getPixels(hsl.hue, hsl.saturation, hsl.lightness, invert);
}

Uint32 RaycastCachedTexture::getPixel(int x, int y) const{
	if (isColor())
		return pixels.at(0);
	if (x < 0 || x >= width || y < 0 || y >= height)
		throw Exception(Exception::ArgumentError, "Pixel (%d, %d) out of bounds for size %d x %d",x,y,width,height);
	return pixels.at(x + y*width);
}

Uint32 RaycastCachedTexture::getPixel(int x, int y, double h, double s, double l, bool invert){
	if (isBitmap()){
		if (x < 0 || x >= width || y < 0 || y >= height)
			throw Exception(Exception::ArgumentError, "Pixel (%d, %d) out of bounds for size %d x %d",x,y,width,height);
	}
	std::vector<Uint32> p = getPixels(h,s,l,invert);
	if (isColor())
		return p.at(0);
	return p.at(x + y*width);
}

Uint32 RaycastCachedTexture::getPixel(int x, int y, const ShiftHSL &hsl, bool invert){
	return getPixel(x,y,hsl.hue,hsl.saturation,hsl.lightness,invert);
}

bool RaycastCachedTexture::operator==(const RaycastCachedTexture& o) const{
	return width == o.width && height == o.height && isColor() == o.isColor() && 
		((isColor() && color == o.color) || (isBitmap() && bitmap == o.bitmap));
}

bool RaycastTextureCacheKey::operator==(const RaycastTextureCacheKey &other) const{
	return h == other.h && s == other.s && l == other.l && invert == other.invert;
}

bool RaycastTextureCacheKey::getNoShift() const{
	return h == 0 && s == 1000 && l == 0;
}

bool RaycastTextureCacheKey::isNormal() const{
	return getNoShift() && !invert;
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