/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTRENDERER_H
#define RAYCASTRENDERER_H
#pragma once
#include "raycastleveldata.h"
#include "raycastplayer.h"
#include "raycasttexturecache.h"
#include "bitmap.h"
#include "etc.h"
#include <ruby.h>
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_rect.h>
#include <SDL_surface.h>

class RaycastRenderer : public Disposable{
	public:
		VALUE rubySelf;
		// RaycastRenderer(Bitmap *bmp, RaycastLevelData* level, VALUE rubyBuffer = Qnil);
		RaycastRenderer(int width, int height, RaycastLevelData* level);
		~RaycastRenderer();
		RaycastPointerList<RaycastCachedTexture>& getTextures();
        const RaycastPointerList<RaycastCachedTexture>& getTextures() const;
		// Sprites should really only be bitmap textures, however to make them 
		// work, they must also be cached
		RaycastPointerNameMap<RaycastCachedTexture>& getSprites();
        const RaycastPointerNameMap<RaycastCachedTexture>& getSprites() const;
		
		Bitmap* getDefaultTexture() const;
		void setDefaultTexture(Bitmap* bmp, VALUE ruby = Qnil);
		VALUE getDefaultTextureRuby() const;
		void setDefaultTextureRuby(VALUE ruby);
		RaycastCachedTexture& getDefaultCachedTexture();
		const RaycastCachedTexture& getDefaultCachedTexture() const;
		
		int width() const;
		int height() const;
		SDL_Surface* surface() const;
		Bitmap* getBuffer() const;
		DECL_ATTR(BufferRuby, VALUE);
		
		RaycastLevelData* getLevel() const;
		void setLevel(RaycastLevelData* level);
		
		DECL_ATTR(Flags, int);
		bool getFlag(int flag) const;
		void setFlag(int flag, bool value);
		DECL_ATTR(RedChannel,double);
		DECL_ATTR(GreenChannel,double);
		DECL_ATTR(BlueChannel,double);
		DECL_ATTR(Inverted,bool);
		DECL_ATTR(HorizFlipped,bool);
		DECL_ATTR(VertFlipped,bool);
		
		void createTextures();
		void renderTest();
	private:
		void releaseResources() override;
		const char *klassName() const override;
		
		SDL_Surface *buffer = 0;
		Bitmap *image = 0;
		VALUE imageRuby;
		int flags = 0x00000000;
		double redChannel = 255.0;
		double greenChannel = 255.0;
		double blueChannel = 255.0;
		
		Uint32 getSDLColor(int r, int g, int b, int a = 0xFF) const;
		Uint32 getSDLColor(unsigned int rgb, bool hasAlpha = false) const;
		Uint32 getSDLColor(const Color &color, bool hasAlpha = false) const;
		void fillRect(int x, int y, int w, int h, Uint32 color);
		void vertLine(int x, int y1, int y2, Uint32 color);
		void horizLine(int y, int x1, int x2, Uint32 color);
		Uint32 changeBrightness(Uint32 color, Uint32 shade, bool invert = false, bool red = true, bool green = true, bool blue = true, Uint32 red1 = 256, Uint32 green1 = 256, Uint32 blue1 = 256) const;
		Uint32 changeBrightness(Uint32 color, double brightness = 1.0, bool invert = false, bool red = true, bool green = true, bool blue = true, Uint32 red1 = 256, Uint32 green1 = 256, Uint32 blue1 = 256) const;
		Uint32 getShade(double brightness = 1.0) const;
		Uint32 applyPixel(Uint32 color, Uint32 baseColor = 0xFF000000, Uint32 opacity = 256, Uint32 shade = 256, bool doXor = false, bool negate = false, bool red = true, bool green = true, bool blue = true, Uint32 red1 = 256, Uint32 green1 = 256, Uint32 blue1 = 256);
		bool isTextureChanged(double h, double s, double l, bool invert) const;
		bool isTextureChanged(const ShiftHSL &hsl, bool invert) const;
		RaycastCachedTexture* getSprite(const std::string &key);
		
		RaycastPointerList<RaycastCachedTexture> textures;
		RaycastPointerNameMap<RaycastCachedTexture> sprites;
		RaycastPointerNameMap<RaycastCachedTexture> loadedSprites;
		RaycastCachedTexture defaultTexture;
		RaycastLevelData* level = 0;
};

#endif