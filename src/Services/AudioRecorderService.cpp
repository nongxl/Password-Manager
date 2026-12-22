#include "AudioRecorderService.h"
#include <M5Cardputer.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_set>

namespace {

std::vector<std::string> splitTabLine(const std::string& line) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t pos = line.find('\t', start);
        if (pos == std::string::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

bool endsWithWavIgnoreCase(const std::string& name) {
    if (name.size() < 4) return false;
    std::string ext = name.substr(name.size() - 4);
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext == ".wav";
}

std::string stripDirPrefix(const std::string& path) {
    size_t slash = path.find_last_of('/');
    return (slash == std::string::npos) ? path : path.substr(slash + 1);
}

uint32_t parseIdFromFilename(const std::string& filename) {
    uint32_t id = 0;
    bool foundDigit = false;
    for (char c : filename) {
        if (c >= '0' && c <= '9') {
            id = id * 10 + static_cast<uint32_t>(c - '0');
            foundDigit = true;
        } else if (foundDigit) {
            break;
        }
    }
    return id;
}

uint32_t readLe32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint16_t readLe16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) |
           (static_cast<uint16_t>(p[1]) << 8);
}

void writeLe32(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFF);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
    p[2] = static_cast<uint8_t>((v >> 16) & 0xFF);
    p[3] = static_cast<uint8_t>((v >> 24) & 0xFF);
}

void writeLe16(uint8_t* p, uint16_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFF);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
}

std::string sanitizeTsvField(std::string s) {
    for (char& c : s) {
        if (c == '\t' || c == '\r' || c == '\n') c = ' ';
    }
    return s;
}

} // namespace

AudioRecorderService::~AudioRecorderService() {
    shutdown();
}

void AudioRecorderService::onMicBufferRelease(void* args, void* data, size_t /*length*/) {
    auto* self = static_cast<AudioRecorderService*>(args);
    if (!self || !self->recBuf_) return;
    int16_t* base = self->recBuf_.get();
    for (size_t i = 0; i < kRecSlots; ++i) {
        if (data == base + (i * kChunkSamples)) {
            self->slotReady_[i].store(true, std::memory_order_release);
            break;
        }
    }
}

std::string AudioRecorderService::buildRecordingPath(const std::string& filename) const {
    return std::string(kRecordingsDir) + "/" + filename;
}

std::string AudioRecorderService::formatFilename(uint32_t id) const {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "REC_%04lu.wav", static_cast<unsigned long>(id));
    return std::string(buf);
}

void AudioRecorderService::writeWavHeader(File& file, uint32_t sampleRate, uint32_t dataBytes) {
    uint8_t hdr[44];
    std::memset(hdr, 0, sizeof(hdr));
    std::memcpy(hdr + 0, "RIFF", 4);
    writeLe32(hdr + 4, 36 + dataBytes);
    std::memcpy(hdr + 8, "WAVE", 4);
    std::memcpy(hdr + 12, "fmt ", 4);
    writeLe32(hdr + 16, 16); // PCM chunk size
    writeLe16(hdr + 20, 1);  // AudioFormat = PCM
    writeLe16(hdr + 22, 1);  // NumChannels = Mono
    writeLe32(hdr + 24, sampleRate);
    writeLe32(hdr + 28, sampleRate * 2); // ByteRate = sampleRate * channels * 2
    writeLe16(hdr + 32, 2);              // BlockAlign = channels * 2
    writeLe16(hdr + 34, 16);             // BitsPerSample
    std::memcpy(hdr + 36, "data", 4);
    writeLe32(hdr + 40, dataBytes);
    file.write(hdr, sizeof(hdr));
}

bool AudioRecorderService::parseWavHeader(File& file, uint32_t& outSampleRate, uint32_t& outDataOffset, uint32_t& outDataSize) {
    if (!file || file.size() < 44) return false;
    file.seek(0);
    uint8_t hdr[12];
    if (file.read(hdr, 12) != 12) return false;
    if (std::memcmp(hdr, "RIFF", 4) != 0 || std::memcmp(hdr + 8, "WAVE", 4) != 0) return false;

    outSampleRate = kDefaultSampleRate;
    outDataOffset = 44;
    outDataSize = static_cast<uint32_t>(file.size() > 44 ? file.size() - 44 : 0);

    bool foundData = false;
    uint32_t pos = 12;
    const uint32_t fileSize = static_cast<uint32_t>(file.size());
    while (pos + 8 <= fileSize) {
        file.seek(pos);
        uint8_t chunkHdr[8];
        if (file.read(chunkHdr, 8) != 8) break;
        uint32_t chunkSize = readLe32(chunkHdr + 4);
        if (std::memcmp(chunkHdr, "fmt ", 4) == 0 && chunkSize >= 16) {
            uint8_t fmt[16];
            if (file.read(fmt, 16) == 16) {
                uint32_t sr = readLe32(fmt + 4);
                if (sr >= 8000 && sr <= 48000) {
                    outSampleRate = sr;
                }
            }
        } else if (std::memcmp(chunkHdr, "data", 4) == 0) {
            outDataOffset = pos + 8;
            uint32_t maxRemain = (fileSize > outDataOffset) ? (fileSize - outDataOffset) : 0;
            outDataSize = (chunkSize > 0 && chunkSize <= maxRemain) ? chunkSize : maxRemain;
            foundData = true;
            break;
        }
        uint32_t nextPos = pos + 8 + chunkSize + (chunkSize & 1U);
        if (nextPos <= pos) break;
        pos = nextPos;
    }
    return foundData || fileSize >= 44;
}

bool AudioRecorderService::loadRecordings(std::vector<RecordingItem>& list) {
    list.clear();
    if (!SD.exists(kRecordingsDir)) {
        if (!SD.mkdir(kRecordingsDir)) {
            return false;
        }
    }

    bool dirty = false;
    std::unordered_set<std::string> knownFiles;
    uint32_t maxId = 0;

    // 1. Read existing index.tsv
    if (SD.exists(kIndexFilePath)) {
        File idxFile = SD.open(kIndexFilePath, FILE_READ);
        if (idxFile) {
            while (idxFile.available()) {
                String s = idxFile.readStringUntil('\n');
                std::string line = s.c_str();
                while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
                    line.pop_back();
                }
                if (line.empty() || line.rfind("id\t", 0) == 0) continue;

                auto cols = splitTabLine(line);
                if (cols.size() < 4) {
                    dirty = true;
                    continue;
                }

                RecordingItem item;
                item.id = static_cast<uint32_t>(std::strtoul(cols[0].c_str(), nullptr, 10));
                item.filename = stripDirPrefix(cols[1]);
                item.durationMs = static_cast<uint32_t>(std::strtoul(cols[2].c_str(), nullptr, 10));
                item.sampleRate = static_cast<uint32_t>(std::strtoul(cols[3].c_str(), nullptr, 10));
                if (item.sampleRate == 0) item.sampleRate = kDefaultSampleRate;
                if (cols.size() >= 5) item.synced = (cols[4] == "1");
                if (cols.size() >= 6) item.syncTime = static_cast<uint32_t>(std::strtoul(cols[5].c_str(), nullptr, 10));
                if (cols.size() >= 7 && !cols[6].empty()) item.aiStatus = cols[6];
                if (cols.size() >= 8) item.title = cols[7];

                std::string fullPath = buildRecordingPath(item.filename);
                if (!item.filename.empty() && SD.exists(fullPath.c_str())) {
                    knownFiles.insert(item.filename);
                    if (item.id > maxId) maxId = item.id;
                    list.push_back(std::move(item));
                } else {
                    dirty = true;
                }
            }
            idxFile.close();
        }
    }

    // 2. Scan /recordings/ for any untracked .wav files (self-healing)
    File dir = SD.open(kRecordingsDir);
    if (dir && dir.isDirectory()) {
        File entry = dir.openNextFile();
        while (entry) {
            if (!entry.isDirectory()) {
                std::string fname = stripDirPrefix(entry.name());
                if (!fname.empty() && fname[0] != '.' && endsWithWavIgnoreCase(fname)) {
                    if (knownFiles.find(fname) == knownFiles.end()) {
                        uint32_t sr = kDefaultSampleRate;
                        uint32_t dataOff = 44;
                        uint32_t dataSize = 0;
                        parseWavHeader(entry, sr, dataOff, dataSize);

                        RecordingItem item;
                        uint32_t parsedId = parseIdFromFilename(fname);
                        if (parsedId > 0 && parsedId > maxId) {
                            item.id = parsedId;
                            maxId = parsedId;
                        } else {
                            item.id = ++maxId;
                        }
                        item.filename = fname;
                        item.sampleRate = sr;
                        item.durationMs = (sr > 0) ? static_cast<uint32_t>((static_cast<uint64_t>(dataSize) * 1000ULL) / (sr * 2ULL)) : 0;
                        item.synced = false;
                        item.aiStatus = "pending";
                        knownFiles.insert(fname);
                        list.push_back(std::move(item));
                        dirty = true;
                    }
                }
            }
            entry.close();
            entry = dir.openNextFile();
        }
        dir.close();
    }

    // Sort descending by ID (newest recording first)
    std::sort(list.begin(), list.end(), [](const RecordingItem& a, const RecordingItem& b) {
        return a.id > b.id;
    });

    if (dirty) {
        saveIndex(list);
    }
    return true;
}

bool AudioRecorderService::saveIndex(const std::vector<RecordingItem>& list) {
    if (!SD.exists(kRecordingsDir)) {
        if (!SD.mkdir(kRecordingsDir)) return false;
    }

    File file = SD.open(kIndexFilePath, FILE_WRITE);
    if (!file) return false;

    file.println("id\tfilename\tduration_ms\tsample_rate\tsynced\tsync_time\tai_status\ttitle");
    for (const auto& item : list) {
        char prefix[128];
        std::snprintf(prefix, sizeof(prefix), "%lu\t%s\t%lu\t%lu\t%d\t%lu\t%s\t%s",
                      static_cast<unsigned long>(item.id),
                      sanitizeTsvField(item.filename).c_str(),
                      static_cast<unsigned long>(item.durationMs),
                      static_cast<unsigned long>(item.sampleRate),
                      item.synced ? 1 : 0,
                      static_cast<unsigned long>(item.syncTime),
                      sanitizeTsvField(item.aiStatus.empty() ? "pending" : item.aiStatus).c_str(),
                      sanitizeTsvField(item.title).c_str());
        file.println(prefix);
    }
    file.flush();
    file.close();
    return true;
}

bool AudioRecorderService::deleteRecording(std::vector<RecordingItem>& list, size_t index) {
    if (index >= list.size()) return false;
    std::string fullPath = buildRecordingPath(list[index].filename);
    if (SD.exists(fullPath.c_str())) {
        SD.remove(fullPath.c_str());
    }
    list.erase(list.begin() + static_cast<ptrdiff_t>(index));
    saveIndex(list);
    return true;
}

void AudioRecorderService::ensureSpeakerClosedForMic() {
    M5Cardputer.Speaker.stop();
    M5Cardputer.Speaker.end();
}

void AudioRecorderService::ensureMicClosedForSpeaker() {
    M5Cardputer.Mic.end();
    M5Cardputer.Mic.setBufferReleaseCallback(nullptr, nullptr);
}

bool AudioRecorderService::startRecording(std::vector<RecordingItem>& list, size_t& outNewIndex) {
    stopPlayback();
    if (recording_) {
        finishRecording(list, 0, true);
    }

    if (!SD.exists(kRecordingsDir)) {
        if (!SD.mkdir(kRecordingsDir)) return false;
    }

    uint32_t maxId = 0;
    for (const auto& it : list) {
        if (it.id > maxId) maxId = it.id;
    }
    uint32_t newId = maxId + 1;
    std::string fname = formatFilename(newId);
    while (SD.exists(buildRecordingPath(fname).c_str())) {
        newId++;
        fname = formatFilename(newId);
    }

    activeRecPath_ = buildRecordingPath(fname);
    recFile_ = SD.open(activeRecPath_.c_str(), FILE_WRITE);
    if (!recFile_) {
        activeRecPath_.clear();
        return false;
    }

    recSampleRate_ = kDefaultSampleRate;
    recordedBytes_ = 0;
    lastFlushMs_ = millis();
    writeWavHeader(recFile_, recSampleRate_, 0);
    recFile_.flush();

    // Allocate Ping-Pong DMA capture buffers (4 KB total)
    recBuf_.reset(new (std::nothrow) int16_t[kRecSlots * kChunkSamples]);
    if (!recBuf_) {
        recFile_.close();
        SD.remove(activeRecPath_.c_str());
        activeRecPath_.clear();
        return false;
    }
    std::memset(recBuf_.get(), 0, kRecSlots * kChunkSamples * sizeof(int16_t));
    for (size_t i = 0; i < kRecSlots; ++i) {
        slotReady_[i].store(false, std::memory_order_relaxed);
    }

    // Strict GPIO43 mutex: stop & end Speaker before starting Mic
    ensureSpeakerClosedForMic();
    M5Cardputer.Mic.setBufferReleaseCallback(this, &AudioRecorderService::onMicBufferRelease);
    if (!M5Cardputer.Mic.begin()) {
        M5Cardputer.Mic.setBufferReleaseCallback(nullptr, nullptr);
        recBuf_.reset();
        recFile_.close();
        SD.remove(activeRecPath_.c_str());
        activeRecPath_.clear();
        M5Cardputer.Speaker.begin();
        return false;
    }

    // Queue both capture buffers
    for (size_t i = 0; i < kRecSlots; ++i) {
        M5Cardputer.Mic.record(recBuf_.get() + (i * kChunkSamples), kChunkSamples, recSampleRate_, false);
    }

    RecordingItem item;
    item.id = newId;
    item.filename = fname;
    item.durationMs = 0;
    item.sampleRate = recSampleRate_;
    item.synced = false;
    item.syncTime = 0;
    item.aiStatus = "pending";
    list.insert(list.begin(), item);
    outNewIndex = 0;

    recording_ = true;
    recPaused_ = false;
    vuLevel_ = 0;
    std::memset(wavePoints_, 0, sizeof(wavePoints_));
    std::memset(spectrumBands_, 0, sizeof(spectrumBands_));
    std::memset(spectrumPeaks_, 0, sizeof(spectrumPeaks_));
    return true;
}

void AudioRecorderService::flushReadyRecSlots(RecordingItem* activeItem) {
    if (!recBuf_ || !recFile_) return;
    for (size_t i = 0; i < kRecSlots; ++i) {
        if (slotReady_[i].exchange(false, std::memory_order_acq_rel)) {
            int16_t* slotPtr = recBuf_.get() + (i * kChunkSamples);
            size_t bytesToWrite = kChunkSamples * sizeof(int16_t);
            size_t written = recFile_.write(reinterpret_cast<const uint8_t*>(slotPtr), bytesToWrite);
            if (written > 0) {
                recordedBytes_ += static_cast<uint32_t>(written);
                if (activeItem) {
                    activeItem->durationMs = getRecordedMs();
                }
            }
            extractVisuals(slotPtr, kChunkSamples);

            // Re-submit buffer if actively recording
            if (recording_ && !recPaused_) {
                M5Cardputer.Mic.record(slotPtr, kChunkSamples, recSampleRate_, false);
            }
        }
    }
}

void AudioRecorderService::tickRecording(RecordingItem& activeItem) {
    if (!recording_ || recPaused_) return;
    flushReadyRecSlots(&activeItem);

    uint32_t now = millis();
    if (now - lastFlushMs_ >= 3000) {
        lastFlushMs_ = now;
        if (recFile_) recFile_.flush();
    }
}

void AudioRecorderService::pauseRecording() {
    if (!recording_ || recPaused_) return;
    recPaused_ = true;

    M5Cardputer.Mic.end();
    // Safe to drain any buffers released right before end() returned
    flushReadyRecSlots(nullptr);
    M5Cardputer.Mic.setBufferReleaseCallback(nullptr, nullptr);
    if (recFile_) recFile_.flush();

    vuLevel_ = 0;
    decayVisuals();
}

bool AudioRecorderService::resumeRecording() {
    if (!recording_ || !recPaused_ || !recBuf_ || !recFile_) return false;

    for (size_t i = 0; i < kRecSlots; ++i) {
        slotReady_[i].store(false, std::memory_order_relaxed);
    }

    ensureSpeakerClosedForMic();
    M5Cardputer.Mic.setBufferReleaseCallback(this, &AudioRecorderService::onMicBufferRelease);
    if (!M5Cardputer.Mic.begin()) {
        M5Cardputer.Mic.setBufferReleaseCallback(nullptr, nullptr);
        return false;
    }

    for (size_t i = 0; i < kRecSlots; ++i) {
        M5Cardputer.Mic.record(recBuf_.get() + (i * kChunkSamples), kChunkSamples, recSampleRate_, false);
    }

    recPaused_ = false;
    lastFlushMs_ = millis();
    return true;
}

bool AudioRecorderService::finishRecording(std::vector<RecordingItem>& list, size_t activeIndex, bool save) {
    if (!recording_) return false;

    M5Cardputer.Mic.end();
    if (activeIndex < list.size()) {
        flushReadyRecSlots(&list[activeIndex]);
    } else {
        flushReadyRecSlots(nullptr);
    }
    M5Cardputer.Mic.setBufferReleaseCallback(nullptr, nullptr);

    recBuf_.reset();
    recording_ = false;
    recPaused_ = false;
    vuLevel_ = 0;
    std::memset(wavePoints_, 0, sizeof(wavePoints_));
    std::memset(spectrumBands_, 0, sizeof(spectrumBands_));
    std::memset(spectrumPeaks_, 0, sizeof(spectrumPeaks_));

    if (save) {
        if (recFile_) {
            recFile_.seek(0);
            writeWavHeader(recFile_, recSampleRate_, recordedBytes_);
            recFile_.flush();
            recFile_.close();
        }
        if (activeIndex < list.size()) {
            list[activeIndex].durationMs = getRecordedMs();
        }
        saveIndex(list);
    } else {
        if (recFile_) recFile_.close();
        if (!activeRecPath_.empty() && SD.exists(activeRecPath_.c_str())) {
            SD.remove(activeRecPath_.c_str());
        }
        if (activeIndex < list.size()) {
            list.erase(list.begin() + static_cast<ptrdiff_t>(activeIndex));
        }
        saveIndex(list);
    }

    activeRecPath_.clear();
    return true;
}

bool AudioRecorderService::startPlayback(const RecordingItem& item) {
    if (recording_) return false;
    stopPlayback();

    std::string fullPath = buildRecordingPath(item.filename);
    if (!SD.exists(fullPath.c_str())) return false;

    playFile_ = SD.open(fullPath.c_str(), FILE_READ);
    if (!playFile_) return false;

    if (!parseWavHeader(playFile_, playSampleRate_, playDataOffset_, playDataSize_) || playDataSize_ == 0) {
        playFile_.close();
        return false;
    }

    computeOverviewWaveform();

    playBuf_.reset(new (std::nothrow) int16_t[kPlaySlots * kChunkSamples]);
    if (!playBuf_) {
        playFile_.close();
        return false;
    }

    // Strict GPIO43 mutex: end Mic before starting Speaker
    ensureMicClosedForSpeaker();
    if (!M5Cardputer.Speaker.begin()) {
        playBuf_.reset();
        playFile_.close();
        return false;
    }
    M5Cardputer.Speaker.setVolume(200);

    playFile_.seek(playDataOffset_);
    playedBytes_ = 0;
    playSlotIndex_ = 0;
    playing_ = true;
    playPaused_ = false;
    vuLevel_ = 0;
    std::memset(wavePoints_, 0, sizeof(wavePoints_));
    return true;
}

bool AudioRecorderService::tickPlayback() {
    if (!playing_) return false;
    if (playPaused_) return true;
    if (!playFile_ || !playBuf_) {
        stopPlayback();
        return false;
    }

    // Keep up to 2 chunks queued on virtual channel 0
    while (M5Cardputer.Speaker.isPlaying(0) < 2) {
        if (playedBytes_ >= playDataSize_) {
            break;
        }
        uint32_t remain = playDataSize_ - playedBytes_;
        size_t maxBytes = kChunkSamples * sizeof(int16_t);
        size_t toRead = (remain < maxBytes) ? static_cast<size_t>(remain) : maxBytes;
        toRead &= ~static_cast<size_t>(1); // 16-bit sample alignment
        if (toRead == 0) break;

        int16_t* slotPtr = playBuf_.get() + (playSlotIndex_ * kChunkSamples);
        size_t got = playFile_.read(reinterpret_cast<uint8_t*>(slotPtr), toRead);
        got &= ~static_cast<size_t>(1);
        if (got == 0) {
            playedBytes_ = playDataSize_;
            break;
        }

        size_t samples = got / sizeof(int16_t);
        extractVisuals(slotPtr, samples);
        M5Cardputer.Speaker.playRaw(slotPtr, samples, playSampleRate_, false, 1, 0, false);

        playedBytes_ += static_cast<uint32_t>(got);
        playSlotIndex_ = (playSlotIndex_ + 1) % kPlaySlots;
    }

    if (playedBytes_ >= playDataSize_ && !M5Cardputer.Speaker.isPlaying(0)) {
        stopPlayback();
        return false;
    }
    return true;
}

void AudioRecorderService::pausePlayback() {
    if (!playing_ || playPaused_) return;
    playPaused_ = true;
    M5Cardputer.Speaker.stop(0);
    vuLevel_ = 0;
}

void AudioRecorderService::resumePlayback() {
    if (!playing_ || !playPaused_) return;
    playPaused_ = false;
}

void AudioRecorderService::seekRelative(int32_t deltaMs) {
    if (!playing_ || !playFile_ || playSampleRate_ == 0) return;
    int64_t bytesPerSec = static_cast<int64_t>(playSampleRate_) * 2;
    int64_t deltaBytes = (static_cast<int64_t>(deltaMs) * bytesPerSec) / 1000;
    int64_t target = static_cast<int64_t>(playedBytes_) + deltaBytes;
    if (target < 0) target = 0;
    if (target > static_cast<int64_t>(playDataSize_)) target = static_cast<int64_t>(playDataSize_);
    target &= ~static_cast<int64_t>(1); // 16-bit alignment

    playedBytes_ = static_cast<uint32_t>(target);
    playFile_.seek(playDataOffset_ + playedBytes_);

    if (!playPaused_) {
        M5Cardputer.Speaker.stop(0);
    }
}

void AudioRecorderService::stopPlayback() {
    if (!playing_ && !playBuf_ && !playFile_) return;
    M5Cardputer.Speaker.stop(0);
    if (playFile_) playFile_.close();
    playBuf_.reset();
    playing_ = false;
    playPaused_ = false;
    playedBytes_ = 0;
    playDataSize_ = 0;
    vuLevel_ = 0;
    std::memset(wavePoints_, 0, sizeof(wavePoints_));
    std::memset(spectrumBands_, 0, sizeof(spectrumBands_));
    std::memset(spectrumPeaks_, 0, sizeof(spectrumPeaks_));
    std::memset(overviewWave_, 0, sizeof(overviewWave_));
}

void AudioRecorderService::shutdown() {
    if (recording_) {
        M5Cardputer.Mic.end();
        M5Cardputer.Mic.setBufferReleaseCallback(nullptr, nullptr);
        if (recFile_) {
            recFile_.seek(0);
            writeWavHeader(recFile_, recSampleRate_, recordedBytes_);
            recFile_.flush();
            recFile_.close();
        }
        recBuf_.reset();
        recording_ = false;
        recPaused_ = false;
    }
    stopPlayback();

    // Restore default Speaker state for the rest of the firmware
    ensureMicClosedForSpeaker();
    M5Cardputer.Speaker.stop();
    M5Cardputer.Speaker.end();
    M5Cardputer.Speaker.begin();
}

uint32_t AudioRecorderService::getRecordedMs() const {
    if (recSampleRate_ == 0) return 0;
    return static_cast<uint32_t>((static_cast<uint64_t>(recordedBytes_) * 1000ULL) / (recSampleRate_ * 2ULL));
}

uint32_t AudioRecorderService::getPlaybackPositionMs() const {
    if (playSampleRate_ == 0) return 0;
    return static_cast<uint32_t>((static_cast<uint64_t>(playedBytes_) * 1000ULL) / (playSampleRate_ * 2ULL));
}

uint32_t AudioRecorderService::getPlaybackDurationMs() const {
    if (playSampleRate_ == 0) return 0;
    return static_cast<uint32_t>((static_cast<uint64_t>(playDataSize_) * 1000ULL) / (playSampleRate_ * 2ULL));
}

void AudioRecorderService::extractVisuals(const int16_t* samples, size_t count) {
    if (!samples || count == 0) return;

    // 1. Compute average absolute level for VU meter
    uint64_t absSum = 0;
    for (size_t i = 0; i < count; ++i) {
        int32_t v = samples[i];
        absSum += static_cast<uint64_t>(v < 0 ? -v : v);
    }
    uint32_t avgAbs = static_cast<uint32_t>(absSum / count);
    // Boost mildly so normal speech reads comfortably on the bar
    int32_t targetVu = static_cast<int32_t>((avgAbs * 100U) / 5500U);
    if (targetVu > 100) targetVu = 100;
    vuLevel_ = static_cast<uint8_t>((vuLevel_ * 2 + targetVu * 3) / 5);

    // 2. Compute 48-point signed peak waveform with light temporal smoothing
    size_t step = count / kWavePointCount;
    if (step == 0) step = 1;
    for (size_t p = 0; p < kWavePointCount; ++p) {
        size_t start = p * step;
        if (start >= count) start = count - 1;
        size_t end = start + step;
        if (end > count) end = count;

        int32_t peak = 0;
        int32_t absPeak = 0;
        for (size_t j = start; j < end; ++j) {
            int32_t s = samples[j];
            int32_t a = (s < 0) ? -s : s;
            if (a > absPeak) {
                absPeak = a;
                peak = s;
            }
        }
        // Adaptive gain mapped to -100..100
        int32_t norm = (peak * 100) / 8000;
        if (norm > 100) norm = 100;
        if (norm < -100) norm = -100;

        int32_t smoothed = (static_cast<int32_t>(wavePoints_[p]) * 35 + norm * 65) / 100;
        wavePoints_[p] = static_cast<int8_t>(smoothed);
    }

    // 3. Lightweight 64-point real FFT for 24-band symmetric spectrum bars (stack-only)
    constexpr size_t N = 64;
    constexpr float kTwoPi = 6.28318530718f;
    float re[N];
    float im[N];
    for (size_t i = 0; i < N; ++i) {
        size_t srcIdx = (i * count) / N;
        if (srcIdx >= count) srcIdx = count - 1;
        // Hann window
        float w = 0.5f * (1.0f - std::cos(kTwoPi * static_cast<float>(i) / static_cast<float>(N - 1)));
        re[i] = (static_cast<float>(samples[srcIdx]) / 32768.0f) * w;
        im[i] = 0.0f;
    }

    // Bit-reversal permutation
    for (size_t i = 1, j = 0; i < N; ++i) {
        size_t bit = N >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            std::swap(re[i], re[j]);
            std::swap(im[i], im[j]);
        }
    }

    // Iterative Cooley-Tukey radix-2 FFT
    for (size_t len = 2; len <= N; len <<= 1) {
        float ang = -kTwoPi / static_cast<float>(len);
        float wlenRe = std::cos(ang);
        float wlenIm = std::sin(ang);
        for (size_t i = 0; i < N; i += len) {
            float wRe = 1.0f;
            float wIm = 0.0f;
            size_t half = len >> 1;
            for (size_t j = 0; j < half; ++j) {
                float uRe = re[i + j];
                float uIm = im[i + j];
                float vRe = re[i + j + half] * wRe - im[i + j + half] * wIm;
                float vIm = re[i + j + half] * wIm + im[i + j + half] * wRe;
                re[i + j] = uRe + vRe;
                im[i + j] = uIm + vIm;
                re[i + j + half] = uRe - vRe;
                im[i + j + half] = uIm - vIm;
                float nextWRe = wRe * wlenRe - wIm * wlenIm;
                wIm = wRe * wlenIm + wIm * wlenRe;
                wRe = nextWRe;
            }
        }
    }

    // Map positive frequency bins (1..31) to 24 bands with mild high-freq boost
    for (size_t b = 0; b < kSpectrumBandCount; ++b) {
        size_t bin = 1 + (b * 30) / (kSpectrumBandCount - 1);
        if (bin >= N / 2) bin = N / 2 - 1;
        float mag = std::sqrt(re[bin] * re[bin] + im[bin] * im[bin]);
        // Slight emphasis for upper vocal harmonics
        float boost = 1.0f + (static_cast<float>(b) / static_cast<float>(kSpectrumBandCount)) * 0.9f;
        float scaled = std::sqrt(mag * boost * 6.5f) * 100.0f;
        if (scaled < 0.0f) scaled = 0.0f;
        if (scaled > 100.0f) scaled = 100.0f;
        uint8_t target = static_cast<uint8_t>(scaled);

        // Fast attack, smooth decay
        if (target >= spectrumBands_[b]) {
            spectrumBands_[b] = static_cast<uint8_t>((spectrumBands_[b] * 30 + target * 70) / 100);
        } else {
            spectrumBands_[b] = static_cast<uint8_t>((spectrumBands_[b] * 72 + target * 28) / 100);
        }

        // Peak hold cap
        if (spectrumBands_[b] >= spectrumPeaks_[b]) {
            spectrumPeaks_[b] = spectrumBands_[b];
        } else if (spectrumPeaks_[b] > 4) {
            spectrumPeaks_[b] = static_cast<uint8_t>(spectrumPeaks_[b] - 4);
        } else {
            spectrumPeaks_[b] = 0;
        }
    }
}

void AudioRecorderService::computeOverviewWaveform() {
    std::memset(overviewWave_, 0, sizeof(overviewWave_));
    if (!playFile_ || playDataSize_ < 2) return;

    uint16_t rawPeaks[kOverviewPointCount];
    uint16_t globalMax = 1500; // floor to avoid boosting pure silence noise
    constexpr size_t kWinSamples = 64;
    int16_t win[kWinSamples];

    for (size_t i = 0; i < kOverviewPointCount; ++i) {
        uint32_t offset = static_cast<uint32_t>((static_cast<uint64_t>(i) * playDataSize_) / kOverviewPointCount);
        offset &= ~static_cast<uint32_t>(1);
        if (offset >= playDataSize_) {
            rawPeaks[i] = 0;
            continue;
        }
        uint32_t remain = playDataSize_ - offset;
        size_t toRead = std::min<size_t>(kWinSamples * sizeof(int16_t), static_cast<size_t>(remain));
        toRead &= ~static_cast<size_t>(1);
        if (toRead < 2) {
            rawPeaks[i] = 0;
            continue;
        }
        playFile_.seek(playDataOffset_ + offset);
        size_t got = playFile_.read(reinterpret_cast<uint8_t*>(win), toRead);
        size_t samplesRead = got / sizeof(int16_t);
        uint16_t peak = 0;
        for (size_t s = 0; s < samplesRead; ++s) {
            int32_t v = win[s];
            uint16_t a = static_cast<uint16_t>(v < 0 ? -v : v);
            if (a > peak) peak = a;
        }
        rawPeaks[i] = peak;
        if (peak > globalMax) globalMax = peak;
    }

    for (size_t i = 0; i < kOverviewPointCount; ++i) {
        uint32_t norm = (static_cast<uint32_t>(rawPeaks[i]) * 100U) / globalMax;
        if (norm < 5) norm = 5;
        if (norm > 100) norm = 100;
        overviewWave_[i] = static_cast<uint8_t>(norm);
    }

    playFile_.seek(playDataOffset_);
}

void AudioRecorderService::decayVisuals() {
    vuLevel_ = static_cast<uint8_t>(vuLevel_ / 2);
    for (size_t p = 0; p < kWavePointCount; ++p) {
        wavePoints_[p] = static_cast<int8_t>(wavePoints_[p] / 2);
    }
    for (size_t b = 0; b < kSpectrumBandCount; ++b) {
        spectrumBands_[b] = static_cast<uint8_t>((spectrumBands_[b] * 7) / 10);
        if (spectrumPeaks_[b] > 4) {
            spectrumPeaks_[b] = static_cast<uint8_t>(spectrumPeaks_[b] - 4);
        } else {
            spectrumPeaks_[b] = 0;
        }
    }
}
