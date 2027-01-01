#include "raycasthit.h"
#include "raycastutils.h"
#include "raycastobject.h"
#include <cmath>
#include <ruby.h>

double RaycastHit::getDirRad() const{
	return atan2(dirY,dirX);
}

double RaycastHit::getDirAngle() const{
	return radiansToAngle(getDirRad());
}

void RaycastHit::setWallHit(int x, int y, int side){
	obj = nullptr;
	this -> objRuby = Qnil;
	mapX = x;
	mapY = y;
	this->side = side;
}

void RaycastHit::setObjectHit(RaycastObject* obj){
	this -> obj = obj;
	this -> objRuby = obj->rubySelf;
	mapX = obj->getMapX();
	mapY = obj->getMapY();
	side = -1;
}

bool RaycastHit::isWallHit() const{
	return !obj;
}

bool RaycastHit::isObjectHit() const{
	return !isWallHit();
}

bool RaycastHit::isCollision() const{
	return getIntFlag(ctrlFlags, 0x00000001);
}

bool RaycastHit::isFirstHit() const{
	return getIntFlag(ctrlFlags, 0x00000002) || hitCount < 2;
}

bool RaycastHit::isLastHit() const{
	return !isFirstHit();
}

bool RaycastHit::operator==(const RaycastHit &o) const{
	if (isWallHit() != o.isWallHit())
		return false;
	if (isWallHit()){
		if (mapX != o.mapX || mapY != o.mapY || side != o.side)
			return false;
	} else if (!areEquivalent(obj,o.obj))
		return false;
	return startX == o.startX && startY == o.startY && dirX == o.dirX && dirY == o.dirY && distance == o.distance && 
		hitCount == o.hitCount && ctrlFlags == o.ctrlFlags;
}

bool RaycastHit::operator!=(const RaycastHit &o) const{
	return !(*this == o);
}

int RaycastHit::compareTo(const RaycastHit &o) const{
	if (distance == o.distance)
		return 0;
	else if (distance < o.distance)
		return -1;
	else
		return 1;
}

bool RaycastHit::operator<(const RaycastHit &o) const{
	return compareTo(o) < 0;
}

bool RaycastHit::operator>(const RaycastHit &o) const{
	return compareTo(o) > 0;
}

bool RaycastHit::operator<=(const RaycastHit &o) const{
	return compareTo(o) <= 0;
}

bool RaycastHit::operator>=(const RaycastHit &o) const{
	return compareTo(o) >= 0;
}

RaycastHit* minHit(RaycastHit* hit1, RaycastHit* hit2){
	if (hit1 && hit2){
		if (hit2 < hit1)
			return hit2;
		return hit1;
	} else if (hit1)
		return hit1;
	else if (hit2)
		return hit2;
	return nullptr;
}

RaycastHit* maxHit(RaycastHit* hit1, RaycastHit* hit2){
	if (hit1 && hit2){
		if (hit1 < hit2)
			return hit2;
		return hit1;
	} else if (hit1)
		return hit1;
	else if (hit2)
		return hit2;
	return nullptr;
}