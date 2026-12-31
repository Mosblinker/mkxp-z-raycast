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
#include "raycastleveldata.h"
#include <ruby.h>
#include <string>

// Forward Declaration so that RaycastEntity can use RaycastLevelData
class RaycastLevelData;

class RaycastEntity : public RaycastObject{
	public:
		RaycastEntity();
		RaycastEntity(double x,double y,double dir = 0.0,double radius = 0.0,std::string* texture=nullptr,double moveSpeed = 0.0, double turnSpeed = 0.0, double reach = 0.0);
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
		
		RaycastHit* raycast(const RaycastLevelData &level, double dirX, double dirY, double limit = -1, int ctrlFlags = 0);
		RaycastHit* raycast(const RaycastLevelData &level, Vec2D dir, double limit = -1, int ctrlFlags = 0);
		RaycastHit* raycastForward(const RaycastLevelData &level, double limit = -1, int ctrlFlags = 0);
		RaycastHit* raycastReach(const RaycastLevelData &level, double dirX, double dirY, int ctrlFlags = 0);
		RaycastHit* raycastReach(const RaycastLevelData &level, Vec2D dir, int ctrlFlags = 0);
		RaycastHit* raycastReachForward(const RaycastLevelData &level, int ctrlFlags = 0);
		RaycastHit* raycastToPoint(const RaycastLevelData &level, double x, double y, int hitLimit = 1, int ctrlFlags = 0);
		
		void turn(double r, double delta, double analog = 1.0);
		RaycastHit* move(const RaycastLevelData &level, double dir, double delta, double analog, double speed);
		RaycastHit* move(const RaycastLevelData &level, double dir, double delta, double analog = 1.0);
		RaycastHit* moveForward(const RaycastLevelData &level, double delta, double analog, double speed);
		RaycastHit* moveForward(const RaycastLevelData &level, double delta, double analog = 1.0);
		RaycastHit* moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog, double speed);
		RaycastHit* moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog = 1.0);
		RaycastHit* sprint(const RaycastLevelData &level, double dir, double delta, double analog = 1.0);
		RaycastHit* sprintForward(const RaycastLevelData &level, double delta, double analog = 1.0);
		RaycastHit* sprintCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog = 1.0);
		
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
};

#endif