#include "raycast-binding-types.h"

VALUE rb_cRaycastHit = Qnil;

VALUE wrapRaycast(RaycastHit* hit){
	if (!hit)
		return Qnil;
	if (!NIL_P(hit->rubySelf))
		return hit->rubySelf;
	hit->rubySelf = TypedData_Wrap_Struct(rb_cRaycastHit, &RaycastHitType, hit);
	return hit->rubySelf;
}

// Add RaycastHit class
static void raycastHitMark(void *ptr){
	RaycastHit *hit = static_cast<RaycastHit*>(ptr);
	if (hit && hit->isObjectHit() && !NIL_P(hit->objRuby))
		rb_gc_mark(hit->objRuby);
}

static void raycastHitFree(void *ptr){
	delete static_cast<RaycastHit*>(ptr);
}

const rb_data_type_t RaycastHitType = {
	"RaycastHit",
	{
		raycastHitMark,
		raycastHitFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastHitAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastHitType, nullptr);
}

RB_METHOD_GUARD(RaycastHitInitialize){
	RaycastHit *hit = 0;
	
	double x, y, dirX, dirY, d;

	if (argc == 6){
		VALUE rayObj;
		rb_get_args(argc, argv, "fffffo", &x, &y, &dirX, &dirY, &rayObj RB_ARG_END);
		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(rayObj, RaycastObjectType);
		if (NIL_P(obj->rubySelf))
			obj->rubySelf = rayObj;
		hit->setObjectHit(obj);
	} else if (argc == 7){
		int flags = 0;
		VALUE rayObj;
		rb_get_args(argc, argv, "fffffoi", &x, &y, &dirX, &dirY, &rayObj, &flags RB_ARG_END);
		hit = new RaycastHit(x,y,dirX,dirY,d);
		if (rb_typeddata_is_kind_of(rayObj, &RaycastObjectType)){
			RaycastObject *obj = getPrivateData<RaycastObject>(rayObj);
			if (NIL_P(obj->rubySelf))
				obj->rubySelf = rayObj;
			hit->setObjectHit(obj);
			hit->ctrlFlags = flags;
		} else if (FIXNUM_P(rayObj) || RB_TYPE_P(rayObj, T_BIGNUM)){
			hit->setWallHit(NUM2INT(rayObj),flags);
		} else {
			throw Exception(Exception::TypeError, "Argument 6 is %s, expected either Integer or RaycastObject", rb_obj_classname(rayObj));
		}
	} else {
		int mapX,mapY;
		int side = 0;
		int count = 1;
		unsigned int flags = 0;
		rb_get_args(argc, argv, "fffffii|iii", &x, &y, &dirX, &dirY, &mapX, &mapY, &side, &flags, &count RB_ARG_END);
		hit = new RaycastHit(x,y,dirX,dirY,d);
		hit->setWallHit(mapX,mapY,side);
		hit->hitCount = count;
		hit->ctrlFlags = flags;
	}
	
	RTYPEDDATA_DATA(self) = hit;
	hit->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD(RaycastHitStartX){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->startX);
}

RB_METHOD(RaycastHitStartY){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->startY);
}

RB_METHOD(RaycastHitDirX){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->dirX);
}

RB_METHOD(RaycastHitDirY){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->dirY);
}

RB_METHOD(RaycastHitDirRad){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->getDirRad());
}

RB_METHOD(RaycastHitDirAngle){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->getDirAngle());
}

RB_METHOD(RaycastHitDistance){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->distance);
}

RB_METHOD(RaycastHitMapX){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_fix_new(o->mapX);
}

RB_METHOD(RaycastHitMapY){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_fix_new(o->mapY);
}

RB_METHOD(RaycastHitSide){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	if (!o->isWallHit())
		return Qnil;
	return rb_fix_new(o->side);
}

RB_METHOD(RaycastHitHitCount){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_fix_new(o->hitCount);
}

RB_METHOD(RaycastHitIsWallHit){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_bool_new(o->isWallHit());
}

RB_METHOD(RaycastHitIsObjectHit){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_bool_new(o->isObjectHit());
}

RB_METHOD(RaycastHitGetObject){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	if (o->isObjectHit())
		return wrapRaycast(o->obj);
	return Qnil;
}

RB_METHOD(RaycastHitGetFlags){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_fix_new(o->ctrlFlags);
}

RB_METHOD(RaycastHitIsCollision){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_bool_new(o->isCollision());
}

RB_METHOD(RaycastHitIsFirstHit){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_bool_new(o->isFirstHit());
}

RB_METHOD(RaycastHitIsLastHit){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_bool_new(o->isLastHit());
}

RB_METHOD_GUARD(RaycastHitEquals){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	
	VALUE obj;
		
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	
	RaycastHit* value = 0;
	
	if (NIL_P(obj))
		value = nullptr;
	else if (rb_typeddata_is_kind_of(obj, &RaycastHitType))
		value = getPrivateData<RaycastHit>(obj);
	else
		return Qfalse;
	
	if (o == value)
		return Qtrue;
	else if (!o || !value)
		return Qfalse;
	return rb_bool_new(*o == *value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastHitCompare){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	
	VALUE obj;
		
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	
	RaycastHit* value = 0;
	
	if (NIL_P(obj))
		value = nullptr;
	else if (rb_typeddata_is_kind_of(obj, &RaycastHitType))
		value = getPrivateData<RaycastHit>(obj);
	else
		return Qfalse;
	
	if (o == value)
		return 0;
	else if (!o || !value)
		return Qnil;
	return rb_fix_new(o->compareTo(*value));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastHitToString){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);

	if (o->isWallHit()){
		return rb_sprintf("#<%s:%p start_x=%.6g, start_y=%.6g, dir=(%.6g, %.6g, rad=%.6g), distance=%.6g, map=(%.6g, %.6g), side=%d, flags=0x%08X, hit_count=%d>",
			rb_obj_classname(self), reinterpret_cast<void*>(self),
			o->startX, o->startY, o->dirX, o->dirY, o->getDirRad(), o->distance, o->mapX, o->mapY,
			o->side,o->ctrlFlags,o->hitCount);
	} else {
		if (NIL_P(o->objRuby))
			o->objRuby = wrapRaycast(o->obj);
		return rb_sprintf("#<%s:%p start_x=%.6g, start_y=%.6g, dir=(%.6g, %.6g, rad=%.6g), distance=%.6g, map=(%.6g, %.6g), obj=%s, flags=0x%08X, hit_count=%d>",
			rb_obj_classname(self), reinterpret_cast<void*>(self),
			o->startX, o->startY, o->dirX, o->dirY, o->getDirRad(), o->distance, o->mapX, o->mapY,
			rubyToString(o->objRuby).c_str(),o->ctrlFlags,o->hitCount);
	}
}
RB_METHOD_GUARD_END

void raycastHitBindingsInit(){
    // Register the RaycastHit class and methods
	rb_cRaycastHit = rb_define_class("RaycastHit", rb_cObject);
	rb_define_alloc_func(rb_cRaycastHit, raycastHitAllocate);
	
	_rb_define_method(rb_cRaycastHit,"initialize",RaycastHitInitialize);
	_rb_define_method(rb_cRaycastHit,"start_x",RaycastHitStartX);
	_rb_define_method(rb_cRaycastHit,"start_y",RaycastHitStartY);
	_rb_define_method(rb_cRaycastHit,"dir_x",RaycastHitDirX);
	_rb_define_method(rb_cRaycastHit,"dir_y",RaycastHitDirY);
	_rb_define_method(rb_cRaycastHit,"dir_rad",RaycastHitDirRad);
	_rb_define_method(rb_cRaycastHit,"dir_angle",RaycastHitDirAngle);
	_rb_define_method(rb_cRaycastHit,"map_x",RaycastHitMapX);
	_rb_define_method(rb_cRaycastHit,"map_y",RaycastHitMapY);
	_rb_define_method(rb_cRaycastHit,"side",RaycastHitSide);
	_rb_define_method(rb_cRaycastHit,"wall?",RaycastHitIsWallHit);
	_rb_define_method(rb_cRaycastHit,"object?",RaycastHitIsObjectHit);
	_rb_define_method(rb_cRaycastHit,"object",RaycastHitGetObject);
	_rb_define_method(rb_cRaycastHit,"distance",RaycastHitDistance);
	_rb_define_method(rb_cRaycastHit,"hit_count",RaycastHitHitCount);
	_rb_define_method(rb_cRaycastHit,"flags",RaycastHitGetFlags);
	_rb_define_method(rb_cRaycastHit,"collision?",RaycastHitIsCollision);
	_rb_define_method(rb_cRaycastHit,"first_hit?",RaycastHitIsFirstHit);
	_rb_define_method(rb_cRaycastHit,"last_hit?",RaycastHitIsLastHit);
	_rb_define_method(rb_cRaycastHit,"==",RaycastHitEquals);
	_rb_define_method(rb_cRaycastHit,"<=>",RaycastHitCompare);
	_rb_define_method(rb_cRaycastHit,"to_s",RaycastHitToString);
	_rb_define_method(rb_cRaycastHit,"inspect",RaycastHitToString);
}