#include "raycastleveldata.h"
#include "raycastobject.h"
#include "raycasthit.h"
#include "etc.h"
#include <vector>
#include <ruby.h>
#include <unordered_map>
#include <cmath>
#include <cstdlib>

RaycastLevelData::RaycastLevelData(int width, int height, double fr, double fg, double fb, double cr, double cg, double cb){
	w = width;
	h = height;
	this -> floorC = Color(fr,fg,fb);
	this -> ceilingC = Color(cr,cg,cb);
	int size = w*h;
	map.resize(size, 0);
	mapFlags.resize(size, 0x00000070);
	mapCollision.resize(size, 0);
	hue.resize(size, 0.0);
	saturation.resize(size, 100.0);
	lightness.resize(size, 0.0);
//	floor.resize(size, 0);
//	ceiling.resize(size, 0);
	rubySelf = Qnil;
	objArrRuby = Qnil;
}

RaycastLevelData::RaycastLevelData(int width, int height, const Color &floor, const Color &ceiling) : 
		RaycastLevelData(width,height,floor.red,floor.green,floor.blue,ceiling.red,ceiling.green,ceiling.blue){
	
}

RaycastLevelData::RaycastLevelData(int width, int height, int floor, int ceiling)  : 
		RaycastLevelData(width,height,(floor >> 16) & 0xFF,(floor >> 8) & 0xFF,floor & 0xFF,(ceiling >> 16) & 0xFF,(ceiling >> 8) & 0xFF,ceiling & 0xFF){
	
}

RaycastLevelData::~RaycastLevelData(){
	objects.clear();
}

int RaycastLevelData::width() const{
	return w;
}

int RaycastLevelData::height() const{
	return h;
}

int RaycastLevelData::size() const{
	return w * h;
}

Color RaycastLevelData::getFloorColor() const{
	return floorC;
}

void RaycastLevelData::setFloorColor(const Color &color){
	floorC = Color(color.red,color.green,color.blue);
}

void RaycastLevelData::setFloorColor(int color){
	floorC = Color((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

void RaycastLevelData::setFloorColor(unsigned char r, unsigned char g, unsigned char b){
	floorC = Color(r, g, b);
}

Color RaycastLevelData::getCeilingColor() const{
	return ceilingC;
}

void RaycastLevelData::setCeilingColor(const Color &color){
	ceilingC = Color(color.red,color.green,color.blue);
}

void RaycastLevelData::setCeilingColor(int color){
	ceilingC = Color((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

void RaycastLevelData::setCeilingColor(unsigned char r, unsigned char g, unsigned char b){
	ceilingC = Color(r, g, b);
}

bool RaycastLevelData::contains(int x, int y) const{
	return x >= 0 && x < w && y >= 0 && y < h;
}

int RaycastLevelData::getIndex(int x, int y, bool check) const{
	if (check && !contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	return y*w+x;
}

int RaycastLevelData::get(int x, int y) const{
	if (!contains(x,y))
		return 1;
	return map.at(getIndex(x,y));
}

void RaycastLevelData::set(int x, int y, int value){
	map.at(getIndex(x,y,true)) = value;
}

int RaycastLevelData::getFlags(int x, int y) const{
	if (!contains(x,y))
		return 0;
	return mapFlags.at(getIndex(x,y));
}

void RaycastLevelData::setFlags(int x, int y, int value){
	mapFlags.at(getIndex(x,y,true)) = value;
}

bool RaycastLevelData::getFlag(int x, int y, int flag) const{
	return (getFlags(x,y) & flag) != 0;
}

void RaycastLevelData::setFlag(int x, int y, int flag, bool value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	int flags = getFlags(x,y);
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
	setFlags(x,y,flags);
}

bool RaycastLevelData::getHorizFlipped(int x, int y) const{
	return getFlag(x,y,0x00000001);
}

void RaycastLevelData::setHorizFlipped(int x, int y, bool value){
	setFlag(x,y,0x00000001,value);
}

bool RaycastLevelData::getVertFlipped(int x, int y) const{
	return getFlag(x,y,0x00000002);
}

void RaycastLevelData::setVertFlipped(int x, int y, bool value){
	setFlag(x,y,0x00000002,value);
}

bool RaycastLevelData::getInverted(int x, int y) const{
	return getFlag(x,y,0x00000004);
}

void RaycastLevelData::setInverted(int x, int y, bool value){
	setFlag(x,y,0x00000004,value);
}

bool RaycastLevelData::getRotated(int x, int y) const{
	return getFlag(x,y,0x00000008);
}

void RaycastLevelData::setRotated(int x, int y, bool value){
	setFlag(x,y,0x00000008,value);
}

bool RaycastLevelData::getRedChannel(int x, int y) const{
	return getFlag(x,y,0x00000010);
}

void RaycastLevelData::setRedChannel(int x, int y, bool value){
	setFlag(x,y,0x00000010,value);
}

bool RaycastLevelData::getGreenChannel(int x, int y) const{
	return getFlag(x,y,0x00000020);
}

void RaycastLevelData::setGreenChannel(int x, int y, bool value){
	setFlag(x,y,0x00000020,value);
}

bool RaycastLevelData::getBlueChannel(int x, int y) const{
	return getFlag(x,y,0x00000040);
}

void RaycastLevelData::setBlueChannel(int x, int y, bool value){
	setFlag(x,y,0x00000040,value);
}

void RaycastLevelData::setHue(int x, int y, double value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	if (value < 0 || value > 360)
		throw Exception(Exception::ArgumentError, "Hue must be between 0 and 360");
	hue.at(getIndex(x,y)) = value;
}

double RaycastLevelData::getHue(int x, int y) const{
	if (!contains(x,y))
		return 0.0;
	return hue.at(getIndex(x,y));
}

void RaycastLevelData::setSaturation(int x, int y, double value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	if (value < 0 || value > 200)
		throw Exception(Exception::ArgumentError, "Saturation must be between 0 and 200");
	saturation.at(getIndex(x,y)) = value;
}

double RaycastLevelData::getSaturation(int x, int y) const{
	if (!contains(x,y))
		return 100.0;
	return saturation.at(getIndex(x,y));
}

void RaycastLevelData::setLightness(int x, int y, double value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	if (value < -255 || value > 255)
		throw Exception(Exception::ArgumentError, "Lightness must be between -255 and 255");
	lightness.at(getIndex(x,y)) = value;
}

double RaycastLevelData::getLightness(int x, int y) const{
	if (!contains(x,y))
		return 0.0;
	return lightness.at(getIndex(x,y));
}

void RaycastLevelData::setHSL(int x, int y, double h, double s, double l){
	int index = getIndex(x,y,true);
	if (h < 0 || h > 360)
		throw Exception(Exception::ArgumentError, "Hue must be between 0 and 360");
	if (s < 0 || s > 200)
		throw Exception(Exception::ArgumentError, "Saturation must be between 0 and 200");
	if (l < -255 || l > 255)
		throw Exception(Exception::ArgumentError, "Lightness must be between -255 and 255");
	hue.at(index) = h;
	saturation.at(index) = s;
	lightness.at(index) = l;
}

int RaycastLevelData::getCollision(int x, int y) const{
	if (!contains(x,y))
		return 1;
	return mapCollision.at(getIndex(x,y));
}

void RaycastLevelData::setCollision(int x, int y, int collision){
	if (contains(x,y))
		mapCollision.at(getIndex(x,y)) = collision;
	else
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
}

//int RaycastLevelData::getFloor(int x, int y) const{
//	if (!contains(x,y))
//		return 0;
//	return floor.at(getIndex(x,y));
//}
//
//void RaycastLevelData::setFloor(int x, int y, int value){
//	if (contains(x,y))
//		floor.at(getIndex(x,y)) = value;
//	else
//		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
//}
//
//int RaycastLevelData::getCeiling(int x, int y) const{
//	if (!contains(x,y))
//		return 0;
//	return ceiling.at(getIndex(x,y));
//}
//
//void RaycastLevelData::setCeiling(int x, int y, int value){
//	if (contains(x,y))
//		ceiling.at(getIndex(x,y)) = value;
//	else
//		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
//}

RaycastObject* RaycastLevelData::getObject(int index) const{
	if (index < 0 || index >= objects.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,objects.size());
	return objects.at(index);
}

RaycastObject* RaycastLevelData::setObject(int index, RaycastObject* object){
	RaycastObject* old = getObject(index);
	objects.at(index) = object;
	return old;
}

void RaycastLevelData::addObject(int index, RaycastObject* object){
	if (index < 0 || index > objects.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,objects.size());
	if (index == objects.size())
		objects.push_back(object);
	else
		objects.insert(objects.begin()+index, object);
}

void RaycastLevelData::addObject(RaycastObject* object){
	addObject(objects.size(),object);
}

RaycastObject* RaycastLevelData::removeObject(int index){
	RaycastObject* old = getObject(index);
	objects.erase(objects.begin()+index);
	return old;
}

void RaycastLevelData::removeAllObjects(){
	objects.clear();
}

int RaycastLevelData::getObjectCount() const{
	return objects.size();
}

VALUE RaycastLevelData::getRubyLayer(int type){
	if (hasRubyLayer(type))
		return layers.at(type);
	return Qnil;
}

void RaycastLevelData::setRubyLayer(int type, VALUE layer){
	if (hasRubyLayer(type))
		layers.at(type) = layer;
	else
		layers.emplace(type,layer);
}

bool RaycastLevelData::hasRubyLayer(int type){
	return layers.count(type);
}

const std::unordered_map<int, VALUE>* RaycastLevelData::getRubyLayers(){
	return &layers;
}

RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, double dirX, double dirY, double limit, int ctrlFlags){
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
	while (hit == 0){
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
		// Check if the ray has hit a wall
		if (collision){
			if (level.getCollision(mapX,mapY) > 0)
				hit = 1;
		} else if (level.get(mapX,mapY) > 0)
			hit = 1;
		// If the ray has hit the limit in distance before we 
		if (limit > 0 && !std::isinf(limit) && ((side == 1 && sideDistX - deltaDistX > limit) || (side == 0 && sideDistY - deltaDistY > limit)))
			break;
	}
	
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

RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, const Vec2D &dir, double limit, int ctrlFlags){
	return raycastFromPoint(level,x,y,dir.x,dir.y,limit,ctrlFlags);
}