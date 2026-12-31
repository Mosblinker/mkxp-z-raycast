#include "raycastaudiomanager.h"
#include "raycastaudiostate.h"
#include "raycastobject.h"
#include "raycastplayer.h"
#include "raycastleveldata.h"
#include "etc.h"
#include <vector>
#include <ruby.h>
#include <unordered_map>
#include "sharedstate.h"
#include "audio/audio.h"
#include "filesystem.h"
#include <string>
#include <SDL_audio.h>
#include <SDL_sound.h>
#include <AL/al.h>
#include "audio/al-util.h"
#include "debugwriter.h"
#include <cmath>

struct RaycastSoundOpenHandler : FileSystem::OpenHandler {

	ALuint buffer = 0;

	bool tryRead(SDL_RWops &ops, const char *ext) override{
		Sound_AudioInfo desired {};
		desired.format = AUDIO_S16SYS;
		desired.channels = 1;	// We need mono audio for stereo panning
		desired.rate = 0;

		Sound_Sample *sample = Sound_NewSample(&ops, ext, &desired, STREAM_BUF_SIZE);
		if (!sample){
			SDL_RWclose(&ops);
			return false;
		}

		uint32_t decBytes = Sound_DecodeAll(sample);
			// If no bytes were decoded or an error occurred 
		if (decBytes == 0 || (sample->flags & SOUND_SAMPLEFLAG_ERROR)){
			Sound_FreeSample(sample);
			return false;
		}

		if (sample->actual.channels == 1){
			alGenBuffers(1, &buffer);
			alBufferData(buffer, AL_FORMAT_MONO16, sample->buffer, static_cast<ALsizei>(decBytes), static_cast<ALsizei>(sample->actual.rate));
		} else if (sample->actual.channels > 1) {
			// Convert the audio to mono in the handler so that we don't have to keep anything around
			const int16_t *audio = static_cast<const int16_t*>(sample->buffer);
			size_t channels = sample->actual.channels;
			size_t frameCount = decBytes / (channels * sizeof(int16_t));
			std::vector<int16_t> mono;
			mono.reserve(frameCount);

			for (size_t i = 0; i < frameCount; i++){
				int32_t sum = 0;
				for (size_t c = 0; c < channels; c++){
					sum += static_cast<int32_t>(audio[i*channels+c]);
				}
				if (channels == 2)
					sum >>= 1;
				else if (channels == 4)
					sum >>= 2;
				else if (channels == 8)
					sum >>= 3;
				else
					sum /= channels;
				mono.push_back(static_cast<int16_t>(sum));
			}

			alGenBuffers(1, &buffer);
			alBufferData(buffer, AL_FORMAT_MONO16, mono.data(), static_cast<ALsizei>(mono.size()*sizeof(int16_t)), static_cast<ALsizei>(sample->actual.rate));
		}

		Sound_FreeSample(sample);
		return buffer != 0;
	}
};

RaycastAudioManager::RaycastAudioManager(RaycastLevelData *level, double volume){
	if (!level)
		throw Exception(Exception::ArgumentError, "Level data cannot be null");
	if (volume < 0.0 || volume > 100.0)
		throw Exception(Exception::ArgumentError, "Volume must be between 0 and 100");
	this->level = level;
	rubySelf = Qnil;
	this->volume = volume;
}

RaycastAudioManager::~RaycastAudioManager(){
	if (!isDisposed())
		dispose();
}

void RaycastAudioManager::saveInitAudioSettings(){
	if (alcGetCurrentContext()){
		alGetListenerfv(AL_POSITION, initPos);
		alGetListenerfv(AL_VELOCITY, initVec);
		alGetListenerfv(AL_ORIENTATION, initOrien);
		alGetIntegerv(AL_DISTANCE_MODEL, &initDistModel);
		hasInitSettings = true;
	}
}

void RaycastAudioManager::releaseActiveSource(ActiveSource &source){
	ALuint s = source.source;
	source.source = 0;
	if (s == 0)
		return;
	alSourceStop(s);
	alSourcei(s, AL_BUFFER, 0);
	alDeleteSources(1, &s);
}

void RaycastAudioManager::releaseResources(){
	if (isDisposed())
		return;
	if (alcGetCurrentContext()){
		if (hasInitSettings){
			alListenerfv(AL_POSITION, initPos);
			alListenerfv(AL_VELOCITY, initVec);
			alListenerfv(AL_ORIENTATION, initOrien);
			alDistanceModel(initDistModel);
		} else {
			alListener3f(AL_POSITION, 0.0f, 0.0f, 0.0f);
			alListener3f(AL_VELOCITY, 0.0f, 0.0f, 0.0f);
			ALfloat defaultOrientation[] = { 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f };
    		alListenerfv(AL_ORIENTATION, defaultOrientation);
			alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);
		}
		
		for (size_t i = 0; i < activeSources.size(); i++){
			syncTimestamp(activeSources.at(i));
			releaseActiveSource(activeSources.at(i));
		}
		for (auto it = bufferCache.begin(); it != bufferCache.end(); ++it){
			ALuint buffer = it->second;
			if (buffer != 0){
				it->second = 0;
				alDeleteBuffers(1, &buffer);
			}
		}
	}
	bufferCache.clear();
	activeSources.clear();
}

const char* RaycastAudioManager::klassName() const{
	return "RaycastAudioManager";
}

ALuint RaycastAudioManager::getMonoBuffer(const std::string &path){
	auto it = bufferCache.find(path);
	if (it != bufferCache.end())
		return it->second;
	
	RaycastSoundOpenHandler handler;
	try{
		shState->fileSystem().openRead(handler, path.c_str());

		if (handler.buffer == 0){
			Debug() << "RaycastAudioManager: Unable to decode audio '" << path << "' - " << Sound_GetError();
			return 0;
		}
	} catch (const Exception& exc){
		std::string newPath = path;
		if (path.substr(0,6) != "Audio/"){
			if (path.substr(0,3) != "SE/")
				newPath = "Audio/SE/"+path;
			else
				newPath = "Audio/"+path;
		} else
			throw exc;
		
		shState->fileSystem().openRead(handler, newPath.c_str());

		if (handler.buffer == 0){
			Debug() << "RaycastAudioManager: Unable to decode audio '" << newPath << "' - " << Sound_GetError();
			return 0;
		}
	}

	bufferCache.emplace(path, handler.buffer);
	return handler.buffer;
}

void RaycastAudioManager::playOneShot(double x, double y, const std::string &path, double volume, double pitch, double pitchRange, int loops, double refDist, double maxDist, double rolloff){
	level->playOneShotAudio(x,y,path,volume,pitch,pitchRange,loops,refDist,maxDist,rolloff);
}

void RaycastAudioManager::playOneShot(double x, double y, const std::string &path, bool isGlobal, double volume, double pitch, double pitchRange, int loops, double refDist, double maxDist, double rolloff){
	level->playOneShotAudio(x,y,path,isGlobal,volume,pitch,pitchRange,loops,refDist,maxDist,rolloff);
}

void RaycastAudioManager::playOneShot(double x, double y, const RaycastAudioState &state){
	level->playOneShotAudio(x,y,state);
}

void RaycastAudioManager::playOneShot(const RaycastPositionalAudioState &state){
	level->playOneShotAudio(state);
}

void RaycastAudioManager::playOneShotGlobal(const std::string &path, double volume, double pitch, double pitchRange, int loops){
	level->playOneShotGlobalAudio(path,volume,pitch,pitchRange,loops);
}

void RaycastAudioManager::playOneShotGlobal(const RaycastAudioState &state){
	level->playOneShotGlobalAudio(state);
}

RaycastLevelData* RaycastAudioManager::getLevel() const{
	return level;
}

void RaycastAudioManager::setLevel(RaycastLevelData* level){
	if (!level)
		throw Exception(Exception::ArgumentError, "Level data cannot be null");
	this->level = level;
}

double RaycastAudioManager::getVolume() const{
	return volume;
}

void RaycastAudioManager::setVolume(double value){
	if (value < 0.0 || value > 100.0)
		throw Exception(Exception::ArgumentError, "Volume must be between 0 and 100");
	volChanged = volume != value;
	volume = value;
}

ALint RaycastAudioManager::syncTimestamp(ActiveSource &source){
	if (source.source == 0){
		source.state->isPlaying = false;
		return AL_STOPPED;
	}
	ALfloat offsetSec = 0.0f;
	alGetSourcef(source.source, AL_SEC_OFFSET, &offsetSec);
	ALint state = 0;
	alGetSourcei(source.source, AL_SOURCE_STATE , &state);
	bool playing = state == AL_PLAYING;
	if (source.state){
		source.state->timestamp = offsetSec;
		source.state->isPlaying = playing;
	}
	return state;
}

void RaycastAudioManager::syncTimestamps(){
	for (int i = 0; i < activeSources.size(); i++){
		syncTimestamp(activeSources.at(i));
	}
}

void RaycastAudioManager::cache(const std::string &path){
	getMonoBuffer(path);
}

void RaycastAudioManager::cache(const RaycastAudioState &state){
	cache(state.filePath);
}

bool RaycastAudioManager::isCached(const std::string &path) const{
	return bufferCache.count(path) > 0;
}

bool RaycastAudioManager::isCached(const RaycastAudioState &state) const{
	return isCached(state.filePath);
}

void RaycastAudioManager::cacheAudio(RaycastObject *obj){
	if (!obj)
		return;
	for (auto it = obj->getAudioStates().begin(); it != obj->getAudioStates().end(); ++it){
		if (it->second)
			cache(*it->second);
	}
}

void RaycastAudioManager::cache(){
	if (!level)
        throw Exception(Exception::RuntimeError, "Level must be set on renderer");
	cacheAudio(level->getPlayer());
	for (size_t i = 0; i < level->getObjects().size(); i++){
		cacheAudio(level->getObjects().get(i));
	}
	for (auto it = level->getAudioStates().begin(); it != level->getAudioStates().end(); ++it){
		if (it->second)
			cache(*it->second);
	}
	for (size_t i = 0; i < level->getOneShotAudioStates().size(); i++){
		RaycastPositionalAudioState* state = level->getOneShotAudioStates().get(i);
		if (state)
			cache(*state);
	}
}

int RaycastAudioManager::getWallsBetweenPlayer(double x, double y) const{
	// TODO: Add code to handle complete blocking
	RaycastHit *hit = level->getPlayer()->raycastToPoint(*level,x,y,3,0x00000001);
	if (hit){
		int walls = hit->hitCount;
		delete hit;
		return walls;
	}
	return 0;
}

double RaycastAudioManager::getOcclusion(int walls) const{
	// TODO: Add code to handle complete blocking
	if (walls <= 0)
		return 1.0;
	if (walls >= 3)
		return 0.0;
	return std::pow(0.4, double(walls));
}

void RaycastAudioManager::play(double x, double y, RaycastAudioState *state, bool shift, RaycastObject *obj, bool oneShot){
	if (state && state->isPlaying && !state->filePath.empty()){
		// Adjust the pitch of the sound
		if (shift)
			state->currPitch = state->generatePitchShift();
		
		// Get if the sound is global or effectively global
		bool global = state->isGlobal || obj && obj->instanceOf(RAYCAST_PLAYER);
		int wallBlock = 0;
		
		// Get the audio to play
		ALuint buffer = getMonoBuffer(state->filePath);
		if (buffer == 0)
			return;
		
		// Create the source
		ALuint src = 0;
		alGenSources(1, &src);
		// If the source loops a given amount of times
		if (state->loops > 0){
			alSourcei(src, AL_BUFFER, 0);
			alSourcei(src, AL_LOOPING, AL_FALSE);
			for (int i = 0; i < state->loops; i++){
				alSourceQueueBuffers(src, 1, &buffer);
			}
		} else {
			alSourcei(src, AL_BUFFER, buffer);
			alSourcei(src, AL_LOOPING, (state->isLoopingInfinite()) ? AL_TRUE : AL_FALSE);
		}
		alSourcef(src, AL_PITCH, static_cast<ALfloat>(state->currPitch/100.0));

		alSourcei(src, AL_SOURCE_RELATIVE, (global) ? AL_TRUE : AL_FALSE);
		// If the source is global, position is (0,0,0) relative to the listener
		if (global){
			alSource3f(src, AL_POSITION, 0.0f, 0.0f, 0.0f);
			alSourcef(src, AL_ROLLOFF_FACTOR, static_cast<ALfloat>(state->rolloff));
		} else {
			alSource3f(src, AL_POSITION, static_cast<ALfloat>(x), 0.0f, static_cast<ALfloat>(y));
			alSourcef(src, AL_REFERENCE_DISTANCE, static_cast<ALfloat>(state->refDist));
			alSourcef(src, AL_MAX_DISTANCE, static_cast<ALfloat>(state->maxDist));
			alSourcef(src, AL_ROLLOFF_FACTOR, static_cast<ALfloat>(state->rolloff/100.0));
			wallBlock = getWallsBetweenPlayer(x,y);
		}

		// Set the time stamp if it's not zero
		if (state->timestamp > 0.0)
			alSourcef(src, AL_SEC_OFFSET, static_cast<ALfloat>(state->timestamp));
		
		// TODO: Add code to handle complete blocking
		double occlusion = getOcclusion(wallBlock);
		setSourceVolume(src,state->volume, occlusion);

		alSourcePlay(src);
		ActiveSource aSrc;
		aSrc.x = x;
		aSrc.y = y;
		aSrc.volume = state->volume;
		aSrc.owner = obj;
		aSrc.source = src;
		aSrc.state = state;
		aSrc.isOneShot = oneShot;
		aSrc.isGlobal = global;
		aSrc.occlusion = occlusion;
		aSrc.currOcclusion = occlusion;
		aSrc.walls = wallBlock;
		activeSources.push_back(aSrc);
	}
}

void RaycastAudioManager::setSourceVolume(ALuint source, double v, double occlusion){
	alSourcef(source, AL_GAIN, static_cast<ALfloat>((v*(volume/100.0)*occlusion)/100.0));
}

void RaycastAudioManager::configureSource(double x, double y, RaycastAudioState *state, ALuint source, ALuint buffer, bool playerSource){
}

void RaycastAudioManager::restoreState(double x, double y, RaycastAudioState *state, RaycastObject *obj, bool oneShot){
	play(x,y,state,false,obj,oneShot);
}

void RaycastAudioManager::restoreState(RaycastObject *obj){
	if (!obj)
		return;
	for (auto it = obj->getAudioStates().begin(); it != obj->getAudioStates().end(); ++it){
		restoreState(obj->getX(),obj->getY(),it->second,obj,false);
	}
}

void RaycastAudioManager::restore(){
	if (!level)
        throw Exception(Exception::RuntimeError, "Level must be set on renderer");
    if (!level->getPlayer())
        throw Exception(Exception::RuntimeError, "Level must have a player set");
	updateListener(level->getPlayer(), 0);
	restoreState(level->getPlayer());
	for (size_t i = 0; i < level->getObjects().size(); i++){
		restoreState(level->getObjects().get(i));
	}
	for (auto it = level->getAudioStates().begin(); it != level->getAudioStates().end(); ++it){
		if (it->second)
			restoreState(it->second->x,it->second->y,it->second);
	}
	for (size_t i = 0; i < level->getOneShotAudioStates().size(); i++){
		RaycastPositionalAudioState *state = level->getOneShotAudioStates().get(i);
		restoreState(state->x,state->y,state,nullptr,true);
	}
}

size_t RaycastAudioManager::indexOf(RaycastAudioState *state, RaycastObject *obj, bool oneShot){
	if (!state)
		return -1;
	for (size_t i = 0; i < activeSources.size(); i++){
		ActiveSource src = activeSources.at(i);
		if (src.state == state && src.owner == obj && src.isOneShot == oneShot)
			return i;
	}
	return -1;
}

void RaycastAudioManager::updateListener(RaycastPlayer *player, double delta){
	if (!hasInitSettings)
		saveInitAudioSettings();
	if (delta > 0.0){
		ALfloat vx = static_cast<ALfloat>((player->getX() - playerX) / delta);
		ALfloat vy = static_cast<ALfloat>((player->getY() - playerY) / delta);
		alListener3f(AL_VELOCITY, vx, 0.0f, vy);
	}
	alListener3f(AL_POSITION, static_cast<ALfloat>(player->getX()), 0.0f, static_cast<ALfloat>(player->getY()));

	// Set the orientation of the player (forwardX, forwardY, forwardZ, upX, upY, upZ)
	ALfloat orientation[] = {
		static_cast<ALfloat>(player->getDirX()), 0.0f, static_cast<ALfloat>(player->getDirY()),
		0.0f, 1.0f, 0.0f
	};
	alListenerfv(AL_ORIENTATION, orientation);
	alDistanceModel(AL_LINEAR_DISTANCE_CLAMPED);
	playerX = player->getX();
	playerY = player->getY();
}

void RaycastAudioManager::update(RaycastObject *obj){
	if (!obj)
		return;
	for (auto it = obj->getAudioStates().begin(); it != obj->getAudioStates().end(); ++it){
		if (it->second && it->second->isPlaying){
			size_t index = indexOf(it->second,obj);
			if (index < 0 || index >= activeSources.size())
				play(obj->getX(),obj->getY(),it->second,true,obj);
		}
	}
}

void RaycastAudioManager::update(double delta){
	if (!level)
        throw Exception(Exception::RuntimeError, "Level must be set on renderer");
    if (!level->getPlayer())
        throw Exception(Exception::RuntimeError, "Level must have a player set");
	updateListener(level->getPlayer(), delta);
	for (size_t i = 0; i < activeSources.size(); i++){
		ActiveSource src = activeSources.at(i);
		ALint state = syncTimestamp(src);
		alGetSourcei(src.source, AL_SOURCE_STATE, &state);
		if (state == AL_STOPPED){
			activeSources.erase(activeSources.begin()+i);
			releaseActiveSource(src);
			i--;
		} else {
			// Do not update the player as their audio is always global
			if (!src.owner || !src.owner->instanceOf(RAYCAST_PLAYER)){
				double x = src.x;
				double y = src.y;
				if (src.owner){
					x = src.owner->getX();
					y = src.owner->getY();
				} else if (src.state && src.state->type() == 1){
					RaycastPositionalAudioState* pos = static_cast<RaycastPositionalAudioState*>(src.state);
					x = pos->x;
					y = pos->y;
				}
				if (x != src.x || y != src.y){
					if (delta > 0.0){
						ALfloat vx = static_cast<ALfloat>((x - src.x) / delta);
						ALfloat vy = static_cast<ALfloat>((x - src.y) / delta);
						alSource3f(src.source, AL_VELOCITY, vx, 0.0f, vy);
					}

					alSource3f(src.source, AL_POSITION, x, 0.0f, y);
				}
				src.x = x;
				src.y = y;
			}
			int wallBlocks = 0;
			if (!src.isGlobal){
				wallBlocks = getWallsBetweenPlayer(src.x,src.y);
			}
			if (src.walls != wallBlocks){
				src.occlusion = getOcclusion(wallBlocks);
				src.walls = wallBlocks;
			}
			bool occlusionChange = src.occlusion != src.currOcclusion;
			// If either the master volume changed or the state's volume has changed
			if (volChanged || src.volume != src.state->volume || occlusionChange){
				if (occlusionChange){
					// Smooth the change
					double lerpSpeed = std::max(0.0, std::min(1.0, delta * 10.0));
					src.currOcclusion += (src.occlusion - src.currOcclusion) * lerpSpeed;
					// If the current occlusion is close enough to the target
					if (src.currOcclusion >= src.occlusion - 0.0001 || src.currOcclusion <= src.occlusion + 0.0001)
						src.currOcclusion = src.occlusion;
				}
				setSourceVolume(src.source,src.state->volume,src.currOcclusion);
			}
		}
	}
	volChanged = false;
	update(level->getPlayer());
	for (size_t i = 0; i < level->getObjects().size(); i++){
		update(level->getObjects().get(i));
	}
	for (auto it = level->getAudioStates().begin(); it != level->getAudioStates().end(); ++it){
		if (it->second && it->second->isPlaying){
			size_t index = indexOf(it->second);
			if (index < 0 || index >= activeSources.size())
				play(it->second->x,it->second->y,it->second,true);
		}
	}
	for (size_t i = 0; i < level->getOneShotAudioStates().size(); i++){
		RaycastPositionalAudioState *state = level->getOneShotAudioStates().get(i);
		if (state){
			if (state->isPlaying){
				size_t index = indexOf(state, nullptr, true);
				if (index < 0 || index >= activeSources.size())
					play(state->x,state->y,state,true,nullptr,true);
			} else {
				level->getOneShotAudioStates().remove(i);
				i--;
			}
		} else {
			level->getOneShotAudioStates().remove(i);
			i--;
		}
	}
}

void RaycastAudioManager::update(double delta, double volume){
	setVolume(volume);
	update(delta);
}

void RaycastAudioManager::stopAll(){
	if (isDisposed())
		return;
	if (alcGetCurrentContext()){
		for (size_t i = 0; i < activeSources.size(); i++){
			releaseActiveSource(activeSources.at(i));
			activeSources.at(i).state->isPlaying = false;
		}
	}
	activeSources.clear();
}