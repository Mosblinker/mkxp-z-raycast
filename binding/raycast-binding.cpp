#include "raycast-binding-types.h"

#if RAPI_FULL > 187
DEF_TYPE(RaycastSpritePath);
#else
DEF_ALLOCFUNC(RaycastSpritePath);
#endif

RB_METHOD(angleToRads){
	RB_UNUSED_PARAM;
	
	double value;
	
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	return rb_float_new(angleToRadians(value));
}

RB_METHOD(radsToAngle){
	RB_UNUSED_PARAM;
	
	double value;
	
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	return rb_float_new(radiansToAngle(value));
}

RB_METHOD_GUARD(raycastGetMissingTexture){
	RB_UNUSED_PARAM;
	
	int width, height;
	
	rb_get_args(argc, argv, "ii", &width, &height RB_ARG_END);
	
	Bitmap *bmp = 0;
	GFX_GUARD_EXC(bmp = getMissingTexture(width,height););
	
	return wrapObject(bmp, BitmapType);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(vectorRotate){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	double rad;
	
	rb_get_args(argc, argv, "of", &arr, &rad RB_ARG_END);
	
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	
	if (len != 2){
		throw Exception(Exception::ArgumentError, "Vector array must have only two elements");
	}
	
	double x = NUM2DBL(rb_ary_entry(arr, 0));
	double y = NUM2DBL(rb_ary_entry(arr, 1));
	
	rotateVector(x,y,rad);
	
	VALUE out = rb_ary_new_capa(2);
	rb_ary_push(out,rb_float_new(x));
	rb_ary_push(out,rb_float_new(y));
	
	return out;
}
RB_METHOD_GUARD_END

// Raycast methods
RB_METHOD_GUARD(raycastGlobalRaycast){
	RB_UNUSED_PARAM;
	
	VALUE levelObj;
	double x, y, dirX, dirY;
	double limit = -1;
	rb_get_args(argc, argv, "offff|f", &levelObj, &x, &y, &dirX, &dirY, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = raycastFromPoint(*level,x,y,dirX,dirY,limit);
	return wrapRaycastHit(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastGlobalRaycastRadians){
	RB_UNUSED_PARAM;
	
	VALUE levelObj;
	double x, y, dir;
	double limit = -1;
	rb_get_args(argc, argv, "offf|f", &levelObj, &x, &y, &dir, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = raycastFromPoint(*level,x,y,cos(dir),sin(dir),limit);
	return wrapRaycastHit(hit);
}
RB_METHOD_GUARD_END




// Sprite Texture Path class methods

// Add RaycastSpritePathDuration proxy class
struct RaycastSpritePathDurations{
	RaycastSpritePath* path;
	VALUE pathRuby;
};

static void raycastSpritePathDurationsMark(void *ptr){
	RaycastSpritePathDurations *path = static_cast<RaycastSpritePathDurations*>(ptr);
	if (path && !NIL_P(path->pathRuby)){
		rb_gc_mark(path->pathRuby);
	}
}

static void raycastSpritePathDurationsFree(void *ptr){
	delete static_cast<RaycastSpritePathDurations*>(ptr);
}

const rb_data_type_t RaycastSpritePathDurationsType = {
	"RaycastSpritePathDurations",
	{
		raycastSpritePathDurationsMark,
		raycastSpritePathDurationsFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastSpritePathDurationsAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastSpritePathDurationsType, nullptr);
}

static VALUE raycastSpritePathAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastSpritePathType, nullptr);
}

RB_METHOD_GUARD(RaycastSpritePathInitialize){
	RaycastSpritePath *path = 0;
	
	if (argc == 1){
		VALUE obj;
		
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		
		if (rb_typeddata_is_kind_of(obj, &RaycastSpritePathType)){
			RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(obj);
			path = new RaycastSpritePath(*o);
		} else {
			Check_Type(obj, T_STRING);
			path = new RaycastSpritePath(std::string(RSTRING_PTR(obj), RSTRING_LEN(obj)));
		}
	} else{
		const char* str;
		int directions;
		int frames = 1;
		VALUE arr = Qnil;
		
		rb_get_args(argc, argv, "zi|io", &str, &directions, &frames, &arr RB_ARG_END);
		
		path = new RaycastSpritePath(std::string(str),directions,frames);
		if (!NIL_P(arr)){
			Check_Type(arr, T_ARRAY);
			long len = RARRAY_LEN(arr);
			if (len > frames)
				throw Exception(Exception::ArgumentError, "Too many frame durations provided (%ld > %d)", len, frames);
			for (int i = 0; i < len; i++){
				VALUE value = rb_ary_entry(arr, i);
				if (RB_FLOAT_TYPE_P(value) || FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
					path->setDuration(i,NUM2DBL(value));
				else
					throw Exception(Exception::TypeError, "Argument 4, index %d is %s, expected Float", i, rb_obj_classname(value));
			}
		}
	}
	
	RTYPEDDATA_DATA(self) = path;
	path->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathGetPath){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	std::string path = 0;
	GFX_GUARD_EXC(path = o->getPath(););
	
	return rb_str_new_cstr(path.c_str());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathSetPath){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	const char* path;
	rb_get_args(argc, argv, "z", &path RB_ARG_END);
	GFX_GUARD_EXC(o->setPath(path););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathGetFrames){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	int frames = 0;
	GFX_GUARD_EXC(frames = o->getFrameCount(););
	
	return rb_fix_new(frames);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathSetFrames){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	int frames;
	rb_get_args(argc, argv, "i", &frames RB_ARG_END);
	GFX_GUARD_EXC(o->setFrameCount(frames););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathGetDirections){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	int dir = 0;
	GFX_GUARD_EXC(dir = o->getDirections(););
	
	return rb_fix_new(dir);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathSetDirections){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	int dir;
	rb_get_args(argc, argv, "i", &dir RB_ARG_END);
	GFX_GUARD_EXC(o->setDirections(dir););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathGetDurations){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	if (NIL_P(o->durationRuby)){
		RaycastSpritePathDurations *dur = new RaycastSpritePathDurations();
		dur->path = o;
		dur->pathRuby = o->rubySelf;
		o->durationRuby = wrapObject(dur, RaycastSpritePathDurationsType);
	}
	
	return o->durationRuby;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathDurationsGet){
	RB_UNUSED_PARAM;
	RaycastSpritePathDurations *o = getPrivateData<RaycastSpritePathDurations>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->path->getDuration(index););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathDurationsSet){
	RB_UNUSED_PARAM;
	RaycastSpritePathDurations *o = getPrivateData<RaycastSpritePathDurations>(self);
	
	int index;
	double dur;
	rb_get_args(argc, argv, "if", &index, &dur RB_ARG_END);
	GFX_GUARD_EXC(o->path->setDuration(index,dur););
	
	return *argv;
}
RB_METHOD_GUARD_END







// Add RaycastTextureCacheVector proxy class
struct RaycastTextureCacheVectorProxy{
	RaycastRenderer* r;
	VALUE renderRuby;
	int type;
	
	RaycastTextureCacheVector* getTextures(){
		switch(type){
			case 0:
				return r->getTextures();
			case 1:
				return r->getSprites();
		}
		return r->getTextures();
	}
};

static void raycastTextureCacheVectorMark(void *ptr){
	RaycastTextureCacheVectorProxy *cache = static_cast<RaycastTextureCacheVectorProxy*>(ptr);
	if (cache && !NIL_P(cache->renderRuby)){
		rb_gc_mark(cache->renderRuby);
	}
}

static void raycastTextureCacheVectorFree(void *ptr){
	delete static_cast<RaycastTextureCacheVectorProxy*>(ptr);
}

const rb_data_type_t RaycastTextureCacheVectorType = {
	"RaycastTextureCacheVector",
	{
		raycastTextureCacheVectorMark,
		raycastTextureCacheVectorFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastTextureCacheVectorAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastTextureCacheVectorType, nullptr);
}

RB_METHOD_GUARD(RaycastTextureCacheVectorGet){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	RaycastTextureCacheVector* cache = o->getTextures();
	RaycastCachedTexture texture;
	GFX_GUARD_EXC(texture = cache->get(index););
	if (texture.isBitmap()){
		if (NIL_P(texture.bitmapRuby))
			texture.bitmapRuby = wrapObject(texture.bitmap,BitmapType);
		return texture.bitmapRuby;
	} else if (texture.isColor()) {
		Color *color = new Color(texture.color);
		return wrapObject(color, ColorType);
	} else
		return Qnil;
}
RB_METHOD_GUARD_END

RaycastCachedTexture getBitmapTextureFromRuby(VALUE texture, int argIndex){
	if (rb_typeddata_is_kind_of(texture, &BitmapType)){
		Bitmap *bmp = getPrivateData<Bitmap>(texture);
		if (!bmp || bmp->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument %d invalid, bitmap has been disposed", argIndex);
		return RaycastCachedTexture(bmp, texture);
	} else {
		rb_raise(rb_eTypeError, "Argument %d is %s, expected Bitmap", argIndex, rb_obj_classname(texture));
	}
}

RaycastCachedTexture getTextureFromRuby(VALUE texture, int argIndex){
	if (rb_typeddata_is_kind_of(texture, &BitmapType)){
		Bitmap *bmp = getPrivateData<Bitmap>(texture);
		if (!bmp || bmp->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument %d invalid, bitmap has been disposed", argIndex);
		return RaycastCachedTexture(bmp, texture);
	} else if (rb_typeddata_is_kind_of(texture, &ColorType)){
		Color *color = getPrivateData<Color>(texture);
		return RaycastCachedTexture(*color);
	} else {
		rb_raise(rb_eTypeError, "Argument %d is %s, expected either Bitmap or Color", argIndex, rb_obj_classname(texture));
	}
}

RB_METHOD_GUARD(RaycastTextureCacheVectorSet){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	int index;
	VALUE texture;
	RaycastTextureCacheVector* cache = o->getTextures();
	rb_get_args(argc, argv, "io", &index, &texture RB_ARG_END);
	RaycastCachedTexture t = getTextureFromRuby(texture, 2);
	
	GFX_GUARD_EXC(cache->set(index, t););
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorInsert){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	int index;
	VALUE texture;
	RaycastTextureCacheVector* cache = o->getTextures();
	rb_get_args(argc, argv, "io", &index, &texture RB_ARG_END);
	RaycastCachedTexture t = getTextureFromRuby(texture, 2);
	
	GFX_GUARD_EXC(cache->add(index, t););
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorAppend){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	VALUE texture;
	RaycastTextureCacheVector* cache = o->getTextures();
	rb_get_args(argc, argv, "o", &texture RB_ARG_END);
	RaycastCachedTexture t = getTextureFromRuby(texture, 1);
	
	GFX_GUARD_EXC(cache->add(t););
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorAdd){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	RaycastTextureCacheVector* cache = o->getTextures();
	
	if (argc == 1){
		VALUE texture;
		rb_get_args(argc, argv, "o", &texture RB_ARG_END);
		RaycastCachedTexture t = getTextureFromRuby(texture, 1);
		GFX_GUARD_EXC(cache->add(t););
	} else {
		int index;
		VALUE texture;
		rb_get_args(argc, argv, "io", &index, &texture RB_ARG_END);
		RaycastCachedTexture t = getTextureFromRuby(texture, 2);
		GFX_GUARD_EXC(cache->add(index,t););
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorRemove){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	RaycastTextureCacheVector* cache = o->getTextures();
	GFX_GUARD_EXC(cache->remove(index););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorClear){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	RaycastTextureCacheVector* cache = o->getTextures();
	GFX_GUARD_EXC(cache->clear(););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorSize){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	RaycastTextureCacheVector* cache = o->getTextures();
	return rb_fix_new(cache->size());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorCreateVersion){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	int index;
	double h,s,l;
	bool invert = false;
	
	RaycastTextureCacheVector* cache = o->getTextures();
	
	if (argc == 2 || argc == 3){
		VALUE arr;
		bool isInvert = false;
		if (argc == 2){
			rb_get_args(argc, argv, "io", &index, &arr RB_ARG_END);
			if (arr == Qtrue || arr == Qfalse){
				invert = arr == Qtrue;
				h = 0.0;
				s = 100.0;
				l = 0.0;
				isInvert = true;
			}
		} else {
			rb_get_args(argc, argv, "iob", &index, &arr, &invert RB_ARG_END);
		}
		if (!isInvert){
			Check_Type(arr, T_ARRAY);
	
			long len = RARRAY_LEN(arr);
			
			if (len != 3){
				throw Exception(Exception::ArgumentError, "HSL array must have only three elements");
			}
			double h = NUM2DBL(rb_ary_entry(arr, 0));
			double s = NUM2DBL(rb_ary_entry(arr, 1));
			double l = NUM2DBL(rb_ary_entry(arr, 2));
		}
	} else {
		rb_get_args(argc, argv, "ifff|b", &index, &h, &s, &l, &invert RB_ARG_END);
	}
	
	cache->getPixels(index,h,s,l,invert);
	
	return *argv;
}
RB_METHOD_GUARD_END





// Add RaycastRenderer class
static void raycastRendererMark(void *ptr){
	RaycastRenderer *r = static_cast<RaycastRenderer*>(ptr);
	if (r){
		if (r->getBuffer() && !NIL_P(r->getBufferRuby()))
			rb_gc_mark(r->getBufferRuby());
		for (int i = 0; i < r->getTextures()->size(); i++){
			RaycastCachedTexture texture = r->getTextures()->get(i);
			if (texture.isBitmap() && !NIL_P(texture.bitmapRuby))
				rb_gc_mark(texture.bitmapRuby);
		}
		for (int i = 0; i < r->getSprites()->size(); i++){
			RaycastCachedTexture texture = r->getSprites()->get(i);
			if (texture.isBitmap() && !NIL_P(texture.bitmapRuby))
				rb_gc_mark(texture.bitmapRuby);
		}
		if (!NIL_P(r->getTextures()->rubyProxy))
			rb_gc_mark(r->getTextures()->rubyProxy);
		if (!NIL_P(r->getSprites()->rubyProxy))
			rb_gc_mark(r->getSprites()->rubyProxy);
		if (r->getDefaultTexture() && !NIL_P(r->getDefaultTextureRuby()))
			rb_gc_mark(r->getDefaultTextureRuby());
		if (r->getPlayer() && !NIL_P(r->getPlayer()->rubySelf))
			rb_gc_mark(r->getPlayer()->rubySelf);
		if (r->getLevel() && !NIL_P(r->getLevel()->rubySelf))
			rb_gc_mark(r->getLevel()->rubySelf);
		
	}
}

static void raycastRendererFree(void *ptr){
	delete static_cast<RaycastRenderer*>(ptr);
}

const rb_data_type_t RaycastRendererType = {
	"RaycastRenderer",
	{
		raycastRendererMark,
		raycastRendererFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastRenderer methods
static VALUE raycastRendererAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastRendererType, nullptr);
}

RB_METHOD_GUARD(raycastRendererInitialize){
	RaycastRenderer *o = 0;
	
	VALUE plr, lvl;
	if (argc == 4){
		int w, h;
		rb_get_args(argc, argv, "iioo", &w, &h, &plr, &lvl RB_ARG_END);
		
		RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
		RaycastPlayer *player = getPrivateDataCheck<RaycastPlayer>(plr, RaycastPlayerType);
		
		GFX_GUARD_EXC(o = new RaycastRenderer(w,h,player,level););
		o->setBufferRuby(wrapObject(o->getBuffer(), BitmapType));
	} else {
		VALUE bmp;
		rb_get_args(argc, argv, "ooo", &bmp, &plr, &lvl RB_ARG_END);
		
		Bitmap *bitmap = getPrivateData<Bitmap>(bmp);
		if (!bitmap || bitmap->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument 1 invalid, bitmap has been disposed");
		RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
		RaycastPlayer *player = getPrivateDataCheck<RaycastPlayer>(plr, RaycastPlayerType);
		GFX_GUARD_EXC(o = new RaycastRenderer(bitmap,player,level,bmp););
	}
	
	o->setDefaultTextureRuby(wrapObject(o->getDefaultTexture(),BitmapType));
	
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererWidth){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	return rb_fix_new(o->width());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererHeight){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	return rb_fix_new(o->height());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getHorizFlipped(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setHorizFlipped(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetVertFlipped){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getVertFlipped(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetVertFlipped){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setVertFlipped(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetInverted){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getInverted(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetInverted){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setInverted(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetRedChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getRedChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetRedChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setRedChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetGreenChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getGreenChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetGreenChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setGreenChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetBlueChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getBlueChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetBlueChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setBlueChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

VALUE getBufferFromRenderer(RaycastRenderer *o){
	if (NIL_P(o->getBufferRuby()))
		o->setBufferRuby(wrapObject(o->getBuffer(),BitmapType));
	return o->getBufferRuby();
}

RB_METHOD_GUARD(raycastRendererGetBuffer){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	VALUE buffer;
	GFX_GUARD_EXC(buffer = getBufferFromRenderer(o););
	
	return buffer;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetPlayer){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	RaycastPlayer *player = 0;
	GFX_GUARD_EXC(player = o->getPlayer(););
	
	return wrapRaycastObject(player);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetPlayer){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	VALUE plr;
	rb_get_args(argc, argv, "o", &plr RB_ARG_END);
	RaycastPlayer *player = getPrivateDataCheck<RaycastPlayer>(plr, RaycastPlayerType);
	
	GFX_GUARD_EXC(o->setPlayer(player););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetLevel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	RaycastLevelData *level = 0;
	GFX_GUARD_EXC(level = o->getLevel(););
	
	if (!level)
		return Qnil;
	else if (NIL_P(level->rubySelf))
		level->rubySelf = wrapObject(level, RaycastLevelDataType);
	return level->rubySelf;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetLevel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	VALUE lvl;
	rb_get_args(argc, argv, "o", &lvl RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
	
	GFX_GUARD_EXC(o->setLevel(level););
		
	return *argv;
}
RB_METHOD_GUARD_END

VALUE createTextureCacheVectorProxy(RaycastRenderer *o, int type){
	RaycastTextureCacheVectorProxy *proxy = new RaycastTextureCacheVectorProxy();
	proxy->r = o;
	proxy->renderRuby = o->rubySelf;
	proxy->type = type;
	return wrapObject(proxy,RaycastTextureCacheVectorType);
}

RB_METHOD_GUARD(RaycastRendererGetTextures){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	if (NIL_P(o->getTextures()->rubyProxy)){
		o->getTextures()->rubyProxy = createTextureCacheVectorProxy(o,0);
	}
	
	return o->getTextures()->rubyProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererGetSprites){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	if (NIL_P(o->getSprites()->rubyProxy)){
		o->getSprites()->rubyProxy = createTextureCacheVectorProxy(o,1);
	}
	
	return o->getSprites()->rubyProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererGetDefaultTexture){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	Bitmap* bmp = o->getDefaultTexture();
	
	if (!bmp)
		return Qnil;
	if (bmp && NIL_P(o->getDefaultTextureRuby()))
		o->setDefaultTextureRuby(wrapObject(bmp,BitmapType));
	
	return o->getDefaultTextureRuby();
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererSetDefaultTexture){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	VALUE bmp;
	rb_get_args(argc, argv, "o", &bmp RB_ARG_END);
	
	if (NIL_P(bmp)){
		GFX_GUARD_EXC(o->setDefaultTexture(nullptr););
	}
	else{
		Bitmap *bitmap = getPrivateDataCheck<Bitmap>(bmp, BitmapType);
		if (!bitmap || bitmap->isDisposed())
			rb_raise(rb_eRuntimeError, "Default texture has been disposed");
		GFX_GUARD_EXC(o->setDefaultTexture(bitmap, bmp););
	}
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererCreateTextures){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	GFX_GUARD_EXC(o->createTextures(););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererRenderTest){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	GFX_GUARD_EXC(o->renderTest(););
		
	return *argv;
}
RB_METHOD_GUARD_END





// Save and load methods
RB_METHOD(RaycastSpritePathMarshalDump){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	return o->toRubyArray();
}

RB_METHOD_GUARD(RaycastSpritePathMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastSpritePath *o = new RaycastSpritePath(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END


void raycastBindingInit(){
	rb_define_global_function("angle_to_radians", RUBY_METHOD_FUNC(angleToRads), -1);
	rb_define_global_function("radians_to_angle", RUBY_METHOD_FUNC(radsToAngle), -1);
	rb_define_global_function("get_missing_texture", RUBY_METHOD_FUNC(raycastGetMissingTexture), -1);
	rb_define_global_function("rotate_vector", RUBY_METHOD_FUNC(vectorRotate), -1);
	
	raycastAudioBindingsInit();
	raycastObjectBindingsInit();
	raycastEntityBindingsInit();
	raycastPlayerBindingsInit();
	raycastHitBindingsInit();
	raycastLevelDataBindingsInit();
	
	
	
	// Raycast Methods
	rb_define_global_function("raycast", RUBY_METHOD_FUNC(raycastGlobalRaycast), -1);
	rb_define_global_function("raycast_rad", RUBY_METHOD_FUNC(raycastGlobalRaycastRadians), -1);
	
	// Register the RaycastSpritePath class and methods
	VALUE raySptKlass = rb_define_class("RaycastSpritePath", rb_cObject);
	rb_define_alloc_func(raySptKlass, raycastSpritePathAllocate);
	
	VALUE raySptDurKlass = rb_define_class("RaycastSpritePathDurations", rb_cObject);
	rb_define_alloc_func(raySptDurKlass, raycastSpritePathDurationsAllocate);
	_rb_define_method(raySptDurKlass,"[]",RaycastSpritePathDurationsGet);
	_rb_define_method(raySptDurKlass,"[]=",RaycastSpritePathDurationsSet);
	
	_rb_define_method(raySptKlass,"initialize",RaycastSpritePathInitialize);
	_rb_define_method(raySptKlass,"path",RaycastSpritePathGetPath);
	_rb_define_method(raySptKlass,"path=",RaycastSpritePathSetPath);
	_rb_define_method(raySptKlass,"frame_count",RaycastSpritePathGetFrames);
	_rb_define_method(raySptKlass,"frame_count=",RaycastSpritePathSetFrames);
	_rb_define_method(raySptKlass,"directions",RaycastSpritePathGetDirections);
	_rb_define_method(raySptKlass,"directions=",RaycastSpritePathSetDirections);
	_rb_define_method(raySptKlass,"durations",RaycastSpritePathGetDurations);
	
	// Register the RaycastRenderer class and methods
	VALUE rayRenderKlass = rb_define_class("RaycastRenderer", rb_cObject);
	rb_define_alloc_func(rayRenderKlass, raycastRendererAllocate);
	
	disposableBindingInit<RaycastRenderer>(rayRenderKlass);
	
	// Register the RaycastTextureCacheVector class and methods
	VALUE rayTextCacheVecKlass = rb_define_class("RaycastTextureCacheVector", rb_cObject);
	rb_define_alloc_func(rayTextCacheVecKlass, raycastTextureCacheVectorAllocate);
	
	_rb_define_method(rayTextCacheVecKlass,"[]",RaycastTextureCacheVectorGet);
	_rb_define_method(rayTextCacheVecKlass,"[]=",RaycastTextureCacheVectorSet);
	_rb_define_method(rayTextCacheVecKlass,"insert",RaycastTextureCacheVectorInsert);
	_rb_define_method(rayTextCacheVecKlass,"push",RaycastTextureCacheVectorAppend);
	_rb_define_method(rayTextCacheVecKlass,"append",RaycastTextureCacheVectorAppend);
	_rb_define_method(rayTextCacheVecKlass,"add",RaycastTextureCacheVectorAdd);
	_rb_define_method(rayTextCacheVecKlass,"remove",RaycastTextureCacheVectorRemove);
	_rb_define_method(rayTextCacheVecKlass,"clear",RaycastTextureCacheVectorClear);
	_rb_define_method(rayTextCacheVecKlass,"size",RaycastTextureCacheVectorSize);
	_rb_define_method(rayTextCacheVecKlass,"cache_version",RaycastTextureCacheVectorCreateVersion);
	
	_rb_define_method(rayRenderKlass,"initialize",raycastRendererInitialize);
	_rb_define_method(rayRenderKlass,"width",raycastRendererWidth);
	_rb_define_method(rayRenderKlass,"height",raycastRendererHeight);
	_rb_define_method(rayRenderKlass,"buffer",raycastRendererGetBuffer);
	_rb_define_method(rayRenderKlass,"player",raycastRendererGetPlayer);
	_rb_define_method(rayRenderKlass,"player=",raycastRendererSetPlayer);
	_rb_define_method(rayRenderKlass,"level",raycastRendererGetLevel);
	_rb_define_method(rayRenderKlass,"level=",raycastRendererSetLevel);
	_rb_define_method(rayRenderKlass,"cache_texture_versions",RaycastRendererCreateTextures);
	_rb_define_method(rayRenderKlass,"flipped_horizontally?",raycastRendererGetHorizFlipped);
	_rb_define_method(rayRenderKlass,"flipped_horizontally=",raycastRendererGetHorizFlipped);
	_rb_define_method(rayRenderKlass,"flipped_vertically?",raycastRendererGetVertFlipped);
	_rb_define_method(rayRenderKlass,"flipped_vertically=",raycastRendererGetVertFlipped);
	_rb_define_method(rayRenderKlass,"inverted?",raycastRendererGetInverted);
	_rb_define_method(rayRenderKlass,"inverted=",raycastRendererSetInverted);
	_rb_define_method(rayRenderKlass,"red_channel?",raycastRendererGetRedChannel);
	_rb_define_method(rayRenderKlass,"red_channel=",raycastRendererSetRedChannel);
	_rb_define_method(rayRenderKlass,"green_channel?",raycastRendererGetGreenChannel);
	_rb_define_method(rayRenderKlass,"green_channel=",raycastRendererSetGreenChannel);
	_rb_define_method(rayRenderKlass,"blue_channel?",raycastRendererGetBlueChannel);
	_rb_define_method(rayRenderKlass,"blue_channel=",raycastRendererSetBlueChannel);
	_rb_define_method(rayRenderKlass,"render_test",raycastRendererRenderTest);
	
	_rb_define_method(rayRenderKlass,"textures",RaycastRendererGetTextures);
	_rb_define_method(rayRenderKlass,"sprites",RaycastRendererGetSprites);
	_rb_define_method(rayRenderKlass,"default_texture",RaycastRendererGetDefaultTexture);
	_rb_define_method(rayRenderKlass,"default_texture=",RaycastRendererSetDefaultTexture);
	
	
	// Save and load methods
	_rb_define_method(raySptKlass,"marshal_dump",RaycastSpritePathMarshalDump);
	_rb_define_method(raySptKlass,"marshal_load",RaycastSpritePathMarshalLoad);
	
}