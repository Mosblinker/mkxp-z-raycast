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
#include "raycastaudiostate.h"
#include <ruby.h>
#include "etc.h"
#include <string>
#include <unordered_map>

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
		RaycastObject(double x,double y,double dir = 0.0,double radius = 0.0,int texture = -1);
		RaycastObject(const RaycastObject &obj);
		RaycastObject(VALUE arr);
		~RaycastObject();
		
		DECL_ATTR(X, double);
		DECL_ATTR(Y, double);
		void setPosition(double x, double y);
		int getMapX() const;
		int getMapY() const;
		
		DECL_ATTR(DirX, double);
		DECL_ATTR(DirY, double);
		DECL_ATTR(DirRad, double);
		DECL_ATTR(DirAngle, double);
		virtual void rotate(double r);
		
		DECL_ATTR(Flags, int);
		bool isFlagSet(int flag) const;
		void setFlag(int flag, bool value);
		
		DECL_ATTR(Active, bool);
		DECL_ATTR(RedChannel, bool);
		DECL_ATTR(GreenChannel, bool);
		DECL_ATTR(BlueChannel, bool);
		DECL_ATTR(Inverted, bool);
		DECL_ATTR(Rotated, bool);
		DECL_ATTR(XorMode, bool);
		DECL_ATTR(Negated, bool);
		
		DECL_ATTR(Radius, double);
		
		DECL_ATTR(Texture, int);
		void setTexture(const std::string &key);
		int getTexture(const std::string &key) const;
		int putTexture(std::string key, int texture);
		bool containsTextureKey(const std::string &key) const;
		bool containsTexture(int texture) const;
		int removeTexture(const std::string &key);
		void putAllTextures(const std::unordered_map<std::string, int> &map);
		void reserveTextures(long size);
		void removeAllTextures();
		int getTextureCount() const;
		bool isTexturesEmpty() const;
		std::unordered_map<std::string, int>& getTextures();
		const std::unordered_map<std::string, int>& getTextures() const;
		VALUE textureProxy = Qnil;
		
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
		void setHSL(const ShiftHSL& hsl);
		void setHSL(double h, double s, double l);
		VALUE hslRuby = Qnil;
		
		RaycastAudioState* getAudio(int index);
		const RaycastAudioState* getAudio(int index) const;
		RaycastAudioState* setAudio(int index, RaycastAudioState* audio);
		void addAudio(int index, RaycastAudioState* audio);
		void addAudio(RaycastAudioState* audio);
		RaycastAudioState* removeAudio(int index);
		bool removeAudio(RaycastAudioState* audio);
		void removeAllAudio();
		void addAllAudio(int index, const std::vector<RaycastAudioState*> &vec);
		void addAllAudio(const std::vector<RaycastAudioState*> &vec);
		int indexOfAudio(RaycastAudioState* audio) const;
		int lastIndexOfAudio(RaycastAudioState* audio) const;
		void reserveAudio(long size);
		bool isAudioEmpty() const;
		bool containsAudio(RaycastAudioState* audio) const;
		int getAudioCount() const;
		std::vector<RaycastAudioState*>& getAudioStates();
		const std::vector<RaycastAudioState*>& getAudioStates() const;
		VALUE audioProxy = Qnil;
		
		virtual RaycastObjectClassType type() const;
		virtual bool instanceOf(RaycastObjectClassType type) const;
		
		VALUE toRubyArray() const;
		virtual VALUE toRubyArray(VALUE arr) const;
	protected:
		void initFromArray(VALUE arr, const char* type, int minLength = 2);
		VALUE objToArray(VALUE arr = Qnil) const;
		void initCopy(const RaycastObject &obj);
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
		int flags;
		int frame;
		int texture;
		std::unordered_map<std::string, int> textures;

		static int addTextureFromRubyHash(VALUE key, VALUE value, VALUE arg);
		std::vector<RaycastAudioState*> audioStates;
};

#endif