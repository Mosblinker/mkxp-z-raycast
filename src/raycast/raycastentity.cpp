#include "raycastentity.h"
#include "raycastutils.h"
#include "raycastobject.h"
#include "raycasthit.h"
#include "raycastlevel.h"
#include <ruby.h>
#include <cmath>
#include <cstdlib>

RaycastEntity::RaycastEntity(double x,double y,double dir,double radius,std::string* texture,double moveSpeed,double turnSpeed,double reach) : RaycastObject(x,y,dir,radius,texture){
	this -> moveSpeed = moveSpeed;
	this -> turnSpeed = turnSpeed;
	sprintSpeed = 0.0;
	this -> reach = reach;
}

RaycastEntity::RaycastEntity(double x,double y,double dir,double radius,std::string* texture,double moveSpeed, double turnSpeed,double reach,double sprintSpeed) : RaycastEntity(x,y,dir,radius,texture,moveSpeed,turnSpeed,reach){
	setSprintSpeed(sprintSpeed);
}

RaycastEntity::RaycastEntity() : RaycastEntity(0.0,0.0) {}

RaycastEntity::RaycastEntity(const RaycastEntity &entity) : RaycastEntity(entity.getX(),entity.getY(),0.0,entity.getRadius(),entity.getTexture(),entity.getMoveSpeed(),entity.getTurnSpeed(),entity.getReach()){
	setSprintSpeed(entity.getSprintSpeed());
	initCopy(entity);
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

void RaycastEntity::turnToward(double x, double y, double delta, double analog){
	double dx = x - getX();
	double dy = y - getY();
	if (dx == 0 && dy == 0)
		return;
	// Get the distance between this entity and the target
	double dist = std::sqrt(dx*dx+dy*dy);
	if (dist == 0)
		return;
	turn(getDirRad() - atan2(dy/dist,dx/dist),delta,analog);
}

unsigned int RaycastEntity::getRaycastCtrlFlags() const{
	if (getCollision())
		return 0x00000001;
	return 0;
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevel &level, double dirX, double dirY, unsigned int ctrlFlags){
	return raycast(level,dirX,dirY,getReach(),ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevel &level, Vec2D dir, unsigned int ctrlFlags){
	return raycastReach(level, dir.x, dir.y, ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevel &level, double dirX, double dirY){
	return raycastReach(level,dirX,dirY,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevel &level, Vec2D dir){
	return raycastReach(level,dir.x,dir.y);
}

RaycastHit* RaycastEntity::raycastReachForward(const RaycastLevel &level, unsigned int ctrlFlags){
	return raycastReach(level, getDirX(),getDirY(), ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReachForward(const RaycastLevel &level){
	return raycastReachForward(level, getRaycastCtrlFlags());
}

double RaycastEntity::getMovement(double delta, double analog, double speed) const{
	return speed * delta * analog;
}

RaycastHit* RaycastEntity::moveImpl(const RaycastLevel &level, double x, double y, double dirX, double dirY, double movement, unsigned int ctrlFlags){
	double newX = getX() + dirX*movement;
	double newY = getY() + dirY*movement;
	if (newX >= x-0.00001 && newX <= x+0.00001)
		newX = x;
	if (newY >= y-0.00001 && newY <= y+0.00001)
		newY = y;
	RaycastHit* hit = nullptr;
	if (getCollision() && getRadius() > 0){
		double moveX = newX - getX();
		double moveY = newY - getY();
		if (moveX != 0){
			double dirX = (moveX > 0) ? 1.0 : -1.0;
			moveX = std::abs(moveX);
			double reach = moveX + getRadius();

			RaycastHit* hitT = level.raycast(getX(),getY()-getRadius()+0.00001,dirX, 0.0, reach,ctrlFlags);
			RaycastHit* hitB = level.raycast(getX(),getY()+getRadius()-0.00001,dirX, 0.0, reach,ctrlFlags);
			if (!hitT)
				hit = hitB;
			else if (!hitB)
				hit = hitT;
			else if (*hitT < *hitB){
				hit = hitT;
				delete hitB;
			} else {
				hit = hitB;
				delete hitT;
			}

			if (hit)
				moveX = std::min(moveX, std::max(0.0,hit.distance-getRadius()));

			setX(getX()+dirX*moveX);
		}
		if (moveY != 0){
			double dirY = (moveY > 0) ? 1.0 : -1.0;
			moveY = std::abs(moveY);
			double reach = moveY + getRadius();

			RaycastHit* hitL = level.raycast(getX()-getRadius()+0.00001,getY(), 0.0,dirY, reach,ctrlFlags);
			RaycastHit* hitR = level.raycast(getX()+getRadius()-0.00001,getY(), 0.0,dirY, reach,ctrlFlags);

			RaycastHit* hitY = nullptr;
			if (!hitL)
				hitY = hitR;
			else if (!hitR)
				hitY = hitL;
			else if (*hitL < *hitR){
				hitY = hitL;
				delete hitR;
			} else {
				hitY = hitR;
				delete hitL;
			}

			if (hitY)
				moveY = std::min(moveY, std::max(0.0,hitY.distance-getRadius()));
			setY(getY()+dirY*moveY);

			if (hitY){
				if (!hit)
					hit = hitY;
				else if (*hitY < *hit){
					delete hit;
					return hitY;
				} else
					delete hitY;
			}
		}
	} else {
		setX(newX);
		setY(newY);
	}
	return hit;
}

RaycastHit* RaycastEntity::move(const RaycastLevel &level, double dir, double delta, double analog, double speed, unsigned int ctrlFlags){
	double movement = getMovement(delta,analog,speed);
	if (movement == 0.0)
		return nullptr;
	
	double dirX = getDirX();
	double dirY = getDirY();
	rotateVector(dirX,dirY,dir);
	
	return moveImpl(level,-2,-2,dirX,dirY,movement,ctrFlags);
}

RaycastHit* RaycastEntity::move(const RaycastLevel &level, double dir, double delta, double analog, double speed){
	return move(level,dir,delta,analog,speed,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::move(const RaycastLevel &level, double dir, double delta, double analog){
	return move(level,dir,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevel &level, double delta, double analog, double speed, unsigned int ctrlFlags){
	return move(level,0.0,delta,analog,speed,ctrlFlags);
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevel &level, double delta, double analog, double speed){
	return moveForward(level,delta,analog,speed,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevel &level, double delta, double analog){
	return moveForward(level,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog, double speed, unsigned int ctrlFlags){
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
	return move(level,dir,delta,analog,speed,ctrlFlags);
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog, double speed){
	return moveCardinal(level,dirX,dirY,delta,analog,speed,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog){
	return moveCardinal(level,dirX,dirY,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveToward(const RaycastLevel &level, double x, double y, double delta, double analog, double speed, unsigned int ctrlFlags){
	double movement = getMovement(delta,analog,speed);
	if (movement == 0.0)
		return nullptr;
	
	double dx = x - getX();
	double dy = y - getY();
	if (dx == 0 && dy == 0)
		return nullptr;
	// Get the distance between this entity and the target
	double dist = std::sqrt(dx*dx+dy*dy);
	if (dist == 0)
		return nullptr;
	
	return moveImpl(level,x,y,dx / dist,dy / dist,movement,ctrFlags);
}

RaycastHit* RaycastEntity::moveToward(const RaycastLevel &level, double x, double y, double delta, double analog, double speed){
	return moveToward(level,x,y,delta,analog,speed,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::moveToward(const RaycastLevel &level, double x, double y, double delta, double analog){
	return moveToward(level,x,y,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::sprint(const RaycastLevel &level, double dir, double delta, double analog, unsigned int ctrlFlags){
	return move(level,dir,delta,analog,ctrlFlags,getSprintSpeed());
}

RaycastHit* RaycastEntity::sprint(const RaycastLevel &level, double dir, double delta, double analog){
	return sprint(level,dir,delta,analog,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::sprintForward(const RaycastLevel &level, double delta, double analog, unsigned int ctrlFlags){
	return sprint(level,0.0,delta,analog,ctrlFlags);
}

RaycastHit* RaycastEntity::sprintForward(const RaycastLevel &level, double delta, double analog){
	return sprintForward(level,delta,analog,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::sprintCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog, unsigned int ctrlFlags){
	return moveCardinal(level,dirX,dirY,delta,analog,ctrlFlags,getSprintSpeed());
}

RaycastHit* RaycastEntity::sprintCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog){
	return sprintCardinal(level,dirX,dirY,delta,analog,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::sprintToward(const RaycastLevel &level, double x, double y, double delta, double analog, unsigned int ctrlFlags){
	return moveToward(level,x,y,delta,analog,ctrlFlags,getSprintSpeed());
}

RaycastHit* RaycastEntity::sprintToward(const RaycastLevel &level, double x, double y, double delta, double analog){
	return sprintToward(level,x,y,delta,analog,getRaycastCtrlFlags());
}

RaycastObjectClassType RaycastEntity::type() const{
	return RAYCAST_ENTITY;
}

bool RaycastEntity::instanceOf(RaycastObjectClassType type) const{
	return RaycastObject::instanceOf(type) || type == RAYCAST_ENTITY;
}

VALUE RaycastEntity::toMarshalArray(VALUE arr) const{
	return entityToArray(arr);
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