#include "raycastobject.h"
#include "raycastutils.h"
#include "raycasthit.h"
#include "raycastlevel.h"
#include "raycastplayer.h"
#include "raycastsprite.h"
#include "raycastaudiostate.h"
#include "raycastpointernamemap.h"
#include <ruby.h>
#include <cmath>
#include <unordered_map>
#include <string>
#include "exception.h"
#include <sigslot/signal.hpp>

bool raycastObjectInstanceOf(int type, RaycastObjectClassType castType){
	return castType <= type;
}

RaycastObject::RaycastObject(double x,double y,double dir,double radius,std::string* texture){
	if (radius < 0)
		throw Exception(Exception::ArgumentError, "Radius cannot be negative");
	flags = 0x0000030F;
	this -> x = x;
	this -> y = y;
	this -> dir = Vec2D(1.0,0.0);
	if (dir != 0.0 && floatMod(dir, M_2_PI) != 0.0)
		this->dir.rotate(dir);
	this -> radius = radius;
	frame = 0;
	this->texture = texture;
	opacity = 255;
	scaleX = 1.0;
	scaleY = 1.0;
	z = 0.0;
	rubySelf = Qnil;
}

RaycastObject::RaycastObject() : RaycastObject(0.0,0.0) {}

void RaycastObject::initCopy(const RaycastObject &obj){
	dir.x = obj.getDirX();
	dir.y = obj.getDirY();
	flags = obj.getFlags();
	opacity = obj.getOpacity();
	scaleX = obj.getScaleX();
	scaleY = obj.getScaleY();
	z = obj.getZ();
	setHSL(obj.getHSL());
	textures.putAll(obj.textures);
	this->frame = obj.getFrame();
	audioStates.putAll(obj.audioStates);
}

RaycastObject::RaycastObject(const RaycastObject &obj): RaycastObject(obj.getX(),obj.getY(),0.0,obj.getRadius(),obj.getTexture()){
	initCopy(obj);
}

RaycastObject::~RaycastObject(){
	hslCon.disconnect();
}

void RaycastObject::setX(double x){
	this -> x = x;
}

double RaycastObject::getX() const{
	return x;
}

void RaycastObject::setY(double y){
	this -> y = y;
}

double RaycastObject::getY() const{
	return y;
}

void RaycastObject::setPosition(double x, double y){
	this -> x = x;
	this -> y = y;
}

bool RaycastObject::isAtPosition(double x, double y, double margin) const{
	return this->x >= (x - margin) && this->x <= (x + margin) && this->y >= (y - margin) && this->y <= (y + margin);
}

int RaycastObject::getMapX() const{
	return (int)x;
}

int RaycastObject::getMapY() const{
	return (int)y;
}

void RaycastObject::setDirX(double x){
	dir.x = x;
}

double RaycastObject::getDirX() const{
	return dir.x;
}

void RaycastObject::setDirY(double y){
	dir.y = y;
}

double RaycastObject::getDirY() const{
	return dir.y;
}

void RaycastObject::setDirRad(double rad){
	rotate(std::remainder(rad - getDirRad(), M_PI*2.0));
}

double RaycastObject::getDirRad() const{
	return atan2(dir.y,dir.x);
}

void RaycastObject::setDirAngle(double angle){
	setDirRad(angleToRadians(angle));
}

double RaycastObject::getDirAngle() const{
	return radiansToAngle(getDirRad());
}

void RaycastObject::rotate(double r){
	dir.rotate(r);
}

void RaycastObject::setRadius(double value){
	if (value < 0)
		throw Exception(Exception::ArgumentError, "Radius cannot be negative");
	radius = value;
}

double RaycastObject::getRadius() const{
	return radius;
}

std::string* RaycastObject::getTexture() const{
	return texture;
}

void RaycastObject::setTexture(std::string* texture){
	this -> texture = texture;
	setFrame(0);
}

std::string* RaycastObject::getTexturePath() const{
	if (texture){
		RaycastSpritePath* path = textures.get(*texture);
		if (path)
			return new std::string(path->getPath());
	}
	return texture;
}

int RaycastObject::getFrame() const{
	return frame;
}

void RaycastObject::setFrame(int frame){
	this->frame = frame;
	animTimerSet = false;
	animTimer = 0;
}

ShiftHSL& RaycastObject::getHSL(){
	return hsl;
}

const ShiftHSL& RaycastObject::getHSL() const{
	return hsl;
}

void RaycastObject::setHSL(const ShiftHSL& hsl){
	setHSL(hsl.hue,hsl.saturation,hsl.lightness);
}

void RaycastObject::bindHSL(ShiftHSL *heapHSL){
	hslCon.disconnect();
	hslCon = heapHSL->valueChanged.connect([this, heapHSL]() {
		this->hsl.hue = heapHSL->hue;
		this->hsl.saturation = heapHSL->saturation;
		this->hsl.lightness = heapHSL->lightness;
	});
}

void RaycastObject::setOpacity(double value){
	if (value < 0 || value > 255)
		throw Exception(Exception::ArgumentError, "Opacity must be between 0 and 255");
	opacity = value;
}

double RaycastObject::getOpacity() const{
	return opacity;
}

void RaycastObject::setScaleX(double value){
	scaleX = value;
}

double RaycastObject::getScaleX() const{
	return scaleX;
}

void RaycastObject::setScaleY(double value){
	scaleY = value;
}

double RaycastObject::getScaleY() const{
	return scaleY;
}

void RaycastObject::setScale(double x, double y){
	setScaleX(x);
	setScaleY(y);
}

void RaycastObject::setScale(double scale){
	setScale(scale,scale);
}

bool RaycastObject::isHorizFlipped() const{
	return scaleX < 0;
}

bool RaycastObject::isVertFlipped() const{
	return scaleY < 0;
}

void RaycastObject::setZ(double value){
	z = value;
}

double RaycastObject::getZ() const{
	return z;
}

unsigned int RaycastObject::getFlags() const{
	return flags;
}

void RaycastObject::setFlags(unsigned int flags){
	this->flags = flags;
}

void RaycastObject::setFlag(unsigned int flag, bool value){
	setIntFlag(flags,flag,value);
}

bool RaycastObject::isFlagSet(unsigned int flag) const{
	return getIntFlag(flags,flag);
}

void RaycastObject::setActive(bool value){
	setFlag(0x00000001,value);
}

bool RaycastObject::getActive() const{
	return isFlagSet(0x00000001);
}

void RaycastObject::setRedChannel(bool value){
	setFlag(0x00000002,value);
}

bool RaycastObject::getRedChannel() const{
	return isFlagSet(0x00000002);
}

void RaycastObject::setGreenChannel(bool value){
	setFlag(0x00000004,value);
}

bool RaycastObject::getGreenChannel() const{
	return isFlagSet(0x00000004);
}

void RaycastObject::setBlueChannel(bool value){
	setFlag(0x00000008,value);
}

bool RaycastObject::getBlueChannel() const{
	return isFlagSet(0x00000008);
}

void RaycastObject::setInverted(bool value){
	setFlag(0x00000010,value);
}

bool RaycastObject::getInverted() const{
	return isFlagSet(0x00000010);
}

void RaycastObject::setRotated(bool value){
	setFlag(0x00000020,value);
}

bool RaycastObject::getRotated() const{
	return isFlagSet(0x00000020);
}

void RaycastObject::setXorMode(bool value){
	setFlag(0x00000040,value);
}

bool RaycastObject::getXorMode() const{
	return isFlagSet(0x00000040);
}

void RaycastObject::setNegated(bool value){
	setFlag(0x00000080,value);
}

bool RaycastObject::getNegated() const{
	return isFlagSet(0x00000080);
}

void RaycastObject::setCollision(bool value){
	setFlag(0x00000100,value);
}

bool RaycastObject::getCollision() const{
	return isFlagSet(0x00000100);
}

void RaycastObject::setAnimated(bool value){
	if (value && !getAnimated()){
		animTimer = 0;
		animTimerSet = false;
	}
	setFlag(0x00000200,value);
}

bool RaycastObject::getAnimated() const{
	return isFlagSet(0x00000200);
}

RaycastObjectClassType RaycastObject::type() const{
	return RAYCAST_OBJECT;
}

bool RaycastObject::instanceOf(RaycastObjectClassType type) const{
	return type == RAYCAST_OBJECT || type == this->type();
}

VALUE RaycastObject::toMarshalArray() const{
	return toMarshalArray(rb_ary_new());
}

VALUE RaycastObject::toMarshalArray(VALUE arr) const{
	return objToArray(arr);
}

RaycastPointerNameMap<RaycastSpritePath>& RaycastObject::getTextures(){
	return textures;
}

const RaycastPointerNameMap<RaycastSpritePath>& RaycastObject::getTextures() const{
	return textures;
}

RaycastPointerNameMap<RaycastAudioState>& RaycastObject::getAudioStates(){
	return audioStates;
}

const RaycastPointerNameMap<RaycastAudioState>& RaycastObject::getAudioStates() const{
	return audioStates;
}

bool RaycastObject::operator==(const RaycastObject &o) const{
	if (texture != o.texture)
		return false;
	if ((!texture || !o.texture) && !(texture || o.texture))
		return false;
	return type() == o.type() && 
		x == o.x && 
		y == o.y &&
		dir == o.dir && 
		radius == o.radius && 
		hsl == o.hsl && 
		opacity == o.opacity && 
		scaleX == o.scaleX && 
		scaleY == o.scaleY && 
		z == o.z && 
		flags == o.flags &&
		frame == o.frame && 
		*texture == *o.texture && 
		audioStates == o.audioStates && 
		textures == o.textures;
}

RaycastHit* RaycastObject::raycast(const RaycastLevel &level, double dirX, double dirY, double dist, unsigned int ctrlFlags, int hitLimit) const{
	return level.raycast(*this, dirX, dirY, dist, ctrlFlags, hitLimit, this);
}

RaycastHit* RaycastObject::raycast(const RaycastLevel &level, const Vec2D& dir, double dist, unsigned int ctrlFlags, int hitLimit) const{
	return level.raycast(*this, dir, dist, ctrlFlags, hitLimit, this);
}

RaycastHit* RaycastObject::raycastRad(const RaycastLevel &level, double rad, double dist, unsigned int ctrlFlags, int hitLimit) const{
	return level.raycastRad(*this, rad, dist, ctrlFlags, hitLimit, this);
}

RaycastHit* RaycastObject::raycastForward(const RaycastLevel &level, double dist, unsigned int ctrlFlags, int hitLimit) const{
	return level.raycast(*this, getDirX(),getDirY(), dist, ctrlFlags, hitLimit, this);
}

RaycastHit* RaycastObject::raycastToPoint(const RaycastLevel &level, double x, double y, unsigned int ctrlFlags, int hitLimit) const{
	return level.raycastPoints(*this,x,y,ctrlFlags,hitLimit, this);
}

RaycastHit* RaycastObject::raycastToPoint(const RaycastLevel &level, const RaycastObject& obj, unsigned int ctrlFlags, int hitLimit) const{
	return level.raycastPoints(*this,obj,ctrlFlags,hitLimit, this);
}

RaycastHit* RaycastObject::raycastToPlayer(const RaycastLevel &level, unsigned int ctrlFlags, int hitLimit) const{
	if (areEquivalent(this,level.getPlayer()))
		return nullptr;
	return level.raycastToPlayer(*this,ctrlFlags,hitLimit, this);
}

RaycastHit* RaycastObject::raycastFromPoint(const RaycastLevel &level, double x, double y, double dirX, double dirY, double dist, unsigned int ctrlFlags, int hitLimit) const{
	return level.raycast(this->x+x, this->y+y, dirX, dirY, dist, ctrlFlags, hitLimit, this);
}

RaycastHit* RaycastObject::raycastFromPoint(const RaycastLevel &level, double x, double y, const Vec2D& dir, double dist, unsigned int ctrlFlags, int hitLimit) const{
	return raycastFromPoint(level,x,y,dir.x,dir.y,dist,ctrlFlags,hitLimit);
}

bool RaycastObject::isFacing(double x, double y, double margin) const{
	double dx = x-this->x;
	double dy = y-this->y;
	if (dx == 0 && dy == 0)
		return true;
	double rad = atan2(dy,dx);
	return std::abs(std::remainder(rad - getDirRad(), M_PI*2.0)) <= margin;
}

bool RaycastObject::isFacing(const RaycastObject& obj, double margin) const{
	return isFacing(obj.getX(),obj.getY(),margin);
}

double RaycastObject::getAnimationMultiplier() const{
	return animMult;
}

void RaycastObject::setAnimationMultiplier(double value){
	animMult = value;
}

void RaycastObject::addAnimationOffset(double value){
	animTimer += value;
}

void RaycastObject::addRandomAnimationOffset(){
	double dur = 0.125;
	if (texture){
		RaycastSpritePath* sprite = textures.get(*texture);
		if (sprite && frame >= 0 && frame < sprite->getFrameCount())
			dur = (sprite->getDuration(frame) / 60.0) / 8.0;
	}
	addAnimationOffset(randDouble(-dur,dur));
}

void RaycastObject::updateAnimation(double delta, double currTime){
	if (!animTimerSet){
		animTimer += currTime;
		animTimerSet = true;
	}
	if (animMult == 0 || !texture)
		return;
	RaycastSpritePath* sprite = textures.get(*texture);
	if (!sprite || sprite->getFrameCount() <= 1)
		return;
	double dur = 0;
	if (frame >= 0 && frame < sprite->getFrameCount())
		dur = sprite->getDuration(frame);
	if ((currTime - animTimer) >= (dur / 60.0) * animMult){
		animTimer = currTime;
		if (frame < 0)
			frame = (sprite->getFrameCount()+frame) % sprite->getFrameCount();
		frame ++;
		frame %= sprite->getFrameCount();
	}
}

void RaycastObject::thinkBase(RaycastLevel &level, double delta, double currTime, bool paused){
	if (getAnimated() && !paused)
		updateAnimation(delta,currTime);
}

bool areEquivalent(RaycastObject* a, RaycastObject* b){
	if (a == b)
		return true;
	if (!a || !b)
		return false;
	return *a == *b;
}

bool areEquivalent(const RaycastObject* a, const RaycastObject* b){
	if (a == b)
		return true;
	if (!a || !b)
		return false;
	return *a == *b;
}

bool areEquivalent(const RaycastObject* a, RaycastObject* b){
	if (a == b)
		return true;
	if (!a || !b)
		return false;
	return *a == *b;
}