#include "raycastlevel.h"
#include "raycastaudiostate.h"
#include "raycastpointerlist.h"
#include "raycastpointernamemap.h"
#include "raycastobject.h"
#include "raycastplayer.h"
#include "raycasthit.h"
#include "etc.h"
#include <vector>
#include <ruby.h>
#include <unordered_map>
#include <cmath>
#include <cstdlib>
#include <sigslot/signal.hpp>

RaycastLevel::RaycastLevel(int width, int height, RaycastPlayer* player, double fr, double fg, double fb, double cr, double cg, double cb){
	w = width;
	h = height;
	this -> floorC = Color(fr,fg,fb);
	this -> ceilingC = Color(cr,cg,cb);
	int size = w*h;
	map.resize(size, 0);
	mapFlags.resize(size, 0x00000070);
	mapCollision.resize(size, 0);
	hsl.resize(size);
	hslRuby.resize(size, Qnil);
	hslCon.resize(size);
//	floor.resize(size, 0);
//	ceiling.resize(size, 0);
	this->player = player;
	rubySelf = Qnil;
}

RaycastLevel::RaycastLevel(int width, int height, RaycastPlayer* player, const Color &floor, const Color &ceiling) : 
		RaycastLevel(width,height,player,floor.red,floor.green,floor.blue,ceiling.red,ceiling.green,ceiling.blue){
	
}

RaycastLevel::RaycastLevel(int width, int height, RaycastPlayer* player, int floor, int ceiling)  : 
		RaycastLevel(width,height,player,(floor >> 16) & 0xFF,(floor >> 8) & 0xFF,floor & 0xFF,(ceiling >> 16) & 0xFF,(ceiling >> 8) & 0xFF,ceiling & 0xFF){
	
}

RaycastLevel::~RaycastLevel(){
	for (int i = 0; i < hslCon.size(); i++){
		hslCon.at(i).disconnect();
	}
	floorCCon.disconnect();
	ceilingCCon.disconnect();
}

int RaycastLevel::width() const{
	return w;
}

int RaycastLevel::height() const{
	return h;
}

int RaycastLevel::size() const{
	return w * h;
}

Color& RaycastLevel::getFloorColor(){
	return floorC;
}

const Color& RaycastLevel::getFloorColor() const{
	return floorC;
}

void RaycastLevel::setFloorColor(const Color &color){
	floorC.red = color.red;
	floorC.green = color.green;
	floorC.blue = color.blue;
	// updateHeapColor(floorC,floorColorRuby, floorCCon);
}

void RaycastLevel::setFloorColor(int color){
	floorC = Color((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
	// updateHeapColor(floorC,floorColorRuby, floorCCon);
}

void RaycastLevel::setFloorColor(unsigned char r, unsigned char g, unsigned char b){
	floorC = Color(r, g, b);
	// updateHeapColor(floorC,floorColorRuby, floorCCon);
}

Color& RaycastLevel::getCeilingColor(){
	return ceilingC;
}

const Color& RaycastLevel::getCeilingColor() const{
	return ceilingC;
}

void RaycastLevel::setCeilingColor(const Color &color){
	ceilingC.red = color.red;
	ceilingC.green = color.green;
	ceilingC.blue = color.blue;
}

void RaycastLevel::setCeilingColor(int color){
	ceilingC = Color((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

void RaycastLevel::setCeilingColor(unsigned char r, unsigned char g, unsigned char b){
	ceilingC = Color(r, g, b);
}

bool RaycastLevel::contains(int x, int y) const{
	return x >= 0 && x < w && y >= 0 && y < h;
}

int RaycastLevel::getIndex(int x, int y, bool check) const{
	if (check && !contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	return y*w+x;
}

int RaycastLevel::get(int x, int y) const{
	if (!contains(x,y))
		return 1;
	return map.at(getIndex(x,y));
}

void RaycastLevel::set(int x, int y, int value){
	map.at(getIndex(x,y,true)) = value;
}

int RaycastLevel::getFlags(int x, int y) const{
	if (!contains(x,y))
		return 0;
	return mapFlags.at(getIndex(x,y));
}

void RaycastLevel::setFlags(int x, int y, int value){
	mapFlags.at(getIndex(x,y,true)) = value;
}

bool RaycastLevel::getFlag(int x, int y, int flag) const{
	return (getFlags(x,y) & flag) != 0;
}

void RaycastLevel::setFlag(int x, int y, int flag, bool value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	int flags = getFlags(x,y);
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
	setFlags(x,y,flags);
}

bool RaycastLevel::getHorizFlipped(int x, int y) const{
	return getFlag(x,y,0x00000001);
}

void RaycastLevel::setHorizFlipped(int x, int y, bool value){
	setFlag(x,y,0x00000001,value);
}

bool RaycastLevel::getVertFlipped(int x, int y) const{
	return getFlag(x,y,0x00000002);
}

void RaycastLevel::setVertFlipped(int x, int y, bool value){
	setFlag(x,y,0x00000002,value);
}

bool RaycastLevel::getInverted(int x, int y) const{
	return getFlag(x,y,0x00000004);
}

void RaycastLevel::setInverted(int x, int y, bool value){
	setFlag(x,y,0x00000004,value);
}

bool RaycastLevel::getRotated(int x, int y) const{
	return getFlag(x,y,0x00000008);
}

void RaycastLevel::setRotated(int x, int y, bool value){
	setFlag(x,y,0x00000008,value);
}

bool RaycastLevel::getRedChannel(int x, int y) const{
	return getFlag(x,y,0x00000010);
}

void RaycastLevel::setRedChannel(int x, int y, bool value){
	setFlag(x,y,0x00000010,value);
}

bool RaycastLevel::getGreenChannel(int x, int y) const{
	return getFlag(x,y,0x00000020);
}

void RaycastLevel::setGreenChannel(int x, int y, bool value){
	setFlag(x,y,0x00000020,value);
}

bool RaycastLevel::getBlueChannel(int x, int y) const{
	return getFlag(x,y,0x00000040);
}

void RaycastLevel::setBlueChannel(int x, int y, bool value){
	setFlag(x,y,0x00000040,value);
}

ShiftHSL& RaycastLevel::getHSL(int x, int y){
	return hsl.at(getIndex(x,y,true));
}

const ShiftHSL& RaycastLevel::getHSL(int x, int y) const{
	return hsl.at(getIndex(x,y,true));
}

void RaycastLevel::setHSL(int x, int y, const ShiftHSL& hsl){
	setHSL(x,y,hsl.hue,hsl.saturation,hsl.lightness);
}

VALUE RaycastLevel::getHSLRuby(int x, int y) const{
	if (!contains(x,y))
		return Qnil;
	return hslRuby.at(getIndex(x,y));
}

void RaycastLevel::setHSLRuby(int x, int y, VALUE hsl){
	if (contains(x,y))
		hslRuby.at(getIndex(x,y)) = hsl;
}

void RaycastLevel::bindHSL(int x, int y, ShiftHSL *heapHSL){
	if (contains(x,y)){
		int index = getIndex(x,y);
		hslCon.at(index).disconnect();
		hslCon.at(index) = heapHSL->valueChanged.connect([this, index, heapHSL](){
			if (index >= 0 && index < size()){
				hsl.at(index).set(heapHSL->hue,heapHSL->saturation,heapHSL->lightness);
			}
		});
	}
}

int RaycastLevel::getCollision(int x, int y) const{
	if (!contains(x,y))
		return 1;
	return mapCollision.at(getIndex(x,y));
}

void RaycastLevel::setCollision(int x, int y, int collision){
	if (contains(x,y))
		mapCollision.at(getIndex(x,y)) = collision;
	else
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
}

//int RaycastLevel::getFloor(int x, int y) const{
//	if (!contains(x,y))
//		return 0;
//	return floor.at(getIndex(x,y));
//}
//
//void RaycastLevel::setFloor(int x, int y, int value){
//	if (contains(x,y))
//		floor.at(getIndex(x,y)) = value;
//	else
//		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
//}
//
//int RaycastLevel::getCeiling(int x, int y) const{
//	if (!contains(x,y))
//		return 0;
//	return ceiling.at(getIndex(x,y));
//}
//
//void RaycastLevel::setCeiling(int x, int y, int value){
//	if (contains(x,y))
//		ceiling.at(getIndex(x,y)) = value;
//	else
//		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
//}

VALUE RaycastLevel::getRubyLayer(int type) const{
	if (hasRubyLayer(type))
		return layers.at(type);
	return Qnil;
}

void RaycastLevel::setRubyLayer(int type, VALUE layer){
	if (hasRubyLayer(type))
		layers.at(type) = layer;
	else
		layers.emplace(type,layer);
}

bool RaycastLevel::hasRubyLayer(int type) const{
	return layers.count(type);
}

const std::unordered_map<int, VALUE>* RaycastLevel::getRubyLayers() const{
	return &layers;
}

RaycastPointerNameMap<RaycastPositionalAudioState>& RaycastLevel::getAudioStates(){
	return audioStates;
}

const RaycastPointerNameMap<RaycastPositionalAudioState>& RaycastLevel::getAudioStates() const{
	return audioStates;
}

RaycastPointerList<RaycastPositionalAudioState>& RaycastLevel::getOneShotAudioStates(){
	return oneShotAudio;
}

const RaycastPointerList<RaycastPositionalAudioState>& RaycastLevel::getOneShotAudioStates() const{
	return oneShotAudio;
}

RaycastPointerList<RaycastObject>& RaycastLevel::getObjects(){
	return objects;
}

const RaycastPointerList<RaycastObject>& RaycastLevel::getObjects() const{
	return objects;
}

RaycastPlayer* RaycastLevel::getPlayer() const{
	return player;
}

void RaycastLevel::setPlayer(RaycastPlayer* player){
	this->player = player;
}

int RaycastLevel::getFlags() const{
	return flags;
}

void RaycastLevel::setFlags(int flags){
	this -> flags = flags;
}

bool RaycastLevel::getFlag(int flag) const{
	return (flags & flag) != 0;
}

void RaycastLevel::setFlag(int flag, bool value){
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
}

double RaycastLevel::getScreenRedChannel() const{
	return redChannel;
}

void RaycastLevel::setScreenRedChannel(double value){
	if (value < 0 || value > 255)
		throw Exception(Exception::ArgumentError, "Red channel must be between 0 and 255");
	redChannel = value;
}

double RaycastLevel::getScreenGreenChannel() const{
	return greenChannel;
}

void RaycastLevel::setScreenGreenChannel(double value){
	if (value < 0 || value > 255)
		throw Exception(Exception::ArgumentError, "Green channel must be between 0 and 255");
	greenChannel = value;
}

double RaycastLevel::getScreenBlueChannel() const{
	return blueChannel;
}

void RaycastLevel::setScreenBlueChannel(double value){
	if (value < 0 || value > 255)
		throw Exception(Exception::ArgumentError, "Blue channel must be between 0 and 255");
	blueChannel = value;
}

bool RaycastLevel::getScreenInverted() const{
	return getFlag(0x00000001);
}

void RaycastLevel::setScreenInverted(bool value){
	return setFlag(0x00000001, value);
}

bool RaycastLevel::getScreenHorizFlipped() const{
	return getFlag(0x00000010);
}

void RaycastLevel::setScreenHorizFlipped(bool value){
	return setFlag(0x00000002, value);
}

bool RaycastLevel::getScreenVertFlipped() const{
	return getFlag(0x00000004);
}

void RaycastLevel::setScreenVertFlipped(bool value){
	return setFlag(0x00000004, value);
}

void RaycastLevel::playOneShotAudio(double x, double y, const RaycastAudioState &state){
	if (state.loops < 0)
		throw Exception(Exception::ArgumentError, "One Shot audio must not loop infinitely");
	RaycastPositionalAudioState* audio = new RaycastPositionalAudioState(x,y,state);
	audio->setGlobal(false);
	audio->restart();
	oneShotAudio.add(audio);
}

void RaycastLevel::playOneShotAudio(const RaycastPositionalAudioState &state){
	if (state.loops < 0)
		throw Exception(Exception::ArgumentError, "One Shot audio must not loop infinitely");
	RaycastPositionalAudioState* audio = new RaycastPositionalAudioState(state);
	audio->restart();
	oneShotAudio.add(audio);
}

void RaycastLevel::playOneShotAudio(double x, double y, const std::string &path, bool isGlobal, double volume, double pitch, double pitchRange, int loops, double refDist, double maxDist, double rolloff, bool blockedByWalls, bool progressiveMuffle){
	if (loops < 0)
		throw Exception(Exception::ArgumentError, "One Shot audio must not loop infinitely");
	RaycastPositionalAudioState* audio = new RaycastPositionalAudioState();
	audio->x = x;
	audio->y = y;
	audio->filePath = path;
	audio->setPlaying(true);
	audio->setGlobal(isGlobal);
	audio->setLoops(loops);
	audio->setVolume(volume);
	audio->setPitch(pitch);
	audio->setRefDist(refDist);
	audio->setMaxDist(maxDist);
	audio->setRolloff(rolloff);
	audio->setPitchRange(pitchRange);
	audio->setBlockedByWalls(blockedByWalls);
	audio->setProgressivelyMuffled(progressiveMuffle);
	oneShotAudio.add(audio);
}

void RaycastLevel::playOneShotAudio(double x, double y, const std::string &path, double volume, double pitch, double pitchRange, int loops, double refDist, double maxDist, double rolloff, bool blockedByWalls, bool progressiveMuffle){
	playOneShotAudio(x,y,path,false,volume,pitch,pitchRange,loops,refDist,maxDist,rolloff,blockedByWalls,progressiveMuffle);
}

void RaycastLevel::playOneShotGlobalAudio(const std::string &path, double volume, double pitch, double pitchRange, int loops){
	playOneShotAudio(0, 0, path, true, volume, pitch,pitchRange,loops);
}

void RaycastLevel::playOneShotGlobalAudio(const RaycastAudioState &state){
	if (state.loops < 0)
		throw Exception(Exception::ArgumentError, "One Shot audio must not loop infinitely");
	RaycastPositionalAudioState* audio = new RaycastPositionalAudioState(state);
	audio->setGlobal(true);
	audio->restart();
	oneShotAudio.add(audio);
}

RaycastHit* RaycastLevel::raycast(double x, double y, double dirX, double dirY, double dist, int ctrlFlags, int hitLimit) const{
	double x2 = -2;
	double y2 = -2;
	if (dist >= 0){
		x2 = x + dist*dirX;
		y2 = y + dist*dirY;
	}
	return raycastImpl(x,y,x2,y2,dirX,dirY,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycast(double x, double y, const Vec2D &dir, double dist, int ctrlFlags, int hitLimit) const{
	return raycast(x,y,dir.x,dir.y,dist,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycast(const RaycastObject &obj, double dirX, double dirY, double dist, int ctrlFlags, int hitLimit) const{
	return raycast(obj.getX(),obj.getY(),dirX,dirY,dist,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycast(const RaycastObject &obj, const Vec2D &dir, double dist, int ctrlFlags, int hitLimit) const{
	return raycast(obj,dir.x,dir.y,dist,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastForward(const RaycastObject &obj, double dist, int ctrlFlags, int hitLimit) const{
	return raycast(obj,obj.getDirX(),obj.getDirY(),dist,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastRad(double x, double y, double rad, double dist, int ctrlFlags, int hitLimit) const{
	return raycast(x,y,cos(rad),sin(rad),dist,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastRad(const RaycastObject &obj, double rad, double dist, int ctrlFlags, int hitLimit) const{
	return raycastRad(obj.getX(),obj.getY(),rad,dist,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastPoints(double x1, double y1, double x2, double y2, int ctrlFlags, int hitLimit) const{
	double dx = x2-x1;
	double dy = y2-y1;

	if (dx == 0 && dy == 0)
		return nullptr;
	// Get the distance between the two points
	double dist = std::sqrt(dx*dx+dy*dy);
	// If the distance between the two points is too minisuel to register a difference
	if (dist <= 0.00001)
		return nullptr;
	return raycastImpl(x1,y1,x2,y2,dx / dist,dy / dist,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastPoints(const RaycastObject &obj1, double x2, double y2, int ctrlFlags, int hitLimit) const{
	return raycastPoints(obj1.getX(),obj1.getY(),x2,y2,ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastPoints(double x1, double y1, const RaycastObject &obj2, int ctrlFlags, int hitLimit) const{
	return raycastPoints(x1,y1,obj2.getX(),obj2.getY(),ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastPoints(const RaycastObject &obj1, const RaycastObject &obj2, int ctrlFlags, int hitLimit) const{
	return raycastPoints(obj1,obj2.getX(),obj2.getY(),ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastToPlayer(double x, double y, int ctrlFlags, int hitLimit) const{
	if (player)
		return raycastPoints(x,y,*player,ctrlFlags,hitLimit);
	return nullptr;
}

RaycastHit* RaycastLevel::raycastToPlayer(const RaycastObject &obj, int ctrlFlags, int hitLimit) const{
	return raycastToPlayer(obj.getX(),obj.getY(),ctrlFlags,hitLimit);
}

RaycastHit* RaycastLevel::raycastImpl(double x1, double y1, double x2, double y2, double dirX, double dirY, int ctrlFlags, int hitLimit) const{
	// TODO: Add code to handle hitting objects and determining what can be hit by the raycast
	// TODO: Also maybe code to handle walkthrough walls
	// TODO: Also add code for varying wall thicknesses.

	bool collision = (ctrlFlags & 0x00000001) != 0;
	bool firstHit = (ctrlFlags & 0x00000002) != 0;

	// Get which box the raycast starts in
	int mapX = (int)x1;
	int mapY = (int)y1;

	// Get which box the raycast starts in
	int mapX2 = (int)x2;
	int mapY2 = (int)y2;

	// If they are in the same square
	if (mapX == mapX2 && mapY == mapY2)
		return nullptr;

	// The length of the ray from the current position to the next x or y-side of the box
	double sideDistX, sideDistY;

	// The length of the ray from one x or y-side to the next x or y-side of the box
	double deltaDistX = 1.0 / dirX;
	if (!std::isinf(deltaDistX))
		deltaDistX = std::abs(deltaDistX);
	double deltaDistY = 1.0 / dirY;
	if (!std::isinf(deltaDistY))
		deltaDistY = std::abs(deltaDistY);
	double distance;

	// What direction to step in the x or y-direction (either +1 or -1)
	int stepX, stepY;
	
	// Was there a wall hit?
	int hit = 0;
	// Was it a North/South wall or an East/West wal that was hit?
	int side;

	// Calculate the step and intitial sideDist
	if (dirX < 0){
		stepX = -1;
		sideDistX = (x1 - mapX) * deltaDistX;
	} else {
		stepX = 1;
		sideDistX = (mapX + 1.0 - x1) * deltaDistX;
	}
	if (dirY < 0){
		stepY = -1;
		sideDistY = (y1 - mapY) * deltaDistY;
	} else {
		stepY = 1;
		sideDistY = (mapY + 1.0 - y1) * deltaDistY;
	}

	int hitX = -2;
	int hitY = 0;
	// Perform the Digital Difference Analysis algorithm
	while (hit < hitLimit && contains(mapX,mapY) && mapX != mapX2 && mapY != mapY2){
		// Jump to the next map square, either in the x or y direction
		if (sideDistX < sideDistY){
			sideDistX += deltaDistX;
			mapX += stepX;
			side = 1;
		} else {
			sideDistY += deltaDistY;
			mapY += stepY;
            side = 0;
		}
		bool isHit = false;
		if (!contains(mapX,mapY))
			isHit = true;
		// Check if the ray has hit a wall
		else if (collision){
			if (getCollision(mapX,mapY) > 0)
				isHit = true;
		} else if (get(mapX,mapY) > 0)
			isHit = true;
		if (isHit){
			hit++;
			if (hitX < -1 || !firstHit){
				hitX = mapX;
				hitY = mapY;
			}
		}
	}

	// Calculate the distance
    if (side == 1)
        distance = sideDistX - deltaDistX;
    else
        distance = sideDistY - deltaDistY;

    if (hit > 0){
    	RaycastHit* target = new RaycastHit(x1,y1,dirX,dirY,distance);
    	target->setWallHit(mapX,mapY,side);
		target->hitCount = hit;
    	return target;
	} else
        return nullptr;
}

RaycastHit* raycastFromPoint(const RaycastLevel &level, double x, double y, double dirX, double dirY, double limit, int ctrlFlags){
	// TODO: Add code to handle hitting objects and determining what can be hit by the raycast
	// TODO: Also maybe code to handle walkthrough walls
	// TODO: Also add code for varying wall thicknesses.
	
	// Get which box the raycast starts in
	int mapX = (int)x;
	int mapY = (int)y;
	
	bool collision = (ctrlFlags & 0x00000001) != 0;
	
	// The length of the ray from the current position to the next x or y-side of the box
	double sideDistX, sideDistY;
	
	// The length of the ray from one x or y-side to the next x or y-side of the box
	double deltaDistX = 1.0 / dirX;
	if (!std::isinf(deltaDistX))
		deltaDistX = std::abs(deltaDistX);
	double deltaDistY = 1.0 / dirY;
	if (!std::isinf(deltaDistY))
		deltaDistY = std::abs(deltaDistY);
	double distance;
	
	// What direction to step in the x or y-direction (either +1 or -1)
	int stepX, stepY;
	
	// Was there a wall hit?
	int hit = 0;
	// Was it a North/South wall or an East/West wal that was hit?
	int side;
	
	// Calculate the step and intitial sideDist
	if (dirX < 0){
		stepX = -1;
		sideDistX = (x - mapX) * deltaDistX;
	} else {
		stepX = 1;
		sideDistX = (mapX + 1.0 - x) * deltaDistX;
	}
	if (dirY < 0){
		stepY = -1;
		sideDistY = (y - mapY) * deltaDistY;
	} else {
		stepY = 1;
		sideDistY = (mapY + 1.0 - y) * deltaDistY;
	}
	
	// Perform the Digital Difference Analysis algorithm
	while (hit == 0 && level.contains(mapX,mapY)){
		// Jump to the next map square, either in the x or y direction
		if (sideDistX < sideDistY){
			sideDistX += deltaDistX;
			mapX += stepX;
			side = 1;
		} else {
			sideDistY += deltaDistY;
			mapY += stepY;
            side = 0;
		}
		if (!level.contains(mapX,mapY))
			hit = 1;
		// Check if the ray has hit a wall
		else if (collision){
			if (level.getCollision(mapX,mapY) > 0)
				hit = 1;
		} else if (level.get(mapX,mapY) > 0)
			hit = 1;
		// If the ray has hit the limit in distance before we 
		if (limit > 0 && !std::isinf(limit) && ((side == 1 && sideDistX - deltaDistX > limit) || (side == 0 && sideDistY - deltaDistY > limit)))
			break;
	}
	if (!level.contains(mapX,mapY))
		hit = 1;
	
	// Calculate the distance
    if (side == 1)
        distance = sideDistX - deltaDistX;
    else
        distance = sideDistY - deltaDistY;

    if (hit == 1 && (limit <= 0 || std::isinf(limit) || distance <= limit)){
    	RaycastHit* target = new RaycastHit(x,y,dirX,dirY,distance);
    	target->setWallHit(mapX,mapY,side);
    	return target;
	} else
        return nullptr;
}

RaycastHit* raycastFromPoint(const RaycastLevel &level, double x, double y, const Vec2D &dir, double limit, int ctrlFlags){
	return raycastFromPoint(level,x,y,dir.x,dir.y,limit,ctrlFlags);
}

RaycastHit* raycastBetweenPoints(const RaycastLevel &level, double x1, double y1, double x2, double y2, int hitLimit, int ctrlFlags){
	// TODO: Add code to handle hitting objects and determining what can be hit by the raycast
	// TODO: Also maybe code to handle walkthrough walls
	// TODO: Also add code for varying wall thicknesses.
	// TODO: Add support for closed doors

	// Get which box the raycast starts in
	int mapX = (int)x1;
	int mapY = (int)y1;
	int mapX2 = (int) x2;
	int mapY2 = (int) y2;

	if (hitLimit == 0)
		hitLimit = 1;

	// The two points occupy the same cell
	if (mapX == mapX2 && mapY == mapY2)
		return nullptr;
	
	bool collision = (ctrlFlags & 0x00000001) != 0;

	double dx = x2-x1;
	double dy = y2-y1;
	// Get the distance between the two points
	double dist = std::sqrt(dx*dx+dy*dy);
	// If the distance between the two points is too minisuel to register a difference
	if (dist <= 0.00001)
		return nullptr;
	
	double dirX = dx / dist;
	double dirY = dy / dist;
	
	// The length of the ray from the current position to the next x or y-side of the box
	double sideDistX, sideDistY;
	
	// The length of the ray from one x or y-side to the next x or y-side of the box
	double deltaDistX = 1.0 / dirX;
	if (!std::isinf(deltaDistX))
		deltaDistX = std::abs(deltaDistX);
	double deltaDistY = 1.0 / dirY;
	if (!std::isinf(deltaDistY))
		deltaDistY = std::abs(deltaDistY);
	double distance;
	
	// What direction to step in the x or y-direction (either +1 or -1)
	int stepX, stepY;
	
	// Was there a wall hit?
	int hits = 0;
	// Was it a North/South wall or an East/West wal that was hit?
	int side;
	
	// Calculate the step and intitial sideDist
	if (dirX < 0){
		stepX = -1;
		sideDistX = (x1 - mapX) * deltaDistX;
	} else {
		stepX = 1;
		sideDistX = (mapX + 1.0 - x1) * deltaDistX;
	}
	if (dirY < 0){
		stepY = -1;
		sideDistY = (y1 - mapY) * deltaDistY;
	} else {
		stepY = 1;
		sideDistY = (mapY + 1.0 - y1) * deltaDistY;
	}
	
	int hitX = 0;
	int hitY = 0;
	// Perform the Digital Difference Analysis algorithm
	while (hits < hitLimit && level.contains(mapX,mapY) && mapX != mapX2 && mapY != mapY2){
		// Jump to the next map square, either in the x or y direction
		if (sideDistX < sideDistY){
			sideDistX += deltaDistX;
			mapX += stepX;
			side = 1;
		} else {
			sideDistY += deltaDistY;
			mapY += stepY;
            side = 0;
		}
		bool isHit = false;
		if (!level.contains(mapX,mapY))
			isHit = true;
		// Check if the ray has hit a wall
		else if (collision){
			if (level.getCollision(mapX,mapY) > 0)
				isHit = true;
		} else if (level.get(mapX,mapY) > 0)
			isHit = true;
		if (isHit){
			hits++;
			hitX = mapX;
			hitY = mapY;
		}
	}

	if (hits > 0){
		RaycastHit* target = new RaycastHit(x1,y1,dirX,dirY,dist);
		target->setWallHit(mapX,mapY,side);
		target->hitCount = hits;
		return target;
	} else
        return nullptr;
}