/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTLEVEL_H
#define RAYCASTLEVEL_H
#pragma once
#include "raycastaudiostate.h"
#include "raycastobject.h"
#include "raycastpointerlist.h"
#include "raycastpointernamemap.h"
#include "raycasthit.h"
#include "etc.h"
#include <vector>
#include <ruby.h>
#include <unordered_map>
#include <sigslot/signal.hpp>

// Forward declaration so that RaycastLevel can use a RaycastPlayer object
class RaycastPlayer;

// Add a proxy class for level data
enum RaycastLevelLayerTypeEnum{
	RAYCAST_LEVEL_DATA_MAP_LAYER,
	RAYCAST_LEVEL_DATA_COLLISION_LAYER,
	RAYCAST_LEVEL_DATA_HORIZ_FLIPPED_LAYER,
	RAYCAST_LEVEL_DATA_VERT_FLIPPED_LAYER,
	RAYCAST_LEVEL_DATA_INVERTED_LAYER,
	RAYCAST_LEVEL_DATA_ROTATED_LAYER,
	RAYCAST_LEVEL_DATA_RED_CHANNEL_LAYER,
	RAYCAST_LEVEL_DATA_GREEN_CHANNEL_LAYER,
	RAYCAST_LEVEL_DATA_BLUE_CHANNEL_LAYER,
	RAYCAST_LEVEL_DATA_HSL_LAYER
	
	
//	RAYCAST_LEVEL_DATA_FLOOR_LAYER,
//	RAYCAST_LEVEL_DATA_CEILING_LAYER,
};
/**
	
*/
class RaycastLevel{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastLevel(int width, int height, RaycastPlayer* player, int floor = 0, int ceiling = 0);
		RaycastLevel(int width, int height, RaycastPlayer* player, const Color &floor, const Color &ceiling);
		RaycastLevel(VALUE arr);
		~RaycastLevel();
		
		int width() const;
		int height() const;
		int size() const;
		
		// Floor and ceiling colors
		Color& getFloorColor();
		const Color& getFloorColor() const;
		void setFloorColor(const Color &color);
		void setFloorColor(int color);
		void setFloorColor(unsigned char r, unsigned char g, unsigned char b);
		void bindFloorColor(Color *heap);
		VALUE floorColorRuby = Qnil;

		Color& getCeilingColor();
		const Color& getCeilingColor() const;
		void setCeilingColor(const Color &color);
		void setCeilingColor(int color);
		void setCeilingColor(unsigned char r, unsigned char g, unsigned char b);
		void bindCeilingColor(Color *heap);
		VALUE ceilingColorRuby = Qnil;
		
		// Map data
		bool contains(int x, int y) const;
		int get(int x, int y) const;
		void set(int x, int y, int value);
		unsigned int getFlags(int x, int y) const;
		void setFlags(int x, int y, unsigned int flags);
		bool getFlag(int x, int y, unsigned int flag) const;
		void setFlag(int x, int y, unsigned int flag, bool value);
		bool getHorizFlipped(int x, int y) const;
		void setHorizFlipped(int x, int y, bool value);
		bool getVertFlipped(int x, int y) const;
		void setVertFlipped(int x, int y, bool value);
		bool getInverted(int x, int y) const;
		void setInverted(int x, int y, bool value);
		bool getRotated(int x, int y) const;
		void setRotated(int x, int y, bool value);
		ShiftHSL& getHSL(int x, int y);
		const ShiftHSL& getHSL(int x, int y) const;
		void setHSL(int x, int y, const ShiftHSL& hsl);
		void setHSL(int x, int y, double h, double s, double l);
		VALUE getHSLRuby(int x, int y) const;
		void setHSLRuby(int x, int y, VALUE hsl);
		void bindHSL(int x, int y, ShiftHSL *heapHSL);
		bool getRedChannel(int x, int y) const;
		void setRedChannel(int x, int y, bool value);
		bool getGreenChannel(int x, int y) const;
		void setGreenChannel(int x, int y, bool value);
		bool getBlueChannel(int x, int y) const;
		void setBlueChannel(int x, int y, bool value);
		int getCollision(int x, int y) const;
		void setCollision(int x, int y, int value);
//		int getFloor(int x, int y) const;
//		void setFloor(int x, int y, int value);
//		int getCeiling(int x, int y) const;
//		void setCeiling(int x, int y, int value);

		DECL_ATTR(Flags, unsigned int);
		bool getFlag(unsigned int flag) const;
		void setFlag(unsigned int flag, bool value);
		DECL_ATTR(ScreenRedChannel,double);
		DECL_ATTR(ScreenGreenChannel,double);
		DECL_ATTR(ScreenBlueChannel,double);
		DECL_ATTR(ScreenInverted,bool);
		DECL_ATTR(ScreenHorizFlipped,bool);
		DECL_ATTR(ScreenVertFlipped,bool);
		DECL_ATTR(DopplerEffect,bool);
		DECL_ATTR(DopplerEffectLimit,double);
		
		RaycastPointerNameMap<RaycastPositionalAudioState>& getAudioStates();
		const RaycastPointerNameMap<RaycastPositionalAudioState>& getAudioStates() const;
		RaycastPointerList<RaycastPositionalAudioState>& getOneShotAudioStates();
		const RaycastPointerList<RaycastPositionalAudioState>& getOneShotAudioStates() const;
		// Play a fire-and-forget one-shot sound effect at (x, y)
		void playOneShotAudio(double x, double y, const std::string &path, double volume = 100.0, double pitch = 100.0, double pitchRange = 16.0, int loops = 0, double refDist = 2.0, double maxDist = 20.0, double rolloff = 100.0, bool blockedByWalls = true, bool progressiveMuffle = true);
		// Play a fire-and-forget one-shot sound effect at (x, y) or globally
		void playOneShotAudio(double x, double y, const std::string &path, bool isGlobal, double volume = 100.0, double pitch = 100.0, double pitchRange = 16.0, int loops = 0, double refDist = 2.0, double maxDist = 20.0, double rolloff = 100.0, bool blockedByWalls = true, bool progressiveMuffle = true);
		// Play a fire-and-forget one-shot sound effect
		void playOneShotAudio(double x, double y, const RaycastAudioState &state);
		// Play a fire-and-forget one-shot sound effect
		void playOneShotAudio(const RaycastPositionalAudioState &state);
		// Play a fire-and-forget one-shot sound effect globally
		void playOneShotGlobalAudio(const std::string &path, double volume = 100.0, double pitch = 100.0, double pitchRange = 16.0, int loops = 0);
		// Play a fire-and-forget one-shot sound effect globally
		void playOneShotGlobalAudio(const RaycastAudioState &state);
		
		RaycastPointerList<RaycastObject>& getObjects();
		const RaycastPointerList<RaycastObject>& getObjects() const;

		RaycastPlayer* getPlayer() const;
		void setPlayer(RaycastPlayer* player);

		VALUE toMarshalArray(VALUE arr = Qnil) const;
		
		VALUE getRubyLayer(int type) const;
		void setRubyLayer(int type, VALUE layer);
		bool hasRubyLayer(int type) const;
		const std::unordered_map<int, VALUE>* getRubyLayers() const;

		RaycastHit* raycast(double x, double y, double dirX, double dirY, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycast(double x, double y, const Vec2D &dir, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycast(const RaycastObject &obj, double dirX, double dirY, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycast(const RaycastObject &obj, const Vec2D &dir, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		
		RaycastHit* raycastForward(const RaycastObject &obj, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;

		RaycastHit* raycastRad(double x, double y, double rad, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycastRad(const RaycastObject &obj, double rad, double dist = -1, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;

		RaycastHit* raycastPoints(double x1, double y1, double x2, double y2, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycastPoints(const RaycastObject &obj1, double x2, double y2, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycastPoints(double x1, double y1, const RaycastObject &obj2, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycastPoints(const RaycastObject &obj1, const RaycastObject &obj2, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;

		RaycastHit* raycastToPlayer(double x, double y, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycastToPlayer(const RaycastObject &obj, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;

		RaycastHit* raycastFromPlayer(double x, double y, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		RaycastHit* raycastFromPlayer(const RaycastObject &obj, unsigned int ctrlFlags = 0, int hitLimit = 1, const RaycastObject* self = nullptr) const;
		
	private:
		RaycastLevel(int width, int height, RaycastPlayer* player, double fr, double fg, double fb, double cr, double cg, double cb);
		
		int w;
		int h;
		Color floorC;
		Color ceilingC;

		RaycastPointerList<RaycastObject> objects;
		RaycastPointerNameMap<RaycastPositionalAudioState> audioStates;
		// RaycastPointerList<RaycastPositionalAudioState> audioStates;
		RaycastPointerList<RaycastPositionalAudioState> oneShotAudio;
		RaycastPlayer* player;

		std::vector<int> map;
		std::vector<unsigned int> mapFlags;
		std::vector<int> mapCollision;
		std::vector<ShiftHSL> hsl;
		std::vector<VALUE> hslRuby;
		std::vector<sigslot::connection> hslCon;
//		std::vector<int> floor;
//		std::vector<int> ceiling;
		sigslot::connection floorCCon;
		sigslot::connection ceilingCCon;
		unsigned int flags = 0x00000000;
		double redChannel = 255.0;
		double greenChannel = 255.0;
		double blueChannel = 255.0;
		double dopplerEffectLimit = 20.0;

		void initIntVectorFromArray(VALUE arr, int size, std::vector<int>& vector, int defaultValue = 0);
		void initIntVectorFromArray(VALUE arr, int size, std::vector<unsigned int>& vector, int defaultValue = 0);
		void initAudioFromArray(VALUE arr, RaycastPointerList<RaycastPositionalAudioState>& audio);
		VALUE intVectorToArray(const std::vector<int>& vector, VALUE arr = Qnil) const;
		VALUE intVectorToArray(const std::vector<unsigned int>& vector, VALUE arr = Qnil) const;
		VALUE audioToArray(const RaycastPointerList<RaycastPositionalAudioState>& audio, VALUE arr = Qnil) const;
		void updateHeapColor(const Color &color, VALUE ruby, sigslot::connection con);

		int getIndex(int x, int y, bool check = false) const;

		std::unordered_map<int, VALUE> layers;

		RaycastHit* raycastImpl(double x1, double y1, double x2, double y2, double dirX, double dirY, unsigned int ctrlFlags, int hitLimit, const RaycastObject* self = nullptr) const;
};

#endif