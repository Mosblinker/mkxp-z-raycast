/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTLEVELDATA_H
#define RAYCASTLEVELDATA_H
#pragma once
#include "raycastobject.h"
#include "raycasthit.h"
#include "etc.h"
#include <vector>
#include <ruby.h>
#include <unordered_map>

// Add a proxy class for level data
enum RaycastLevelDataLayerTypeEnum{
	RAYCAST_LEVEL_DATA_COLLISION_LAYER,
	RAYCAST_LEVEL_DATA_HORIZ_FLIPPED_LAYER,
	RAYCAST_LEVEL_DATA_VERT_FLIPPED_LAYER,
	RAYCAST_LEVEL_DATA_INVERTED_LAYER,
	RAYCAST_LEVEL_DATA_ROTATED_LAYER,
	RAYCAST_LEVEL_DATA_HUE_LAYER,
	RAYCAST_LEVEL_DATA_SATURATION_LAYER,
	RAYCAST_LEVEL_DATA_LIGHTNESS_LAYER,
	RAYCAST_LEVEL_DATA_HSL_LAYER,
	RAYCAST_LEVEL_DATA_RED_CHANNEL_LAYER,
	RAYCAST_LEVEL_DATA_GREEN_CHANNEL_LAYER,
	RAYCAST_LEVEL_DATA_BLUE_CHANNEL_LAYER
	
	
	
//	RAYCAST_LEVEL_DATA_FLOOR_LAYER,
//	RAYCAST_LEVEL_DATA_CEILING_LAYER,
};
/**
	
*/
class RaycastLevelData{
	public:
		// Keep track of this object in Ruby.
		VALUE rubySelf;
		RaycastLevelData(int width, int height, int floor = 0, int ceiling = 0);
		RaycastLevelData(int width, int height, const Color &floor, const Color &ceiling);
		~RaycastLevelData();
		
		int width() const;
		int height() const;
		int size() const;
		
		// Floor and ceiling colors
		Color getFloorColor() const;
		void setFloorColor(const Color &color);
		void setFloorColor(int color);
		void setFloorColor(unsigned char r, unsigned char g, unsigned char b);
		Color getCeilingColor() const;
		void setCeilingColor(const Color &color);
		void setCeilingColor(int color);
		void setCeilingColor(unsigned char r, unsigned char g, unsigned char b);
		
		// Map data
		bool contains(int x, int y) const;
		int get(int x, int y) const;
		void set(int x, int y, int value);
		int getFlags(int x, int y) const;
		void setFlags(int x, int y, int flags);
		bool getFlag(int x, int y, int flag) const;
		void setFlag(int x, int y, int flag, bool value);
		bool getHorizFlipped(int x, int y) const;
		void setHorizFlipped(int x, int y, bool value);
		bool getVertFlipped(int x, int y) const;
		void setVertFlipped(int x, int y, bool value);
		bool getInverted(int x, int y) const;
		void setInverted(int x, int y, bool value);
		bool getRotated(int x, int y) const;
		void setRotated(int x, int y, bool value);
		double getHue(int x, int y) const;
		void setHue(int x, int y, double value);
		double getSaturation(int x, int y) const;
		void setSaturation(int x, int y, double value);
		double getLightness(int x, int y) const;
		void setLightness(int x, int y, double value);
		void setHSL(int x, int y, double h, double s, double l);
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
		RaycastObject* getObject(int index) const;
		RaycastObject* setObject(int index, RaycastObject* object);
		void addObject(int index, RaycastObject* object);
		void addObject(RaycastObject* object);
		RaycastObject* removeObject(int index);
		void removeAllObjects();
		int getObjectCount() const;
		VALUE objArrRuby;
		
		VALUE getRubyLayer(int type);
		void setRubyLayer(int type, VALUE layer);
		bool hasRubyLayer(int type);
		const std::unordered_map<int, VALUE>* getRubyLayers();
		
	private:
		RaycastLevelData(int width, int height, double fr, double fg, double fb, double cr, double cg, double cb);
		
		int w;
		int h;
		Color floorC;
		Color ceilingC;
		std::vector<int> map;
		std::vector<RaycastObject*> objects;
		std::vector<int> mapFlags;
		std::vector<int> mapCollision;
		std::vector<double> hue;
		std::vector<double> saturation;
		std::vector<double> lightness;
//		std::vector<int> floor;
//		std::vector<int> ceiling;

		int getIndex(int x, int y, bool check = false) const;
		std::unordered_map<int, VALUE> layers;
};

RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, double dirX, double dirY, double limit = -1, int ctrlFlags = 0);
RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, const Vec2D &dir, double limit = -1, int ctrlFlags = 0);

#endif