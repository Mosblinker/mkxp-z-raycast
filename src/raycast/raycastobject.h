/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/
#ifndef RAYCASTOBJECT_H
#define RAYCASTOBJECT_H
#pragma once
#include "raycastutils.h"
#include "raycastspritecontrols.h"
#include <ruby.h>
#include "etc.h"

enum RaycastObjectType{
	RAYCAST_OBJECT,
	RAYCAST_ENTITY,
	RAYCAST_PLAYER
};
/**
	Base class for all objects and entities in a raycasted world.
*/
class RaycastObject : public RaycastSpriteControls{
	public:
		RaycastObject();
		RaycastObject(double x,double y,double dir = 0.0,double radius = 0.0,int texture = -1);
		RaycastObject(const RaycastObject &obj);
		RaycastObject(const VALUE &arr);
		~RaycastObject();
		
		DECL_ATTR(X, double);
		DECL_ATTR(Y, double);
		DECL_ATTR(DirX, double);
		DECL_ATTR(DirY, double);
		DECL_ATTR(DirRad, double);
		DECL_ATTR(DirAngle, double);
		DECL_ATTR(Active, bool);
		DECL_ATTR(Radius, double);
		DECL_ATTR(Texture, int);
		DECL_ATTR(Hue, double);
		DECL_ATTR(Saturation, double);
		DECL_ATTR(Lightness, double);
		void setHSL(double h, double s, double l);
		
		DECL_ATTR(Inverted, bool);
		DECL_ATTR(Rotated, bool);
		DECL_ATTR(RedChannel, bool);
		DECL_ATTR(GreenChannel, bool);
		DECL_ATTR(BlueChannel, bool);
		
		void setPosition(double x, double y);
		int getMapX() const;
		int getMapY() const;
		
		virtual void rotate(double r);
		
		virtual RaycastObjectType type();
		
		VALUE toRubyArray();
		VALUE toRubyArray(VALUE arr) override;
	protected:
		void initFromArrayObj(const VALUE &arr, const char* type, int minLength = 14);
		VALUE objToArray(VALUE arr = Qnil);
	private:	
		double x;
		double y;
		Vec2D dir;
		double radius;
		int texture;
		double hue;
		double saturation;
		double lightness;
};

#endif