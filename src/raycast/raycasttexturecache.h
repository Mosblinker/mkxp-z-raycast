#ifndef RAYCASTTEXTURECACHE_H
#define RAYCASTTEXTURECACHE_H
#pragma once
#include "raycastpointerlist.h"
#include "bitmap.h"
#include <ruby.h>
#include <vector>
#include "etc.h"

struct RaycastCachedTexture{
	Bitmap* bitmap = nullptr;
	VALUE rubySelf = Qnil;
	Color color;
	std::vector<Uint32> pixels;
	int width = 1;
	int height = 1;
	
	// Do not use unless needing to temporarilly create a texture
	RaycastCachedTexture(){};
	RaycastCachedTexture(Bitmap* bmp, VALUE ruby = Qnil);
	RaycastCachedTexture(const Color &c, VALUE ruby = Qnil);
	
	bool isBitmap() const;
	bool isColor() const;
	Uint32 getPixel(int x, int y) const;

	bool operator==(const RaycastCachedTexture& o) const;
};

struct RaycastTextureCacheKey{
	// Fixed point h, s, l. These are expected to be in the style XXX.XXXXXX
	int h;
	int s;
	int l;
	bool invert;
	RaycastTextureCacheKey(int h = 0, int s = 100000000, int l = 0, bool invert = false) : h(h),s(s),l(l),invert(invert) {}
	bool isNormal() const;
	bool operator==(const RaycastTextureCacheKey &other) const;
};

struct RaycastTextureCacheKeyHash{
	std::size_t operator()(const RaycastTextureCacheKey& s) const noexcept;
};



#endif