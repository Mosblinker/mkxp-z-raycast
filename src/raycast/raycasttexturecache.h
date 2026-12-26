/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTTEXTURECACHE_H
#define RAYCASTTEXTURECACHE_H
#pragma once
#include "raycastpointerlist.h"
#include "bitmap.h"
#include <ruby.h>
#include <vector>
#include "etc.h"
#include <unordered_map>

struct RaycastTextureCacheKey{
	// Fixed point h, s, l. These are expected to be in the style XXX.XXXXXX
	int h;
	int s;
	int l;
	bool invert;
	RaycastTextureCacheKey(int h = 0, int s = 100000000, int l = 0, bool invert = false) : h(h),s(s),l(l),invert(invert) {}
	bool isNormal() const;
	bool getNoShift() const;
	bool operator==(const RaycastTextureCacheKey &other) const;
};

struct RaycastTextureCacheKeyHash{
	std::size_t operator()(const RaycastTextureCacheKey& s) const noexcept;
};

struct RaycastCachedTexture{
	Bitmap* bitmap = nullptr;
	VALUE rubySelf = Qnil;
	Color color;
	std::vector<Uint32> pixels;
	int width = 0;
	int height = 0;
	std::unordered_map<RaycastTextureCacheKey, std::vector<Uint32>, RaycastTextureCacheKeyHash> pixelCache;
	
	// Do not use unless needing to temporarilly create a texture
	RaycastCachedTexture(){};
	RaycastCachedTexture(Bitmap* bmp, VALUE ruby = Qnil);
	RaycastCachedTexture(const Color &c, VALUE ruby = Qnil);
	
	bool isBitmap() const;
	bool isColor() const;

	const std::vector<Uint32>& getPixels() const;
	const std::vector<Uint32>& getPixels(double h, double s = 100.0, double l = 0.0, bool invert = false);
	const std::vector<Uint32>& getPixels(const ShiftHSL &hsl, bool invert = false);
	Uint32 getPixel(int x, int y) const;
	Uint32 getPixel(int x, int y, double h, double s = 100.0, double l = 0.0, bool invert = false);
	Uint32 getPixel(int x, int y, const ShiftHSL &hsl, bool invert = false);

	bool operator==(const RaycastCachedTexture& o) const;
};

#endif