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
	int hFixed = int(h * 1000000);
	int sFixed = int(s * 1000000);
	int lFixed = int(l * 1000000);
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
			double h = key.h / 1000000.0;
			if (h > 180)
				h -= 360;
			double s = key.s / 100000000.0;
			double l = key.l / 255000000.0;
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
				}
			}
		}

		pixelCache.emplace(key,p);
		return p;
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
	return h == 0 && s == 100000000 && l == 0;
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

RaycastTextureCache::RaycastTextureCache(){
	rubyProxy = Qnil;
}

RaycastTextureCache::~RaycastTextureCache(){
	textures.clear();
}

RaycastCachedTexture* RaycastTextureCache::getTexture(CacheTexture* texture) const{
	if (texture)
		return &texture->texture;
	return nullptr;
}

RaycastCachedTexture* RaycastTextureCache::get(size_t index) const{
	return getTexture(textures.get(index));
}

RaycastCachedTexture* RaycastTextureCache::first() const{
	return getTexture(textures.first());
}

RaycastCachedTexture* RaycastTextureCache::last() const{
	return getTexture(textures.last());
}

RaycastCachedTexture* RaycastTextureCache::set(size_t index, RaycastCachedTexture *texture){
	return getTexture(textures.set(index, getCacheTexture(texture)));
}

void RaycastTextureCache::add(size_t index, RaycastCachedTexture *texture){
	textures.add(index, getCacheTexture(texture));
}

void RaycastTextureCache::add(RaycastCachedTexture *texture){
	textures.add(getCacheTexture(texture));
}

void RaycastTextureCache::addAll(size_t index, const std::vector<RaycastCachedTexture*> &vector){
	for (size_t i = 0; i < vector.size(); i++, index++)
		add(index, vector.at(i));
}

void RaycastTextureCache::addAll(size_t index, const RaycastPointerList<RaycastCachedTexture> &vector){
	addAll(index, vector.getVector());
}

void RaycastTextureCache::addAll(size_t index, const RaycastTextureCache &vector){
	textures.addAll(index, vector.textures);
}

void RaycastTextureCache::addAll(const std::vector<RaycastCachedTexture*> &vector){
	addAll(textures.size(),vector);
}

void RaycastTextureCache::addAll(const RaycastPointerList<RaycastCachedTexture> &vector){
	addAll(textures.size(),vector);
}

void RaycastTextureCache::addAll(const RaycastTextureCache &vector){
	addAll(textures.size(),vector);
}

RaycastCachedTexture* RaycastTextureCache::remove(size_t index){
	return getTexture(textures.remove(index));
}

bool RaycastTextureCache::remove(RaycastCachedTexture *texture){
	int index = indexOf(texture);
	if (index >= 0){
		remove(index);
		return true;
	}
	return false;
}

RaycastCachedTexture* RaycastTextureCache::pop(){
	return getTexture(textures.pop());
}

void RaycastTextureCache::clear(){
	textures.clear();
}

size_t RaycastTextureCache::size() const{
	return textures.size();
}

bool RaycastTextureCache::empty() const{
	return textures.empty();
}

bool RaycastTextureCache::areEquivalent(CacheTexture* a, RaycastCachedTexture* b) const{
	if (!a && !b)
		return true;
	if (!a || !b)
		return false;
	return a->texture == *b;
}

bool RaycastTextureCache::areEquivalent(CacheTexture* a, Bitmap* b, const Color* c) const{
	if (!a && !b && !c)
		return true;
	if (!a || (!b && !c))
		return false;
	if (a->texture.isColor() && c)
		return a->texture.color == *c;
	if (a->texture.isBitmap() && b)
		return a->texture.bitmap == b;
	return false;
}

size_t RaycastTextureCache::indexOf(RaycastCachedTexture *texture) const{
	for (size_t i = 0; i < textures.size(); i++){
		if (areEquivalent(textures.get(i),texture))
			return i;
	}
	return -1;
}

size_t RaycastTextureCache::indexOf(Bitmap* bmp) const{
	for (size_t i = 0; i < textures.size(); i++){
		if (areEquivalent(textures.get(i),bmp,nullptr))
			return i;
	}
	return -1;
}

size_t RaycastTextureCache::indexOf(const Color &color) const{
	for (size_t i = 0; i < textures.size(); i++){
		if (areEquivalent(textures.get(i),nullptr,&color))
			return i;
	}
	return -1;
}

size_t RaycastTextureCache::lastIndexOf(RaycastCachedTexture *texture) const{
	for (size_t i = textures.size()-1; i >= 0; i--){
		if (areEquivalent(textures.get(i),texture))
			return i;
	}
	return -1;
}

size_t RaycastTextureCache::lastIndexOf(Bitmap* bmp) const{
	for (size_t i = textures.size()-1; i >= 0; i--){
		if (areEquivalent(textures.get(i),bmp,nullptr))
			return i;
	}
	return -1;
}

size_t RaycastTextureCache::lastIndexOf(const Color &color) const{
	for (size_t i = textures.size()-1; i >= 0; i--){
		if (areEquivalent(textures.get(i),nullptr,&color))
			return i;
	}
	return -1;
}

bool RaycastTextureCache::contains(RaycastCachedTexture *texture) const{
	return indexOf(texture) >= 0;
}

bool RaycastTextureCache::contains(Bitmap* bmp) const{
	return indexOf(bmp) >= 0;
}

bool RaycastTextureCache::contains(const Color &color) const{
	return indexOf(color) >= 0;
}

void RaycastTextureCache::reserve(size_t size){
	textures.reserve(size);
}

int RaycastTextureCache::getWidth(size_t index) const{
	RaycastCachedTexture* texture = get(index);
	if (texture)
		return texture->width;
	return -1;
}

int RaycastTextureCache::getHeight(size_t index) const{
	RaycastCachedTexture* texture = get(index);
	if (texture)
		return texture->height;
	return -1;
}

bool RaycastTextureCache::isColor(size_t index) const{
	RaycastCachedTexture* texture = get(index);
	if (texture)
		return texture->isColor();
	return false;
}

bool RaycastTextureCache::isBitmap(size_t index) const{
	RaycastCachedTexture* texture = get(index);
	if (texture)
		return texture->isBitmap();
	return false;
}

RaycastCachedTexture* RaycastTextureCache::getRuby(size_t index) const{
	return getTexture(textures.getRuby(index));
}

RaycastCachedTexture* RaycastTextureCache::setRuby(size_t index, RaycastCachedTexture* value){
	return getTexture(textures.setRuby(index, getCacheTexture(value)));
}

void RaycastTextureCache::addRuby(size_t index, RaycastCachedTexture* value){
	textures.addRuby(index, getCacheTexture(value));
}

void RaycastTextureCache::addRuby(RaycastCachedTexture* value){
	textures.addRuby(getCacheTexture(value));
}

void RaycastTextureCache::addAllRuby(size_t index, const std::vector<RaycastCachedTexture*> &vec){
	if (index < 0)
		index = textures.size()-1+index;
	if (index > textures.size())
		textures.resize(index);
	addAll(index, vec);
}

void RaycastTextureCache::addAllRuby(const std::vector<RaycastCachedTexture*> &vec){
	addAll(vec);
}

void RaycastTextureCache::addAllRuby(size_t index, const RaycastPointerList<RaycastCachedTexture> &vec){
	if (index < 0)
		index = textures.size()-1+index;
	if (index > textures.size())
		textures.resize(index);
	addAll(index, vec);
}

void RaycastTextureCache::addAllRuby(const RaycastPointerList<RaycastCachedTexture> &vec){
	addAll(vec);
}

void RaycastTextureCache::addAllRuby(size_t index, const RaycastTextureCache &vec){
	if (index < 0)
		index = textures.size()-1+index;
	if (index > textures.size())
		textures.resize(index);
	addAll(index, vec);
}

void RaycastTextureCache::addAllRuby(const RaycastTextureCache &vec){
	addAll(vec);
}

RaycastCachedTexture* RaycastTextureCache::removeRuby(size_t index){
	return getTexture(textures.removeRuby(index));
}

RaycastCachedTexture* RaycastTextureCache::removeRuby(RaycastCachedTexture* value){
	return removeRuby(indexOf(value));
}

RaycastCachedTexture* RaycastTextureCache::removeAllRuby(RaycastCachedTexture* value){
	CacheTexture* last = nullptr;
	for (size_t i = 0; i < textures.size(); i++){
		if (areEquivalent(textures.get(i), value)){
			last = textures.remove(i);
		}
	}
	return getTexture(last);
}

const std::vector<Uint32>* RaycastTextureCache::createTextureVersion(CacheTexture& texture, const RaycastTextureCacheKey &key){
	std::vector<Uint32> pixels;
	// Copy the texture into the pixels array
	pixels.assign(texture.texture.pixels.begin(),texture.texture.pixels.end());
	if (key.getNoShift() && key.invert){
		for (int i = 0; i < pixels.size(); i++){
			Uint32 color = pixels.at(i);
			pixels.at(i) = (~color & 0x00FFFFFF) | (color & 0xFF000000);
		}
	} else if (!key.isNormal()){
		double h = key.h / 1000000.0;
		if (h > 180)
			h -= 360;
		double s = key.s / 100000000.0;
		double l = key.l / 255000000.0;
		std::unordered_map<Uint32, Uint32> cache;
		for (int i = 0; i < pixels.size(); i++){
			Uint32 color = pixels.at(i);
			if ((color & 0xFF000000) != 0){
				if (cache.count(color))
					pixels.at(i) = cache.at(color);
				else{
					Uint32 rgb = color;
					if (key.invert)
						rgb = (~color & 0x00FFFFFF) | (color & 0xFF000000);
					rgb = shiftHSL(rgb,h,s,l);
					cache.emplace(color, rgb);
					pixels.at(i) = rgb;
				}
			}
		}
	}

	texture.pixelCache.emplace(key,pixels);
	return &pixels;
}

const std::vector<Uint32>* RaycastTextureCache::getPixels(size_t index, double h, double s, double l, bool invert){
	CacheTexture* texture = textures.get(index);
	if (!texture)
		return nullptr;
	int hFixed = int(h * 1000000);
	int sFixed = int(s * 1000000);
	int lFixed = int(l * 1000000);
	RaycastTextureCacheKey key = RaycastTextureCacheKey(hFixed,sFixed,lFixed,invert);
	if (!texture->pixelCache.count(key))
		createTextureVersion(*texture,key);
	return &texture->pixelCache.at(key);
}

const std::vector<Uint32>* RaycastTextureCache::getPixels(size_t index, const ShiftHSL &hsl, bool invert){
	return getPixels(index, hsl.hue, hsl.saturation, hsl.lightness, invert);
}

Uint32 RaycastTextureCache::getPixel(size_t index, int x, int y, double h, double s, double l, bool invert){
	const std::vector<Uint32> *pixels = getPixels(index, h, s, l, invert);
	if (!pixels)
		return 0;
	int width = getWidth(index);
	int height = getHeight(index);
	int i = x + y*width;
	if (isColor(index))
		i = 0;
	else if (x < 0 || x >= width || y < 0 || y >= height)
		throw Exception(Exception::ArgumentError, "Pixel (%d, %d) out of bounds for size %d x %d",x,y,width,height);
	else if (i >= pixels->size())
		throw Exception(Exception::RuntimeError, "Size Mismatch (%d x %d != %d) in RaycastTextureCache::getPixel(), cache may be outdated",width,height,pixels->size());
	return pixels->at(i);
}

Uint32 RaycastTextureCache::getPixel(size_t index, int x, int y, const ShiftHSL &hsl, bool invert){
	return getPixel(index, x, y, hsl.hue, hsl.saturation, hsl.lightness, invert);
}