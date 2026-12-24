#ifndef RAYCASTCACHEDTEXTURE_H
#define RAYCASTCACHEDTEXTURE_H
#pragma once
#include "bitmap.h"
#include <ruby.h>
#include <vector>
#include "etc.h"

struct RaycastCachedTexture{
	Bitmap* bitmap = nullptr;
	VALUE bitmapRuby = Qnil;
	Color color;
	std::vector<Uint32> pixels;
	int width = 1;
	int height = 1;
	
	// Do not use unless needing to temporarilly create a texture
	RaycastCachedTexture(){};
	RaycastCachedTexture(Bitmap* bmp, VALUE ruby = Qnil);
	RaycastCachedTexture(const Color &c);
	
	bool isBitmap() const;
	bool isColor() const;
	Uint32 getPixel(int x, int y) const;
};

#endif