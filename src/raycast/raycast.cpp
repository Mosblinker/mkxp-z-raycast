#include "raycast.h"
#include <cmath>
#include <cstdlib>
#include "bitmap.h"
#include "etc.h"
#include <vector>
#include <variant>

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

Vector2D::Vector2D() : x(0.0), y(0.0) {}

Vector2D::Vector2D(double x, double y) : x(x), y(y) {}

Vector2D::Vector2D(const Vector2D &value) : x(value.x), y(value.y) {}

bool Vector2D::operator==(const Vector2D &value) const{
	return x == value.x && y == value.y;
}

bool Vector2D::operator!=(const Vector2D &value) const{
	return !(*this == value);
}

Vector2D &Vector2D::operator+=(const Vector2D &value){
	x += value.x;
	y += value.y;
	return *this;
}

Vector2D &Vector2D::operator-=(const Vector2D &value){
	x -= value.x;
	y -= value.y;
	return *this;
}

Vector2D &Vector2D::operator*=(const Vector2D &value){
	x *= value.x;
	y *= value.y;
	return *this;
}

Vector2D &Vector2D::operator/=(const Vector2D &value){
	x /= value.x;
	y /= value.y;
	return *this;
}

Vector2D Vector2D::operator+(const Vector2D &value) const{
	return Vector2D(x+value.x, y+value.y);
}
	
Vector2D Vector2D::operator-(const Vector2D &value) const{
	return Vector2D(x-value.x, y-value.y);
}

Vector2D Vector2D::operator*(const Vector2D &value) const{
	return Vector2D(x*value.x, y*value.y);
}

Vector2D Vector2D::operator/(const Vector2D &value) const{
	return Vector2D(x/value.x, y/value.y);
}

void Vector2D::rotate(double r){
	double s = sin(r);
	double c = cos(r);
	x = x*c+y*s;
	y = x*-s+y*c;
}

Vec2 rotateVector(const Vec2 &vector, double r){
	double s = sin(r);
	double c = cos(r);
	return Vec2(float(vector.x*c+vector.y*s),float(vector.x*-s+vector.y*c));
}

RaycastObject::RaycastObject(double x,double y,double dir,double radius){
	this -> x = x;
	this -> y = y;
	this -> dir = Vector2D(1.0,0.0);
	if (dir != 0.0 && floatMod(dir, M_2_PI) != 0.0)
		this->dir.rotate(dir);
	active = true;
	this -> radius = radius;
}

RaycastObject::RaycastObject() : RaycastObject(0.0,0.0) {}

RaycastObject::RaycastObject(const RaycastObject &obj): RaycastObject(obj.getX(),obj.getY(),0.0,obj.getRadius()){
	dir.x = obj.getDirX();
	dir.y = obj.getDirY();
	this -> active = obj.getActive();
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

int RaycastObject::mapX(){
	return (int)x;
}

int RaycastObject::mapY(){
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

virtual void RaycastObject::rotate(double r){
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

virtual RaycastObject::RaycastObjectType type(){
	return RAYCAST_OBJECT;
}

double RaycastHit::dirRad() const{
	return atan2(dirY,dirX);
}

double RaycastHit::dirAngle() const{
	return radiansToAngle(dirRad());
}

RaycastLevelData::RaycastLevelData(int width, int height, int floorColor, int ceilingColor){
	w = width;
	h = height;
	fColor = floorColor;
	cColor = ceilingColor;
	for (int y = 0; y < h; y++){
		std::vector<int> mapRow;
		mapRow.insert(mapRow.end(), w, 0);
		map.push_back(mapRow);
	}
}

int RaycastLevelData::width() const{
	return w;
}

int RaycastLevelData::height() const{
	return h;
}

int RaycastLevelData::getFloorColor() const{
	return fColor;
}

void RaycastLevelData::setFloorColor(int color){
	fColor = color;
}

void RaycastLevelData::setFloorColor(unsigned char r, unsigned char g, unsigned char b){
	setFloorColor((int(r) << 16) | (int(g) << 8) | int(b));
}

int RaycastLevelData::getCeilingColor() const{
	return cColor;
}

void RaycastLevelData::setCeilingColor(int color){
	cColor = color;
}

void RaycastLevelData::setCeilingColor(unsigned char r, unsigned char g, unsigned char b){
	setCeilingColor((int(r) << 16) | (int(g) << 8) | int(b));
}

bool RaycastLevelData::contains(int x, int y) const{
	return x >= 0 && x < w && y >= 0 && y < h;
}

int RaycastLevelData::get(int x, int y) const{
	if (!contains(x,y))
		return 1;
	return map.at(y).at(x);
}

void RaycastLevelData::set(int x, int y, int value){
	if (contains(x,y))
		map.at(y).at(x) = value;
}


RaycastEntity::RaycastEntity(double x,double y){
	this -> x = x;
	this -> y = y;
	dir = Vector2D(1.0,0.0);
	moveSpeed = 0.0;
	turnSpeed = 0.0;
	sprintSpeedSet = false;
	sprintSpeed = 0.0;
	active = true;
	reach = 0.0;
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

void RaycastEntity::setSprintSpeed(double speed){
	sprintSpeed = speed;
	sprintSpeedSet = true;
}

double RaycastEntity::getSprintSpeed() const{
	if (!sprintSpeedSet)
		return moveSpeed * 1.5;
	return sprintSpeed;
}

bool RaycastEntity::isSprintSpeedSet(){
	return sprintSpeedSet;
}

void RaycastEntity::clearSprintSpeed(){
	sprintSpeed = 0.0;
	sprintSpeedSet = false;
}

void RaycastEntity::turn(double r, double delta, double analog){
	rotate(r * delta * analog * -1);
}

void RaycastEntity::setReach(double value){
	reach = value;
}

double RaycastEntity::getReach() const{
	return reach;
}

RaycastObjectType RaycastEntity::type() override{
	return RAYCAST_ENTITY;
}

RaycastPlayer::RaycastPlayer(double x, double y) : RaycastEntity(x,y,0.0,0.0,5.0,3.0,1.0){
	plane = Vector2D(0, 0.66);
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
	setActive(entity.getActive());
	setRadius(entity.getRadius());
	setMoveSpeed(entity.getMoveSpeed());
	setTurnSpeed(entity.getTurnSpeed());
	if (entity.isSprintSpeedSet())
		setSprintSpeed(entity.getSprintSpeed());
	setReach(entity.getReach());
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

void RaycastPlayer::rotate(double r) override{
	RaycastObject::rotate(r);
	plane.rotate(r);
}

RaycastObjectType RaycastPlayer::type() override{
	return RAYCAST_PLAYER;
}

