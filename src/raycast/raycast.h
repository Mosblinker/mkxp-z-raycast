/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCAST_H
#define RAYCAST_H
#pragma once
#include "raycastutils.h"
#include "raycastobject.h"
#include "raycasthit.h"
#include "raycastleveldata.h"
#include "bitmap.h"
#include "etc.h"
#include <vector>
#include <ruby.h>
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_rect.h>
#include <SDL_surface.h>
#include <string>
#include <unordered_map>

class RaycastSpritePath{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastSpritePath(const std::string &path, int directions = 1, int frames = 1);
		RaycastSpritePath(const char* path, int directions = 1, int frames = 1);
		RaycastSpritePath();
		RaycastSpritePath(const RaycastSpritePath &path);
		RaycastSpritePath(const VALUE &arr);
		
		std::string getPath() const;
		void setPath(const std::string &path);
		void setPath(const char* path);
		DECL_ATTR(Directions, int);
		DECL_ATTR(FrameCount, int);
		
		double getDuration(int index) const;
		void setDuration(int index, double duration);
		
		VALUE toRubyArray();
		VALUE toRubyArray(VALUE arr);
		VALUE durationRuby = Qnil;
		
	private:
		std::string path;
		int directions;
		int frames;
		std::vector<double> durations;
};

class RaycastEntity : public RaycastObject{
	public:
		RaycastEntity();
		RaycastEntity(double x,double y,double dir = 0.0,double radius = 0.0,int texture=-1,double moveSpeed = 0.0, double turnSpeed = 0.0, double reach = 0.0);
		RaycastEntity(double x,double y,double dir,double radius,int texture,double moveSpeed, double turnSpeed, double reach, double sprintSpeed);
		RaycastEntity(const RaycastEntity &entity);
		RaycastEntity(const VALUE &arr);
		~RaycastEntity();
		
		DECL_ATTR(MoveSpeed, double);
		DECL_ATTR(TurnSpeed, double);
		DECL_ATTR(SprintSpeed, double);
		DECL_ATTR(Reach, double);
		
		bool isSprintSpeedSet() const;
		void clearSprintSpeed();
		
		RaycastHit* raycast(const RaycastLevelData &level, double dirX, double dirY, double limit = -1, int ctrlFlags = 0);
		RaycastHit* raycast(const RaycastLevelData &level, Vec2D dir, double limit = -1, int ctrlFlags = 0);
		RaycastHit* raycastForward(const RaycastLevelData &level, double limit = -1, int ctrlFlags = 0);
		RaycastHit* raycastReach(const RaycastLevelData &level, double dirX, double dirY, int ctrlFlags = 0);
		RaycastHit* raycastReach(const RaycastLevelData &level, Vec2D dir, int ctrlFlags = 0);
		RaycastHit* raycastReachForward(const RaycastLevelData &level, int ctrlFlags = 0);
		
		void turn(double r, double delta, double analog = 1.0);
		RaycastHit* move(const RaycastLevelData &level, double dir, double delta, double analog, double speed);
		RaycastHit* move(const RaycastLevelData &level, double dir, double delta, double analog = 1.0);
		RaycastHit* moveForward(const RaycastLevelData &level, double delta, double analog, double speed);
		RaycastHit* moveForward(const RaycastLevelData &level, double delta, double analog = 1.0);
		RaycastHit* moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog, double speed);
		RaycastHit* moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog = 1.0);
		RaycastHit* sprint(const RaycastLevelData &level, double dir, double delta, double analog = 1.0);
		RaycastHit* sprintForward(const RaycastLevelData &level, double delta, double analog = 1.0);
		RaycastHit* sprintCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog = 1.0);
		
		RaycastObjectType type() override;
		
		VALUE toRubyArray(VALUE arr) override;
	protected:
		void initFromArrayEntity(const VALUE &arr, const char* type, int minLength = 20);
		VALUE entityToArray(VALUE arr = Qnil);
	private:
		double moveSpeed;
		double turnSpeed;
		double sprintSpeed;
		double reach;
};

class RaycastPlayer : public RaycastEntity{
	public:
		RaycastPlayer();
		RaycastPlayer(double fov,bool angle = false);
		RaycastPlayer(double x,double y);
		RaycastPlayer(double x,double y,double fov,bool angle = false);
		RaycastPlayer(const RaycastPlayer &player);
		RaycastPlayer(const VALUE &arr);
		~RaycastPlayer();
		
		DECL_ATTR(PlaneX, double);
		DECL_ATTR(PlaneY, double);
		
		void rotate(double r) override;
		
		RaycastObjectType type() override;
		
		VALUE toRubyArray(VALUE arr) override;
	private:
		Vec2D plane;
};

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

struct RaycastTextureCacheKey{
	// Fixed point h, s, l. These are expected to be in the style XXX.XXXXXX
	int h;
	int s;
	int l;
	bool invert;
	RaycastTextureCacheKey(int h = 0, int s = 100000000, int l = 0, bool invert = false) : h(h),s(s),l(l),invert(invert) {}
	bool operator==(const RaycastTextureCacheKey &other) const;
};

struct RaycastTextureCacheKeyHash{
	std::size_t operator()(const RaycastTextureCacheKey& s) const noexcept;
};

class RaycastTextureCacheVector{
	public:
		// Keep track of this object in Ruby.
		VALUE rubyProxy;
		RaycastTextureCacheVector();
		
		RaycastCachedTexture get(int index) const;
		RaycastCachedTexture set(int index, const RaycastCachedTexture &texture);
		RaycastCachedTexture set(int index, Bitmap* bmp, VALUE ruby = Qnil);
		RaycastCachedTexture set(int index, const Color &color);
		void add(int index, const RaycastCachedTexture &texture);
		void add(int index, Bitmap* bmp, VALUE ruby = Qnil);
		void add(int index, const Color &color);
		void add(const RaycastCachedTexture &texture);
		void add(Bitmap* bmp, VALUE ruby = Qnil);
		void add(const Color &color);
		RaycastCachedTexture remove(int index);
		void clear();
		int size() const;
		int getWidth(int index) const;
		int getHeight(int index) const;
		bool isColor(int index) const;
		bool isBitmap(int index) const;
		const std::vector<Uint32>* getPixels(int index, double h = 0.0, double s = 100.0, double l = 0.0, bool invert = false);
		Uint32 getPixel(int index, int x, int y, double h = 0.0, double s = 100.0, double l = 0.0, bool invert = false);
	private:
		std::vector<RaycastCachedTexture> textures;
		std::vector<std::unordered_map<RaycastTextureCacheKey, std::vector<Uint32>, RaycastTextureCacheKeyHash>> pixelCache;
		const std::vector<Uint32>* createTextureVersion(int index, const RaycastTextureCacheKey &key);
};

class RaycastRenderer : public Disposable{
	public:
		VALUE rubySelf;
		RaycastRenderer(Bitmap *bmp, RaycastPlayer* player, RaycastLevelData* level, VALUE rubyBuffer = Qnil);
		RaycastRenderer(int width, int height, RaycastPlayer* player, RaycastLevelData* level);
		~RaycastRenderer();
		RaycastTextureCacheVector* getTextures();
		// Sprites should really only be bitmap textures, however to make them 
		// work, they must also be cached
		RaycastTextureCacheVector* getSprites();
		
		Bitmap* getDefaultTexture() const;
		void setDefaultTexture(Bitmap* bmp, VALUE ruby = Qnil);
		VALUE getDefaultTextureRuby() const;
		void setDefaultTextureRuby(VALUE ruby);
		RaycastCachedTexture getDefaultCachedTexture() const;
		
		int width() const;
		int height() const;
		SDL_Surface* surface() const;
		Bitmap* getBuffer() const;
		DECL_ATTR(BufferRuby, VALUE);
		
		RaycastPlayer* getPlayer() const;
		void setPlayer(RaycastPlayer* player);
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
		
		Uint32 getSDLColor(int r, int g, int b, int a = 0xFF);
		Uint32 getSDLColor(unsigned int rgb, bool hasAlpha = false);
		Uint32 getSDLColor(const Color &color, bool hasAlpha = false);
		void fillRect(int x, int y, int w, int h, Uint32 color);
		void vertLine(int x, int y1, int y2, Uint32 color);
		void horizLine(int y, int x1, int x2, Uint32 color);
		Uint32 changeBrightness(Uint32 color, Uint32 shade, bool invert = false, bool red = true, bool green = true, bool blue = true, Uint32 red1 = 256, Uint32 green1 = 256, Uint32 blue1 = 256);
		Uint32 changeBrightness(Uint32 color, double brightness = 1.0, bool invert = false, bool red = true, bool green = true, bool blue = true, Uint32 red1 = 256, Uint32 green1 = 256, Uint32 blue1 = 256);
		Uint32 getShade(double brightness = 1.0);
		Uint32 applyPixel(Uint32 color, Uint32 baseColor = 0xFF000000, Uint32 opacity = 256, Uint32 shade = 256, bool doXor = false, bool negate = false, bool red = true, bool green = true, bool blue = true, Uint32 red1 = 256, Uint32 green1 = 256, Uint32 blue1 = 256);
		bool isTextureChanged(double h, double s, double l, bool invert);
		
		RaycastTextureCacheVector textures;
		RaycastTextureCacheVector sprites;
		RaycastCachedTexture defaultTexture;
		RaycastPlayer* player = 0;
		RaycastLevelData* level = 0;
};

#endif