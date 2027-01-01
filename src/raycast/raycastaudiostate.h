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
	RaycastAudioState() {};
	RaycastAudioState(const RaycastAudioState &state);
	RaycastAudioState(VALUE arr);
	std::string filePath;
	unsigned int flags = 0x0000000C;
	int loops = 0;			// < 0 for infinite looping, 0 for no loops, > 0 for a number of loops
	double volume = 100.0;	// Between 0 and 100
	double pitch = 100.0;	// Between 50 and 200
	double refDist = 2.0;	// The full volume radius (local sounds only)
	double maxDist = 20.0;	// The maximum audible radius (local sounds only)
							// For noises made by the player, this is how far 
							// entities can "hear" it. Any entity that "hears" 
							// the sound will be alerted to the player.
	double rolloff = 100.0;	// How fast the sound drops off as the player 
							// moves away. Less than 100 for a slower, gentler fade-out.
							// Greater than 100 for a faster, steeper fade-out
	double timestamp = 0.0;	// The playback offset in seconds (primarily used 
							// for loading and saving to restore sounds)
	// int currentLoop = 0;
	double pitchRange = 16.0;	// Between 0 and 300, range for altering the pitch so a sound doesn't sound too same-y
	double currPitch = 0.0;
	virtual int type() const;
	
	bool getFlag(unsigned int flag) const;
	void setFlag(unsigned int flag, bool value);
	bool getPlaying() const;
	void setPlaying(bool value);
	bool getGlobal() const;
	void setGlobal(bool value);
	bool getBlockedByWalls() const;
	void setBlockedByWalls(bool value);
	bool getProgressivelyMuffled() const;
	void setProgressivelyMuffled(bool value);
	
	int getLoops() const;
	void setLoops(int value);
	bool getLooping() const;
	bool isLoopingInfinite() const;
	double getVolume() const;
	void setVolume(double value);
	double getPitch() const;
	void setPitch(double value);
	double getRefDist() const;
	void setRefDist(double value);
	double getMaxDist() const;
	void setMaxDist(double value);
	double getRolloff() const;
	void setRolloff(double value);
	double getPitchRange() const;
	void setPitchRange(double value);
	
	void restart();
	
	virtual VALUE toMarshalArray(VALUE arr = Qnil) const;
	virtual bool equals(const RaycastAudioState &o) const;
	void initFromRubyCommon(VALUE arr, const char* type, int minLength = 11);
	double generatePitchShift() const;
	
	bool operator==(const RaycastAudioState &o) const;
};

struct RaycastPositionalAudioState : public RaycastAudioState{
	
	RaycastPositionalAudioState() {};
	
	RaycastPositionalAudioState(const RaycastAudioState &state);
	RaycastPositionalAudioState(double x, double y, const RaycastAudioState &state);
	RaycastPositionalAudioState(VALUE arr);
	
	double x = 0.0;
	double y = 0.0;
	
	int type() const override;
	double getX() const;
	void setX(double value);
	double getY() const;
	void setY(double value);
	
	VALUE toMarshalArray(VALUE arr = Qnil) const override;
	bool equals(const RaycastAudioState &o) const override;
};

bool areEquivalent(RaycastAudioState* a, RaycastAudioState* b);

#endif