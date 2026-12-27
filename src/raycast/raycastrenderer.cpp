#include "raycastrenderer.h"
#include "raycastutils.h"
#include "raycastsprite.h"
#include "raycastleveldata.h"
#include "raycastobject.h"
#include "raycastentity.h"
#include "raycastplayer.h"
#include "raycasttexturecache.h"
#include "bitmap.h"
#include "etc.h"
#include <ruby.h>
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_rect.h>
#include <SDL_surface.h>
#include <cmath>
#include <vector>
#include "exception.h"
#include "debugwriter.h"

// RaycastRenderer::RaycastRenderer(Bitmap *bmp, RaycastLevelData* level, VALUE rubyBuffer){
// 	image = bmp;
// 	imageRuby = rubyBuffer;
// 	buffer = SDL_CreateRGBSurfaceWithFormat(0,image->width(),image->height(),32,SDL_PIXELFORMAT_ABGR8888);
// 	rubySelf = Qnil;
// 	if (!level)
// 		throw Exception(Exception::ArgumentError, "Level data cannot be null");
// 	this -> level = level;
// 	this -> defaultTexture = RaycastCachedTexture(getMissingTexture(64,64), Qnil);
// }

// RaycastRenderer::RaycastRenderer(int width, int height, RaycastLevelData* level) : RaycastRenderer(new Bitmap(width, height), level) {
RaycastRenderer::RaycastRenderer(int width, int height, RaycastLevelData* level) {
	image = new Bitmap(width, height);
	imageRuby = Qnil;
	buffer = SDL_CreateRGBSurfaceWithFormat(0,width,height,32,SDL_PIXELFORMAT_ABGR8888);
	rubySelf = Qnil;
	if (!level)
		throw Exception(Exception::ArgumentError, "Level data cannot be null");
	this -> level = level;
	this -> defaultTexture = RaycastCachedTexture(getMissingTexture(64,64), Qnil);
}

RaycastRenderer::~RaycastRenderer(){
	dispose();
}

int RaycastRenderer::width() const{
	return image->width();
}

int RaycastRenderer::height() const{
	return image->height();
}

SDL_Surface* RaycastRenderer::surface() const{
	guardDisposed();
	return buffer;
}

Bitmap* RaycastRenderer::getBuffer() const{
	return image;
}

VALUE RaycastRenderer::getBufferRuby() const{
	return imageRuby;
}

void RaycastRenderer::setBufferRuby(VALUE ruby){
	imageRuby = ruby;
}

RaycastLevelData* RaycastRenderer::getLevel() const{
	return level;
}

void RaycastRenderer::setLevel(RaycastLevelData* level){
	if (!level)
		throw Exception(Exception::ArgumentError, "Level data cannot be null");
	this->level = level;
}

RaycastPointerList<RaycastCachedTexture>& RaycastRenderer::getTextures(){
	return textures;
}

const RaycastPointerList<RaycastCachedTexture>& RaycastRenderer::getTextures() const{
	return textures;
}

RaycastPointerNameMap<RaycastCachedTexture>& RaycastRenderer::getSprites(){
	return sprites;
}

const RaycastPointerNameMap<RaycastCachedTexture>& RaycastRenderer::getSprites() const{
	return sprites;
}

Bitmap* RaycastRenderer::getDefaultTexture() const{
	return defaultTexture.bitmap;
}

void RaycastRenderer::setDefaultTexture(Bitmap* bmp, VALUE ruby){
	if (bmp)
		defaultTexture = RaycastCachedTexture(bmp, ruby);
	else
		defaultTexture = RaycastCachedTexture(Color(255,0,255));
}

VALUE RaycastRenderer::getDefaultTextureRuby() const{
	return defaultTexture.rubySelf;
}

void RaycastRenderer::setDefaultTextureRuby(VALUE ruby){
	defaultTexture.rubySelf = ruby;
}

RaycastCachedTexture& RaycastRenderer::getDefaultCachedTexture(){
	return defaultTexture;
}

const RaycastCachedTexture& RaycastRenderer::getDefaultCachedTexture() const{
	return defaultTexture;
}

int RaycastRenderer::getFlags() const{
	return flags;
}

void RaycastRenderer::setFlags(int flags){
	this -> flags = flags;
}

bool RaycastRenderer::getFlag(int flag) const{
	return (flags & flag) != 0;
}

void RaycastRenderer::setFlag(int flag, bool value){
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
}

double RaycastRenderer::getRedChannel() const{
	return redChannel;
}

void RaycastRenderer::setRedChannel(double value){
	redChannel = value;
}

double RaycastRenderer::getGreenChannel() const{
	return greenChannel;
}

void RaycastRenderer::setGreenChannel(double value){
	greenChannel = value;
}

double RaycastRenderer::getBlueChannel() const{
	return blueChannel;
}

void RaycastRenderer::setBlueChannel(double value){
	blueChannel = value;
}

bool RaycastRenderer::getInverted() const{
	return getFlag(0x00000001);
}

void RaycastRenderer::setInverted(bool value){
	return setFlag(0x00000001, value);
}

bool RaycastRenderer::getHorizFlipped() const{
	return getFlag(0x00000010);
}

void RaycastRenderer::setHorizFlipped(bool value){
	return setFlag(0x00000002, value);
}

bool RaycastRenderer::getVertFlipped() const{
	return getFlag(0x00000004);
}

void RaycastRenderer::setVertFlipped(bool value){
	return setFlag(0x00000004, value);
}

bool RaycastRenderer::isTextureChanged(double h, double s, double l, bool invert) const{
	return h != 0 || s != 100.0 || l != 0.0 || invert;
}

bool RaycastRenderer::isTextureChanged(const ShiftHSL &hsl, bool invert) const{
	return isTextureChanged(hsl.hue,hsl.saturation,hsl.lightness,invert);
}

void RaycastRenderer::createTextures(){
	for (int y = 0; y < level->height(); y++){
		for (int x = 0; x < level->width(); x++){
			int index = level->get(x,y)-1;
			if (index >= 0 && index < textures.size() && 
				isTextureChanged(level->getHSL(x,y),level->getInverted(x,y))){
				RaycastCachedTexture* t = textures.get(index);
				if (t)
					t->getPixels(level->getHSL(x,y),level->getInverted(x,y));
			}
				
		}
	}
	for (size_t i = 0; i < level->getObjects().size(); i++){
		RaycastObject *obj = level->getObjects().get(i);
		bool changed = isTextureChanged(obj->getHSL(),obj->getInverted());

		for (auto it = obj->getTextures().begin(); it != obj->getTextures().end(); ++it){
			RaycastSpritePath* path = it->second;
			RaycastCachedTexture* t = getSprite(path->getPath());
			if (t && changed)
				t->getPixels(obj->getHSL(),obj->getInverted());
		}

		std::string* tex = obj->getTexture();
		if (tex && !obj->getTextures().containsKey(*tex)){
			RaycastCachedTexture* t = getSprite(*tex);
			if (t && changed)
				t->getPixels(obj->getHSL(),obj->getInverted());
		}
	}
}

Uint32 RaycastRenderer::getSDLColor(int r, int g, int b, int a) const{
	r = std::max(std::min(r,255),0);
	g = std::max(std::min(g,255),0);
	b = std::max(std::min(b,255),0);
	a = std::max(std::min(a,255),0);
	return SDL_MapRGBA(buffer->format,Uint8(r),Uint8(g),Uint8(b),Uint8(a));
}

Uint32 RaycastRenderer::getSDLColor(unsigned int rgb, bool hasAlpha) const{
	int a = 255;
	if (hasAlpha)
		a = (rgb >> 24) & 0xFF;
	return getSDLColor((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, a);
}

Uint32 RaycastRenderer::getSDLColor(const Color &color, bool hasAlpha) const{
	int a = 255;
	if (hasAlpha)
		a = int(color.alpha+0.5);
	return getSDLColor(int(color.red+0.5),int(color.green+0.5),int(color.blue+0.5),a);
}

void RaycastRenderer::fillRect(int x, int y, int w, int h, Uint32 color){
	SDL_Rect rect {x,y,w,h};
	if (SDL_FillRect(buffer, &rect, color) != 0){
		const char* errorStr = SDL_GetError();
		if (strlen(errorStr) > 0)
			throw Exception(Exception::SDLError, "Error drawing rectangle (%d, %d), %d x %d - Cause: %s", x, y, w, h, errorStr);
		else
			throw Exception(Exception::SDLError, "Error drawing rectangle (%d, %d), %d x %d", x, y, w, h);
	}
}

void RaycastRenderer::vertLine(int x, int y1, int y2, Uint32 color){
	if (y1 > y2){
		int temp = y1;
		y1 = y2;
		y2 = temp;
	}
	fillRect(x,y1,1,std::min(y2-y1+1,height()),color);
}

void RaycastRenderer::horizLine(int y, int x1, int x2, Uint32 color){
	if (x1 > x2){
		int temp = x1;
		x1 = x2;
		x2 = temp;
	}
	fillRect(x1,y,std::min(x2-x1+1,width()),1,color);
}

Uint32 RaycastRenderer::changeBrightness(Uint32 color, Uint32 shade, bool invert, bool red, bool green, bool blue, Uint32 red1, Uint32 green1, Uint32 blue1) const{
	if (getInverted())
		color = (~color & 0x00FFFFFF) | (color & 0xFF000000);
	if (!red)
		color &= 0xFFFFFF00;
	if (!green)
		color &= 0xFFFF00FF;
	if (!blue)
		color &= 0xFF00FFFF;
	if (shade >= 256){
		if (invert)
			color = (~color & 0x00FFFFFF) | (color & 0xFF000000);
		if (red1 == 0)
			color &= 0xFFFFFF00;
		else if (red1 < 256){
			int value = color & 0x000000FF;
			color &= 0xFFFFFF00;
			color |= ((value * red1) >> 8) & 0x000000FF;
		}
		if (green1 == 0)
			color &= 0xFFFF00FF;
		else if (green1 < 256){
			int value = color & 0x0000FF00;
			color &= 0xFFFF00FF;
			color |= ((value * green1) >> 8) & 0x0000FF00;
		}
		if (blue1 == 0)
			color &= 0xFF00FFFF;
		else if (blue1 < 256){
			int value = color & 0x00FF0000;
			color &= 0xFF00FFFF;
			color |= ((value * blue1) >> 8) & 0x00FF0000;
		}
		return color;
	}
	Uint32 rgb = color & 0xFF000000;
	if (invert)
		color = ~color & 0x00FFFFFF;
	if (red1 == 0)
		color &= 0xFFFFFF00;
	else if (red1 < 256){
		int value = color & 0x000000FF;
		color &= 0xFFFFFF00;
		color |= ((value * red1) >> 8) & 0x000000FF;
	}
	if (green1 == 0)
		color &= 0xFFFF00FF;
	else if (green1 < 256){
		int value = color & 0x0000FF00;
		color &= 0xFFFF00FF;
		color |= ((value * green1) >> 8) & 0x0000FF00;
	}
	if (blue1 == 0)
		color &= 0xFF00FFFF;
	else if (blue1 < 256){
		int value = color & 0x00FF0000;
		color &= 0xFF00FFFF;
		color |= ((value * blue1) >> 8) & 0x00FF0000;
	}
	rgb |= (((color & 0x000000FF) * shade) >> 8) & 0x000000FF;
	rgb |= (((color & 0x0000FF00) * shade) >> 8) & 0x0000FF00;
	rgb |= (((color & 0x00FF0000) * shade) >> 8) & 0x00FF0000;
	return rgb;
}

Uint32 RaycastRenderer::changeBrightness(Uint32 color, double brightness, bool invert, bool red, bool green, bool blue, Uint32 red1, Uint32 green1, Uint32 blue1) const{
	return changeBrightness(color,getShade(brightness),invert,red,green,blue,red1,green1,blue1);
}

Uint32 RaycastRenderer::getShade(double brightness) const{
	return static_cast<Uint32>(brightness * 256.0);
}

Uint32 RaycastRenderer::applyPixel(Uint32 color, Uint32 baseColor, Uint32 opacity, Uint32 shade, bool doXor, bool negate, bool red, bool green, bool blue, Uint32 red1, Uint32 green1, Uint32 blue1){
	Uint32 a = ((((color & 0xFF000000) >> 24) * opacity)>>8) & 0xFF;
	if (a == 0)
		return baseColor;
	Uint32 aTemp = color & 0xFF000000;
	color = changeBrightness(color,shade,false,red,green,blue,red1,green1,blue1);
	if (negate){
		int r = (0xFF - ((baseColor >> 16) & 0xFF)) / 2 + ((color >> 16) & 0xFF) / 2;
		int g = (0xFF - ((baseColor >> 8) & 0xFF)) / 2 + ((color >> 8) & 0xFF) / 2;
		int b = (0xFF - (baseColor & 0xFF)) / 2 + (color & 0xFF) / 2;
		color = ((r & 0xFF) << 16) | ((b & 0xFF) << 8) | (b & 0xFF);
	}
	if (doXor)
		color = baseColor ^ color;
	double a1 = ((baseColor & 0xFF000000) >> 24) * 1.0;
	if (a == 0xFF || a1 == 0)
		return (color & 0x00FFFFFF) | aTemp;
	// Blend the two colors
	a1 /= 255.0;
	double a2 = a / 255.0;
	double w1 = a1 * (1 - a2);
	double ao = a2 + w1;
	if (ao <= 0)
		return 0x00000000;
	double r = (((color >> 16) & 0xFF)*a2 + ((baseColor >> 16) & 0xFF)*w1) / ao;
	double g = (((color >> 8) & 0xFF)*a2 + ((baseColor >> 8) & 0xFF)*w1) / ao;
	double b = ((color & 0xFF)*a2 + (baseColor & 0xFF)*w1) / ao;
	Uint32 rgb = (int((ao * 255) + 0.5) & 0xFF) << 24;
	rgb |= (int(r + 0.5) & 0xFF) << 16;
	rgb |= (int(g + 0.5) & 0xFF) << 8;
	rgb |= int(b + 0.5) & 0xFF;
	return rgb;
}

RaycastCachedTexture* RaycastRenderer::getSprite(const std::string &key){
	RaycastCachedTexture* texture = sprites.get(key);
	if (texture)
		return texture;
	texture = loadedSprites.get(key);
	if (texture)
		return texture;
	try{
		Bitmap* bmp = new Bitmap(key.c_str());
		texture = new RaycastCachedTexture(bmp);
		loadedSprites.put(key, texture);
		return texture;
	} catch (const Exception &exc){
		Debug() << "RaycastRenderer: Failed to load sprite '" << key << "' - " << exc.msg << ", defaulting to default texture";
		return nullptr;
	}
}

void RaycastRenderer::renderTest(){
    if (!level)
        throw Exception(Exception::RuntimeError, "Level must be set on renderer");
    if (!level->getPlayer())
        throw Exception(Exception::RuntimeError, "Level must have a player set");
	guardDisposed();
	SDL_ClearError();
	int w = width();
	int h = height();
	fillRect(0,0,w,h/2,getSDLColor(level->getCeilingColor()));
	fillRect(0,h/2,w,h-h/2,getSDLColor(level->getFloorColor()));
	Uint32 red1 = getShade(redChannel / 255.0);
	Uint32 green1 = getShade(greenChannel / 255.0);
	Uint32 blue1 = getShade(blueChannel / 255.0);
	
//	Uint32 floorColor = getSDLColor(level->getFloorColor());
//	Uint32 ceilingColor = getSDLColor(level->getCeilingColor());
	Uint32 magenta = getSDLColor(255,0,255);
	
	Uint32 *pixels = static_cast<Uint32*>(buffer->pixels);
	int pitch = buffer->pitch / 4;
	
	// 1 Dimensional z-buffer
	std::vector<double> zBuffer;
	zBuffer.resize(w);
	
	// Arrays used to sort the sprites
	std::vector<std::pair<double, int>>spriteOrder;
	spriteOrder.reserve(level->getObjects().size());
	
//	// Vertical position of the camera
//	double posZ = 0.5 * h;
//	// Raycast direction for leftmost ray (x = 0 and rightmost ray (x = w)
//	double rayDirX0 = level->getPlayer()->getDirX() - level->getPlayer()->getPlaneX();
//	double rayDirY0 = level->getPlayer()->getDirY() - level->getPlayer()->getPlaneY();
//	double rayDirX1 = level->getPlayer()->getDirX() + level->getPlayer()->getPlaneX();
//	double rayDirY1 = level->getPlayer()->getDirY() + level->getPlayer()->getPlaneY();
//	
//	// Floor and ceiling Casting
//	for (int y = h/2; y < h; y++){
//		// Current y position compared to the center of the screen
//		int p = y-h/2;
//		
//		// Horizontal distance from the camera to the floor for the current row.
//		// 0.5 is the z position exactly in the middle between floor and ceiling.
//		double rowDistance = posZ / p;
//		
//		// Calculate the real world step vector we have to add for each x 
//		// (parallel to the camera plane). Adding step by step avoids 
//		// multiplications with a weight in the inner loop.
//		double floorStepX = rowDistance * (rayDirX1 - rayDirX0) / w;
//		double floorStepY = rowDistance * (rayDirY1 - rayDirY0) / w;
//		
//		// Real world coordinates of the leftmost column. This will be updated as we step to the right.
//		double floorX = level->getPlayer()->getX() + rowDistance * rayDirX0;
//		double floorY = level->getPlayer()->getY() + rowDistance * rayDirY0;
//		
//		Uint32 halfBright = getShade(0.5);
//		
//		int screenY = h - y - 1;
//		
//		for (int x = 0; x < w; x++){
//			int cellX = int(floorX);
//			int cellY = int(floorY);
//			bool inverted = level->getInverted(cellX,cellY);
//			bool hFlipped = level->getHorizFlipped(cellX,cellY);
//			bool vFlipped = level->getVertFlipped(cellX,cellY);
//			
//			// Choose the textures
//			int floorIndex = level->getFloor(cellX,cellY) - 1;
//			int ceilIndex = level->getCeiling(cellX,cellY) - 1;
//			
//			
//			if (floorIndex >= 0){
//				RaycastCachedTexture texture;
//				if (floorIndex < textures.size()){
//					texture = textures.get(floorIndex);
//					if (!texture.isColor()&&!texture.isBitmap())
//						texture = defaultTexture;
//				} else {
//					texture = defaultTexture;
//				}
//				
//				if (!texture.isBitmap())
//					pixels[pitch * y + x] = changeBrightness(getSDLColor(texture.color),halfBright,inverted);
//				else{
//					int tx = std::max(std::min(int(texture.width * (floorX - cellX)),texture.width-1),0);
//					if (hFlipped)
//						tx = texture.width - tx - 1;
//					int ty = std::max(std::min(int(texture.height * (floorY - cellY)),texture.height-1),0);
//					if (vFlipped)
//						ty = texture.height - ty - 1;
//					pixels[pitch * y + x] = changeBrightness(texture.getPixel(tx,ty),halfBright,inverted);
//				}
//			} else {
//				pixels[pitch * y + x] = floorColor;
//			}
//			
//			if (ceilIndex >= 0){
//				RaycastCachedTexture texture;
//				if (ceilIndex < textures.size()){
//					texture = textures.get(ceilIndex);
//					if (!texture.isColor()&&!texture.isBitmap())
//						texture = defaultTexture;
//				} else {
//					texture = defaultTexture;
//				}
//				
//				if (!texture.isBitmap())
//					pixels[pitch * screenY + x] = changeBrightness(getSDLColor(texture.color),halfBright,inverted);
//				else{
//					int tx = std::max(std::min(int(texture.width * (floorX - cellX)),texture.width-1),0);
//					if (hFlipped)
//						tx = texture.width - tx - 1;
//					int ty = std::max(std::min(int(texture.height * (floorY - cellY)),texture.height-1),0);
//					if (vFlipped)
//						ty = texture.height - ty - 1;
//					pixels[pitch * screenY + x] = changeBrightness(texture.getPixel(tx,ty),halfBright,inverted);
//				}
//			} else
//				pixels[pitch * screenY + x] = ceilingColor;
//			
//			floorX += floorStepX;
//			floorY += floorStepY;
//		}
//	}

	RaycastCachedTexture* tex = nullptr;
	int texIndex;
	int lastMapX = -2;
	int lastMapY = -2;
	const std::vector<Uint32> *texturePixels = nullptr;
	bool textured;
	
	// Iterate through each column in the bitmap
	for (int x = 0; x < w; x++){
		int drawX = x;
		if (getHorizFlipped())
			drawX = w - x - 1;
		// Calculate the ray position and direction
		double cameraX = 2.0 * x / double(w) - 1;
		
		double rayDirX = level->getPlayer()->getDirX() + level->getPlayer()->getPlaneX() * cameraX;
		double rayDirY = level->getPlayer()->getDirY() + level->getPlayer()->getPlaneY() * cameraX;
		
		RaycastHit *hit = level->getPlayer()->raycast(*level, rayDirX, rayDirY);
		
		// Calculate the height of the line to draw on the screen
		double lh = h / hit->distance;
		
		int lineHeight;
		if (std::isinf(lh))
			lineHeight = h;
		else
			lineHeight = int(lh);
		
		// Calculate the lowest and highest pixel to fill in the current stripe
		int drawStart = -lineHeight / 2 + h/2;
		if (drawStart < 0)
			drawStart = 0;
			
		int drawEnd = lineHeight / 2 + h/2;
		if (drawEnd >= h)
			drawEnd = h-1;
		
		// Give the x and y sides different brightness
		double brightness = 1.0;
		if (hit->side == 1)
			brightness = 0.5;
		Uint32 shade = getShade(brightness);
		
		// Choose the wall color or texture
		if (hit->mapX != lastMapX || hit->mapY != lastMapY){
			lastMapX = hit->mapX;
			lastMapY = hit->mapY;
			texIndex = (level->get(hit->mapX,hit->mapY)) - 1;
			textured = texIndex >= 0 && texIndex < textures.size();
			tex = nullptr;
			if (textured)
				tex = textures.get(texIndex);
			if (!tex)
				textured = false;
			if (textured)
				textured = (tex->isColor() || tex->isBitmap()) && tex->width > 0 && tex->height > 0;
			if (textured){
				texturePixels = &tex->getPixels(level->getHSL(hit->mapX,hit->mapY),
					level->getInverted(hit->mapX,hit->mapY));
			} else {
				Debug() << "RaycastRenderer: Missing texture at index " << texIndex << " for cell (" << hit->mapX << ", " << hit->mapY << "), falling back to default texture";
				tex = &defaultTexture;
				texturePixels = &defaultTexture.pixels;
				textured = false;
			}
		}
		bool red = level->getRedChannel(hit->mapX,hit->mapY) || !textured;
		bool green = level->getGreenChannel(hit->mapX,hit->mapY) || !textured;
		bool blue = level->getBlueChannel(hit->mapX,hit->mapY) || !textured;
		
		if (tex->isColor() || (tex->width == 1 && tex->height == 1)){
			vertLine(drawX,drawStart,drawEnd,changeBrightness(texturePixels->at(0),shade,false,red,green,blue,red1,green1,blue1));
		} else if (textured || defaultTexture.isBitmap()){
			int texW = tex->width;
			int texH = tex->height;
			bool rotated = level->getRotated(hit->mapX,hit->mapY);
			if (rotated){
				texW = tex->height;
				texH = tex->width;
			}
			
			// Calculate where exactly the wall was hit
			double wallX;
			if (hit->side == 0)
				wallX = hit->startX + hit->distance * hit->dirX;
			else
				wallX = hit->startY + hit->distance * hit->dirY;
			wallX -= floor(wallX);
			
			// Calculate the x-coordinate on the texture
			int texX = int(wallX * double(texW));
			if ((hit->side == 1 && hit->dirX > 0) || (hit->side == 0 && hit->dirY < 0))
				texX = texW - texX - 1;
			if (!level->getHorizFlipped(hit->mapX,hit->mapY))
				texX = texW - texX - 1;
			
			// How much to increase the texture coordinate per screen pixel
		    double step = 1.0 * texH / lineHeight;
		    // Starting texture y-coordinate
		    double texPos = (drawStart - h / 2.0 + lineHeight / 2.0) * step;
		    
		    for (int y = drawStart; y <= drawEnd; y++){
		    	double temp = texPos;
		    	// Add 0.5 around the center of the screen to avoid some noise caused by rounding
		    	if (y >= h/2-2 && y <= h/2+2)
		    		temp += 0.5;
		    	// Cast the texture coordinate to an integer and make sure it stays within texture height - 1 in case of overflow
		    	int texY = std::max(std::min(int(temp),texH-1),0);
		    	if (level->getVertFlipped(hit->mapX,hit->mapY))
		    		texY = texH - texY - 1;
		    		
		    	texPos += step;
		    	int tx = texX;
		    	int ty = texY;
		    	if (rotated){
		    		tx = texY;
		    		ty = texX;
				}
		    	
		    	Uint32 color = getPixel(std::max(std::min(tx,tex->width-1),0),std::max(std::min(ty,tex->height-1),0),tex->width,tex->height,*texturePixels);
		    	int drawY = y;
		    	if (getVertFlipped())
		    		drawY = h - y - 1;
		    	pixels[pitch * drawY + drawX] = changeBrightness(color,shade,false,red,green,blue,red1,green1,blue1);
			}
		} else {
			vertLine(drawX,drawStart,drawEnd,changeBrightness(magenta,shade,false,true,true,true,red1,green1,blue1));
		}
		
		// Set the z-buffer for the sprite casting
		// The perpendicular distance is used
		zBuffer.at(x) = hit->distance;
		delete hit;
	}
	
	// Sprite casting
	
	// Sort the sprites from far to close
	for (int i = 0; i < level->getObjects().size(); i++){
		RaycastObject* obj = level->getObjects().get(i);
		// If the current object either doesn't have a texture or is the player
		if (obj && obj->getTexture() && obj != level->getPlayer() && obj->getActive()){
			double distanceX = (level->getPlayer()->getX() - obj->getX());
			double distanceY = (level->getPlayer()->getY() - obj->getY());
			double distance = distanceX*distanceX + distanceY*distanceY;
			std::pair<double, int> order;
			order.first = distance;
			order.second = i;
			spriteOrder.push_back(order);
		}
	}
	spriteOrder.shrink_to_fit();
	
	// Sort the sprites based on distance and reverse the order (from farthest to nearest)
	std::sort(spriteOrder.begin(), spriteOrder.end());
	std::reverse(spriteOrder.begin(), spriteOrder.end());
	
	// After sorting the sprites, do the projection and draw them
	for (int i = 0; i < spriteOrder.size(); i++){
		RaycastObject *obj = level->getObjects().get(spriteOrder.at(i).second);
		// Translate the sprite position relative to the camera
		double spriteX = obj->getX() - level->getPlayer()->getX();
		double spriteY = obj->getY() - level->getPlayer()->getY();
		
		std::string* texPath = obj->getTexture();
		// If there's no texture set, skip this object
		if (!texPath)
			continue;
		RaycastSpritePath* texData = obj->getTextures().get(*texPath);
		int frames = 1;
		int directions = 1;
		if (texData){
			texPath = new std::string(texData->getPath());
			frames = texData->getFrameCount();
			directions = texData->getDirections();
		}
		textured = true;
		tex = nullptr;
		if (textured)
			tex = getSprite(*texPath);
		if (!tex)
			textured = false;
		if (textured){
			textured = (tex->isColor() || tex->isBitmap()) && tex->width > 0 && tex->height > 0;
			if (!textured)
				Debug() << "RaycastRenderer: Missing sprite texture at path " << texPath << ", falling back to default texture";
		}
		if (textured){
			texturePixels = &tex->getPixels(obj->getHSL(),obj->getInverted());
		} else {
			tex = &defaultTexture;
			texturePixels = &defaultTexture.pixels;
			textured = false;
		}
		
		if (tex->width <= 0 && tex->height <= 0)
			continue;
		
		double scaleX = obj->getScaleX();
		double scaleY = obj->getScaleY();
		double op = obj->getOpacity();
		
		if (scaleX == 0 || scaleY == 0 || op == 0)
			continue;
		
		Uint32 opacity = getShade(op / 255.0);

		/*
			To get direction faced, rotate object direction faced by 
			180-division/2(so 45 for 90, 4 directions)+(angle faced by the player) so tthat 0 is at the 
			start of the partition facing the player. Then divide by direction count and round to int to get direction.
		*/

		// Calculate the frame size
		int frameW = int(ceil(tex->width/double(frames)));
		int frameH = int(ceil(tex->height/double(directions)));
		int frame = obj->getFrame();
		if (frame < 0)
			frame = frames - frame;
		frame %= frames;
		int frameX = frameW * frame;
		// Get the direction for the object
		int dir = 0;
		if (directions > 1){
				// Get the direction the object is facing, rotated around the player and 180 degrees.
				// This way, if the object and the player are facing each other, this will effectively 
				// become 0 degrees
			double rad = obj->getDirRad() + level->getPlayer()->getDirRad() + M_PI;
				// Add half a partition so that 0 is now the start of the partition.
				// If the player and the object are facing each other, this will mean that
				// this will be right in the middle of a partition
			rad += M_PI / directions;
				// Bound it by 2Pi and divide it by the direction count to get the direction faced
			dir = int(floor(floatMod(rad,M_2_PI)/directions));
		}
		int frameY = frameH * dir;
		
		bool rotated = obj->getRotated();
		int texW = (rotated) ? frameH : frameW;
		int texH = (rotated) ? frameW : frameH;
		
		bool doXor = obj->getXorMode() && textured;
		bool negate = obj->getNegated() && textured;
		bool red = obj->getRedChannel() || !textured;
		bool green = obj->getGreenChannel() || !textured;
		bool blue = obj->getBlueChannel() || !textured;
		
		double spriteZ = obj->getZ() * texH;
		spriteZ = -spriteZ;
		
		Uint32 shade = 256;
		
		// Transform the sprite with the inverse camera matrix
		
		// Required for correct matrix multiplication
		double invDet = 1.0 / (level->getPlayer()->getPlaneX() * level->getPlayer()->getDirY() - level->getPlayer()->getDirX() * level->getPlayer()->getPlaneY());
		
		double transformX = invDet * (level->getPlayer()->getDirY() * spriteX - level->getPlayer()->getDirX() * spriteY);
		// This is actually the depth inside the screen, what Z is in 3D
		double transformY = invDet * (-level->getPlayer()->getPlaneY() * spriteX + level->getPlayer()->getPlaneX() * spriteY);
		
		int spriteScreenX = int((w / 2.0) * (1 + transformX / transformY));
		
		// Calculate the heigth of the sprite on the screen
		int vMoveScreen = int(spriteZ / transformY);
		
		// Using transformY instead of the real distance prevents fisheye
		int spriteHeight = std::abs(int(h / transformY)) * std::abs(scaleY);
		// Calculate the lowest and highest pixel to fill in current stripe
		int drawStartY = -spriteHeight / 2 + h / 2 + vMoveScreen;
		if (drawStartY < 0)
			drawStartY = 0;
		int drawEndY = spriteHeight / 2 + h / 2 + vMoveScreen;
		if (drawEndY >= h)
			drawEndY = h - 1;
			
		// Calculate the width of the sprite
		// TODO: Rework to make sprites not have to be square
		int spriteWidth = std::abs(int(h / transformY * double(texW)/texH)) * std::abs(scaleX);
		int drawStartX = -spriteWidth / 2 + spriteScreenX;
		if (drawStartX < 0)
			drawStartX = 0;
		int drawEndX = spriteWidth / 2 + spriteScreenX;
		if (drawEndX >= w)
			drawEndX = w-1;
		
		if (tex->isBitmap()){
			// Loop through every vertical stripe of the sprite on screen
			for (int stripe = drawStartX; stripe <= drawEndX; stripe++){
				int drawX = stripe;
				if (getHorizFlipped())
					drawX = w - stripe - 1;
				int texX = int(256 * (stripe - (-spriteWidth / 2 + spriteScreenX)) * texW / spriteWidth) / 256;
				texX = std::max(std::min(texX,texW-1),0);
				if (obj->isHorizFlipped())
					texX = texW - texX - 1;
				// The conditions in the if are:
	            // 1. It's in front of the camera plane so you don't see things behind you
	            // 2. It's on the screen (left)
	            // 3. It's on the screen (right)
	            // 4. Z-buffer, with perpendicular distance
	            if (transformY > 0 && stripe >= 0 && stripe < w && transformY < zBuffer.at(stripe)){
	            	// For every pixel of the current stripe
	            	for (int y = drawStartY; y <= drawEndY; y++){
	            		// 256 and 128 factors to avoid floats
	            		int d = (y-vMoveScreen) * 256 - h * 128 + spriteHeight * 128;
	            		int texY = ((d * texH) / spriteHeight) / 256;
	            		if (obj->isVertFlipped())
	            			texY = texH - texY - 1;
	            		texY = std::max(std::min(texY,texH-1),0);
	            		int tx = texX;
	            		int ty = texY;
	            		if (rotated){
	            			tx = texY;
	            			ty = texX;
						}

						Uint32 color;
						if (textured)
							color = getPixel(std::max(std::min(frameX+tx,tex->width-1),0),std::max(std::min(frameY+ty,tex->height-1),0),tex->width,tex->height,*texturePixels);
						else
							color = defaultTexture.getPixel(std::max(std::min(frameX+tx,defaultTexture.width-1),0),std::max(std::min(frameY+ty,defaultTexture.height-1),0));
						int drawY = y;
						if (getVertFlipped())
							drawY = h - y - 1;
	            		pixels[pitch * drawY + drawX] = applyPixel(color, pixels[pitch * drawY + drawX], opacity, shade, doXor, negate,red,green,blue,red1,green1,blue1);
					}
				}
			}
		} else {
			Uint32 color = magenta;
			if (textured)
				color = texturePixels->at(0);
			// Loop through every vertical stripe of the sprite on screen
			for (int stripe = drawStartX; stripe <= drawEndX; stripe++){
				int drawX = stripe;
				if (getHorizFlipped())
					drawX = w - stripe - 1;
				// The conditions in the if are:
	            // 1. It's in front of the camera plane so you don't see things behind you
	            // 2. It's on the screen (left)
	            // 3. It's on the screen (right)
	            // 4. Z-buffer, with perpendicular distance
				if (transformY > 0 && stripe >= 0 && stripe < w && transformY < zBuffer.at(stripe)){
					if (opacity != 256 || (color & 0xFF000000) != 0xFF000000 || doXor || negate){
						// For every pixel of the current stripe
	            		for (int y = drawStartY; y <= drawEndY; y++){
	            			pixels[pitch * y + drawX] = applyPixel(pixels[pitch * y + drawX], color, opacity, shade, doXor, negate,red,green,blue,red1,green1,blue1);
	            		}
					} else{
						vertLine(drawX,drawStartY,drawEndY,changeBrightness(color, shade, false,red,green,blue,red1,green1,blue1));
					}
				}
			}
		}
	}
	
	image->replaceRaw(buffer->pixels,w*h*4);
}

void RaycastRenderer::releaseResources(){
	SDL_FreeSurface(buffer);
	image->dispose();
	for (auto it = loadedSprites.begin(); it != loadedSprites.end(); ++it){
		it->second->bitmap->dispose();
	}
}

const char* RaycastRenderer::klassName() const{
	return "RaycastRenderer";
}