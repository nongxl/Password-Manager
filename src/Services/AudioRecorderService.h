#ifndef AUDIO_RECORDER_SERVICE_H
#define AUDIO_RECORDER_SERVICE_H

#include <SD.h>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "Models/RecordingItem.h"

class AudioRecorderService {
public:
    static constexpr const char* kRecordingsDir = "/recordings";
    static constexpr const char* kIndexFilePath = "/recordings/index.tsv";
    static constexpr uint32_t kDefaultSampleRate = 16000;
    static constexpr size_t kChunkSamples = 1024;
    static constexpr size_t kRecSlots = 2;
    static constexpr size_t kPlaySlots = 3;
    static constexpr size_t kWavePointCount = 48;
    static constexpr size_t kSpectrumBandCount = 24;
    static constexpr size_t kOverviewPointCount = 108;

    AudioRecorderService() = default;
    ~AudioRecorderService();

    // Index & SD management
    bool loadRecordings(std::vector<RecordingItem>& list);
    bool saveIndex(const std::vector<RecordingItem>& list);
    bool deleteRecording(std::vector<RecordingItem>& list, size_t index);

    // Streaming WAV recording (multiple pauses append to the same file)
    bool startRecording(std::vector<RecordingItem>& list, size_t& outNewIndex);
    void tickRecording(RecordingItem& activeItem);
    void pauseRecording();
    bool resumeRecording();
    bool finishRecording(std::vector<RecordingItem>& list, size_t activeIndex, bool save);

    // Streaming WAV playback with relative seek
    bool startPlayback(const RecordingItem& item);
    bool tickPlayback(); // returns false when finished or stopped
    void pausePlayback();
    void resumePlayback();
    void seekRelative(int32_t deltaMs);
    void stopPlayback();

    // Release all audio buffers and restore default Speaker state
    void shutdown();

    // State & visualization accessors
    bool isRecording() const { return recording_; }
    bool isRecPaused() const { return recPaused_; }
    bool isPlaying() const { return playing_; }
    bool isPlayPaused() const { return playPaused_; }

    uint32_t getRecordedMs() const;
    uint32_t getPlaybackPositionMs() const;
    uint32_t getPlaybackDurationMs() const;

    uint8_t getVuLevel() const { return vuLevel_; }
    const int8_t* getWavePoints() const { return wavePoints_; }
    const uint8_t* getSpectrumBands() const { return spectrumBands_; }
    const uint8_t* getSpectrumPeaks() const { return spectrumPeaks_; }
    const uint8_t* getOverviewWave() const { return overviewWave_; }
    void decayVisuals();

private:
    static void onMicBufferRelease(void* args, void* data, size_t length);

    void writeWavHeader(File& file, uint32_t sampleRate, uint32_t dataBytes);
    bool parseWavHeader(File& file, uint32_t& outSampleRate, uint32_t& outDataOffset, uint32_t& outDataSize);
    void extractVisuals(const int16_t* samples, size_t count);
    void computeOverviewWaveform();
    void flushReadyRecSlots(RecordingItem* activeItem);
    void ensureSpeakerClosedForMic();
    void ensureMicClosedForSpeaker();
    std::string buildRecordingPath(const std::string& filename) const;
    std::string formatFilename(uint32_t id) const;

    // Recording state
    bool recording_ = false;
    bool recPaused_ = false;
    File recFile_;
    std::string activeRecPath_;
    uint32_t recSampleRate_ = kDefaultSampleRate;
    uint32_t recordedBytes_ = 0;
    uint32_t lastFlushMs_ = 0;
    std::unique_ptr<int16_t[]> recBuf_; // kRecSlots * kChunkSamples
    std::atomic<bool> slotReady_[kRecSlots]{{false}, {false}};

    // Playback state
    bool playing_ = false;
    bool playPaused_ = false;
    File playFile_;
    uint32_t playSampleRate_ = kDefaultSampleRate;
    uint32_t playDataOffset_ = 44;
    uint32_t playDataSize_ = 0;
    uint32_t playedBytes_ = 0;
    size_t playSlotIndex_ = 0;
    std::unique_ptr<int16_t[]> playBuf_; // kPlaySlots * kChunkSamples

    // Visualization state
    uint8_t vuLevel_ = 0;
    int8_t wavePoints_[kWavePointCount] = {0};
    uint8_t spectrumBands_[kSpectrumBandCount] = {0};
    uint8_t spectrumPeaks_[kSpectrumBandCount] = {0};
    uint8_t overviewWave_[kOverviewPointCount] = {0};
};

#endif // AUDIO_RECORDER_SERVICE_H
