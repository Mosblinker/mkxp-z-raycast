#include "raycast-binding-types.h"

VALUE rb_cRaycastRenderer = Qnil;

VALUE wrapRaycast(RaycastCachedTexture* texture){
    if (texture){
        if (NIL_P(texture->rubySelf)){
            if (texture->isBitmap())
                texture->rubySelf = wrapObject(texture->bitmap,BitmapType);
            else if (texture->isColor())
				return wrapObject(new Color(texture->color), ColorType);
                // texture->rubySelf = wrapObject(&texture->color, ColorType);
        }
        return texture->rubySelf;
    }
	return Qnil;
}

RaycastCachedTexture* getAnyTextureFromRuby(VALUE texture, int argIndex, bool canBeColor, bool canBeStr, bool canBeNil, const char* additionalTypes){
	if (rb_typeddata_is_kind_of(texture, &BitmapType)){
		Bitmap *bmp = getPrivateData<Bitmap>(texture);
		if (!bmp || bmp->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument %d invalid, bitmap has been disposed", argIndex);
		return new RaycastCachedTexture(bmp, texture);
    } else if (canBeColor && rb_typeddata_is_kind_of(texture, &ColorType)){
		Color *color = getPrivateData<Color>(texture);
		return new RaycastCachedTexture(*color, texture);
	} else if (canBeStr && RB_TYPE_P(texture, T_STRING)){
		std::string path = std::string(RSTRING_PTR(texture), RSTRING_LEN(texture));
		try{
			Bitmap* bmp = new Bitmap(path.c_str());
			return new RaycastCachedTexture(bmp);
		} catch (const Exception &exc){
			if (canBeNil){
				rb_warn("Raycast: failed to load image file '%s' - %s", path.c_str(), exc.msg.c_str());
				return nullptr;
			} else {
				rb_raise(rb_eRuntimeError, "Raycast: failed to load image file '%s' - %s", path.c_str(), exc.msg.c_str());
			}
		}
	} else if (canBeNil && NIL_P(texture))
		return nullptr;
	else{
		if (canBeColor && canBeStr && canBeNil)
			rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap, Color, String, or nil", argIndex, rb_obj_classname(texture),additionalTypes);
		else if (canBeColor && canBeStr)
			rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap, Color, or String", argIndex, rb_obj_classname(texture),additionalTypes);
		else if (canBeColor && canBeNil)
			rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap, Color, or nil", argIndex, rb_obj_classname(texture),additionalTypes);
		else if (canBeColor)
			rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap or Color", argIndex, rb_obj_classname(texture),additionalTypes);
		else if (canBeStr && canBeNil)
			rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap, String, or nil", argIndex, rb_obj_classname(texture),additionalTypes);
		else if (canBeStr)
			rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap or String", argIndex, rb_obj_classname(texture),additionalTypes);
		else if (canBeNil)
			rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap or nil", argIndex, rb_obj_classname(texture),additionalTypes);
		else
			rb_raise(rb_eTypeError, "Argument %d is %s, expected %sBitmap", argIndex, rb_obj_classname(texture),additionalTypes);
	}
}

RaycastCachedTexture* getBitmapTextureFromRuby(VALUE texture, int argIndex, bool canBeStr, bool canBeNil, const char* additionalTypes){
	return getAnyTextureFromRuby(texture, argIndex, false, canBeStr, canBeNil, additionalTypes);
}

RaycastCachedTexture* getTextureFromRuby(VALUE texture, int argIndex, bool canBeStr, bool canBeNil, const char* additionalTypes){
	return getAnyTextureFromRuby(texture, argIndex, true, canBeStr, canBeNil, additionalTypes);
}

// Add RaycastRenderer class
static void raycastRendererMark(void *ptr){
	RaycastRenderer *r = static_cast<RaycastRenderer*>(ptr);
	if (r){
		if (r->getBuffer() && !NIL_P(r->getBufferRuby()))
			rb_gc_mark(r->getBufferRuby());
		for (int i = 0; i < r->getTextures().size(); i++){
			RaycastCachedTexture* texture = r->getTextures().get(i);
			if (texture && !NIL_P(texture->rubySelf))
				rb_gc_mark(texture->rubySelf);
		}
		for (auto it = r->getSprites().begin(); it != r->getSprites().end(); ++it){
			if (it->second && !NIL_P(it->second->rubySelf))
				rb_gc_mark(it->second->rubySelf);
		}
		if (!NIL_P(r->getTextures().rubyProxy))
			rb_gc_mark(r->getTextures().rubyProxy);
		if (!NIL_P(r->getSprites().rubyProxy))
			rb_gc_mark(r->getSprites().rubyProxy);
		if (r->getDefaultTexture() && !NIL_P(r->getDefaultTextureRuby()))
			rb_gc_mark(r->getDefaultTextureRuby());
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
	
	VALUE lvl;
	int w, h;
	rb_get_args(argc, argv, "iio", &w, &h, &lvl RB_ARG_END);
	
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
	
	GFX_GUARD_EXC(o = new RaycastRenderer(w,h,level););
	o->setBufferRuby(wrapObject(o->getBuffer(), BitmapType));
	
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

RB_METHOD_GUARD(raycastRendererGetLevel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	RaycastLevelData *level = 0;
	GFX_GUARD_EXC(level = o->getLevel(););
	
	return wrapRaycast(level);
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

RB_METHOD_GUARD(RaycastRendererGetTextures){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	if (NIL_P(o->getTextures().rubyProxy)){
		RaycastTextureCacheProxy *proxy = new RaycastTextureCacheProxy();
		proxy->r = o;
		proxy->renderRuby = o->rubySelf;
		o->getTextures().rubyProxy = TypedData_Wrap_Struct(rb_cRaycastTextureCache, &RaycastTextureCacheType, proxy);
	}
	
	return o->getTextures().rubyProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererGetSprites){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	if (NIL_P(o->getSprites().rubyProxy)){
		RaycastSpriteCacheProxy *proxy = new RaycastSpriteCacheProxy();
		proxy->r = o;
		proxy->renderRuby = o->rubySelf;
		o->getSprites().rubyProxy = TypedData_Wrap_Struct(rb_cRaycastSpriteCache, &RaycastSpriteCacheType, proxy);
	}
	
	return o->getSprites().rubyProxy;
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

void raycastRendererBindingInit(){
    // Register the RaycastRenderer class and methods
	VALUE rb_cRaycastRenderer = rb_define_class("RaycastRenderer", rb_cObject);
	rb_define_alloc_func(rb_cRaycastRenderer, raycastRendererAllocate);
	
	disposableBindingInit<RaycastRenderer>(rb_cRaycastRenderer);
	
	_rb_define_method(rb_cRaycastRenderer,"initialize",raycastRendererInitialize);
	_rb_define_method(rb_cRaycastRenderer,"width",raycastRendererWidth);
	_rb_define_method(rb_cRaycastRenderer,"height",raycastRendererHeight);
	_rb_define_method(rb_cRaycastRenderer,"buffer",raycastRendererGetBuffer);
	_rb_define_method(rb_cRaycastRenderer,"level",raycastRendererGetLevel);
	_rb_define_method(rb_cRaycastRenderer,"level=",raycastRendererSetLevel);
    _rb_define_method(rb_cRaycastRenderer,"cache_textures",RaycastRendererCreateTextures);
    _rb_define_method(rb_cRaycastRenderer,"cache",RaycastRendererCreateTextures);
	_rb_define_method(rb_cRaycastRenderer,"flipped_horizontally?",raycastRendererGetHorizFlipped);
	_rb_define_method(rb_cRaycastRenderer,"flipped_horizontally=",raycastRendererGetHorizFlipped);
	_rb_define_method(rb_cRaycastRenderer,"flipped_vertically?",raycastRendererGetVertFlipped);
	_rb_define_method(rb_cRaycastRenderer,"flipped_vertically=",raycastRendererGetVertFlipped);
	_rb_define_method(rb_cRaycastRenderer,"inverted?",raycastRendererGetInverted);
	_rb_define_method(rb_cRaycastRenderer,"inverted=",raycastRendererSetInverted);
	_rb_define_method(rb_cRaycastRenderer,"red_channel?",raycastRendererGetRedChannel);
	_rb_define_method(rb_cRaycastRenderer,"red_channel=",raycastRendererSetRedChannel);
	_rb_define_method(rb_cRaycastRenderer,"green_channel?",raycastRendererGetGreenChannel);
	_rb_define_method(rb_cRaycastRenderer,"green_channel=",raycastRendererSetGreenChannel);
	_rb_define_method(rb_cRaycastRenderer,"blue_channel?",raycastRendererGetBlueChannel);
	_rb_define_method(rb_cRaycastRenderer,"blue_channel=",raycastRendererSetBlueChannel);
	_rb_define_method(rb_cRaycastRenderer,"render_test",raycastRendererRenderTest);
	
	_rb_define_method(rb_cRaycastRenderer,"textures",RaycastRendererGetTextures);
	_rb_define_method(rb_cRaycastRenderer,"sprites",RaycastRendererGetSprites);
	_rb_define_method(rb_cRaycastRenderer,"default_texture",RaycastRendererGetDefaultTexture);
	_rb_define_method(rb_cRaycastRenderer,"default_texture=",RaycastRendererSetDefaultTexture);
}