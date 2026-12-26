#include "raycastsprite.h"
#include "raycastutils.h"
#include <ruby.h>
#include <string>
#include <vector>
#include "exception.h"

RaycastSpritePath::RaycastSpritePath(const std::string &path, int directions, int frames){
	rubySelf = Qnil;
	this -> path = std::string(path);
	setDirections(directions);
	setFrameCount(frames);
}

RaycastSpritePath::RaycastSpritePath(const char* path, int directions, int frames){
	rubySelf = Qnil;
	this -> path = std::string(path);
	setDirections(directions);
	setFrameCount(frames);
}

RaycastSpritePath::RaycastSpritePath(const RaycastSpritePath &path){
	rubySelf = Qnil;
	this -> path = std::string(path.getPath());
	this -> directions = path.getDirections();
	setFrameCount(path.getFrameCount());
	for (int i = 0; i < frames; i++)
		durations.at(i) = path.getDuration(i);
}

RaycastSpritePath::RaycastSpritePath() : RaycastSpritePath(""){
	
}

std::string RaycastSpritePath::getPath() const{
	return std::string(path);
}

void RaycastSpritePath::setPath(const std::string &path){
	this -> path = std::string(path);
}

void RaycastSpritePath::setPath(const char* path){
	this -> path = std::string(path);
}

void RaycastSpritePath::setDirections(int dir){
	if (dir <= 0)
		throw Exception(Exception::ArgumentError, "Directions must be a positive, non-zero power of two");
	int bits = 0;
	for (int i = 0; i < sizeof(int); i++){
		int mask = 1 << i;
		if ((dir & mask) != 0)
			bits++;
		if (bits > 1)
			throw Exception(Exception::ArgumentError, "Directions must be a positive, non-zero power of two");
	}
	this -> directions = dir;
}

int RaycastSpritePath::getDirections() const{
	return directions;
}

void RaycastSpritePath::setFrameCount(int size){
	if (size <= 0)
		throw Exception(Exception::ArgumentError, "Frame count must be a positive, non-zero integer");
	this -> frames = size;
	durations.resize(frames, ONE_SIXITH);
}

int RaycastSpritePath::getFrameCount() const{
	return frames;
}

double RaycastSpritePath::getDuration(int index) const{
	if (index < 0 || index >= frames)
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,frames);
	if (index < durations.size())
		return ONE_SIXITH;
	return durations.at(index);
}

void RaycastSpritePath::setDuration(int index, double duration){
	if (index < 0 || index >= frames)
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,frames);
	if (duration <= 0)
		throw Exception(Exception::ArgumentError, "Duration must be a positive, non-zero value");
	if (durations.size() < frames)
		durations.resize(frames, ONE_SIXITH);
	durations.at(index) = duration;
}

std::vector<double>& RaycastSpritePath::getDurations(){
	return durations;
}

const std::vector<double>& RaycastSpritePath::getDurations() const{
	return durations;
}

bool RaycastSpritePath::operator==(const RaycastSpritePath &o) const{
	if (frames != o.frames)
		return false;
	for (int i = 0; i < frames; i++){
		if (getDuration(i) != o.getDuration(i))
			return false;
	}
	return path == o.path && directions == o.directions;
}

bool areEquivalent(RaycastSpritePath* a, RaycastSpritePath*b){
	if (a == b)
		return true;
	if (!a || !b)
		return false;
	return *a == *b;
}