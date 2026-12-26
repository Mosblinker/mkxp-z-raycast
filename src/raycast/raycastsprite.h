/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTSPRITE_H
#define RAYCASTSPRITE_H
#pragma once
#include <ruby.h>
#include <string>
#include <vector>
#include "etc.h"

class RaycastSpritePath{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastSpritePath(const std::string &path, int directions = 1, int frames = 1);
		RaycastSpritePath(const char* path, int directions = 1, int frames = 1);
		RaycastSpritePath();
		RaycastSpritePath(const RaycastSpritePath &path);
		RaycastSpritePath(VALUE arr);
		
		std::string getPath() const;
		void setPath(const std::string &path);
		void setPath(const char* path);
		DECL_ATTR(Directions, int);
		DECL_ATTR(FrameCount, int);
		
		double getDuration(int index) const;
		void setDuration(int index, double duration);
		std::vector<double>& getDurations();
		const std::vector<double>& getDurations() const;
		VALUE durationRuby = Qnil;
		
		VALUE toMarshalArray(VALUE arr = Qnil) const;
		
		std::string toString() const;
		bool operator==(const RaycastSpritePath &o) const;
	private:
		std::string path;
		int directions;
		int frames;
		std::vector<double> durations;
};

bool areEquivalent(RaycastSpritePath* a, RaycastSpritePath*b);

#endif