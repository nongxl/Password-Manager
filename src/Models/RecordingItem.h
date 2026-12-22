#ifndef RECORDING_ITEM_H
#define RECORDING_ITEM_H

#include <cstdint>
#include <string>

struct RecordingItem {
    uint32_t id = 0;
    std::string filename;       // e.g. "REC_0001.wav"
    uint32_t durationMs = 0;
    uint32_t sampleRate = 16000;
    bool synced = false;
    uint32_t syncTime = 0;
    std::string aiStatus = "pending"; // reserved for PC AI pipeline: "pending" / "done"
    std::string title;                // reserved for PC AI summarized short title
};

#endif // RECORDING_ITEM_H
