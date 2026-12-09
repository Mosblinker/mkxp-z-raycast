#include "raycasthit.h"
#include "raycastobject.h"
#include <cmath>

double RaycastHit::getDirRad() const{
	return atan2(dirY,dirX);
}

double RaycastHit::getDirAngle() const{
	return radiansToAngle(getDirRad());
}

void RaycastHit::setWallHit(int x, int y, int side){
	obj = nullptr;
	mapX = x;
	mapY = y;
	this->side = side;
}

void RaycastHit::setObjectHit(RaycastObject* obj){
	this-> obj = obj;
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