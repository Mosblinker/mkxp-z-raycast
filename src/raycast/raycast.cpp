#include "raycast.h"
#include <cmath>
#include <cstdlib>
#include "bitmap.h"
#include "etc.h"
#include <vector>
#include <cstring>
#include <ruby.h>
#include "exception.h"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_rect.h>
#include <SDL_surface.h>

#ifndef M_PI
# define M_PI 3.14159265358979323846
#endif

#ifndef M_2_PI
# define M_2_PI (M_PI*2.0)
#endif

#ifndef M_PI_2
# define M_PI_2 (M_PI/2.0)
#endif

#ifndef M_PI_4
# define M_PI_4 (M_PI/4.0)
#endif

#ifndef M_PI_8
# define M_PI_8 (M_PI/8.0)
#endif

double floatMod(double a, double b){
	int q = floor(a / b);
	return a - q * b;
}

double angleToRadians(double a){
	return a * M_PI / 180.0;
}

double radiansToAngle(double r){
	return floatMod(360.0 + (r * 180.0 / M_PI),360.0);
}

Bitmap* getMissingTexture(int width, int height){
	Bitmap *img = new Bitmap(width,height);
	Color black(0,0,0,255);
	img->fillRect(0,0,width,height,black.norm);
	Color magenta(255,0,255,255);
	int squareW = (int) ceil(width / 8.0);
	int squareH = (int) ceil(height / 8.0);
	for (int i = 0; i < 8; i++){
		int y = i*squareH;
		if (y >= height)
			break;
		for (int x = i % 2; x < 8; x+=2){
			img->fillRect(x*squareW, y, squareW, squareH, magenta.norm);
		}
	}
	return img;
}

Color changeBrightness(const Color &color, double brightness, bool hasAlpha){
	double a = (hasAlpha) ? color.alpha : 255.0;
	if (brightness >= 1.0)
		return Color(color.red, color.green, color.blue, a);
	if (brightness <= 0.0)
		return Color(0.0,0.0,0.0,a);
	return Color(color.red*brightness,color.green*brightness,color.blue*brightness,a);
}

Vec2D::Vec2D() : x(0.0), y(0.0) {}

Vec2D::Vec2D(double x, double y) : x(x), y(y) {}

Vec2D::Vec2D(const Vec2D &value) : x(value.x), y(value.y) {}

bool Vec2D::operator==(const Vec2D &value) const{
	return x == value.x && y == value.y;
}

bool Vec2D::operator!=(const Vec2D &value) const{
	return !(*this == value);
}

Vec2D &Vec2D::operator+=(const Vec2D &value){
	x += value.x;
	y += value.y;
	return *this;
}

Vec2D &Vec2D::operator-=(const Vec2D &value){
	x -= value.x;
	y -= value.y;
	return *this;
}

Vec2D &Vec2D::operator*=(const Vec2D &value){
	x *= value.x;
	y *= value.y;
	return *this;
}

Vec2D &Vec2D::operator/=(const Vec2D &value){
	x /= value.x;
	y /= value.y;
	return *this;
}

Vec2D Vec2D::operator+(const Vec2D &value) const{
	return Vec2D(x+value.x, y+value.y);
}
	
Vec2D Vec2D::operator-(const Vec2D &value) const{
	return Vec2D(x-value.x, y-value.y);
}

Vec2D Vec2D::operator*(const Vec2D &value) const{
	return Vec2D(x*value.x, y*value.y);
}

Vec2D Vec2D::operator/(const Vec2D &value) const{
	return Vec2D(x/value.x, y/value.y);
}

void Vec2D::rotate(double r){
	double s = sin(r);
	double c = cos(r);
	double temp = x;
	x = x*c+y*s;
	y = temp*-s+y*c;
}

Vec2 rotateVector(const Vec2 &vector, double r){
	double s = sin(r);
	double c = cos(r);
	return Vec2(float(vector.x*c+vector.y*s),float(vector.x*-s+vector.y*c));
}

RaycastObject::RaycastObject(double x,double y,double dir,double radius){
	this -> x = x;
	this -> y = y;
	this -> dir = Vec2D(1.0,0.0);
	if (dir != 0.0 && floatMod(dir, M_2_PI) != 0.0)
		this->dir.rotate(dir);
	active = true;
	this -> radius = radius;
	rubySelf = Qnil;
}

RaycastObject::RaycastObject() : RaycastObject(0.0,0.0) {}

RaycastObject::RaycastObject(const RaycastObject &obj): RaycastObject(obj.getX(),obj.getY(),0.0,obj.getRadius()){
	dir.x = obj.getDirX();
	dir.y = obj.getDirY();
	this -> active = obj.getActive();
}

RaycastObject::RaycastObject(const VALUE &arr){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 6)
		rb_raise(rb_eArgError, "corrupted RaycastObject marshal data");
	
	this -> x = NUM2DBL(rb_ary_entry(arr, 0));
	this -> y = NUM2DBL(rb_ary_entry(arr, 1));
	dir.x = NUM2DBL(rb_ary_entry(arr, 2));
	dir.y = NUM2DBL(rb_ary_entry(arr, 3));
	this -> active = RTEST(rb_ary_entry(arr, 4));
	radius = NUM2DBL(rb_ary_entry(arr, 5));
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

void RaycastObject::setActive(bool value){
	active = value;
}

bool RaycastObject::getActive() const{
	return active;
}

void RaycastObject::setRadius(double value){
	radius = value;
}

double RaycastObject::getRadius() const{
	return radius;
}

RaycastObjectType RaycastObject::type(){
	return RAYCAST_OBJECT;
}

VALUE RaycastObject::toRubyArray(){
	return toRubyArray(rb_ary_new());
}

VALUE RaycastObject::toRubyArray(VALUE arr){
	rb_ary_push(arr, rb_float_new(x));
	rb_ary_push(arr, rb_float_new(y));
	rb_ary_push(arr, rb_float_new(dir.x));
	rb_ary_push(arr, rb_float_new(dir.y));
	rb_ary_push(arr, active ? Qtrue : Qfalse);
	rb_ary_push(arr, rb_float_new(radius));
	
	return arr;
}

double RaycastHit::getDirRad() const{
	return atan2(dirY,dirX);
}

double RaycastHit::getDirAngle() const{
	return radiansToAngle(getDirRad());
}

void RaycastHit::setWallHit(int x, int y, int side){
	obj = nullptr;
	mapX = x;
	mapY = y;
	this->side = side;
}

void RaycastHit::setObjectHit(RaycastObject* obj){
	this-> obj = obj;
	mapX = obj->getMapX();
	mapY = obj->getMapY();
	side = -1;
}

bool RaycastHit::isWallHit() const{
	return !obj;
}

bool RaycastHit::isObjectHit() const{
	return !isWallHit();
}

RaycastLevelData::RaycastLevelData(int width, int height, double fr, double fg, double fb, double cr, double cg, double cb){
	w = width;
	h = height;
	this -> floor = Color(fr,fg,fb);
	this -> ceiling = Color(cr,cg,cb);
	map.resize(w*h, 0);
//	for (int y = 0; y < h; y++){
//		std::vector<int> collisionRow;
//		collisionRow.insert(collisionRow.end(), w, 0);
//		mapCollision.push_back(collisionRow);
//		std::vector<int> triggerRow;
//		triggerRow.insert(triggerRow.end(), w, 0);
//		mapTriggers.push_back(triggerRow);
//		std::vector<int> tagRow;
//		tagRow.insert(tagRow.end(), w, -1);
//		mapTags.push_back(tagRow);
//		std::vector<int> interactableRow;
//		interactableRow.insert(interactableRow.end(), w, 0);
//		interactable.push_back(interactableRow);
//		std::vector<int> overRow;
//		overRow.insert(overRow.end(), w, -1);
//		textureOverrides.push_back(overRow);
//		std::vector<double> durRow;
//		durRow.insert(durRow.end(), w, 0.0);
//		cooldownDur.push_back(durRow);
//		std::vector<double> timerRow;
//		timerRow.insert(timerRow.end(), w, 0.0);
//		cooldown.push_back(timerRow);
//	}
//	startCount = 0;
//	tCount = 0;
	rubySelf = Qnil;
}

RaycastLevelData::RaycastLevelData(int width, int height, const Color &floor, const Color &ceiling) : 
		RaycastLevelData(width,height,floor.red,floor.green,floor.blue,ceiling.red,ceiling.green,ceiling.blue){
	
}

RaycastLevelData::RaycastLevelData(int width, int height, int floor, int ceiling)  : 
		RaycastLevelData(width,height,(floor >> 16) & 0xFF,(floor >> 8) & 0xFF,floor & 0xFF,(ceiling >> 16) & 0xFF,(ceiling >> 8) & 0xFF,ceiling & 0xFF){
	
}

RaycastLevelData::~RaycastLevelData(){
	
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
	return floor;
}

void RaycastLevelData::setFloorColor(const Color &color){
	floor = Color(color.red,color.green,color.blue);
}

void RaycastLevelData::setFloorColor(int color){
	floor = Color((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

void RaycastLevelData::setFloorColor(unsigned char r, unsigned char g, unsigned char b){
	floor = Color(r, g, b);
}

Color RaycastLevelData::getCeilingColor() const{
	return ceiling;
}

void RaycastLevelData::setCeilingColor(const Color &color){
	ceiling = Color(color.red,color.green,color.blue);
}

void RaycastLevelData::setCeilingColor(int color){
	ceiling = Color((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

void RaycastLevelData::setCeilingColor(unsigned char r, unsigned char g, unsigned char b){
	ceiling = Color(r, g, b);
}

bool RaycastLevelData::contains(int x, int y) const{
	return x >= 0 && x < w && y >= 0 && y < h;
}

int RaycastLevelData::getIndex(int x, int y) const{
	return y*w+x;
}

int RaycastLevelData::get(int x, int y) const{
	if (!contains(x,y))
		return 1;
	return map.at(getIndex(x,y));
}

void RaycastLevelData::set(int x, int y, int value){
	if (contains(x,y))
		map.at(getIndex(x,y)) = value;
	else
		throw Exception(Exception::ArgumentError, "(%ld, %ld) out of range for map", x, y);
}


RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, double dirX, double dirY, double limit, int ctrlFlags){
	// TODO: Add code to handle hitting objects and determining what can be hit by the raycast
	// TODO: Also maybe code to handle walkthrough walls
	// TODO: Also add code for varying wall thicknesses.
	
	// Get which box the raycast starts in
	int mapX = (int)x;
	int mapY = (int)y;
	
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
		if (level.get(mapX,mapY) > 0)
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

RaycastEntity::RaycastEntity(double x,double y,double dir,double radius,double moveSpeed,double turnSpeed,double reach) : RaycastObject(x,y,dir,radius){
	this -> moveSpeed = moveSpeed;
	this -> turnSpeed = turnSpeed;
	sprintSpeedSet = false;
	sprintSpeed = 0.0;
	this -> reach = reach;
}

RaycastEntity::RaycastEntity(double x,double y,double dir,double radius,double moveSpeed, double turnSpeed,double reach,double sprintSpeed) : RaycastEntity(x,y,dir,radius,moveSpeed,turnSpeed,reach){
	sprintSpeedSet = true;
	this -> sprintSpeed = sprintSpeed;
}

RaycastEntity::RaycastEntity() : RaycastEntity(0.0,0.0) {}

RaycastEntity::RaycastEntity(const RaycastEntity &entity) : RaycastEntity(entity.getX(),entity.getY(),0.0,entity.getRadius(),entity.getMoveSpeed(),entity.getTurnSpeed(),entity.getReach()){
	setDirX(entity.getDirX());
	setDirY(entity.getDirY());
	setActive(entity.getActive());
	if (entity.isSprintSpeedSet())
		setSprintSpeed(entity.getSprintSpeed());
	setReach(entity.getReach());
}

RaycastEntity::RaycastEntity(const VALUE &arr){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 10)
		rb_raise(rb_eArgError, "corrupted RaycastEntity marshal data");
	
	setX(NUM2DBL(rb_ary_entry(arr, 0)));
	setY(NUM2DBL(rb_ary_entry(arr, 1)));
	setDirX(NUM2DBL(rb_ary_entry(arr, 2)));
	setDirY(NUM2DBL(rb_ary_entry(arr, 3)));
	setActive(RTEST(rb_ary_entry(arr, 4)));
	setRadius(NUM2DBL(rb_ary_entry(arr, 5)));
	this -> moveSpeed = NUM2DBL(rb_ary_entry(arr, 6));
	this -> turnSpeed = NUM2DBL(rb_ary_entry(arr, 7));
	VALUE sprint = rb_ary_entry(arr, 8);
	if (!NIL_P(sprint)){
		this -> sprintSpeedSet = true;
		this -> sprintSpeed = NUM2DBL(sprint);
	}
	this -> reach = NUM2DBL(rb_ary_entry(arr, 9));
}

RaycastEntity::~RaycastEntity(){
	
}

void RaycastEntity::setMoveSpeed(double speed){
	moveSpeed = speed;
}

double RaycastEntity::getMoveSpeed() const{
	return moveSpeed;
}

void RaycastEntity::setTurnSpeed(double speed){
	turnSpeed = speed;
}

double RaycastEntity::getTurnSpeed() const{
	return turnSpeed;
}

void RaycastEntity::setReach(double value){
	reach = value;
}

double RaycastEntity::getReach() const{
	return reach;
}

void RaycastEntity::setSprintSpeed(double speed){
	sprintSpeed = speed;
	sprintSpeedSet = true;
}

double RaycastEntity::getSprintSpeed() const{
	if (!sprintSpeedSet)
		return moveSpeed * 1.5;
	return sprintSpeed;
}

bool RaycastEntity::isSprintSpeedSet() const{
	return sprintSpeedSet;
}

void RaycastEntity::clearSprintSpeed(){
	sprintSpeed = 0.0;
	sprintSpeedSet = false;
}

void RaycastEntity::turn(double r, double delta, double analog){
	rotate(r * delta * analog * -1);
}

RaycastHit* RaycastEntity::raycast(const RaycastLevelData &level, double dirX, double dirY, double limit, int ctrlFlags){
	return raycastFromPoint(level,getX(),getY(),dirX,dirY,limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycast(const RaycastLevelData &level, Vec2D dir, double limit, int ctrlFlags){
	return raycast(level,dir.x,dir.y,limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycastForward(const RaycastLevelData &level, double limit, int ctrlFlags){
	return raycast(level,getDirX(),getDirY(),limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevelData &level, double dirX, double dirY, int ctrlFlags){
	return raycast(level,dirX,dirY,getReach(),ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevelData &level, Vec2D dir, int ctrlFlags){
	return raycastReach(level, dir.x, dir.y, ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReachForward(const RaycastLevelData &level, int ctrlFlags){
	return raycastReach(level, getDirX(),getDirY(), ctrlFlags);
}

RaycastHit* RaycastEntity::move(const RaycastLevelData &level, double dir, double delta, double analog, double speed){
	Vec2D direction = Vec2D(getDirX(),getDirY());
	if (dir != 0.0)
		direction.rotate(dir);
		
	double movement = speed * delta * analog;
	if (movement == 0.0)
		return nullptr;
	
	// Do collision detection
	Vec2D rayDir = Vec2D(direction);
	if (movement < 0.0)
		rayDir.rotate(M_PI);
	
    RaycastHit* hit = raycast(level,rayDir);
    
    if (!hit || hit->distance > std::abs(movement)){
    	setX(getX() + direction.x*movement);
    	setY(getY() + direction.y*movement);
    	if (hit)
    		delete hit;
    	return nullptr;
	} else
		return hit;
}

RaycastHit* RaycastEntity::move(const RaycastLevelData &level, double dir, double delta, double analog){
	return move(level,dir,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevelData &level, double delta, double analog, double speed){
	return move(level,0.0,delta,analog,speed);
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevelData &level, double delta, double analog){
	return moveForward(level,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog, double speed){
	double dir = 0.0;
	// Bound x and y directions to within -1 and 1
	dirX = std::max(std::min(dirX,1),-1);
	dirY = std::max(std::min(dirY,1),-1);
	// If moving left or right
	if (dirX != 0 && dirY == 0){
		speed *= -dirX;
		dir = M_PI_2;
	} 	// If moving forward or backwards
	else if (dirX == 0 && dirY != 0){
		speed *= dirY;
	}	// If moving Forward and Right
	else if (dirX == 1 && dirY == 1){
		dir = M_PI_4 * 3.0;
		speed = -speed;
	}	// If moving Backwards and Left
	else if (dirX == -1 && dirY == -1){
		dir = M_PI_4 * 3.0;
	}	// If moving Backward and Right
	else if (dirX == -1 && dirY == 1){
		dir = M_PI_4;
		speed = -speed;
	}	// If moving Forward and Left
	else if (dirX == 1 && dirY == -1){
		dir = M_PI_4;
	} else {
		return nullptr;
	}
	return move(level,dir,delta,analog,speed);
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog){
	return moveCardinal(level,dirX,dirY,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::sprint(const RaycastLevelData &level, double dir, double delta, double analog){
	return move(level,dir,delta,analog,getSprintSpeed());
}

RaycastHit* RaycastEntity::sprintForward(const RaycastLevelData &level, double delta, double analog){
	return sprint(level,0.0,delta,analog);
}

RaycastHit* RaycastEntity::sprintCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog){
	return moveCardinal(level,dirX,dirY,delta,analog,getSprintSpeed());
}

RaycastObjectType RaycastEntity::type(){
	return RAYCAST_ENTITY;
}

VALUE RaycastEntity::toRubyArray(VALUE arr){
	rb_ary_push(arr, rb_float_new(getX()));
	rb_ary_push(arr, rb_float_new(getY()));
	rb_ary_push(arr, rb_float_new(getDirX()));
	rb_ary_push(arr, rb_float_new(getDirY()));
	rb_ary_push(arr, getActive() ? Qtrue : Qfalse);
	rb_ary_push(arr, rb_float_new(getRadius()));
	rb_ary_push(arr, rb_float_new(moveSpeed));
	rb_ary_push(arr, rb_float_new(turnSpeed));
	if (sprintSpeedSet)
		rb_ary_push(arr, rb_float_new(sprintSpeed));
	else
		rb_ary_push(arr, Qnil);
	rb_ary_push(arr, rb_float_new(reach));
	
	return arr;
}

RaycastPlayer::RaycastPlayer(double x, double y) : RaycastEntity(x,y,0.0,0.0,5.0,3.0,1.0){
	plane = Vec2D(0, 0.66);
}

RaycastPlayer::RaycastPlayer(double x, double y, double fov, bool angle) : RaycastPlayer(x,y){
	if (angle)
		fov = angleToRadians(fov);
	plane.y = tan(fov / 2.0);
}

RaycastPlayer::RaycastPlayer() : RaycastPlayer(0.0,0.0){}

RaycastPlayer::RaycastPlayer(double fov,bool angle) : RaycastPlayer(0.0,0.0,fov,angle){}

RaycastPlayer::RaycastPlayer(const RaycastPlayer &player) : RaycastPlayer(player.getX(),player.getY()){
	setDirX(player.getDirX());
	setDirY(player.getDirY());
	plane.x = player.getPlaneX();
	plane.y = player.getPlaneY();
	setActive(player.getActive());
	setRadius(player.getRadius());
	setMoveSpeed(player.getMoveSpeed());
	setTurnSpeed(player.getTurnSpeed());
	if (player.isSprintSpeedSet())
		setSprintSpeed(player.getSprintSpeed());
	setReach(player.getReach());
}

RaycastPlayer::RaycastPlayer(const VALUE &arr){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 12)
		rb_raise(rb_eArgError, "corrupted RaycastPlayer marshal data");
	
	setX(NUM2DBL(rb_ary_entry(arr, 0)));
	setY(NUM2DBL(rb_ary_entry(arr, 1)));
	setDirX(NUM2DBL(rb_ary_entry(arr, 2)));
	setDirY(NUM2DBL(rb_ary_entry(arr, 3)));
	setActive(RTEST(rb_ary_entry(arr, 4)));
	setRadius(NUM2DBL(rb_ary_entry(arr, 5)));
	setMoveSpeed(NUM2DBL(rb_ary_entry(arr, 6)));
	setTurnSpeed(NUM2DBL(rb_ary_entry(arr, 7)));
	VALUE sprint = rb_ary_entry(arr, 8);
	if (!NIL_P(sprint))
		setSprintSpeed(NUM2DBL(sprint));
	setReach(NUM2DBL(rb_ary_entry(arr, 9)));
	plane.x = NUM2DBL(rb_ary_entry(arr, 10));
	plane.y = NUM2DBL(rb_ary_entry(arr, 11));
}

RaycastPlayer::~RaycastPlayer(){
	
}

void RaycastPlayer::setPlaneX(double x){
	plane.x = x;
}

double RaycastPlayer::getPlaneX() const{
	return plane.x;
}

void RaycastPlayer::setPlaneY(double y){
	plane.y = y;
}

double RaycastPlayer::getPlaneY() const{
	return plane.y;
}

void RaycastPlayer::rotate(double r){
	RaycastObject::rotate(r);
	plane.rotate(r);
}

RaycastObjectType RaycastPlayer::type(){
	return RAYCAST_PLAYER;
}

VALUE RaycastPlayer::toRubyArray(VALUE arr){
	rb_ary_push(arr, rb_float_new(getX()));
	rb_ary_push(arr, rb_float_new(getY()));
	rb_ary_push(arr, rb_float_new(getDirX()));
	rb_ary_push(arr, rb_float_new(getDirY()));
	rb_ary_push(arr, getActive() ? Qtrue : Qfalse);
	rb_ary_push(arr, rb_float_new(getRadius()));
	rb_ary_push(arr, rb_float_new(getMoveSpeed()));
	rb_ary_push(arr, rb_float_new(getTurnSpeed()));
	if (isSprintSpeedSet())
		rb_ary_push(arr, rb_float_new(getSprintSpeed()));
	else
		rb_ary_push(arr, Qnil);
	rb_ary_push(arr, rb_float_new(getReach()));
	rb_ary_push(arr, rb_float_new(plane.x));
	rb_ary_push(arr, rb_float_new(plane.y));
	
	return arr;
}

RaycastWallTexture::RaycastWallTexture(Bitmap* bmp, VALUE ruby) : bitmap(bmp),bitmapRuby(ruby) {
	if (bmp){
		width = bmp->width();
		height = bmp->height();
		pixels.resize(width*height);
		SDL_Surface *surface = bmp->surface();
		if (surface){
			SDL_Surface *conv = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ABGR8888, 0);
			int pitch;
			Uint32 *p = 0;
			if (conv){
				for (int y = 0; y < height; y++){
					const Uint32 *row = reinterpret_cast<const Uint32*>(static_cast<const Uint8*>(conv->pixels) + y * conv->pitch);
					std::memcpy(&pixels[y*width], row, width*sizeof(Uint32));
				}
				SDL_FreeSurface(conv);
			} else {
				int pitch = surface->pitch / 4;
				Uint32 *p = static_cast<Uint32*>(surface->pixels);
				for (int y = 0; y < height; y++){
					for (int x = 0; x < width; x++){
						pixels.push_back(p[x+y*pitch]);
					}
				}
			}
		} else {
			bmp->getRaw(pixels.data(),pixels.size()*sizeof(Uint32));
		}
	}
		
}
	
bool RaycastWallTexture::isBitmap() const{
	return !isColor();
}

bool RaycastWallTexture::isColor() const{
	return !bitmap;
}

Uint32 RaycastWallTexture::getPixel(int x, int y) const{
	if (isColor())
		return ((int(color.alpha + 0.5) & 0xFF) << 24) | ((int(color.red + 0.5) & 0xFF) << 16) | ((int(color.green + 0.5) & 0xFF) << 8) | (int(color.blue + 0.5) & 0xFF);
	else{
		return pixels.at(x + y*width);
	}
}

RaycastTextureCache::RaycastTextureCache(Bitmap* defaultTexture, VALUE rubyDefault){
	if (!defaultTexture)
		this -> defaultTexture = RaycastWallTexture(getMissingTexture(64,64), rubyDefault);
	else
		this -> defaultTexture = RaycastWallTexture(defaultTexture, rubyDefault);
	rubySelf = Qnil;
}

RaycastWallTexture RaycastTextureCache::getWallTexture(int index) const{
	if (index < 0 || index >= wallTextures.size())
		throw Exception(Exception::ArgumentError, "Index %ld out of bounds for size %ld",index,wallTextures.size());
	return wallTextures.at(index);
}

void RaycastTextureCache::setWallTexture(int index, const RaycastWallTexture &texture){
	if (index < 0 || index >= wallTextures.size())
		throw Exception(Exception::ArgumentError, "Index %ld out of bounds for size %ld",index,wallTextures.size());
	wallTextures.at(index) = texture;
}

void RaycastTextureCache::setWallTexture(int index, Bitmap* bmp, VALUE ruby){
	setWallTexture(index,RaycastWallTexture(bmp,ruby));
}

void RaycastTextureCache::setWallTexture(int index, const Color &color){
	setWallTexture(index,RaycastWallTexture(color));
}

void RaycastTextureCache::addWallTexture(int index, const RaycastWallTexture &texture){
	if (index < 0 || index > wallTextures.size())
		throw Exception(Exception::ArgumentError, "Index %ld out of bounds for size %ld",index,wallTextures.size());
	if (index == wallTextures.size())
		wallTextures.push_back(texture);
	else
		wallTextures.insert(wallTextures.begin()+index, texture);
}

void RaycastTextureCache::addWallTexture(int index, Bitmap* bmp, VALUE ruby){
	addWallTexture(index,RaycastWallTexture(bmp,ruby));
}

void RaycastTextureCache::addWallTexture(int index, const Color &color){
	addWallTexture(index,RaycastWallTexture(color));
}

void RaycastTextureCache::addWallTexture(const RaycastWallTexture &texture){
	addWallTexture(wallTextures.size(),texture);
}

void RaycastTextureCache::addWallTexture(Bitmap* bmp, VALUE ruby){
	addWallTexture(wallTextures.size(),bmp,ruby);
}

void RaycastTextureCache::addWallTexture(const Color &color){
	addWallTexture(wallTextures.size(),color);
}

void RaycastTextureCache::removeWallTexture(int index){
	wallTextures.erase(wallTextures.begin()+index);
}

void RaycastTextureCache::clearWallTextures(){
	wallTextures.clear();
}

int RaycastTextureCache::wallTextureSize() const{
	return wallTextures.size();
}

Bitmap* RaycastTextureCache::getDefaultTexture() const{
	return defaultTexture.bitmap;
}

void RaycastTextureCache::setDefaultTexture(Bitmap* bmp, VALUE ruby){
	defaultTexture = RaycastWallTexture(bmp, ruby);
}

VALUE RaycastTextureCache::getDefaultTextureRuby() const{
	return defaultTexture.bitmapRuby;
}

void RaycastTextureCache::setDefaultTextureRuby(VALUE ruby){
	defaultTexture.bitmapRuby = ruby;
}

RaycastWallTexture RaycastTextureCache::getDefaultWallTexture() const{
	return defaultTexture;
}

void drawVerticalStrip(Bitmap &buffer, int x, int y1, int y2, const Bitmap &texture, const RaycastHit &hit, int lineHeight, double brightness){
	// Calculate where exactly the wall was hit
	double wallX;
	if (hit.side == 0)
		wallX = hit.startX + hit.distance * hit.dirX;
	else
		wallX = hit.startY + hit.distance * hit.dirY;
	wallX -= floor(wallX);
	
	// Calculate the x-coordinate on the texture
	int texX = int(wallX * double(texture.width()));
	if ((hit.side == 1 && hit.dirX > 0) || (hit.side == 0 && hit.dirY < 0))
		texX = texture.width() - texX - 1;
	texX = texture.width() - texX - 1;
	
	// How much to increase the texture coordinate per screen pixel
    double step = (1.0 * texture.height()) / lineHeight;
    
    // Starting texture y-coordinate
    double texPos = (y1 - buffer.height() / 2.0 + lineHeight / 2.0) * step;
    double texPos3 = (y2 + buffer.height() / 2.0 + lineHeight / 2.0 + 1) * step;
    double texPos2 = texPos + step*(y2-y1);
    int texY1 = std::max(int(texPos), 0);
    int texY2 = std::min(int(texPos2),texture.height()-1);
    int texY3 = std::min(int(texPos3),texture.height()-1);
    IntRect rect = IntRect(x,std::max(y1,0),1,std::min(y2-y1,buffer.height()));
    // Draw a black line behind the texture to make it darker
	if (brightness < 1.0)
		buffer.fillRect(rect,Color(0,0,0).norm);
    buffer.stretchBlt(rect,texture,IntRect(texX,texY1,1,std::min((texY3-texY1+1),texture.height())),int(255*brightness));
}

void renderRaycastTemp(Bitmap &buffer, const RaycastLevelData &level, RaycastPlayer &player, const RaycastTextureCache &textures){
	buffer.clear();
	int w = buffer.width();
	int h = buffer.height();
//	buffer.fillRect(0,0,w,h/2,level.getCeilingColor().norm);
//	buffer.fillRect(0,h/2,w,h-h/2,level.getFloorColor().norm);
	Color magenta = Color(255,0,255);
	// terate through each column in the bitmap
	for (int x = 0; x < w; x++){
		// Calculate the ray position and direction
		double cameraX = 2.0 * x / double(w) - 1;
		
		double rayDirX = player.getDirX() + player.getPlaneX() * cameraX;
		double rayDirY = player.getDirY() + player.getPlaneY() * cameraX;
		
		RaycastHit *hit = player.raycast(level, rayDirX, rayDirY);
		
		// Calculate the height of the line to draw on the screen
		double lh = h / hit->distance;
		
		int lineHeight;
		if (std::isinf(lh))
			lineHeight = h;
		else
			lineHeight = int(lh);
		
		// Calculate the lowest and highest pixel to fill in the current stripe
		int drawStart = -lineHeight / 2 + h/2;
		if (drawStart < 0)
			drawStart = 0;
			
		int drawEnd = (lineHeight / 2 + h/2) + 1;
		if (drawEnd >= h)
			drawEnd = h-1;
		
		// Give the x and y sides different brightness
		double brightness = 1.0;
		if (hit->side == 1)
			brightness = 0.5;
		
		// Choose the wall color or texture
		int textureIndex = level.get(hit->mapX,hit->mapY) - 1;
		if (textureIndex < textures.wallTextureSize()){
			RaycastWallTexture texture = textures.getWallTexture(textureIndex);
			
			if (texture.isColor()){
				buffer.drawLine(x,drawStart,x,drawEnd,changeBrightness(texture.color,brightness));
			}
			else if (texture.isBitmap()){
				drawVerticalStrip(buffer,x,drawStart,drawEnd,*texture.bitmap,*hit,lineHeight,brightness);
			}
			else if (!textures.getDefaultTexture())
				buffer.drawLine(x,drawStart,x,drawEnd,changeBrightness(magenta,brightness));
			else
				drawVerticalStrip(buffer,x,drawStart,drawEnd,*textures.getDefaultTexture(),*hit,lineHeight,brightness);
		} else if (!textures.getDefaultTexture())
			buffer.drawLine(x,drawStart,x,drawEnd,changeBrightness(magenta,brightness));
		else
			drawVerticalStrip(buffer,x,drawStart,drawEnd,*textures.getDefaultTexture(),*hit,lineHeight,brightness);
	}
void renderRaycastTemp2(Bitmap &buffer, Bitmap &bufferDark, const RaycastLevelData &level, RaycastPlayer &player, const RaycastTextureCache &textures){
	buffer.clear();
	bufferDark.clear();
	int w = buffer.width();
	int h = buffer.height();
//	buffer.fillRect(0,0,w,h/2,level.getCeilingColor().norm);
//	buffer.fillRect(0,h/2,w,h-h/2,level.getFloorColor().norm);
	Color magenta = Color(255,0,255);
	// terate through each column in the bitmap
	for (int x = 0; x < w; x++){
		// Calculate the ray position and direction
		double cameraX = 2.0 * x / double(w) - 1;
		
		double rayDirX = player.getDirX() + player.getPlaneX() * cameraX;
		double rayDirY = player.getDirY() + player.getPlaneY() * cameraX;
		
		RaycastHit *hit = player.raycast(level, rayDirX, rayDirY);
		
		// Calculate the height of the line to draw on the screen
		double lh = h / hit->distance;
		
		int lineHeight;
		if (std::isinf(lh))
			lineHeight = h;
		else
			lineHeight = int(lh);
		
		// Calculate the lowest and highest pixel to fill in the current stripe
		int drawStart = -lineHeight / 2 + h/2;
		if (drawStart < 0)
			drawStart = 0;
			
		int drawEnd = (lineHeight / 2 + h/2) + 1;
		if (drawEnd >= h)
			drawEnd = h-1;
		
		// Give the x and y sides different brightness
		double brightness = 1.0;
		if (hit->side == 1)
			brightness = 0.5;
		
		// Choose the wall color or texture
		int textureIndex = level.get(hit->mapX,hit->mapY) - 1;
		if (textureIndex < textures.wallTextureSize()){
			RaycastWallTexture texture = textures.getWallTexture(textureIndex);
			
			if (texture.isColor()){
				if (hit->side == 1)
					bufferDark.drawLine(x,drawStart,x,drawEnd,texture.color);
				else
					buffer.drawLine(x,drawStart,x,drawEnd,texture.color);
			}
			else if (texture.isBitmap()){
				if (hit->side == 1)
					drawVerticalStrip(bufferDark,x,drawStart,drawEnd,*texture.bitmap,*hit,lineHeight);
				else
					drawVerticalStrip(buffer,x,drawStart,drawEnd,*texture.bitmap,*hit,lineHeight,brightness);
			}
			else if (!textures.getDefaultTexture()){
				if (hit->side == 1)
					bufferDark.drawLine(x,drawStart,x,drawEnd,magenta);
				else
					buffer.drawLine(x,drawStart,x,drawEnd,magenta);
			}
			else{
				if (hit->side == 1)
					drawVerticalStrip(bufferDark,x,drawStart,drawEnd,*textures.getDefaultTexture(),*hit,lineHeight);
				else
					drawVerticalStrip(buffer,x,drawStart,drawEnd,*textures.getDefaultTexture(),*hit,lineHeight,brightness);
			}
		} else if (!textures.getDefaultTexture()){
			if (hit->side == 1)
				bufferDark.drawLine(x,drawStart,x,drawEnd,magenta);
			else
				buffer.drawLine(x,drawStart,x,drawEnd,magenta);
		}
		else{
			if (hit->side == 1)
				drawVerticalStrip(bufferDark,x,drawStart,drawEnd,*textures.getDefaultTexture(),*hit,lineHeight);
			else
				drawVerticalStrip(buffer,x,drawStart,drawEnd,*textures.getDefaultTexture(),*hit,lineHeight,brightness);
		}
	}
}

int boundToByte(int value){
	return std::max(std::min(value,255),0);
}

Uint32 getSDLColor(const SDL_PixelFormat * format, int r, int g, int b){
	return SDL_MapRGB(format,Uint8(boundToByte(r)),Uint8(boundToByte(g)),Uint8(boundToByte(b)));
}

Uint32 getSDLColor(const SDL_PixelFormat * format, const Color &color){
	return getSDLColor(format,int(color.red+0.5),int(color.green+0.5),int(color.blue+0.5));
}

Uint32 getSDLColor(const SDL_PixelFormat * format, int rgb){
	return getSDLColor(format,(rgb >> 16) & 0xFF,(rgb >> 8) & 0xFF,rgb & 0xFF);
}

int fillRectU(SDL_Surface * surface, int x, int y, int w, int h, Uint32 rgb){
	SDL_Rect rect {x,y,w,h};
	return SDL_FillRect(surface, &rect, rgb);
}

int fillRect(SDL_Surface * surface, int x, int y, int w, int h, int r, int g, int b){
	return fillRectU(surface, x,y,w,h, getSDLColor(surface->format, r,g,b));
}

int fillRect(SDL_Surface * surface, int x, int y, int w, int h, const Color &color){
	return fillRect(surface,x,y,w,h,int(color.red+0.5),int(color.green+0.5),int(color.blue+0.5));
}

int fillRect(SDL_Surface * surface, int x, int y, int w, int h, int rgb){
	return fillRect(surface,x,y,w,h,(rgb >> 16) & 0xFF,(rgb >> 8) & 0xFF,rgb & 0xFF);
}

int drawVertLineU(SDL_Surface * surface, int x, int y1, int y2, Uint32 rgb){
	if (y1 > y2){
		int temp = y1;
		y1 = y2;
		y2 = temp;
	}
	return fillRectU(surface,x,y1,1,y2-y1+1,rgb);
}

int drawVertLine(SDL_Surface * surface, int x, int y1, int y2, int r, int g, int b){
	if (y1 > y2){
		int temp = y1;
		y1 = y2;
		y2 = temp;
	}
	return fillRect(surface,x,y1,1,y2-y1+1,r,g,b);
}

int drawVertLine(SDL_Surface * surface, int x, int y1, int y2, const Color &color){
	if (y1 > y2){
		int temp = y1;
		y1 = y2;
		y2 = temp;
	}
	return fillRect(surface,x,y1,1,y2-y1+1,color);
}

int drawVertLine(SDL_Surface * surface, int x, int y1, int y2, int rgb){
	if (y1 > y2){
		int temp = y1;
		y1 = y2;
		y2 = temp;
	}
	return fillRect(surface,x,y1,1,y2-y1+1,rgb);
}

void drawVerticalStripSurf(SDL_Surface *surface, int x, int y1, int y2, const RaycastWallTexture &texture,const RaycastHit &hit, int lineHeight, double brightness){
	// Calculate where exactly the wall was hit
	double wallX;
	if (hit.side == 0)
		wallX = hit.startX + hit.distance * hit.dirX;
	else
		wallX = hit.startY + hit.distance * hit.dirY;
	wallX -= floor(wallX);
	
	// Calculate the x-coordinate on the texture
	int texX = int(wallX * double(texture.width));
	if ((hit.side == 1 && hit.dirX > 0) || (hit.side == 0 && hit.dirY < 0))
		texX = texture.width - texX - 1;
	texX = texture.width - texX - 1;
	
	// How much to increase the texture coordinate per screen pixel
    double step = (1.0 * texture.height) / lineHeight;
    
    Uint32 *pixels = static_cast<Uint32*>(surface->pixels);
    int pitch = surface->pitch / 4;
    
    Uint32 shade = static_cast<Uint32>(brightness * 256.0);
    
    // Starting texture y-coordinate
    double texPos = (y1 - surface->h / 2.0 + lineHeight / 2.0) * step;
    for (int y = y1; y < y2; y++){
    	// Cast the texture coordinate to an integer and make sure it stays within texture height - 1 in case of overflow
    	int texY = std::min(int(texPos+0.5),texture.height-1);
    	texPos += step;
    	
    	Uint32 color = texture.getPixel(texX,texY);
    	Uint32 rgb = 0xFF000000;
    	rgb |= (((color & 0x000000FF) * shade) >> 8) & 0x000000FF;
    	rgb |= (((color & 0x0000FF00) * shade) >> 8) & 0x0000FF00;
    	rgb |= (((color & 0x00FF0000) * shade) >> 8) & 0x00FF0000;
    	pixels[pitch * y + x] = rgb;
	}
}

void renderRaycastTemp3(Bitmap &buffer, const RaycastLevelData &level, RaycastPlayer &player, RaycastTextureCache &textures){
	int w = buffer.width();
	int h = buffer.height();
	SDL_Surface *bufferSurf = SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ABGR8888);
	
	fillRect(bufferSurf,0,0,w,h/2,level.getCeilingColor());
	fillRect(bufferSurf,0,h/2,w,h-h/2,level.getFloorColor());
	
	Color magenta = Color(255,0,255);
	
	// terate through each column in the bitmap
	for (int x = 0; x < w; x++){
		// Calculate the ray position and direction
		double cameraX = 2.0 * x / double(w) - 1;
		
		double rayDirX = player.getDirX() + player.getPlaneX() * cameraX;
		double rayDirY = player.getDirY() + player.getPlaneY() * cameraX;
		
		RaycastHit *hit = player.raycast(level, rayDirX, rayDirY);
		
		// Calculate the height of the line to draw on the screen
		double lh = h / hit->distance;
		
		int lineHeight;
		if (std::isinf(lh))
			lineHeight = h;
		else
			lineHeight = int(lh);
		
		// Calculate the lowest and highest pixel to fill in the current stripe
		int drawStart = -lineHeight / 2 + h/2;
		if (drawStart < 0)
			drawStart = 0;
			
		int drawEnd = (lineHeight / 2 + h/2) + 1;
		if (drawEnd >= h)
			drawEnd = h-1;
		
		// Give the x and y sides different brightness
		double brightness = 1.0;
		if (hit->side == 1)
			brightness = 0.5;
		
		// Choose the wall color or texture
		int textureIndex = level.get(hit->mapX,hit->mapY) - 1;
		RaycastWallTexture texture;
		if (textureIndex < textures.wallTextureSize()){
			texture = textures.getWallTexture(textureIndex);
			if (!texture.isColor()&&!texture.isBitmap())
				texture = textures.getDefaultWallTexture();
		} else {
			texture = textures.getDefaultWallTexture();
		}
		
		if (texture.isColor()){
			drawVertLine(bufferSurf,x,drawStart,drawEnd,changeBrightness(texture.color,brightness));
		} else if (texture.isBitmap()){
			drawVerticalStripSurf(bufferSurf,x,drawStart,drawEnd,texture,*hit,lineHeight,brightness);
		} else {
			drawVertLine(bufferSurf,x,drawStart,drawEnd,changeBrightness(magenta,brightness));
		}
	}
	
	buffer.replaceRaw(bufferSurf->pixels,w*h*4);
	
	SDL_FreeSurface(bufferSurf);
}

RaycastRenderer::RaycastRenderer(Bitmap *bmp, VALUE ruby){
	image = bmp;
	imageRuby = ruby;
	buffer = SDL_CreateRGBSurfaceWithFormat(0,image->width(),image->height(),32,SDL_PIXELFORMAT_ABGR8888);
	rubySelf = Qnil;
}

RaycastRenderer::RaycastRenderer(int width, int height) : RaycastRenderer(new Bitmap(width, height)) {
	
}

RaycastRenderer::~RaycastRenderer(){
	dispose();
}

int RaycastRenderer::width() const{
	return image->width();
}

int RaycastRenderer::height() const{
	return image->height();
}

SDL_Surface* RaycastRenderer::surface() const{
	guardDisposed();
	return buffer;
}

Bitmap* RaycastRenderer::getBuffer() const{
	return image;
}

VALUE RaycastRenderer::getBufferRuby() const{
	return imageRuby;
}

void RaycastRenderer::setBufferRuby(VALUE ruby){
	imageRuby = ruby;
}

Uint32 RaycastRenderer::getSDLColor(int r, int g, int b, int a){
	r = std::max(std::min(r,255),0);
	g = std::max(std::min(g,255),0);
	b = std::max(std::min(b,255),0);
	a = std::max(std::min(a,255),0);
	return SDL_MapRGBA(buffer->format,Uint8(r),Uint8(g),Uint8(b),Uint8(a));
}

Uint32 RaycastRenderer::getSDLColor(unsigned int rgb, bool hasAlpha){
	int a = 255;
	if (hasAlpha)
		a = (rgb >> 24) & 0xFF;
	return getSDLColor((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, a);
}

Uint32 RaycastRenderer::getSDLColor(const Color &color, bool hasAlpha){
	int a = 255;
	if (hasAlpha)
		a = int(color.alpha+0.5);
	return getSDLColor(int(color.red+0.5),int(color.green+0.5),int(color.blue+0.5),a);
}

void RaycastRenderer::fillRect(int x, int y, int w, int h, Uint32 color){
	SDL_Rect rect {x,y,w,h};
	if (SDL_FillRect(buffer, &rect, color) != 0){
		const char* errorStr = SDL_GetError();
		if (strlen(errorStr) > 0)
			throw Exception(Exception::SDLError, "Error drawing rectangle (%d, %d), %d x %d - Cause: %s", x, y, w, h, errorStr);
		else
			throw Exception(Exception::SDLError, "Error drawing rectangle (%d, %d), %d x %d", x, y, w, h);
	}
}

void RaycastRenderer::vertLine(int x, int y1, int y2, Uint32 color){
	if (y1 > y2){
		int temp = y1;
		y1 = y2;
		y2 = temp;
	}
	fillRect(x,y1,1,y2-y1+1,color);
}

Uint32 RaycastRenderer::changeBrightness(Uint32 color, Uint32 shade){
	Uint32 rgb = color & 0xFF000000;
	rgb |= (((color & 0x000000FF) * shade) >> 8) & 0x000000FF;
	rgb |= (((color & 0x0000FF00) * shade) >> 8) & 0x0000FF00;
	rgb |= (((color & 0x00FF0000) * shade) >> 8) & 0x00FF0000;
	return rgb;
}

Uint32 RaycastRenderer::changeBrightness(Uint32 color, double brightness){
	return changeBrightness(color,getShade(brightness));
}

Uint32 RaycastRenderer::getShade(double brightness){
	return static_cast<Uint32>(brightness * 256.0);
}

void RaycastRenderer::renderTest(const RaycastLevelData &level, RaycastPlayer &player, RaycastTextureCache &textures){
	guardDisposed();
	SDL_ClearError();
	int w = width();
	int h = height();
	fillRect(0,0,w,h/2,getSDLColor(level.getCeilingColor()));
	fillRect(0,h/2,w,h-h/2,getSDLColor(level.getFloorColor()));
	
	Uint32 magenta = getSDLColor(255,0,255);
	
	Uint32 *pixels = static_cast<Uint32*>(buffer->pixels);
	int pitch = buffer->pitch / 4;
	
	// Iterate through each column in the bitmap
	for (int x = 0; x < w; x++){
		// Calculate the ray position and direction
		double cameraX = 2.0 * x / double(w) - 1;
		
		double rayDirX = player.getDirX() + player.getPlaneX() * cameraX;
		double rayDirY = player.getDirY() + player.getPlaneY() * cameraX;
		
		RaycastHit *hit = player.raycast(level, rayDirX, rayDirY);
		
		// Calculate the height of the line to draw on the screen
		double lh = h / hit->distance;
		
		int lineHeight;
		if (std::isinf(lh))
			lineHeight = h;
		else
			lineHeight = int(lh);
		
		// Calculate the lowest and highest pixel to fill in the current stripe
		int drawStart = -lineHeight / 2 + h/2;
		if (drawStart < 0)
			drawStart = 0;
			
		int drawEnd = (lineHeight / 2 + h/2) + 1;
		if (drawEnd >= h)
			drawEnd = h-1;
		
		// Give the x and y sides different brightness
		double brightness = 1.0;
		if (hit->side == 1)
			brightness = 0.5;
		
		// Choose the wall color or texture
		int textureIndex = level.get(hit->mapX,hit->mapY) - 1;
		RaycastWallTexture texture;
		if (textureIndex < textures.wallTextureSize()){
			texture = textures.getWallTexture(textureIndex);
			if (!texture.isColor()&&!texture.isBitmap())
				texture = textures.getDefaultWallTexture();
		} else {
			texture = textures.getDefaultWallTexture();
		}
		
		if (texture.isColor()){
			vertLine(x,drawStart,drawEnd,changeBrightness(getSDLColor(texture.color),brightness));
		} else if (texture.isBitmap()){
			// Calculate where exactly the wall was hit
			double wallX;
			if (hit->side == 0)
				wallX = hit->startX + hit->distance * hit->dirX;
			else
				wallX = hit->startY + hit->distance * hit->dirY;
			wallX -= floor(wallX);
			
			// Calculate the x-coordinate on the texture
			int texX = int(wallX * double(texture.width));
			if ((hit->side == 1 && hit->dirX > 0) || (hit->side == 0 && hit->dirY < 0))
				texX = texture.width - texX - 1;
			texX = texture.width - texX - 1;
			
			// How much to increase the texture coordinate per screen pixel
		    double step = (1.0 * texture.height) / lineHeight;
		    
		    Uint32 shade = static_cast<Uint32>(brightness * 256.0);
		    
		    // Starting texture y-coordinate
		    double texPos = (drawStart - h / 2.0 + lineHeight / 2.0) * step;
		    for (int y = drawStart; y < drawEnd; y++){
		    	// Cast the texture coordinate to an integer and make sure it stays within texture height - 1 in case of overflow
		    	int texY = std::min(int(texPos+0.5),texture.height-1);
		    	texPos += step;
		    	
		    	pixels[pitch * y + x] = changeBrightness(texture.getPixel(texX,texY),shade);
			}
		} else {
			vertLine(x,drawStart,drawEnd,changeBrightness(magenta,brightness));
		}
		delete hit;
	}
	
	image->replaceRaw(buffer->pixels,w*h*4);
}

void RaycastRenderer::releaseResources(){
	SDL_FreeSurface(buffer);
}

const char* RaycastRenderer::klassName() const{
	return "RaycastRenderer";
}