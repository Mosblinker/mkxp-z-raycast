/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/
#ifndef RAYCASTSPRITECONTROLS_H
#define RAYCASTSPRITECONTROLS_H
#pragma once
#include <ruby.h>
#include "etc.h"

class RaycastSpriteControls{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastSpriteControls();
		
		DECL_ATTR(Opacity, double);
		bool isOpacitySet() const;
		void clearOpacity();
		
		DECL_ATTR(ScaleX, double);
		bool isScaleXSet() const;
		void clearScaleX();
		
		DECL_ATTR(ScaleY, double);
		bool isScaleYSet() const;
		void clearScaleY();
		
		void setScale(double x, double y);
		void setScale(double scale);
		
		DECL_ATTR(Z, double);
		bool isZSet() const;
		void clearZ();
		
		DECL_ATTR(Xor, bool);
		bool isXorSet() const;
		void clearXor();
		
		DECL_ATTR(Negated, bool);
		bool isNegatedSet() const;
		void clearNegated();
		
		bool isHorizFlipped() const;
		bool isVertFlipped() const;
		
		DECL_ATTR(Flags, int);
		bool isFlagSet(int flag) const;
		void setFlag(int flag, bool value);
		
		VALUE toRubyArray();
		virtual VALUE toRubyArray(VALUE arr) = 0;
	protected:
		void initFromArray(const VALUE &arr, const char* type, int minLength = 5);
		VALUE spriteToArray(VALUE arr = Qnil);
	private:
		double opacity = 255;
		double scaleX = 1.0;
		double scaleY = 1.0;
		double z = 0.0;
		int flags = 0;
};

#endif