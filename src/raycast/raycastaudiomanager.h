/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTAUDIOMANAGER_H
#define RAYCASTAUDIOMANAGER_H
#pragma once
#include "raycastaudiostate.h"
#include "raycastobject.h"
#include "raycastplayer.h"
#include "raycastleveldata.h"
#include "etc.h"
#include <vector>
#include <ruby.h>
#include <string>
#include <unordered_map>
#include <AL/al.h>

class RaycastAudioManager : public Disposable{
	public:
		VALUE rubySelf;
		
		RaycastAudioManager(RaycastLevelData *level, double volume = 100.0);
		~RaycastAudioManager();

		RaycastLevelData* getLevel() const;
		void setLevel(RaycastLevelData* level);

		// Play a fire-and-forget one-shot sound effect at (x, y)
		void playOneShot(double x, double y, const std::string &path, double volume = 100.0, double pitch = 100.0, double pitchRange = 16.0, int loops = 0, double refDist = 2.0, double maxDist = 20.0, double rolloff = 100.0);
		// Play a fire-and-forget one-shot sound effect at (x, y) or globally
		void playOneShot(double x, double y, const std::string &path, bool isGlobal, double volume = 100.0, double pitch = 100.0, double pitchRange = 16.0, int loops = 0, double refDist = 2.0, double maxDist = 20.0, double rolloff = 100.0);
		// Play a fire-and-forget one-shot sound effect
		void playOneShot(double x, double y, const RaycastAudioState &state);
		// Play a fire-and-forget one-shot sound effect
		void playOneShot(const RaycastPositionalAudioState &state);
		// Play a fire-and-forget one-shot sound effect globally
		void playOneShotGlobal(const std::string &path, double volume = 100.0, double pitch = 100.0, double pitchRange = 16.0, int loops = 0);
		// Play a fire-and-forget one-shot sound effect globally
		void playOneShotGlobal(const RaycastAudioState &state);
		
		void update(double delta);
		void update(double delta, double volume);
		
		// Sync the timestamps to the audio states
		void syncTimestamps();
	
		void cache();
		void cache(const std::string &path);
		void cache(const RaycastAudioState &state);
		bool isCached(const std::string &path) const;
		bool isCached(const RaycastAudioState &state) const;
		void restore();

		void stopAll();

		double getVolume() const;
		void setVolume(double value);

	private:
		
		struct ActiveSource{
			ALuint source = 0;
			double volume = 100.0;
			double occlusion = 1.0;
			double currOcclusion = 1.0;
			bool isGlobal = false;
			int walls = 0;
			double x = 0;
			double y = 0;
			RaycastObject *owner = nullptr;	// nullptr for audio on the level
			RaycastAudioState* state;		// The actual audio state
			bool isOneShot = false;
		};
		double volume;
		bool volChanged = false;
		double playerX = 0;
		double playerY = 0;
		ALfloat initPos[3];
		ALfloat initVec[3];
		ALfloat initOrien[6];
		ALenum initDistModel;
		bool hasInitSettings = false;

		RaycastLevelData *level;
		
		std::vector<ActiveSource> activeSources;
		// Cache the decoded buffers keyed by the audio path
		std::unordered_map<std::string, ALuint> bufferCache;
		
		ALuint getMonoBuffer(const std::string &path);
		
		void releaseResources() override;
		const char *klassName() const override;

		void updateListener(RaycastPlayer *player, double delta);
		void releaseActiveSource(ActiveSource &source);
		void cacheAudio(RaycastObject *obj);
		void restoreState(RaycastObject *obj);
		void restoreState(double x, double y, RaycastAudioState *state, RaycastObject *obj = nullptr, bool oneShot = false);
		void configureSource(double x, double y, RaycastAudioState *state, ALuint source, ALuint buffer, bool playerSource = false);
		void play(double x, double y, RaycastAudioState *state, bool shift, RaycastObject *obj = nullptr, bool oneShot = false);
		void update(RaycastObject *obj);
		size_t indexOf(RaycastAudioState *state, RaycastObject *obj = nullptr, bool oneShot = false);
		void setSourceVolume(ALuint source, double v, double occlusion = 1.0);
		ALint syncTimestamp(ActiveSource &source);
		void saveInitAudioSettings();
		int getWallsBetweenPlayer(double x, double y) const;
		double getOcclusion(int walls) const;

};

#endif