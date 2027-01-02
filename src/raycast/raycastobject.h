/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTOBJECT_H
#define RAYCASTOBJECT_H
#pragma once
#include "raycastutils.h"
#include "raycastsprite.h"
#include "raycastaudiostate.h"
#include "raycastpointernamemap.h"
#include <ruby.h>
#include "etc.h"
#include <string>
#include <unordered_map>
#include <sigslot/signal.hpp>

// Forward Declaration so that RaycastObject can use RaycastLevel
class RaycastLevel;
// Forward Declaration so that RaycastObject can use RaycastHit
struct RaycastHit;

enum RaycastObjectClassType{
	RAYCAST_OBJECT,
	RAYCAST_ENTITY,
	RAYCAST_PLAYER
};

bool raycastObjectInstanceOf(int type, RaycastObjectClassType castType);
/**
	Base class for all objects and entities in a raycasted world.
*/
class RaycastObject{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastObject();
		RaycastObject(double x,double y,double dir = 0.0,double radius = 0.25,std::string* texture = nullptr);
		RaycastObject(const RaycastObject &obj);
		RaycastObject(VALUE arr);
		~RaycastObject();
		
		DECL_ATTR(X, double);
		DECL_ATTR(Y, double);
		void setPosition(double x, double y);
		bool isAtPosition(double x, double y, double margin = 0.0001) const;
		int getMapX() const;
		int getMapY() const;
		
		DECL_ATTR(DirX, double);
		DECL_ATTR(DirY, double);
		DECL_ATTR(DirRad, double);
		DECL_ATTR(DirAngle, double);
		virtual void rotate(double r);
		
		DECL_ATTR(Flags, unsigned int);
		bool isFlagSet(unsigned int flag) const;
		void setFlag(unsigned int flag, bool value);
		
		DECL_ATTR(Active, bool);
		DECL_ATTR(RedChannel, bool);
		DECL_ATTR(GreenChannel, bool);
		DECL_ATTR(BlueChannel, bool);
		DECL_ATTR(Inverted, bool);
		DECL_ATTR(Rotated, bool);
		DECL_ATTR(XorMode, bool);
		DECL_ATTR(Negated, bool);
		DECL_ATTR(Collision, bool);
		DECL_ATTR(Animated, bool);
		
		DECL_ATTR(Radius, double);
		
		std::string* getTexture() const;
		void setTexture(std::string* str);
		std::string* getTexturePath() const;
		RaycastPointerNameMap<RaycastSpritePath>& getTextures();
		const RaycastPointerNameMap<RaycastSpritePath>& getTextures() const;
		
		DECL_ATTR(Frame, int);
		
		DECL_ATTR(Opacity, double);
		DECL_ATTR(Z, double);
		
		DECL_ATTR(ScaleX, double);
		DECL_ATTR(ScaleY, double);
		void setScale(double x, double y);
		void setScale(double scale);
		bool isHorizFlipped() const;
		bool isVertFlipped() const;
		
		ShiftHSL& getHSL();
		const ShiftHSL& getHSL() const;
		void bindHSL(ShiftHSL *heapHSL);
		void setHSL(const ShiftHSL& hsl);
		void setHSL(double h, double s, double l);
		VALUE hslRuby = Qnil;
		
		RaycastPointerNameMap<RaycastAudioState>& getAudioStates();
		const RaycastPointerNameMap<RaycastAudioState>& getAudioStates() const;
		
		virtual RaycastObjectClassType type() const;
		virtual bool instanceOf(RaycastObjectClassType type) const;

		DECL_ATTR(AnimationMultiplier, double);
		void addAnimationOffset(double value);
		void addRandomAnimationOffset();

		void updateAnimation(double delta, double currTime);

		// Only to be called by the ruby think method as a base implementation
		virtual void thinkBase(RaycastLevel &level, double delta, double currTime, bool paused = false);
		// This calls the ruby method, possibly overridden with logic for the object
		int think(RaycastLevel &level, double delta, double currTime, bool paused = false);
		
		VALUE toMarshalArray() const;
		virtual VALUE toMarshalArray(VALUE arr) const;

		virtual bool operator==(const RaycastObject &o) const;

		RaycastHit* raycast(const RaycastLevel &level, double dirX, double dirY, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1) const;
		RaycastHit* raycast(const RaycastLevel &level, const Vec2D& dir, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1) const;

		RaycastHit* raycastRad(const RaycastLevel &level, double rad, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1) const;

		RaycastHit* raycastForward(const RaycastLevel &level, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1) const;

		RaycastHit* raycastToPoint(const RaycastLevel &level, double x, double y, unsigned int ctrlFlags = 0, int hitLimit = 1) const;
		RaycastHit* raycastToPoint(const RaycastLevel &level, const RaycastObject& obj, unsigned int ctrlFlags = 0, int hitLimit = 1) const;

		RaycastHit* raycastToPlayer(const RaycastLevel &level, unsigned int ctrlFlags = 0, int hitLimit = 1) const;

		RaycastHit* raycastFromPoint(const RaycastLevel &level, double x, double y, double dirX, double dirY, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1) const;
		RaycastHit* raycastFromPoint(const RaycastLevel &level, double x, double y, const Vec2D& dir, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1) const;

		bool isFacing(double x, double y, double margin = 0.0001) const;
		bool isFacing(const RaycastObject& obj, double margin = 0.0001) const;

	protected:
		void initFromArray(VALUE arr, const char* type, int minLength = 1);
		VALUE objToArray(VALUE arr = Qnil) const;
		void initCopy(const RaycastObject &obj);
		sigslot::connection hslCon;

		
	private:
		double x;
		double y;
		Vec2D dir;
		double radius;
		ShiftHSL hsl;
		double opacity;
		double scaleX;
		double scaleY;
		double z;
		unsigned int flags;
		int frame;
		std::string* texture;
		double animMult = 1.0;
		double animTimer = 0;
		bool animTimerSet = false;

		RaycastPointerNameMap<RaycastSpritePath> textures;
		RaycastPointerNameMap<RaycastAudioState> audioStates;
};

bool areEquivalent(RaycastObject* a, RaycastObject* b);
bool areEquivalent(const RaycastObject* a, const RaycastObject* b);
bool areEquivalent(const RaycastObject* a, RaycastObject* b);

#endif