#include "raycast-binding-types.h"

VALUE rb_cRaycastEntity = Qnil;


RaycastEntity::RaycastEntity(VALUE arr) : RaycastEntity(){
	initFromArrayEntity(arr,"RaycastEntity",2);
}

void RaycastEntity::initFromArrayEntity(VALUE arr, const char* type, int minLength){
	initFromArray(arr,type,minLength);
	
	VALUE data = rb_ary_entry(arr, 1);
	Check_Type(data, T_ARRAY);
	
	if (RARRAY_LEN(data) < 4)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	
	this -> moveSpeed = NUM2DBL(rb_ary_entry(data, 0));
	this -> turnSpeed = NUM2DBL(rb_ary_entry(data, 1));
	VALUE sprint = rb_ary_entry(data, 2);
	if (!NIL_P(sprint))
		this -> sprintSpeed = NUM2DBL(sprint);
	else
		clearSprintSpeed();
	this -> reach = NUM2DBL(rb_ary_entry(data, 3));
}

VALUE RaycastEntity::entityToArray(VALUE arr) const{
	arr = objToArray(arr);
	
	VALUE data = rb_ary_new();
	rb_ary_push(data, rb_float_new(moveSpeed));
	rb_ary_push(data, rb_float_new(turnSpeed));
	if (isSprintSpeedSet())
		rb_ary_push(data, rb_float_new(sprintSpeed));
	else
		rb_ary_push(data, Qnil);
	rb_ary_push(data, rb_float_new(reach));
	
	rb_ary_push(arr, data);
	return arr;
}

// Add RaycastEntity
static void raycastEntityFree(void *ptr){
	delete static_cast<RaycastEntity*>(ptr);
}

const rb_data_type_t RaycastEntityType = {
	"RaycastEntity",
	{
		raycastObjectMark,
		raycastEntityFree,
		nullptr
	},
	&RaycastObjectType,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastEntity methods
static VALUE raycastEntityAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastEntityType, nullptr);
}

RB_METHOD_GUARD(RaycastEntityInitialize){
	RaycastEntity *e = 0;
	
	VALUE texHash = Qnil;
	VALUE audioHash = Qnil;
	if (argc == 0){
		e = new RaycastEntity();
	} else if (argc == 1){
		VALUE rayObj;
		RaycastEntity *obj;
		
		rb_get_args(argc, argv, "o", &rayObj RB_ARG_END);
		
		obj = getPrivateDataCheck<RaycastEntity>(rayObj, RaycastEntityType);
		e = new RaycastEntity(*obj);
	} else if (argc == 11){
		double x, y, dir, r, move, turn, reach, sprint;
		VALUE texture;
		
		rb_get_args(argc, argv, "ffffoffffoo", &x, &y, &dir, &r, &texture, &move, &turn, &reach, &sprint, &texHash, &audioHash RB_ARG_END);
		
		std::string* tex = nullptr;
		if (!NIL_P(texture)){
			Check_Type(texture, T_STRING);
			tex = new std::string(RSTRING_PTR(texture), RSTRING_LEN(texture));
		}

		e = new RaycastEntity(x,y,dir,r,tex,move,turn,reach,sprint);
		raycastObjectSetTexturesFromHash(e, 10, texHash);
		raycastObjectSetAudioFromHash(e, 11, audioHash);
	} else {
		double x, y;
		double dir = 0.0;
		double r = 0.25;
		double move = 5.0;
		double turn = 3.0;
		double reach = 1.0;
		VALUE texture = Qnil;
		rb_get_args(argc, argv, "ff|ffofffoo", &x, &y, &dir, &r, &texture, &move, &turn, &reach, &texHash, &audioHash RB_ARG_END);
		
		std::string* tex = nullptr;
		if (!NIL_P(texture)){
			Check_Type(texture, T_STRING);
			tex = new std::string(RSTRING_PTR(texture), RSTRING_LEN(texture));
		}
		
		if (RB_FLOAT_TYPE_P(texHash) || FIXNUM_P(texHash) || RB_TYPE_P(texHash, T_BIGNUM)){
			e = new RaycastEntity(x,y,dir,r,tex,move,turn,reach,NUM2DBL(texHash));
			raycastObjectSetTexturesFromHash(e, 10, audioHash);
		} else {
			e = new RaycastEntity(x,y,dir,r,tex,move,turn,reach);
			raycastObjectSetTexturesFromHash(e, 9, texHash, true, "Double, ");
			raycastObjectSetAudioFromHash(e, 10, audioHash);
		}
	}
	
	RTYPEDDATA_DATA(self) = e;
	e->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastEntity, double, MoveSpeed, float, rb_float_new);
DEF_PROP(RaycastEntity, double, TurnSpeed, float, rb_float_new);
DEF_PROP(RaycastEntity, double, Reach, float, rb_float_new);

RB_METHOD(RaycastEntityIsSprintSpeedSet){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	return rb_bool_new(o->isSprintSpeedSet());
}

RB_METHOD(RaycastEntityGetSprintSpeed){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	return rb_float_new(o->getSprintSpeed());
}

RB_METHOD_GUARD(RaycastEntitySetSprintSpeed){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE speed;
	
	rb_get_args(argc, argv, "o", &speed RB_ARG_END);
	
	if (NIL_P(speed))
		o->clearSprintSpeed();
	else
		o->setSprintSpeed(NUM2DBL(speed));
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastEntityTurn){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	double r, delta;
	double analog = 1.0;
	
	rb_get_args(argc, argv, "ff|f", &r, &delta, &analog RB_ARG_END);
	
	o->turn(r,delta,analog);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastEntityTurnToward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	double x,y, delta;
	double analog = 1.0;
	
	rb_get_args(argc, argv, "fff|f", &x, &y, &delta, &analog RB_ARG_END);
	
	o->turnToward(x,y,delta,analog);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastEntityTurnTowardObj){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE objRuby;
	double delta;
	double analog = 1.0;
	
	rb_get_args(argc, argv, "of|f", &objRuby, &delta, &analog RB_ARG_END);
	RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);
	
	o->turnToward(*obj,delta,analog);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastEntityTurnTowardPlayer){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double delta;
	double analog = 1.0;
	
	rb_get_args(argc, argv, "of|f", &levelObj, &delta, &analog RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
	
	o->turnTowardPlayer(*level,delta,analog);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycastReach){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double dirX, dirY;
	rb_get_args(argc, argv, "off", &levelObj, &dirX, &dirY RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
	RaycastHit* hit = o->raycastReach(*level,dirX,dirY);
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycastReachRadians){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double dir;
	rb_get_args(argc, argv, "of", &levelObj, &dir RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
	RaycastHit* hit = o->raycastReach(*level,cos(dir),sin(dir));
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycastReachForward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	rb_get_args(argc, argv, "o", &levelObj RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
	RaycastHit* hit = o->raycastReachForward(*level);
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMove){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double dir, delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	if (argc == 6){
		unsigned int flags;
		rb_get_args(argc, argv, "offfoi", &levelObj, &dir, &delta, &analog, &speed, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		double s = o->getMoveSpeed();
		if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			s = NUM2DBL(speed);
		else if (!NIL_P(speed))
			throw Exception(Exception::TypeError, "Argument 5 is %s, expected either Float or nil", rb_obj_classname(speed));
		hit = o->move(*level,dir,delta,analog,s,flags);
	} else {
		rb_get_args(argc, argv, "off|fo", &levelObj, &dir, &delta, &analog, &speed RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		if (NIL_P(speed))
			hit = o->move(*level,dir,delta,analog);
		else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			hit = o->move(*level,dir,delta,analog,NUM2DBL(speed));
		else
			throw Exception(Exception::TypeError, "Argument 5 is %s, expected either Float or nil", rb_obj_classname(speed));
	}
	
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMoveForward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	if (argc == 5){
		unsigned int flags;
		rb_get_args(argc, argv, "offoi", &levelObj, &delta, &analog, &speed, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		double s = o->getMoveSpeed();
		if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			s = NUM2DBL(speed);
		else if (!NIL_P(speed))
			throw Exception(Exception::TypeError, "Argument 4 is %s, expected either Float or nil", rb_obj_classname(speed));
		hit = o->moveForward(*level,delta,analog,s,flags);
	} else {
		rb_get_args(argc, argv, "of|fo", &levelObj, &delta, &analog, &speed RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		if (NIL_P(speed))
			hit = o->moveForward(*level,delta,analog);
		else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			hit = o->moveForward(*level,delta,analog,NUM2DBL(speed));
		else
			throw Exception(Exception::TypeError, "Argument 4 is %s, expected either Float or nil", rb_obj_classname(speed));
	}
	
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMoveCardinal){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	int dirX, dirY;
	double delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	if (argc == 7){
		unsigned int flags;
		rb_get_args(argc, argv, "oiiffoi", &levelObj, &dirX, &dirY, &delta, &analog, &speed, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		double s = o->getMoveSpeed();
		if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			s = NUM2DBL(speed);
		else if (!NIL_P(speed))
			throw Exception(Exception::TypeError, "Argument 6 is %s, expected either Float or nil", rb_obj_classname(speed));
		hit = o->moveCardinal(*level,dirX,dirY,delta,analog,s,flags);
	} else {
		rb_get_args(argc, argv, "oiif|fo", &levelObj, &dirX, &dirY, &delta, &analog, &speed RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		if (NIL_P(speed))
			hit = o->moveCardinal(*level,dirX,dirY,delta,analog);
		else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			hit = o->moveCardinal(*level,dirX,dirY,delta,analog,NUM2DBL(speed));
		else
			throw Exception(Exception::TypeError, "Argument 6 is %s, expected either Float or nil", rb_obj_classname(speed));
	}
	
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMoveToward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double x, y;
	double delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	if (argc == 7){
		unsigned int flags;
		rb_get_args(argc, argv, "offffoi", &levelObj, &x, &y, &delta, &analog, &speed, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		double s = o->getMoveSpeed();
		if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			s = NUM2DBL(speed);
		else if (!NIL_P(speed))
			throw Exception(Exception::TypeError, "Argument 6 is %s, expected either Float or nil", rb_obj_classname(speed));
		hit = o->moveToward(*level,x,y,delta,analog,s,flags);
	} else {
		rb_get_args(argc, argv, "offf|fo", &levelObj, &x, &y, &delta, &analog, &speed RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		if (NIL_P(speed))
			hit = o->moveToward(*level,x,y,delta,analog);
		else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			hit = o->moveToward(*level,x,y,delta,analog,NUM2DBL(speed));
		else
			throw Exception(Exception::TypeError, "Argument 6 is %s, expected either Float or nil", rb_obj_classname(speed));
	}

	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMoveTowardObj){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	VALUE objRuby;
	double delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	if (argc == 7){
		unsigned int flags;
		rb_get_args(argc, argv, "ooffoi", &levelObj, &objRuby, &delta, &analog, &speed, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);
		double s = o->getMoveSpeed();
		if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			s = NUM2DBL(speed);
		else if (!NIL_P(speed))
			throw Exception(Exception::TypeError, "Argument 5 is %s, expected either Float or nil", rb_obj_classname(speed));
		hit = o->moveToward(*level,*obj,delta,analog,s,flags);
	} else {
		rb_get_args(argc, argv, "oof|fo", &levelObj, &objRuby, &delta, &analog, &speed RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);
		if (NIL_P(speed))
			hit = o->moveToward(*level,*obj,delta,analog);
		else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			hit = o->moveToward(*level,*obj,delta,analog,NUM2DBL(speed));
		else
			throw Exception(Exception::TypeError, "Argument 5 is %s, expected either Float or nil", rb_obj_classname(speed));
	}

	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMoveTowardPlayer){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	if (argc == 7){
		unsigned int flags;
		rb_get_args(argc, argv, "offoi", &levelObj, &delta, &analog, &speed, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		double s = o->getMoveSpeed();
		if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			s = NUM2DBL(speed);
		else if (!NIL_P(speed))
			throw Exception(Exception::TypeError, "Argument 4 is %s, expected either Float or nil", rb_obj_classname(speed));
		hit = o->moveTowardPlayer(*level,delta,analog,s,flags);
	} else {
		rb_get_args(argc, argv, "of|fo", &levelObj, &delta, &analog, &speed RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		if (NIL_P(speed))
			hit = o->moveTowardPlayer(*level,delta,analog);
		else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
			hit = o->moveTowardPlayer(*level,delta,analog,NUM2DBL(speed));
		else
			throw Exception(Exception::TypeError, "Argument 4 is %s, expected either Float or nil", rb_obj_classname(speed));
	}

	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprint){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double dir, delta;
	double analog = 1.0;
	if (argc == 5){
		unsigned int flags;
		rb_get_args(argc, argv, "offfi", &levelObj, &dir, &delta, &flags, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprint(*level,dir,delta,analog,flags);
	} else {
		rb_get_args(argc, argv, "off|f", &levelObj, &dir, &delta, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprint(*level,dir,delta,analog);
	}
	
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprintForward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double delta;
	double analog = 1.0;
	if (argc == 4){
		unsigned int flags;
		rb_get_args(argc, argv, "offi", &levelObj, &delta, &flags, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprintForward(*level,delta,analog,flags);
	} else {
		rb_get_args(argc, argv, "of|f", &levelObj, &delta, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprintForward(*level,delta,analog);
	}
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprintCardinal){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	int dirX, dirY;
	double delta;
	double analog = 1.0;
	if (argc == 6){
		unsigned int flags;
		rb_get_args(argc, argv, "oiiffi", &levelObj, &dirX, &dirY, &delta, &flags, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprintCardinal(*level,dirX,dirY,delta,analog,flags);
	} else {
		rb_get_args(argc, argv, "oiif|f", &levelObj, &dirX, &dirY, &delta, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprintCardinal(*level,dirX,dirY,delta,analog);
	}
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprintToward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double x, y;
	double delta;
	double analog = 1.0;
	if (argc == 6){
		unsigned int flags;
		rb_get_args(argc, argv, "offffi", &levelObj, &x, &y, &delta, &analog, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprintToward(*level,x,y,delta,analog,flags);
	} else {
		rb_get_args(argc, argv, "offf|f", &levelObj, &x, &y, &delta, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprintToward(*level,x,y,delta,analog);
	}

	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprintTowardObj){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	VALUE objRuby;
	int x, y;
	double delta;
	double analog = 1.0;
	if (argc == 6){
		unsigned int flags;
		rb_get_args(argc, argv, "ooffi", &levelObj, &objRuby, &delta, &analog, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);
		hit = o->sprintToward(*level,*obj,delta,analog,flags);
	} else {
		rb_get_args(argc, argv, "oof|f", &levelObj, &objRuby, &delta, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);
		hit = o->sprintToward(*level,*obj,delta,analog);
	}

	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprintTowardPlayer){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	int x, y;
	double delta;
	double analog = 1.0;
	if (argc == 6){
		unsigned int flags;
		rb_get_args(argc, argv, "offi", &levelObj, &delta, &analog, &flags RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprintTowardPlayer(*level,delta,analog,flags);
	} else {
		rb_get_args(argc, argv, "of|f", &levelObj, &delta, &analog RB_ARG_END);
		RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
		hit = o->sprintTowardPlayer(*level,delta,analog);
	}

	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastEntityEquals){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	RaycastEntity *obj;
	if (NIL_P(value))
		obj = nullptr;
	else if (rb_typeddata_is_kind_of(value, &RaycastEntityType))
		obj = getPrivateData<RaycastEntity>(value);
	else
		return Qnil;
	
	return rb_bool_new(areEquivalent(o,obj));
}
RB_METHOD_GUARD_END

// Save and load methods
RB_METHOD_GUARD(RaycastEntityMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastEntity *o = new RaycastEntity(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

void raycastEntityBindingsInit(){
    // Register the RaycastEntity class and methods
	rb_cRaycastEntity = rb_define_class("RaycastEntity", rb_cRaycastObject);
	rb_define_alloc_func(rb_cRaycastEntity, raycastEntityAllocate);

	_rb_define_method(rb_cRaycastEntity,"initialize",RaycastEntityInitialize);
	_rb_define_method(rb_cRaycastEntity,"move_speed",RaycastEntityGetMoveSpeed);
	_rb_define_method(rb_cRaycastEntity,"move_speed=",RaycastEntitySetMoveSpeed);
	_rb_define_method(rb_cRaycastEntity,"turn_speed",RaycastEntityGetTurnSpeed);
	_rb_define_method(rb_cRaycastEntity,"turn_speed=",RaycastEntitySetTurnSpeed);
	_rb_define_method(rb_cRaycastEntity,"reach",RaycastEntityGetReach);
	_rb_define_method(rb_cRaycastEntity,"reach=",RaycastEntitySetReach);
	_rb_define_method(rb_cRaycastEntity,"sprint_speed",RaycastEntityGetSprintSpeed);
	_rb_define_method(rb_cRaycastEntity,"sprint_speed=",RaycastEntitySetSprintSpeed);
	_rb_define_method(rb_cRaycastEntity,"sprint_speed?",RaycastEntityIsSprintSpeedSet);

	_rb_define_method(rb_cRaycastEntity,"raycast_reach",raycastEntityRaycastReach);
	_rb_define_method(rb_cRaycastEntity,"raycast_reach_rad",raycastEntityRaycastReachRadians);
	_rb_define_method(rb_cRaycastEntity,"raycast_reach_forward",raycastEntityRaycastReachForward);

	_rb_define_method(rb_cRaycastEntity,"==",RaycastEntityEquals);
	
	// Entity movement methods
	_rb_define_method(rb_cRaycastEntity,"turn",RaycastEntityTurn);
	_rb_define_method(rb_cRaycastEntity,"turn_toward",RaycastEntityTurnToward);
	_rb_define_method(rb_cRaycastEntity,"turn_toward_object",RaycastEntityTurnTowardObj);
	_rb_define_method(rb_cRaycastEntity,"turn_toward_player",RaycastEntityTurnTowardPlayer);

	_rb_define_method(rb_cRaycastEntity,"move",raycastEntityMove);
	_rb_define_method(rb_cRaycastEntity,"move_forward",raycastEntityMoveForward);
	_rb_define_method(rb_cRaycastEntity,"move_cardinal",raycastEntityMoveCardinal);
	_rb_define_method(rb_cRaycastEntity,"move_toward",raycastEntityMoveToward);
	_rb_define_method(rb_cRaycastEntity,"move_toward_object",raycastEntityMoveTowardObj);
	_rb_define_method(rb_cRaycastEntity,"move_toward_player",raycastEntityMoveTowardPlayer);
	_rb_define_method(rb_cRaycastEntity,"sprint",raycastEntitySprint);
	_rb_define_method(rb_cRaycastEntity,"sprint_forward",raycastEntitySprintForward);
	_rb_define_method(rb_cRaycastEntity,"sprint_cardinal",raycastEntitySprintCardinal);
	_rb_define_method(rb_cRaycastEntity,"sprint_toward",raycastEntitySprintToward);
	_rb_define_method(rb_cRaycastEntity,"sprint_toward_object",raycastEntitySprintTowardObj);
	_rb_define_method(rb_cRaycastEntity,"sprint_toward_player",raycastEntitySprintTowardPlayer);

    // Save and load methods
    _rb_define_method(rb_cRaycastEntity,"marshal_load",RaycastEntityMarshalLoad);
}