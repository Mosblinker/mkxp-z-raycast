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

enum RaycastObjectType{
	RAYCAST_OBJECT,
	RAYCAST_ENTITY,
	RAYCAST_PLAYER
};
/**
	Base class for all objects and entities in a raycasted world.
*/
class RaycastObject{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastObject();
		RaycastObject(double x,double y,double dir = 0.0,double radius = 0.0);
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
	RaycastObject* obj;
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
	
	private:
		RaycastLevelData(int width, int height, double fr, double fg, double fb, double cr, double cg, double cb);
		
		int w;
		int h;
		Color floor;
		Color ceiling;
		std::vector<int> map;

		int getIndex(int x, int y) const;
};

RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, double dirX, double dirY, double limit = -1, int ctrlFlags = 0);
RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, const Vec2D &dir, double limit = -1, int ctrlFlags = 0);

class RaycastEntity : public RaycastObject{
	public:
		RaycastEntity();
		RaycastEntity(double x,double y,double dir = 0.0,double radius = 0.0,double moveSpeed = 0.0, double turnSpeed = 0.0, double reach = 0.0);
		RaycastEntity(double x,double y,double dir,double radius,double moveSpeed, double turnSpeed, double reach, double sprintSpeed);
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


struct RaycastWallTexture{
	Bitmap* bitmap = nullptr;
	VALUE bitmapRuby = Qnil;
	Color color;
	std::vector<Uint32> pixels;
	int width = 0;
	int height = 0;
	
	// Do not use unless needing to temporarilly create a texture
	RaycastWallTexture(){}
	RaycastWallTexture(Bitmap* bmp, VALUE ruby = Qnil);
	RaycastWallTexture(const Color &c) : color(Color(c.red,c.green,c.blue)) {}
	
	bool isBitmap() const;
	bool isColor() const;
	Uint32 getPixel(int x, int y) const;
};

class RaycastTextureCache{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastTextureCache(Bitmap* defaultTexture = nullptr, VALUE rubyDefault = Qnil);
		
		RaycastWallTexture getWallTexture(int index) const;
		void setWallTexture(int index, const RaycastWallTexture &texture);
		void setWallTexture(int index, Bitmap* bmp, VALUE ruby = Qnil);
		void setWallTexture(int index, const Color &color);
		void addWallTexture(int index, const RaycastWallTexture &texture);
		void addWallTexture(int index, Bitmap* bmp, VALUE ruby = Qnil);
		void addWallTexture(int index, const Color &color);
		void addWallTexture(const RaycastWallTexture &texture);
		void addWallTexture(Bitmap* bmp, VALUE ruby = Qnil);
		void addWallTexture(const Color &color);
		void removeWallTexture(int index);
		void clearWallTextures();
		int wallTextureSize() const;
		
		Bitmap* getDefaultTexture() const;
		void setDefaultTexture(Bitmap* bmp, VALUE ruby = Qnil);
		VALUE getDefaultTextureRuby() const;
		void setDefaultTextureRuby(VALUE ruby);
		RaycastWallTexture getDefaultWallTexture() const;
	
	private:
		std::vector<RaycastWallTexture> wallTextures;
		RaycastWallTexture defaultTexture;
};

int boundToByte(int value);

void drawVerticalStrip(Bitmap &buffer, int x, int y1, int y2, const Bitmap &texture,const RaycastHit &hit, int lineHeight, double brightness = 1.0);

void renderRaycastTemp(Bitmap &buffer, const RaycastLevelData &level, RaycastPlayer &player, const RaycastTextureCache &textures);

void renderRaycastTemp2(Bitmap &buffer, Bitmap &bufferDark, const RaycastLevelData &level, RaycastPlayer &player, const RaycastTextureCache &textures);

Uint32 getSDLColor(const SDL_PixelFormat * format, int r, int g, int b);

Uint32 getSDLColor(const SDL_PixelFormat * format, const Color &color);

Uint32 getSDLColor(const SDL_PixelFormat * format, int rgb);

int fillRect(SDL_Surface *surface, int x, int y, int w, int h, int r, int g, int b);

int fillRect(SDL_Surface *surface, int x, int y, int w, int h, const Color &color);

int fillRect(SDL_Surface *surface, int x, int y, int w, int h, int rgb);

int fillRectU(SDL_Surface *surface, int x, int y, int w, int h, Uint32 rgb);

int drawVertLine(SDL_Surface *surface, int x, int y1, int y2, int r, int g, int b);

int drawVertLine(SDL_Surface *surface, int x, int y1, int y2, const Color &color);

int drawVertLine(SDL_Surface *surface, int x, int y1, int y2, int rgb);

int drawVertLineU(SDL_Surface *surface, int x, int y1, int y2, Uint32 rgb);

void drawVerticalStripSurf(SDL_Surface *surface, int x, int y1, int y2, const RaycastWallTexture &texture,const RaycastHit &hit, int lineHeight, double brightness = 1.0);

void renderRaycastTemp3(Bitmap &buffer, const RaycastLevelData &level, RaycastPlayer &player, RaycastTextureCache &textures);

// TODO: Move raycast rendering code into its own class, and make it reuse the SDL_Surface that it renders to.
class RaycastRenderer : public Disposable{
	public:
		VALUE rubySelf;
		RaycastRenderer(Bitmap *bmp, VALUE ruby = Qnil);
		RaycastRenderer(int width, int height);
		~RaycastRenderer();
		
		int width() const;
		int height() const;
		SDL_Surface* surface() const;
		Bitmap* getBuffer() const;
		VALUE getBufferRuby() const;
		void setBufferRuby(VALUE ruby);
		
		void renderTest(const RaycastLevelData &level, RaycastPlayer &player, RaycastTextureCache &textures);
		
		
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
		Uint32 changeBrightness(Uint32 color, Uint32 shade);
		Uint32 changeBrightness(Uint32 color, double brightness = 1.0);
		Uint32 getShade(double brightness = 1.0);
		
};

#endif