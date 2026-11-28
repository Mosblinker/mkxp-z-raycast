/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
*/

#ifndef RAYCAST_H
#define RAYCAST_H
#pragma once
#include "bitmap.h"
#include "etc.h"
#include <vector>
#include <variant>

double floatMod(double a, double b);

double angleToRadians(double a);

double radiansToAngle(double r);

Bitmap* getMissingTexture(int width, int height);

Color changeBrightness(const Color &color, double brightness, bool hasAlpha = false);

struct Vector2D{
	
	double x;
	double y;
	
	Vector2D();
	
	Vector2D(double x, double y);
	
	Vector2D(const Vector2D &value);
	
	bool operator==(const Vector2D &value) const;
	
	bool operator!=(const Vector2D &value) const;
	
	Vector2D &operator+=(const Vector2D &value);
	
	Vector2D &operator-=(const Vector2D &value);
	
	Vector2D &operator*=(const Vector2D &value);
	
	Vector2D &operator/=(const Vector2D &value);
	
	Vector2D operator+(const Vector2D &value) const;
	
	Vector2D operator-(const Vector2D &value) const;
	
	Vector2D operator*(const Vector2D &value) const;
	
	Vector2D operator/(const Vector2D &value) const;
	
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
		RaycastObject();
		RaycastObject(double x,double y,double dir = 0.0,double radius = 0.0);
		RaycastObject(const RaycastObject &obj);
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
		int mapX() const;
		int mapY() const;
		
		virtual void rotate(double r);
		
		virtual RaycastObjectType type();
		
	private:
		double x;
		double y;
		Vector2D dir;
		bool active;
		double radius;
};

struct RaycastObjectHit{
	RaycastObject* obj;
	virtual ~RaycastObjectHit() {}
}

struct RaycastWallHit{
	int mapX;
	int mapY;
	int side;
	RaycastWallHit(int x, int y,int side, int type) : mapX(x),mapY(y),side(side) {}
	RaycastWallHit() : RaycastWallHit(0,0,0) {}
};
/**
	Struct for representing a wall or object that was hit by a raycast.
*/
struct RaycastHit{
	double dirX;
	double dirY;
	double distance;
	RaycastHit(double dirX, double dirY, double distance) : dirX(dirX),dirY(dirY),distance(distance) {}
	RaycastHit() : RaycastHit(1.0,0.0,0.0) {}
	virtual ~RaycastHit() {}
	std::variant<RaycastObjectHit,RaycastWallHit> target;
	double dirRad();
	double dirAngle();
};

/**
	
*/
class RaycastLevelData{
	public:
		RaycastLevelData(int width, int height, int floorColor = 0, int ceilingColor = 0);
		
		int width() const;
		int height() const;
		
		// Floor and ceiling colors
		DECL_ATTR(FloorColor, int);
		void setFloorColor(unsigned char r, unsigned char g, unsigned char b);
		DECL_ATTR(CeilingColor, int);
		void setCeilingColor(unsigned char r, unsigned char g, unsigned char b);
		
		// Map data
		bool contains(int x, int y) const;
		int get(int x, int y) const;
		void set(int x, int y, int value);
	
	private:
		int w;
		int h;
		int fColor;
		int cColor;
		std::vector<std::vector<int>> map;
};


class RaycastEntity : public RaycastObject{
	public:
		RaycastEntity();
		RaycastEntity(double x,double y,double dir = 0.0,double radius = 0.0,double moveSpeed = 0.0, double turnSpeed = 0.0, double reach = 0.0);
		RaycastEntity(double x,double y,double dir,double radius,double moveSpeed, double turnSpeed, double reach, double sprintSpeed);
		RaycastEntity(const RaycastEntity &entity);
		~RaycastEntity()
		
		DECL_ATTR(MoveSpeed, double);
		DECL_ATTR(TurnSpeed, double);
		DECL_ATTR(SprintSpeed, double);
		DECL_ATTR(Reach, double);
		
		bool isSprintSpeedSet() const;
		void clearSprintSpeed();
		
		void turn(double r, double delta, double analog = 1.0);
		
		RaycastObjectType type() override;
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
		~RaycastPlayer();
		
		DECL_ATTR(PlaneX, double);
		DECL_ATTR(PlaneY, double);
		
		void rotate(double r) override;
		
		RaycastObjectType type() override;
	private:
		Vector2D plane;
};


#endif