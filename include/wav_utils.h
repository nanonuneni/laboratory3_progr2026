#pragma once
#include <cstdint>
#include <vector>
#include <string>

// WAV Header structure (44 bytes)
#pragma pack(push, 1)
struct WavHeader {
    char     chunkId[4];       // "RIFF"
    uint32_t chunkSize;        // File size - 8
    char     format[4];        // "WAVE"
    char     subchunk1Id[4];   // "fmt "
    uint32_t subchunk1Size;    // 16 (for PCM)
    uint16_t audioFormat;      // 1 (PCM)
    uint16_t numChannels;      // 1 (Mono) or 2 (Stereo) etc.
    uint32_t sampleRate;       // 44100
    uint32_t byteRate;         // sampleRate * numChannels * bitsPerSample / 8
    uint16_t blockAlign;       // numChannels * bitsPerSample / 8
    uint16_t bitsPerSample;    // 8, 16, 24, 32...
    char     subchunk2Id[4];   // "data"
    uint32_t subchunk2Size;    // Data size in bytes
};
#pragma pack(pop)

// Function declarations
int16_t clamp_audio(int value);
bool read_wav(const std::string & path, std::vector<int16_t> & data, uint32_t & rate);
bool write_wav(const std::string & path, const std::vector<int16_t> & data, uint32_t rate);
bool make_sine(const std::string & path, double freq, double seconds, double amp, uint32_t rate = 44100);
void change_volume(std::vector<int16_t> & data, double factor);
std::pair<std::vector<int16_t>, uint32_t> decimate(const std::vector<int16_t> & data, uint32_t rate, int N);