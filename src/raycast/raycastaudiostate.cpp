#include "raycastaudiostate.h"
#include "raycastutils.h"
#include <string>
#include <ruby.h>
#include "exception.h"
#include <cstdio>
#include <cstdlib>

RaycastAudioState::RaycastAudioState(const RaycastAudioState &state){
	filePath = std::string(state.filePath);
	flags = state.flags;
	setPlaying(false);
	volume = state.volume;
	pitch = state.pitch;
	refDist = state.refDist;
	maxDist = state.maxDist;
	timestamp = 0.0;
	rolloff = state.rolloff;
	loops = state.loops;
	currPitch = pitch;
	// currentLoop = 0;
}

int RaycastAudioState::type() const{
	return 0;
}

bool RaycastAudioState::getFlag(int flag) const{
	return (flags & flag) != 0;
}

void RaycastAudioState::setFlag(int flag, bool value){
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
}

bool RaycastAudioState::getPlaying() const{
	return getFlag(0x00000001);
}

void RaycastAudioState::setPlaying(bool value){
	setFlag(0x00000001, value);
}

bool RaycastAudioState::getGlobal() const{
	return getFlag(0x00000002);
}

void RaycastAudioState::setGlobal(bool value){
	setFlag(0x00000002, value);
}

bool RaycastAudioState::getBlockedByWalls() const{
	return getFlag(0x00000004);
}

void RaycastAudioState::setBlockedByWalls(bool value){
	setFlag(0x00000004, value);
}

bool RaycastAudioState::getProgressivelyMuffled() const{
	return getFlag(0x00000008);
}

void RaycastAudioState::setProgressivelyMuffled(bool value){
	setFlag(0x00000008, value);
}

int RaycastAudioState::getLoops() const{
	return loops;
}

void RaycastAudioState::setLoops(int value){
	loops = value;
}

bool RaycastAudioState::getLooping() const{
	return loops != 0;
}

bool RaycastAudioState::isLoopingInfinite() const{
	return loops < 0;
}

double RaycastAudioState::getVolume() const{
	return volume;
}

void RaycastAudioState::setVolume(double value){
	if (value < 0.0 || value > 100.0)
		throw Exception(Exception::ArgumentError, "Volume must be between 0 and 100");
	volume = value;
}

double RaycastAudioState::getPitch() const{
	return pitch;
}

void RaycastAudioState::setPitch(double value){
	if (value < 50.0 || value > 200.0)
		throw Exception(Exception::ArgumentError, "Pitch must be between 1 and 200");
	pitch = value;
	currPitch = pitch;
}

double RaycastAudioState::getRefDist() const{
	return refDist;
}

void RaycastAudioState::setRefDist(double value){
	refDist = value;
}

double RaycastAudioState::getMaxDist() const{
	return maxDist;
}

void RaycastAudioState::setMaxDist(double value){
	maxDist = value;
}

double RaycastAudioState::getRolloff() const{
	return rolloff;
}

void RaycastAudioState::setRolloff(double value){
	if (value < 0.0)
		throw Exception(Exception::ArgumentError, "Rolloff Factor must be greater than or equal to zero");
	rolloff = value;
}

void RaycastAudioState::restart(){
	setPlaying(true);
	timestamp = 0.0;
	// currentLoop = 0;
}

double RaycastAudioState::getPitchRange() const{
	return pitchRange;
}

void RaycastAudioState::setPitchRange(double value){
	if (value < 0.0 || value > 300.0)
		throw Exception(Exception::ArgumentError, "Pitch range must be between 0 and 300");
	pitchRange = value;
}

double RaycastAudioState::generatePitchShift() const{
	if (pitchRange == 0.0)
		return pitch;
	double rangeHalf = pitchRange / 2.0;
	return randDouble(std::max(1.0,pitch-rangeHalf),pitch+rangeHalf);
}

bool RaycastAudioState::equals(const RaycastAudioState &o) const{
	return type() == o.type() && filePath == o.filePath && flags == o.flags &&
		loops == o.loops && volume == o.volume && pitch == o.pitch && refDist == o.refDist && 
		maxDist == o.maxDist && timestamp == o.timestamp && rolloff == o.rolloff && 
		pitchRange == o.pitchRange;// && currPitch == o.currPitch; // && currentLoop == o.currentLoop*/;
}

bool RaycastAudioState::operator==(const RaycastAudioState &o) const{
	return equals(o);
}

RaycastPositionalAudioState::RaycastPositionalAudioState(const RaycastAudioState &state) : RaycastAudioState(state){
	if (state.type() == 1){
		const RaycastPositionalAudioState posAudio = static_cast<const RaycastPositionalAudioState&>(state);
		x = posAudio.x;
		y = posAudio.y;
	} else {
		x = 0.0;
		y = 0.0;
	}
}

int RaycastPositionalAudioState::type() const{
	return 1;
}

RaycastPositionalAudioState::RaycastPositionalAudioState(double x, double y, const RaycastAudioState &state) : RaycastAudioState(state){
	this->x = x;
	this->y = y;
}

double RaycastPositionalAudioState::getX() const{
	return x;
}

void RaycastPositionalAudioState::setX(double value){
	x = value;
}

double RaycastPositionalAudioState::getY() const{
	return y;
}

void RaycastPositionalAudioState::setY(double value){
	y = value;
}

bool RaycastPositionalAudioState::equals(const RaycastAudioState &o) const{
	if (o.type() < 1 || !RaycastAudioState::equals(o))
		return false;
	const RaycastPositionalAudioState pos = static_cast<const RaycastPositionalAudioState&>(o);
	return x == pos.x && y == pos.y;
}

bool areEquivalent(RaycastAudioState* a, RaycastAudioState* b){
	if (a == b)
		return true;
	if (!a || !b)
		return false;
	return *a == *b;
}