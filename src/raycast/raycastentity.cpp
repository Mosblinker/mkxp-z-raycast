#include "raycastentity.h"
#include "raycastutils.h"
#include "raycastobject.h"
#include "raycasthit.h"
#include "raycastleveldata.h"
#include <ruby.h>
#include <cmath>
#include <cstdlib>


RaycastEntity::RaycastEntity(double x,double y,double dir,double radius,int texture,double moveSpeed,double turnSpeed,double reach) : RaycastObject(x,y,dir,radius,texture){
	this -> moveSpeed = moveSpeed;
	this -> turnSpeed = turnSpeed;
	sprintSpeed = 0.0;
	this -> reach = reach;
}

RaycastEntity::RaycastEntity(double x,double y,double dir,double radius,int texture,double moveSpeed, double turnSpeed,double reach,double sprintSpeed) : RaycastEntity(x,y,dir,radius,texture,moveSpeed,turnSpeed,reach){
	setSprintSpeed(sprintSpeed);
}

RaycastEntity::RaycastEntity() : RaycastEntity(0.0,0.0) {}

RaycastEntity::RaycastEntity(const RaycastEntity &entity) : RaycastEntity(entity.getX(),entity.getY(),0.0,entity.getRadius(),entity.getTexture(),entity.getMoveSpeed(),entity.getTurnSpeed(),entity.getReach()){
	setSprintSpeed(entity.getSprintSpeed());
	initCopy(entity);
}

void RaycastEntity::initFromArrayEntity(VALUE arr, const char* type, int minLength){
	initFromArray(arr,type,minLength);
	
	VALUE data = rb_ary_entry(arr, 2);
	Check_Type(data, T_ARRAY);
	
	if (RARRAY_LEN(data) < 4)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	
	this -> moveSpeed = NUM2DBL(rb_ary_entry(data, 0));
	this -> turnSpeed = NUM2DBL(rb_ary_entry(data, 1));
	VALUE sprint = rb_ary_entry(data, 2);
	if (!NIL_P(sprint))
		this -> sprintSpeed = NUM2DBL(sprint);
	else
		clearSprintSpeed();
	this -> reach = NUM2DBL(rb_ary_entry(data, 3));
}

RaycastEntity::RaycastEntity(VALUE arr) : RaycastEntity(){
	initFromArrayEntity(arr,"RaycastEntity",2);
}

RaycastEntity::~RaycastEntity(){
	
}

void RaycastEntity::setMoveSpeed(double speed){
	moveSpeed = speed;
}

double RaycastEntity::getMoveSpeed() const{
	return moveSpeed;
}

void RaycastEntity::setTurnSpeed(double speed){
	turnSpeed = speed;
}

double RaycastEntity::getTurnSpeed() const{
	return turnSpeed;
}

void RaycastEntity::setReach(double value){
	reach = value;
}

double RaycastEntity::getReach() const{
	return reach;
}

void RaycastEntity::setSprintSpeed(double speed){
	sprintSpeed = speed;
	setFlag(0x00000800,true);
}

bool RaycastEntity::isSprintSpeedSet() const{
	return isFlagSet(0x00000800);
}


double RaycastEntity::getSprintSpeed() const{
	if (!isSprintSpeedSet())
		return moveSpeed * 1.5;
	return sprintSpeed;
}

void RaycastEntity::clearSprintSpeed(){
	sprintSpeed = 0.0;
	setFlag(0x00000800,false);
}

void RaycastEntity::turn(double r, double delta, double analog){
	rotate(r * delta * analog * -1);
}

RaycastHit* RaycastEntity::raycast(const RaycastLevelData &level, double dirX, double dirY, double limit, int ctrlFlags){
	return raycastFromPoint(level,getX(),getY(),dirX,dirY,limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycast(const RaycastLevelData &level, Vec2D dir, double limit, int ctrlFlags){
	return raycast(level,dir.x,dir.y,limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycastForward(const RaycastLevelData &level, double limit, int ctrlFlags){
	return raycast(level,getDirX(),getDirY(),limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevelData &level, double dirX, double dirY, int ctrlFlags){
	return raycast(level,dirX,dirY,getReach(),ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevelData &level, Vec2D dir, int ctrlFlags){
	return raycastReach(level, dir.x, dir.y, ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReachForward(const RaycastLevelData &level, int ctrlFlags){
	return raycastReach(level, getDirX(),getDirY(), ctrlFlags);
}

RaycastHit* RaycastEntity::move(const RaycastLevelData &level, double dir, double delta, double analog, double speed){
	Vec2D direction = Vec2D(getDirX(),getDirY());
	if (dir != 0.0)
		direction.rotate(dir);
		
	double movement = speed * delta * analog;
	if (movement == 0.0)
		return nullptr;
	
	// Do collision detection
	Vec2D rayDir = Vec2D(direction);
	if (movement < 0.0)
		rayDir.rotate(M_PI);
	
    RaycastHit* hit = raycast(level,rayDir,-1,0x00000001);
    
    if (!hit || hit->distance > std::abs(movement)){
    	setX(getX() + direction.x*movement);
    	setY(getY() + direction.y*movement);
    	if (hit)
    		delete hit;
    	return nullptr;
	} else
		return hit;
}

RaycastHit* RaycastEntity::move(const RaycastLevelData &level, double dir, double delta, double analog){
	return move(level,dir,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevelData &level, double delta, double analog, double speed){
	return move(level,0.0,delta,analog,speed);
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevelData &level, double delta, double analog){
	return moveForward(level,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog, double speed){
	double dir = 0.0;
	// Bound x and y directions to within -1 and 1
	dirX = std::max(std::min(dirX,1),-1);
	dirY = std::max(std::min(dirY,1),-1);
	// If moving left or right
	if (dirX != 0 && dirY == 0){
		speed *= -dirX;
		dir = M_PI_2;
	} 	// If moving forward or backwards
	else if (dirX == 0 && dirY != 0){
		speed *= dirY;
	}	// If moving Forward and Right
	else if (dirX == 1 && dirY == 1){
		dir = M_PI_4 * 3.0;
		speed = -speed;
	}	// If moving Backwards and Left
	else if (dirX == -1 && dirY == -1){
		dir = M_PI_4 * 3.0;
	}	// If moving Backward and Right
	else if (dirX == -1 && dirY == 1){
		dir = M_PI_4;
		speed = -speed;
	}	// If moving Forward and Left
	else if (dirX == 1 && dirY == -1){
		dir = M_PI_4;
	} else {
		return nullptr;
	}
	return move(level,dir,delta,analog,speed);
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog){
	return moveCardinal(level,dirX,dirY,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::sprint(const RaycastLevelData &level, double dir, double delta, double analog){
	return move(level,dir,delta,analog,getSprintSpeed());
}

RaycastHit* RaycastEntity::sprintForward(const RaycastLevelData &level, double delta, double analog){
	return sprint(level,0.0,delta,analog);
}

RaycastHit* RaycastEntity::sprintCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog){
	return moveCardinal(level,dirX,dirY,delta,analog,getSprintSpeed());
}

RaycastObjectClassType RaycastEntity::type() const{
	return RAYCAST_ENTITY;
}

bool RaycastEntity::instanceOf(RaycastObjectClassType type) const{
	return RaycastObject::instanceOf(type) || type == RAYCAST_ENTITY;
}

VALUE RaycastEntity::entityToArray(VALUE arr) const{
	arr = objToArray(arr);
	
	VALUE data = rb_ary_new();
	rb_ary_push(data, rb_float_new(moveSpeed));
	rb_ary_push(data, rb_float_new(turnSpeed));
	if (isSprintSpeedSet())
		rb_ary_push(data, rb_float_new(sprintSpeed));
	else
		rb_ary_push(data, Qnil);
	rb_ary_push(data, rb_float_new(reach));
	
	rb_ary_push(arr, data);
	return arr;
}

VALUE RaycastEntity::toRubyArray(VALUE arr) const{
	return entityToArray(arr);
}

std::string RaycastEntity::toString() const{
	return "#<RaycastEntity "+toStringCommon()+">";
}

bool RaycastEntity::operator==(const RaycastObject &o) const{
	if (!RaycastObject::operator==(o))
		return false;
	const RaycastEntity e = static_cast<const RaycastEntity&>(o);
	return moveSpeed == e.moveSpeed && 
		turnSpeed == e.turnSpeed &&
		reach == e.reach && 
		(!isSprintSpeedSet() || sprintSpeed == e.sprintSpeed);
}