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
	
	if (argc == 6){
		double x, y, dirX, dirY, d;
		VALUE rayObj;
		rb_get_args(argc, argv, "fffffo", &x, &y, &dirX, &dirY, &rayObj RB_ARG_END);
		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(rayObj, RaycastObjectType);
		obj->rubySelf = rayObj;
		hit = new RaycastHit(x,y,dirX,dirY,d);
		hit->setObjectHit(obj);
	} else {
		double x, y, dirX, dirY, d;
		int mapX,mapY;
		int side = 0;
		int count = 1;
		rb_get_args(argc, argv, "fffffii|ii", &x, &y, &dirX, &dirY, &mapX, &mapY, &side, &count RB_ARG_END);
		hit = new RaycastHit(x,y,dirX,dirY,d);
		hit->setWallHit(mapX,mapY,side);
		hit->hitCount = count;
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
}