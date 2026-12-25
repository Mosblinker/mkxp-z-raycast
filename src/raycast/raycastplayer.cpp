#include "raycastplayer.h"
#include "raycastutils.h"
#include "raycastobject.h"
#include "raycastentity.h"
#include <ruby.h>

RaycastPlayer::RaycastPlayer(double x, double y) : RaycastEntity(x,y,0.0,0.0,-1,255,5.0,3.0,1.0){
	plane = Vec2D(0, 0.66);
}

RaycastPlayer::RaycastPlayer(double x, double y, double fov, bool angle) : RaycastPlayer(x,y){
	if (angle)
		fov = angleToRadians(fov);
	plane.y = tan(fov / 2.0);
}

RaycastPlayer::RaycastPlayer() : RaycastPlayer(0.0,0.0){}

RaycastPlayer::RaycastPlayer(double fov,bool angle) : RaycastPlayer(0.0,0.0,fov,angle){}

RaycastPlayer::RaycastPlayer(const RaycastPlayer &player) : RaycastPlayer(player.getX(),player.getY()){
	plane.x = player.getPlaneX();
	plane.y = player.getPlaneY();
	setRadius(player.getRadius());
	setMoveSpeed(player.getMoveSpeed());
	setTurnSpeed(player.getTurnSpeed());
	setTexture(player.getTexture());
	setSprintSpeed(player.getSprintSpeed());
	setReach(player.getReach());
	initCopy(player);
}

RaycastPlayer::~RaycastPlayer(){
	
}

void RaycastPlayer::setPlaneX(double x){
	plane.x = x;
}

double RaycastPlayer::getPlaneX() const{
	return plane.x;
}

void RaycastPlayer::setPlaneY(double y){
	plane.y = y;
}

double RaycastPlayer::getPlaneY() const{
	return plane.y;
}

void RaycastPlayer::rotate(double r){
	RaycastObject::rotate(r);
	plane.rotate(r);
}

RaycastObjectClassType RaycastPlayer::type() const{
	return RAYCAST_PLAYER;
}

std::string RaycastPlayer::toString() const{
	return "#<RaycastPlayer "+toStringCommon(formatString("plane=(%.6g, %.6g), ",plane.x, plane.y))+">";
}

bool RaycastPlayer::operator==(const RaycastObject &o) const{
	if (!RaycastEntity::operator==(o))
		return false;
	const RaycastPlayer p = static_cast<const RaycastPlayer&>(o);
	return plane == p.plane;
}