/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTPLAYER_H
#define RAYCASTPLAYER_H
#pragma once
#include "raycastutils.h"
#include "raycastobject.h"
#include "raycastentity.h"
#include <ruby.h>

class RaycastPlayer : public RaycastEntity{
	public:
		RaycastPlayer();
		RaycastPlayer(double fov,bool angle = false);
		RaycastPlayer(double x,double y);
		RaycastPlayer(double x,double y,double fov,bool angle = false);
		RaycastPlayer(const RaycastPlayer &player);
		RaycastPlayer(VALUE arr);
		~RaycastPlayer();
		
		DECL_ATTR(PlaneX, double);
		DECL_ATTR(PlaneY, double);
		
		void rotate(double r) override;
		
		RaycastObjectClassType type() const override;
		
		VALUE toMarshalArray(VALUE arr) const override;

		std::string toString() const override;
		bool operator==(const RaycastObject &o) const override;
	private:
		Vec2D plane;
};

#endif