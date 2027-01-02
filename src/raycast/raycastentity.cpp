#include "raycastentity.h"
#include "raycastutils.h"
#include "raycastobject.h"
#include "raycastplayer.h"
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
	setFlag(0x00010000,true);
}

bool RaycastEntity::isSprintSpeedSet() const{
	return isFlagSet(0x00010000);
}


double RaycastEntity::getSprintSpeed() const{
	if (!isSprintSpeedSet())
		return moveSpeed * 1.5;
	return sprintSpeed;
}

void RaycastEntity::clearSprintSpeed(){
	sprintSpeed = 0.0;
	setFlag(0x00010000,false);
}

void RaycastEntity::turn(double r, double delta, double analog){
	rotate(r * turnSpeed * delta * analog);
}

void RaycastEntity::turnToward(double x, double y, double delta, double analog){
	double dx = x - getX();
	double dy = y - getY();
	if (dx == 0 && dy == 0)
		return;
	double rad = atan2(dy,dx);
	double diff = std::remainder(rad-getDirRad(), M_PI*2.0);
	double maxTurn = std::abs(turnSpeed*delta*analog);
	if (std::abs(diff) <= maxTurn)
		// Just jump to the target angle
		setDirRad(rad);
	else
		rotate((diff > 0.0) ? maxTurn : -maxTurn);
}

void RaycastEntity::turnToward(const RaycastObject &obj, double delta, double analog){
	turnToward(obj.getX(),obj.getY(),delta,analog);
}

void RaycastEntity::turnTowardPlayer(const RaycastLevel &level, double delta, double analog){
	if (level.getPlayer() && !areEquivalent(this,level.getPlayer()))
		turnToward(*level.getPlayer(),delta,analog);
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
			double r = moveX + getRadius();

			RaycastHit* hitT = level.raycast(getX(),getY()-getRadius()+0.00001,dirX, 0.0, r,ctrlFlags);
			RaycastHit* hitB = level.raycast(getX(),getY()+getRadius()-0.00001,dirX, 0.0, r,ctrlFlags);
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
				moveX = std::min(moveX, std::max(0.0,hit->distance-getRadius()));

			setX(getX()+dirX*moveX);
		}
		if (moveY != 0){
			double dirY = (moveY > 0) ? 1.0 : -1.0;
			moveY = std::abs(moveY);
			double r = moveY + getRadius();

			RaycastHit* hitL = level.raycast(getX()-getRadius()+0.00001,getY(), 0.0,dirY, r,ctrlFlags);
			RaycastHit* hitR = level.raycast(getX()+getRadius()-0.00001,getY(), 0.0,dirY, r,ctrlFlags);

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
				moveY = std::min(moveY, std::max(0.0,hitY->distance-getRadius()));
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
		setX(std::max(std::min(newX,double(level.width())), 0.0));
		setY(std::max(std::min(newY,double(level.height())), 0.0));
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
	
	return moveImpl(level,-2,-2,dirX,dirY,movement,ctrlFlags);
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
	if (dirX == 0 && dirY == 0)
		return nullptr;
	return move(level,atan2(dirX,dirY),delta,analog,speed,ctrlFlags);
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
	
	return moveImpl(level,x,y,dx / dist,dy / dist,movement,ctrlFlags);
}

RaycastHit* RaycastEntity::moveToward(const RaycastLevel &level, double x, double y, double delta, double analog, double speed){
	return moveToward(level,x,y,delta,analog,speed,getRaycastCtrlFlags());
}

RaycastHit* RaycastEntity::moveToward(const RaycastLevel &level, double x, double y, double delta, double analog){
	return moveToward(level,x,y,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog, double speed, unsigned int ctrlFlags){
	return moveToward(level,obj.getX(),obj.getY(),delta,analog,speed,ctrlFlags);
}

RaycastHit* RaycastEntity::moveToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog, double speed){
	return moveToward(level,obj.getX(),obj.getY(),delta,analog,speed);
}

RaycastHit* RaycastEntity::moveToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog){
	return moveToward(level,obj.getX(),obj.getY(),delta,analog);
}

RaycastHit* RaycastEntity::moveTowardPlayer(const RaycastLevel &level, double delta, double analog, double speed, unsigned int ctrlFlags){
	if (level.getPlayer() && !areEquivalent(this,level.getPlayer()))
		return moveToward(level,*level.getPlayer(),delta,analog,speed,ctrlFlags);
	return nullptr;
}

RaycastHit* RaycastEntity::moveTowardPlayer(const RaycastLevel &level, double delta, double analog, double speed){
	if (level.getPlayer() && !areEquivalent(this,level.getPlayer()))
		return moveToward(level,*level.getPlayer(),delta,analog,speed);
	return nullptr;
}

RaycastHit* RaycastEntity::moveTowardPlayer(const RaycastLevel &level, double delta, double analog){
	if (level.getPlayer() && !areEquivalent(this,level.getPlayer()))
		return moveToward(level,*level.getPlayer(),delta,analog);
	return nullptr;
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

RaycastHit* RaycastEntity::sprintToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog, unsigned int ctrlFlags){
	return sprintToward(level,obj.getX(),obj.getY(),delta,analog,ctrlFlags);
}

RaycastHit* RaycastEntity::sprintToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog){
	return sprintToward(level,obj.getX(),obj.getY(),delta,analog);
}

RaycastHit* RaycastEntity::sprintTowardPlayer(const RaycastLevel &level, double delta, double analog, unsigned int ctrlFlags){
	if (level.getPlayer() && !areEquivalent(this,level.getPlayer()))
		return sprintToward(level,*level.getPlayer(),delta,analog,ctrlFlags);
	return nullptr;
}

RaycastHit* RaycastEntity::sprintTowardPlayer(const RaycastLevel &level, double delta, double analog){
	if (level.getPlayer() && !areEquivalent(this,level.getPlayer()))
		return sprintToward(level,*level.getPlayer(),delta,analog);
	return nullptr;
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