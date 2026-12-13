/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTAUDIOSTATE_H
#define RAYCASTAUDIOSTATE_H
#pragma once
#include <string>
#include <ruby.h>

struct RaycastAudioState{
	VALUE rubySelf = Qnil;
	std::string filePath;
	bool isPlaying = false;
	bool isLooping = false;
	bool isGlobal = false;
	double volume = 1.0;	// Between 0 and 1
	double pitch = 1.0;		// Between 0.5 and 2
	double refDist = 2.0;	// The full volume radius (local sounds only)
	double maxDist = 20.0;	// The maximum audible radius (local sounds only)
	double timestamp = 0.0;	// The playback offset in seconds (primarily used 
							// for loading and saving to restore sounds)
	VALUE toRubyArray(VALUE arr = Qnil);
	
};

RaycastAudioState getRaycastAudioState(const VALUE &arr);

#endif