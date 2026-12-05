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

double floatMod(double a, double b);

double angleToRadians(double a);

double radiansToAngle(double r);

Bitmap* getMissingTexture(int width, int height);

Color changeBrightness(const Color &color, double brightness, bool hasAlpha = false);

struct Vec2D{
	
	double x;
	double y;
	
	Vec2D();
	
	Vec2D(double x, double y);
	
	Vec2D(const Vec2D &value);
	
	bool operator==(const Vec2D &value) const;
	
	bool operator!=(const Vec2D &value) const;
	
	Vec2D &operator+=(const Vec2D &value);
	
	Vec2D &operator-=(const Vec2D &value);
	
	Vec2D &operator*=(const Vec2D &value);
	
	Vec2D &operator/=(const Vec2D &value);
	
	Vec2D operator+(const Vec2D &value) const;
	
	Vec2D operator-(const Vec2D &value) const;
	
	Vec2D operator*(const Vec2D &value) const;
	
	Vec2D operator/(const Vec2D &value) const;
	
	void rotate(double r);
};

Vec2 rotateVector(const Vec2 &vector, double r);

class RaycastSpriteControls{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastSpriteControls();
		
		DECL_ATTR(Opacity, double);
		bool isOpacitySet() const;
		void clearOpacity();
		
		DECL_ATTR(ScaleX, double);
		bool isScaleXSet() const;
		void clearScaleX();
		
		DECL_ATTR(ScaleY, double);
		bool isScaleYSet() const;
		void clearScaleY();
		
		void setScale(double x, double y);
		void setScale(double scale);
		
		DECL_ATTR(Z, double);
		bool isZSet() const;
		void clearZ();
		
		DECL_ATTR(Xor, bool);
		bool isXorSet() const;
		void clearXor();
		
		DECL_ATTR(Negated, bool);
		bool isNegatedSet() const;
		void clearNegated();
		
		bool isHorizFlipped() const;
		bool isVertFlipped() const;
		
		DECL_ATTR(Flags, int);
		bool isFlagSet(int flag) const;
		void setFlag(int flag, bool value);
		
		VALUE toRubyArray();
		virtual VALUE toRubyArray(VALUE arr) = 0;
	protected:
		void initFromArray(const VALUE &arr, const char* type, int minLength = 5);
		VALUE spriteToArray(VALUE arr = Qnil);
	private:
		double opacity = 255;
		double scaleX = 1.0;
		double scaleY = 1.0;
		double z = 0.0;
		int flags = 0;
};

class RaycastSpritePath : public RaycastSpriteControls{
	public:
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
		VALUE toRubyArray(VALUE arr) override;
		VALUE durationRuby = Qnil;
		
	private:
		std::string path;
		int directions;
		int frames;
		std::vector<double> durations;
};

enum RaycastObjectType{
	RAYCAST_OBJECT,
	RAYCAST_ENTITY,
	RAYCAST_PLAYER
};
/**
	Base class for all objects and entities in a raycasted world.
*/
class RaycastObject : public RaycastSpriteControls{
	public:
		RaycastObject();
		RaycastObject(double x,double y,double dir = 0.0,double radius = 0.0,int texture = -1);
		RaycastObject(const RaycastObject &obj);
		RaycastObject(const VALUE &arr);
		~RaycastObject();
		
		DECL_ATTR(X, double);
		DECL_ATTR(Y, double);
		DECL_ATTR(DirX, double);
		DECL_ATTR(DirY, double);
		DECL_ATTR(DirRad, double);
		DECL_ATTR(DirAngle, double);
		DECL_ATTR(Active, bool);
		DECL_ATTR(Radius, double);
		DECL_ATTR(Texture, int);
		DECL_ATTR(Hue, double);
		DECL_ATTR(Saturation, double);
		DECL_ATTR(Lightness, double);
		void setHSL(double h, double s, double l);
		
		DECL_ATTR(Inverted, bool);
		DECL_ATTR(Rotated, bool);
		DECL_ATTR(RedChannel, bool);
		DECL_ATTR(GreenChannel, bool);
		DECL_ATTR(BlueChannel, bool);
		
		void setPosition(double x, double y);
		int getMapX() const;
		int getMapY() const;
		
		virtual void rotate(double r);
		
		virtual RaycastObjectType type();
		
		VALUE toRubyArray();
		VALUE toRubyArray(VALUE arr) override;
	protected:
		void initFromArrayObj(const VALUE &arr, const char* type, int minLength = 14);
		VALUE objToArray(VALUE arr = Qnil);
	private:	
		double x;
		double y;
		Vec2D dir;
		double radius;
		int texture;
		double hue;
		double saturation;
		double lightness;
};            
/**
	Struct for representing a wall or object that was hit by a raycast.
	This should be treated as read only after being initialized.
*/
struct RaycastHit{
	double startX;
	double startY;
	double dirX;
	double dirY;
	double distance;
	int mapX;
	int mapY;
	int side;
	RaycastObject* obj = 0;
	RaycastHit(double x, double y, double dirX, double dirY, double distance) : startX(x),startY(y),dirX(dirX),dirY(dirY),distance(distance) {}
	RaycastHit() : RaycastHit(0.0,0.0,1.0,0.0,0.0) {}
	virtual ~RaycastHit() {}
	double getDirRad() const;
	double getDirAngle() const;
	void setWallHit(int x, int y, int side);
	void setObjectHit(RaycastObject* obj);
	bool isWallHit() const;
	bool isObjectHit() const;
};

// Add a proxy class for level data
enum RaycastLevelDataLayerTypeEnum{
	RAYCAST_LEVEL_DATA_COLLISION_LAYER,
	RAYCAST_LEVEL_DATA_HORIZ_FLIPPED_LAYER,
	RAYCAST_LEVEL_DATA_VERT_FLIPPED_LAYER,
	RAYCAST_LEVEL_DATA_INVERTED_LAYER,
	RAYCAST_LEVEL_DATA_ROTATED_LAYER,
	RAYCAST_LEVEL_DATA_HUE_LAYER,
	RAYCAST_LEVEL_DATA_SATURATION_LAYER,
	RAYCAST_LEVEL_DATA_LIGHTNESS_LAYER,
	RAYCAST_LEVEL_DATA_HSL_LAYER,
	RAYCAST_LEVEL_DATA_RED_CHANNEL_LAYER,
	RAYCAST_LEVEL_DATA_GREEN_CHANNEL_LAYER,
	RAYCAST_LEVEL_DATA_BLUE_CHANNEL_LAYER
	
	
	
//	RAYCAST_LEVEL_DATA_FLOOR_LAYER,
//	RAYCAST_LEVEL_DATA_CEILING_LAYER,
};
/**
	
*/
class RaycastLevelData{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastLevelData(int width, int height, int floor = 0, int ceiling = 0);
		RaycastLevelData(int width, int height, const Color &floor, const Color &ceiling);
		~RaycastLevelData();
		
		int width() const;
		int height() const;
		int size() const;
		
		// Floor and ceiling colors
		Color getFloorColor() const;
		void setFloorColor(const Color &color);
		void setFloorColor(int color);
		void setFloorColor(unsigned char r, unsigned char g, unsigned char b);
		Color getCeilingColor() const;
		void setCeilingColor(const Color &color);
		void setCeilingColor(int color);
		void setCeilingColor(unsigned char r, unsigned char g, unsigned char b);
		
		// Map data
		bool contains(int x, int y) const;
		int get(int x, int y) const;
		void set(int x, int y, int value);
		int getFlags(int x, int y) const;
		void setFlags(int x, int y, int flags);
		bool getFlag(int x, int y, int flag) const;
		void setFlag(int x, int y, int flag, bool value);
		bool getHorizFlipped(int x, int y) const;
		void setHorizFlipped(int x, int y, bool value);
		bool getVertFlipped(int x, int y) const;
		void setVertFlipped(int x, int y, bool value);
		bool getInverted(int x, int y) const;
		void setInverted(int x, int y, bool value);
		bool getRotated(int x, int y) const;
		void setRotated(int x, int y, bool value);
		double getHue(int x, int y) const;
		void setHue(int x, int y, double value);
		double getSaturation(int x, int y) const;
		void setSaturation(int x, int y, double value);
		double getLightness(int x, int y) const;
		void setLightness(int x, int y, double value);
		void setHSL(int x, int y, double h, double s, double l);
		bool getRedChannel(int x, int y) const;
		void setRedChannel(int x, int y, bool value);
		bool getGreenChannel(int x, int y) const;
		void setGreenChannel(int x, int y, bool value);
		bool getBlueChannel(int x, int y) const;
		void setBlueChannel(int x, int y, bool value);
		int getCollision(int x, int y) const;
		void setCollision(int x, int y, int value);
//		int getFloor(int x, int y) const;
//		void setFloor(int x, int y, int value);
//		int getCeiling(int x, int y) const;
//		void setCeiling(int x, int y, int value);
		RaycastObject* getObject(int index) const;
		RaycastObject* setObject(int index, RaycastObject* object);
		void addObject(int index, RaycastObject* object);
		void addObject(RaycastObject* object);
		RaycastObject* removeObject(int index);
		void removeAllObjects();
		int getObjectCount() const;
		VALUE objArrRuby;
		
		VALUE getRubyLayer(int type);
		void setRubyLayer(int type, VALUE layer);
		bool hasRubyLayer(int type);
		const std::unordered_map<int, VALUE>* getRubyLayers();
		
	private:
		RaycastLevelData(int width, int height, double fr, double fg, double fb, double cr, double cg, double cb);
		
		int w;
		int h;
		Color floorC;
		Color ceilingC;
		std::vector<int> map;
		std::vector<RaycastObject*> objects;
		std::vector<int> mapFlags;
		std::vector<int> mapCollision;
		std::vector<double> hue;
		std::vector<double> saturation;
		std::vector<double> lightness;
//		std::vector<int> floor;
//		std::vector<int> ceiling;

		int getIndex(int x, int y, bool check = false) const;
		std::unordered_map<int, VALUE> layers;
};

RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, double dirX, double dirY, double limit = -1, int ctrlFlags = 0);
RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, const Vec2D &dir, double limit = -1, int ctrlFlags = 0);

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
		void initFromArrayEntity(const VALUE &arr, const char* type, int minLength = 18);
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

int getRGBIntFromHSL(double n1, double n2, double hue);

Uint32 shiftHSL(Uint32 color, double h, double s, double l);

Uint32 getPixel(int x, int y, int w, int h, const std::vector<Uint32> &pixels);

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

class RaycastTextureCache{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastTextureCache(Bitmap* defaultTexture = nullptr, VALUE rubyDefault = Qnil);
		
		RaycastTextureCacheVector* getTextures();
		
		// Sprites should really only be bitmap textures, however to make them 
		// work, they must also be cached
		RaycastTextureCacheVector* getSprites();
		
		Bitmap* getDefaultTexture() const;
		void setDefaultTexture(Bitmap* bmp, VALUE ruby = Qnil);
		VALUE getDefaultTextureRuby() const;
		void setDefaultTextureRuby(VALUE ruby);
		RaycastCachedTexture getDefaultCachedTexture() const;
	
	private:
		RaycastTextureCacheVector textures;
		RaycastTextureCacheVector sprites;
		RaycastCachedTexture defaultTexture;
};

class RaycastRenderer : public Disposable{
	public:
		VALUE rubySelf;
		RaycastRenderer(Bitmap *bmp, RaycastPlayer* player, RaycastLevelData* level, RaycastTextureCache* textures = nullptr, VALUE ruby = Qnil);
		RaycastRenderer(int width, int height, RaycastPlayer* player, RaycastLevelData* level, RaycastTextureCache* textures = nullptr);
		~RaycastRenderer();
		
		int width() const;
		int height() const;
		SDL_Surface* surface() const;
		Bitmap* getBuffer() const;
		DECL_ATTR(BufferRuby, VALUE);
		RaycastTextureCache* getTextureCache() const;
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
		
		RaycastTextureCache* textures = 0;
		RaycastPlayer* player = 0;
		RaycastLevelData* level = 0;
};

#endif