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
		RaycastSpriteControls();
		RaycastSpriteControls(const RaycastSpriteControls &o);
		RaycastSpriteControls(const VALUE &arr);
		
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
		
		DECL_ATTR(Brightness, double);
		bool isBrightnessSet() const;
		void clearBrightness();
		
		DECL_ATTR(Flags, int);
		
		DECL_ATTR(Inverted, bool);
		bool isInvertedSet() const;
		void clearInverted();
		DECL_ATTR(Xor, bool);
		bool isXorSet() const;
		void clearXor();
		DECL_ATTR(Negated, bool);
		bool isNegatedSet() const;
		void clearNegated();
		
		bool isFlagSet(int flag) const;
		void setFlag(int flag, bool value);
		
		VALUE spriteToArray(VALUE arr = Qnil);
	protected:
		void initFromArray(const VALUE &arr, const char* type = "RaycastSpriteControls");
	private:
		double opacity = 255;
		double scaleX = 1.0;
		double scaleY = 1.0;
		double z = 0.0;
		double brightness = 255.0;
		int flags = 0;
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
		// Keep track of this object in Ruby.
		VALUE rubySelf;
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
		
		void setPosition(double x, double y);
		int getMapX() const;
		int getMapY() const;
		
		virtual void rotate(double r);
		
		virtual RaycastObjectType type();
		
		VALUE toRubyArray();
		virtual VALUE toRubyArray(VALUE arr);
	private:	
		double x;
		double y;
		Vec2D dir;
		bool active;
		double radius;
		int texture;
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
//		std::vector<int> floor;
//		std::vector<int> ceiling;

		int getIndex(int x, int y) const;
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
	private:
		double moveSpeed;
		double turnSpeed;
		bool sprintSpeedSet;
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
	int width = 8;
	int height = 8;
	// Only really used for sprites
	RaycastSpriteControls ctrls;
	
	// Do not use unless needing to temporarilly create a texture
	RaycastCachedTexture(){};
	RaycastCachedTexture(Bitmap* bmp, VALUE ruby = Qnil);
	RaycastCachedTexture(const Color &c) : color(Color(c.red,c.green,c.blue)) {};
	
	bool isBitmap() const;
	bool isColor() const;
	Uint32 getPixel(int x, int y) const;
};

class RaycastTextureCache{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastTextureCache(Bitmap* defaultTexture = nullptr, VALUE rubyDefault = Qnil);
		
		RaycastCachedTexture getTexture(int index) const;
		RaycastCachedTexture setTexture(int index, const RaycastCachedTexture &texture);
		RaycastCachedTexture setTexture(int index, Bitmap* bmp, VALUE ruby = Qnil);
		RaycastCachedTexture setTexture(int index, const Color &color);
		void addTexture(int index, const RaycastCachedTexture &texture);
		void addTexture(int index, Bitmap* bmp, VALUE ruby = Qnil);
		void addTexture(int index, const Color &color);
		void addTexture(const RaycastCachedTexture &texture);
		void addTexture(Bitmap* bmp, VALUE ruby = Qnil);
		void addTexture(const Color &color);
		RaycastCachedTexture removeTexture(int index);
		void removeAllTextures();
		int getTextureCount() const;
		
		// Sprites should really only be bitmap textures, however to make them 
		// work, they must also be cached
		RaycastCachedTexture getSprite(int index) const;
		RaycastCachedTexture setSprite(int index, const RaycastCachedTexture &texture);
		RaycastCachedTexture setSprite(int index, Bitmap* bmp, VALUE ruby = Qnil);
		void addSprite(int index, const RaycastCachedTexture &texture);
		void addSprite(int index, Bitmap* bmp, VALUE ruby = Qnil);
		void addSprite(const RaycastCachedTexture &texture);
		void addSprite(Bitmap* bmp, VALUE ruby = Qnil);
		RaycastCachedTexture removeSprite(int index);
		void removeAllSprites();
		int getSpriteCount() const;
		
		Bitmap* getDefaultTexture() const;
		void setDefaultTexture(Bitmap* bmp, VALUE ruby = Qnil);
		VALUE getDefaultTextureRuby() const;
		void setDefaultTextureRuby(VALUE ruby);
		RaycastCachedTexture getDefaultCachedTexture() const;
	
	private:
		std::vector<RaycastCachedTexture> textures;
		std::vector<RaycastCachedTexture> sprites;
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
		VALUE getBufferRuby() const;
		void setBufferRuby(VALUE ruby);
		RaycastTextureCache* getTextureCache() const;
		RaycastPlayer* getPlayer() const;
		void setPlayer(RaycastPlayer* player);
		RaycastLevelData* getLevel() const;
		void setLevel(RaycastLevelData* level);
		
		void renderTest();
		
		
	private:
		void releaseResources() override;
		const char *klassName() const override;
		
		SDL_Surface *buffer = 0;
		Bitmap *image = 0;
		VALUE imageRuby;
		
		Uint32 getSDLColor(int r, int g, int b, int a = 0xFF);
		Uint32 getSDLColor(unsigned int rgb, bool hasAlpha = false);
		Uint32 getSDLColor(const Color &color, bool hasAlpha = false);
		void fillRect(int x, int y, int w, int h, Uint32 color);
		void vertLine(int x, int y1, int y2, Uint32 color);
		void horizLine(int y, int x1, int x2, Uint32 color);
		Uint32 changeBrightness(Uint32 color, Uint32 shade, bool invert = false);
		Uint32 changeBrightness(Uint32 color, double brightness = 1.0, bool invert = false);
		Uint32 getShade(double brightness = 1.0);
		Uint32 applyPixel(Uint32 baseColor, Uint32 color, Uint32 opacity = 256, Uint32 shade = 256, bool invert = false, bool doXor = false, bool negate = false);
		
		RaycastTextureCache* textures = 0;
		RaycastPlayer* player = 0;
		RaycastLevelData* level = 0;
};

#endif