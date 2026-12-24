#include "raycastobject.h"
#include "raycastutils.h"
#include "raycastaudiostate.h"
#include <ruby.h>
#include <cmath>
#include <unordered_map>
#include <string>
#include "exception.h"

bool raycastObjectInstanceOf(int type, RaycastObjectClassType castType){
	return castType <= type;
}

RaycastObject::RaycastObject(double x,double y,double dir,double radius,int texture){
	flags = 0x0000000F;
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
	textures.reserve(obj.textures.size());
	for (auto it = obj.textures.begin(); it != obj.textures.end(); ++it){
		textures.emplace(std::string(it->first),it->second);
	}
	this->frame = obj.getFrame();
	audioStates.reserve(obj.getAudioCount());
	for (int i = 0; i < obj.getAudioCount(); i++)
		audioStates.push_back(new RaycastAudioState(*obj.getAudio(i)));
}

RaycastObject::RaycastObject(const RaycastObject &obj): RaycastObject(obj.getX(),obj.getY(),0.0,obj.getRadius(),obj.getTexture()){
	initCopy(obj);
}

int RaycastObject::addTextureFromRubyHash(VALUE key, VALUE value, VALUE arg){
	RaycastObject *self = reinterpret_cast<RaycastObject*>(arg);
	
	// Check the values provided
	Check_Type(key, T_STRING);
	int v;
	if (NIL_P(value))
		v = -1;
	else if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
		v = NUM2INT(value);
	else
		throw Exception(Exception::TypeError, "Hash values must by Integers or nil");
	
	std::string k = std::string(RSTRING_PTR(key), RSTRING_LEN(key));
	self->textures.emplace(k, v);
	
	return ST_CONTINUE;
}

void RaycastObject::initFromArray(VALUE arr, const char* type, int minLength){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < minLength)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	
	int t = NUM2INT(rb_ary_entry(arr, 0));
	if (!raycastObjectInstanceOf(t,this->type())){
		const char* actualType;
		switch(t){
			case(0):
				actualType = "RaycastObject";
				break;
			case(1):
				actualType = "RaycastEntity";
				break;
			case(2):
				actualType = "RaycastPlayer";
				break;
			default:
				actualType = "Unknown";
		}
		rb_raise(rb_eArgError, "Corrupted %s marshal data, cannot cast %s to %s", type, actualType, type);
	}
	
	VALUE data = rb_ary_entry(arr, 1);
	Check_Type(data, T_ARRAY);
	
	if (RARRAY_LEN(data) < 16)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	
	x = NUM2DBL(rb_ary_entry(data, 0));
	y = NUM2DBL(rb_ary_entry(data, 1));
	dir.x = NUM2DBL(rb_ary_entry(data, 2));
	dir.y = NUM2DBL(rb_ary_entry(data, 3));
	flags = NUM2INT(rb_ary_entry(data, 4));
	radius = NUM2DBL(rb_ary_entry(data, 5));
	texture = NUM2INT(rb_ary_entry(data, 6));
	
	VALUE tex = rb_ary_entry(data, 7);
	Check_Type(tex, T_HASH);
	long len = RHASH_SIZE(tex);
	if (len > 0){
		textures.reserve(len);
		rb_hash_foreach(tex,&RaycastObject::addTextureFromRubyHash,reinterpret_cast<VALUE>(this));
	}
	
	frame = NUM2INT(rb_ary_entry(data, 8));
	opacity = NUM2DBL(rb_ary_entry(data, 9));
	scaleX = NUM2DBL(rb_ary_entry(data, 10));
	scaleY = NUM2DBL(rb_ary_entry(data, 11));
	z = NUM2DBL(rb_ary_entry(data, 12));
	hsl.hue = NUM2DBL(rb_ary_entry(data, 13));
	hsl.saturation = NUM2DBL(rb_ary_entry(data, 14));
	hsl.lightness = NUM2DBL(rb_ary_entry(data, 15));
	
	VALUE audio = rb_ary_entry(data, 16);
	long aLen = RARRAY_LEN(audio);
	if (aLen > 0){
		audioStates.reserve(aLen);
		for (long i = 0; i < aLen; i++){
			VALUE temp = rb_ary_entry(audio, i);
			if (!NIL_P(temp))
				audioStates.push_back(getRaycastAudioState(temp));
		}
	}
}

RaycastObject::RaycastObject(VALUE arr) : RaycastObject(){
	initFromArray(arr,"RaycastObject",1);
}

RaycastObject::~RaycastObject(){
	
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
	rotate(getDirRad() - rad);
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
	radius = value;
}

double RaycastObject::getRadius() const{
	return radius;
}

int RaycastObject::getTexture() const{
	return texture;
}

void RaycastObject::setTexture(int texture){
	this -> texture = texture;
}

void RaycastObject::setTexture(const std::string &key){
	setTexture(getTexture(key));
}

int RaycastObject::getFrame() const{
	return frame;
}

void RaycastObject::setFrame(int frame){
	this->frame = frame;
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

void RaycastObject::setHSL(double h, double s, double l){
	hsl.set(h,s,l);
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

int RaycastObject::getFlags() const{
	return flags;
}

void RaycastObject::setFlags(int flags){
	this->flags = flags;
}

void RaycastObject::setFlag(int flag, bool value){
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
}

bool RaycastObject::isFlagSet(int flag) const{
	return (flags & flag) != 0;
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

RaycastObjectClassType RaycastObject::type() const{
	return RAYCAST_OBJECT;
}

bool RaycastObject::instanceOf(RaycastObjectClassType type) const{
	return type == RAYCAST_OBJECT || type == this->type();
}

VALUE RaycastObject::toRubyArray() const{
	return toRubyArray(rb_ary_new());
}

VALUE RaycastObject::toRubyArray(VALUE arr) const{
	return objToArray(arr);
}

VALUE RaycastObject::objToArray(VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);
	
	rb_ary_push(arr, rb_fix_new(type()));
	
	VALUE data = rb_ary_new();
	rb_ary_push(data, rb_float_new(x));
	rb_ary_push(data, rb_float_new(y));
	rb_ary_push(data, rb_float_new(dir.x));
	rb_ary_push(data, rb_float_new(dir.y));
	rb_ary_push(data, rb_fix_new(flags));
	rb_ary_push(data, rb_float_new(radius));
	rb_ary_push(data, rb_fix_new(texture));
	VALUE tex = rb_hash_new();
	for (auto it = textures.begin(); it != textures.end(); ++it){
		VALUE key = rb_str_new_cstr(it->first.c_str());
		VALUE val = Qnil;
		if (it->second >= 0)
			val = rb_fix_new(it->second);
		rb_hash_aset(tex,key,val);
	}
	rb_ary_push(data, tex);
	rb_ary_push(data, rb_fix_new(frame));
	rb_ary_push(data, rb_float_new(opacity));
	rb_ary_push(data, rb_float_new(scaleX));
	rb_ary_push(data, rb_float_new(scaleY));
	rb_ary_push(data, rb_float_new(z));
	rb_ary_push(data, rb_float_new(hsl.hue));
	rb_ary_push(data, rb_float_new(hsl.saturation));
	rb_ary_push(data, rb_float_new(hsl.lightness));
	
	VALUE audio = rb_ary_new();
	for (int i = 0; i < audioStates.size(); i++){
		rb_ary_push(audio, audioStates.at(i)->toRubyArray());
	}
	rb_ary_push(data, audio);
	
	rb_ary_push(arr, data);
	
	return arr;
}

std::unordered_map<std::string, int>& RaycastObject::getTextures(){
	return textures;
}

const std::unordered_map<std::string, int>& RaycastObject::getTextures() const{
	return textures;
}

int RaycastObject::getTexture(const std::string &key) const{
	if (containsTextureKey(key))
		return textures.at(key);
	else
		return -1;
}

int RaycastObject::putTexture(std::string key, int texture){
	if (containsTextureKey(key)){
		int i = textures.at(key);
		textures.at(key) = texture;
		return i;
	}
	textures.emplace(key,texture);
	return -1;
}

bool RaycastObject::containsTextureKey(const std::string &key) const{
	return textures.count(key) != 0;
}

bool RaycastObject::containsTexture(int texture) const{
	for (auto it = textures.begin(); it != textures.end(); ++it){
		if (it->second == texture)
			return true;
	}
	return false;
}

int RaycastObject::removeTexture(const std::string &key){
	if (containsTextureKey(key)){
		int value = textures.at(key);
		textures.erase(key);
		return value;
	}
	return -1;
}

void RaycastObject::putAllTextures(const std::unordered_map<std::string, int> &map){
	textures.reserve(textures.size()+map.size());
	for (auto it = map.begin(); it != map.end(); ++it){
		textures.emplace(std::string(it->first),it->second);
	}
}

void RaycastObject::reserveTextures(long size){
	textures.reserve(size);
}

void RaycastObject::removeAllTextures(){
	textures.clear();
}

bool RaycastObject::isTexturesEmpty() const{
	return textures.empty();
}

int RaycastObject::getTextureCount() const{
	return textures.size();
}

RaycastAudioState* RaycastObject::getAudio(int index){
	if (index < 0 || index >= audioStates.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,audioStates.size());
	return audioStates.at(index);
}

const RaycastAudioState* RaycastObject::getAudio(int index) const{
	if (index < 0 || index >= audioStates.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,audioStates.size());
	return audioStates.at(index);
}

RaycastAudioState* RaycastObject::setAudio(int index, RaycastAudioState* audio){
	RaycastAudioState* old = getAudio(index);
	audioStates.at(index) = audio;
	return old;
}

void RaycastObject::addAudio(int index, RaycastAudioState* audio){
	if (index < 0 || index > audioStates.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,audioStates.size());
	if (index == audioStates.size())
		audioStates.push_back(audio);
	else
		audioStates.insert(audioStates.begin()+index, audio);
}

void RaycastObject::addAudio(RaycastAudioState* audio){
	addAudio(audioStates.size(), audio);
}

RaycastAudioState* RaycastObject::removeAudio(int index){
	if (index < 0 || index >= audioStates.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,audioStates.size());
	RaycastAudioState* old = audioStates.at(index);
	audioStates.erase(audioStates.begin()+index);
	return old;
}

bool RaycastObject::removeAudio(RaycastAudioState* audio){
	int index = indexOfAudio(audio);
	if (index >= 0){
		removeAudio(index);
		return true;
	}
	return false;
}

void RaycastObject::removeAllAudio(){
	audioStates.clear();
}

int RaycastObject::getAudioCount() const{
	return audioStates.size();
}

void RaycastObject::addAllAudio(int index, const std::vector<RaycastAudioState*> &vec){
	if (index < 0 || index > audioStates.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,audioStates.size());
	audioStates.reserve(audioStates.size()+vec.size());
	if (index == audioStates.size()){
		for (int i = 0; i < vec.size(); i++){
			audioStates.push_back(vec.at(i));
		}
	} else {
		for (int i = 0; i < vec.size(); i++){
			audioStates.insert(audioStates.begin()+i+index, vec.at(i));
		}
	}
}

void RaycastObject::addAllAudio(const std::vector<RaycastAudioState*> &vec){
	addAllAudio(audioStates.size(), vec);
}

void RaycastObject::reserveAudio(long size){
	audioStates.reserve(size);
}

bool RaycastObject::isAudioEmpty() const{
	return audioStates.empty();
}

int RaycastObject::indexOfAudio(RaycastAudioState* audio) const{
	for (int i = 0; i < audioStates.size(); i++){
		if (areEquivalent(audioStates.at(i),audio))
			return i;
	}
	return -1;
}

int RaycastObject::lastIndexOfAudio(RaycastAudioState* audio) const{
	for (int i = audioStates.size()-1; i >= 0; i--){
		if (areEquivalent(audioStates.at(i),audio))
			return i;
	}
	return -1;
}

bool RaycastObject::containsAudio(RaycastAudioState* audio) const{
	return indexOfAudio(audio) >= 0;
}

std::vector<RaycastAudioState*>& RaycastObject::getAudioStates(){
	return audioStates;
}

const std::vector<RaycastAudioState*>& RaycastObject::getAudioStates() const{
	return audioStates;
}