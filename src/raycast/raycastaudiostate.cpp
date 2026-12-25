#include "raycastaudiostate.h"
#include "raycastutils.h"
#include <string>
#include <ruby.h>
#include "exception.h"
#include <cstdio>

RaycastAudioState::RaycastAudioState(const RaycastAudioState &state){
	filePath = std::string(state.filePath);
	isPlaying = false;
	isLooping = state.isLooping;
	isGlobal = state.isGlobal;
	volume = state.volume;
	pitch = state.pitch;
	refDist = state.refDist;
	maxDist = state.maxDist;
	timestamp = 0.0;
	rolloff = state.rolloff;
}

int RaycastAudioState::type() const{
	return 0;
}

bool RaycastAudioState::getPlaying() const{
	return isPlaying;
}

void RaycastAudioState::setPlaying(bool value){
	isPlaying = value;
}

bool RaycastAudioState::getLooping() const{
	return isLooping;
}

void RaycastAudioState::setLooping(bool value){
	isLooping = value;
}

bool RaycastAudioState::getGlobal() const{
	return isGlobal;
}

void RaycastAudioState::setGlobal(bool value){
	isGlobal = value;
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
		throw Exception(Exception::ArgumentError, "Pitch must be between 50 and 200");
	pitch = value;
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
	isPlaying = true;
	timestamp = 0.0;
}

bool RaycastAudioState::equals(const RaycastAudioState &o) const{
	return type() == o.type() && filePath == o.filePath && isPlaying == o.isPlaying &&
		isLooping == o.isLooping && isGlobal == o.isGlobal && volume == o.volume && 
		pitch == o.pitch && refDist == o.refDist && maxDist == o.maxDist && 
		timestamp == o.timestamp && rolloff == o.rolloff;
}

bool RaycastAudioState::operator==(const RaycastAudioState &o) const{
	return equals(o);
}

std::string RaycastAudioState::toStringCommon() const{
	return formatString("path=%s, playing=%s, looping=%s, global=%s, volume=%.6g, pitch=%.6g, reference_distance=%.6g, maximum_distance=%.6g, rolloff_factor=%.6g, timestamp=%.6g",
		filePath,boolToString(isPlaying),boolToString(isLooping),boolToString(isGlobal),volume,pitch,refDist,maxDist,rolloff,timestamp);
}

std::string RaycastAudioState::toString() const{
	return "#<RaycastAudio "+toStringCommon()+">";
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

std::string RaycastPositionalAudioState::toString() const{
	return formatString("#<PositionalRaycastAudio x=%.6g, y=%.6g, %s>", x, y, toStringCommon());
}

bool areEquivalent(RaycastAudioState* a, RaycastAudioState* b){
	if (a == b)
		return true;
	if (!a || !b)
		return false;
	return *a == *b;
}