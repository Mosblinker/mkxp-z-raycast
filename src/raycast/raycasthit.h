/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/
#ifndef RAYCASTHIT_H
#define RAYCASTHIT_H
#pragma once
#include "raycastobject.h"
#include <ruby.h>

/**
	Struct for representing a wall or object that was hit by a raycast.
	This should be treated as read only after being initialized.
*/
struct RaycastHit{
	VALUE rubySelf = Qnil;
	double startX;
	double startY;
	double dirX;
	double dirY;
	double distance;
	int hitCount = 1;
	unsigned int ctrlFlags = 0;
	int mapX;
	int mapY;
	int side;
	RaycastObject* obj = 0;
	VALUE objRuby = Qnil;
	RaycastHit(double x, double y, double dirX, double dirY, double distance) : startX(x),startY(y),dirX(dirX),dirY(dirY),distance(distance) {}
	RaycastHit() : RaycastHit(0.0,0.0,1.0,0.0,0.0) {}
	virtual ~RaycastHit() {}
	double getDirRad() const;
	double getDirAngle() const;
	void setWallHit(int x, int y, int side = 0);
	void setObjectHit(RaycastObject* obj);
	bool isWallHit() const;
	bool isObjectHit() const;
	bool isCollision() const;
	bool isFirstHit() const;
	bool isLastHit() const;
	int compareTo(const RaycastHit &o) const;
	bool operator==(const RaycastHit &o) const;
	bool operator!=(const RaycastHit &o) const;
	bool operator<(const RaycastHit &o) const;
	bool operator>(const RaycastHit &o) const;
	bool operator<=(const RaycastHit &o) const;
	bool operator>=(const RaycastHit &o) const;
};

RaycastHit* minHit(RaycastHit* hit1, RaycastHit* hit2);
RaycastHit* maxHit(RaycastHit* hit1, RaycastHit* hit2);

#endif