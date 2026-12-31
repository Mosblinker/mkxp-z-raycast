#ifndef RAYCASTBINDINGTYPES_H
#define RAYCASTBINDINGTYPES_H
#pragma once
#include "binding-util.h"
#include "binding-types.h"
#include "raycast/raycastaudiostate.h"
#include "raycast/raycastsprite.h"
#include "raycast/raycastpointerlist.h"
#include "raycast/raycastpointernamemap.h"
#include "raycast/raycastobject.h"
#include "raycast/raycastutils.h"
#include "raycast/raycasthit.h"
#include "raycast/raycastleveldata.h"
#include "raycast/raycastentity.h"
#include "raycast/raycastplayer.h"
#include "raycast/raycasttexturecache.h"
#include "raycast/raycastrenderer.h"
#include "raycast/raycastaudiomanager.h"
#include "disposable-binding.h"
#include <cmath>
#include <unordered_map>
#include <string>
#include "exception.h"
#include "sharedstate.h"

// Proxy Structs

// Proxy for the RaycastObject data map
struct RaycastObjectProxyMap{
	RaycastObject* obj;
	VALUE objRuby;
	int type;
};

// RaycastLevelData layer proxy
struct RaycastLevelDataLayer{
	RaycastLevelData *level;
	RaycastLevelDataLayerTypeEnum type;
	VALUE levelRuby;
	
	VALUE get(int x, int y) const;
	void set(int x, int y, VALUE value);
};

// RaycastLevelData list proxy
struct RaycastLevelDataProxyList{
    RaycastLevelData *level;
    VALUE levelRuby;
    int type;
};

// RaycastLevelData map proxy
struct RaycastLevelDataProxyMap{
    RaycastLevelData *level;
    VALUE levelRuby;
};

// Add RaycastSpritePathDuration proxy class
struct RaycastSpritePathDurations{
	RaycastSpritePath* path;
	VALUE pathRuby;
};

// Add RaycastTextureCacheProxy
struct RaycastTextureCacheProxy{
    RaycastRenderer* r;
	VALUE renderRuby;
};

// Add RaycastSpriteCacheProxy
struct RaycastSpriteCacheProxy{
    RaycastRenderer* r;
	VALUE renderRuby;
};

// TypedData definitions
extern const rb_data_type_t RaycastAudioType;
extern const rb_data_type_t PositionalRaycastAudioType;
extern const rb_data_type_t RaycastSpriteType;
extern const rb_data_type_t RaycastSpriteDurationsType;
extern const rb_data_type_t RaycastObjectType;
extern const rb_data_type_t RaycastObjectProxyMapType;
extern const rb_data_type_t RaycastEntityType;
extern const rb_data_type_t RaycastPlayerType;
extern const rb_data_type_t RaycastHitType;
extern const rb_data_type_t RaycastLevelDataType;
extern const rb_data_type_t RaycastLevelDataLayerType;
extern const rb_data_type_t RaycastLevelDataProxyListType;
extern const rb_data_type_t RaycastLevelDataProxyMapType;
extern const rb_data_type_t RaycastRendererType;
extern const rb_data_type_t RaycastTextureCacheType;
extern const rb_data_type_t RaycastSpriteCacheType;
extern const rb_data_type_t RaycastAudioManagerType;

// Ruby Class VALUEs (needed for subclasses and factory/marshal instantiation)
extern VALUE rb_cRaycastAudio;
extern VALUE rb_cPositionalRaycastAudio;
extern VALUE rb_cRaycastSprite;
extern VALUE rb_cRaycastSpriteDurations;
extern VALUE rb_cRaycastObject;
extern VALUE rb_cRaycastObjectProxyMap;
extern VALUE rb_cRaycastEntity;
extern VALUE rb_cRaycastPlayer;
extern VALUE rb_cRaycastHit;
extern VALUE rb_cRaycastLevelData;
extern VALUE rb_cRaycastLevelDataLayer;
extern VALUE rb_cRaycastLevelDataProxyList;
extern VALUE rb_cRaycastLevelDataProxyMap;
extern VALUE rb_cRaycastRenderer;
extern VALUE rb_cRaycastTextureCache;
extern VALUE rb_cRaycastSpriteCache;
extern VALUE rb_cRaycastAudioManagerType;


// Shared GC mark callbacks
void raycastObjectMark(void *ptr);


// Wrapper methods
VALUE wrapRaycast(RaycastAudioState* obj);
VALUE wrapRaycast(RaycastSpritePath* obj);
VALUE wrapRaycast(RaycastObject* obj);
VALUE wrapRaycast(RaycastLevelData *obj);
VALUE wrapRaycast(RaycastHit* hit);
VALUE wrapRaycast(RaycastCachedTexture* texture);



// Common methods
void raycastObjectSetTexturesFromHash(RaycastObject* obj, int argIndex, VALUE hash, bool canBeNil = true, const char* additionalTypes = "");
void raycastObjectSetAudioFromHash(RaycastObject* obj, int argIndex, VALUE hash, bool canBeNil = true, const char* additionalTypes = "");
void raycastObjectInitTexturesAndAudio(RaycastObject* obj, int argTex, int argAudio, VALUE texHash = Qnil, VALUE audioArr = Qnil, const char* additionalTypes = "");
std::string getSymbolOrStringKey(VALUE sym);
RaycastCachedTexture* getBitmapTextureFromRuby(VALUE texture, int argIndex, bool canBeStr = true, bool canBeNil = true, const char* additionalTypes = "");
RaycastCachedTexture* getTextureFromRuby(VALUE texture, int argIndex, bool canBeStr = true, bool canBeNil = true, const char* additionalTypes = "");
std::string rubyToString(VALUE obj);
RaycastSpritePath* getSpritePath(VALUE value, int argIndex = 1, bool canBeNil = true, const char* additionalTypes = "");
RaycastSpritePath* getPathFromHashValue(VALUE value);
int extractNamedValuesFromHash(VALUE key, VALUE value, VALUE arg);

// Sub-module initialization functions
void raycastAudioBindingsInit();
void raycastSpriteBindingsInit();
void raycastObjectBindingsInit();
void raycastObjectProxyMapBindingsInit();
void raycastEntityBindingsInit();
void raycastPlayerBindingsInit();
void raycastHitBindingsInit();
void raycastLevelDataBindingsInit();
void raycastLevelDataProxyBindingsInit();
void raycastRendererBindingInit();
void raycastTextureCacheBindingsInit();
void raycastSpriteCacheBindingsInit();
void raycastAudioManagerBindingsInit();

#endif