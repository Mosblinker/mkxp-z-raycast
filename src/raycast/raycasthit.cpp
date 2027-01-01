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