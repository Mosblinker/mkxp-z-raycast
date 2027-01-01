/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTENTITY_H
#define RAYCASTENTITY_H
#pragma once
#include "raycastutils.h"
#include "raycastobject.h"
#include "raycasthit.h"
#include "raycastlevel.h"
#include <ruby.h>
#include <string>

// Forward Declaration so that RaycastEntity can use RaycastLevel
class RaycastLevel;

class RaycastEntity : public RaycastObject{
	public:
		RaycastEntity();
		RaycastEntity(double x,double y,double dir = 0.0,double radius = 0.25,std::string* texture=nullptr,double moveSpeed = 5.0, double turnSpeed = 3.0, double reach = 1.0);
		RaycastEntity(double x,double y,double dir,double radius,std::string* texture,double moveSpeed, double turnSpeed, double reach, double sprintSpeed);
		RaycastEntity(const RaycastEntity &entity);
		RaycastEntity(VALUE arr);
		~RaycastEntity();
		
		DECL_ATTR(MoveSpeed, double);
		DECL_ATTR(TurnSpeed, double);
		DECL_ATTR(SprintSpeed, double);
		DECL_ATTR(Reach, double);
		
		bool isSprintSpeedSet() const;
		void clearSprintSpeed();
		
		RaycastHit* raycastReach(const RaycastLevel &level, double dirX, double dirY, unsigned int ctrlFlags);
		RaycastHit* raycastReach(const RaycastLevel &level, Vec2D dir, unsigned int ctrlFlags);
		RaycastHit* raycastReach(const RaycastLevel &level, double dirX, double dirY);
		RaycastHit* raycastReach(const RaycastLevel &level, Vec2D dir);

		RaycastHit* raycastReachForward(const RaycastLevel &level, unsigned int ctrlFlags);
		RaycastHit* raycastReachForward(const RaycastLevel &level);
		
		void turn(double r, double delta, double analog = 1.0);

		void turnToward(double x, double y, double delta, double analog = 1.0);
		void turnToward(const RaycastObject &obj, double delta, double analog = 1.0);
		void turnTowardPlayer(const RaycastLevel &level, double delta, double analog = 1.0);

		RaycastHit* move(const RaycastLevel &level, double dir, double delta, double analog, double speed, unsigned int ctrlFlags);
		RaycastHit* move(const RaycastLevel &level, double dir, double delta, double analog, double speed);
		RaycastHit* move(const RaycastLevel &level, double dir, double delta, double analog = 1.0);

		RaycastHit* moveForward(const RaycastLevel &level, double delta, double analog, double speed, unsigned int ctrlFlags);
		RaycastHit* moveForward(const RaycastLevel &level, double delta, double analog, double speed);
		RaycastHit* moveForward(const RaycastLevel &level, double delta, double analog = 1.0);

		RaycastHit* moveCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog, double speed, unsigned int ctrlFlags);
		RaycastHit* moveCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog, double speed);
		RaycastHit* moveCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog = 1.0);

		RaycastHit* moveToward(const RaycastLevel &level, double x, double y, double delta, double analog, double speed, unsigned int ctrlFlags);
		RaycastHit* moveToward(const RaycastLevel &level, double x, double y, double delta, double analog, double speed);
		RaycastHit* moveToward(const RaycastLevel &level, double x, double y, double delta, double analog = 1.0);

		RaycastHit* moveToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog, double speed, unsigned int ctrlFlags);
		RaycastHit* moveToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog, double speed);
		RaycastHit* moveToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog = 1.0);

		RaycastHit* moveTowardPlayer(const RaycastLevel &level, double delta, double analog, double speed, unsigned int ctrlFlags);
		RaycastHit* moveTowardPlayer(const RaycastLevel &level, double delta, double analog, double speed);
		RaycastHit* moveTowardPlayer(const RaycastLevel &level, double delta, double analog = 1.0);

		RaycastHit* sprint(const RaycastLevel &level, double dir, double delta, double analog, unsigned int ctrlFlags);
		RaycastHit* sprint(const RaycastLevel &level, double dir, double delta, double analog = 1.0);

		RaycastHit* sprintForward(const RaycastLevel &level, double delta, double analog, unsigned int ctrlFlags);
		RaycastHit* sprintForward(const RaycastLevel &level, double delta, double analog = 1.0);

		RaycastHit* sprintCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog, unsigned int ctrlFlags);
		RaycastHit* sprintCardinal(const RaycastLevel &level, int dirX, int dirY, double delta, double analog = 1.0);

		RaycastHit* sprintToward(const RaycastLevel &level, double x, double y, double delta, double analog, unsigned int ctrlFlags);
		RaycastHit* sprintToward(const RaycastLevel &level, double x, double y, double delta, double analog = 1.0);

		RaycastHit* sprintToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog, unsigned int ctrlFlags);
		RaycastHit* sprintToward(const RaycastLevel &level, const RaycastObject &obj, double delta, double analog = 1.0);

		RaycastHit* sprintTowardPlayer(const RaycastLevel &level, double delta, double analog, unsigned int ctrlFlags);
		RaycastHit* sprintTowardPlayer(const RaycastLevel &level, double delta, double analog = 1.0);
		
		RaycastObjectClassType type() const override;
		bool instanceOf(RaycastObjectClassType type) const override;
		
		VALUE toMarshalArray(VALUE arr) const override;

		bool operator==(const RaycastObject &o) const override;
	protected:
		void initFromArrayEntity(VALUE arr, const char* type, int minLength = 2);
		VALUE entityToArray(VALUE arr = Qnil) const ;
	private:
		double moveSpeed;
		double turnSpeed;
		double sprintSpeed;
		double reach;

		RaycastHit* moveImpl(const RaycastLevel &level, double x, double y, double dirX, double dirY, double movement, unsigned int ctrlFlags);
		double getMovement(double delta, double analog, double speed) const;
		unsigned int getRaycastCtrlFlags() const;
};

#endif